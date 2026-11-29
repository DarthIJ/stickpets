#include "link.h"

#ifndef SIM
#include <ESPmDNS.h>
#endif
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <freertos/task.h>
#include <mbedtls/sha256.h>

#include <atomic>

#include "engine/engine.h"
#include "engine/screens.h"
#include "engine/web.h"
#include "net.h"

// The stick calls the Studio (../studio/STICK-LINK.md): hello with its /state once online, then every minute and at
// once when a version on trial is kept; its screen after each hello; and, while it is trusted, the version the Studio
// offers, checked by its length and SHA-256 before it is installed to run on trial (net.h).
//
// The stick finds a Studio over mDNS if it has no saved address or its hellos keep failing. A pairing build can save
// a fallback URL in NVS (`studio`), and a legacy token, which is never shown or logged.
//
// The link runs in its own task, so the game never waits for the network. What it sends reads the game (the /state
// text, the screen's pixels), so the game's loop reads them when the task asks (loop()), into buffers the task then
// sends. The loop also shows the download's progress, and saves the game and restarts once the new version is in.
namespace studio {
namespace {
String url, savedUrl, token, mac;
UpdatingScene *updating = nullptr;

enum Ask { NOTHING, STATE, SCREEN };
std::atomic<int> asked{NOTHING};  // what the task waits for the game's loop to read
char state[STATE_TEXT];
bool stateTrusted = false;  // net::trusted as the state was read
uint8_t *screen = nullptr;  // SCREEN_BMP bytes
std::atomic<bool> online{false}, helloNow{false}, busy{false}, installed{false};
std::atomic<uint32_t> downloaded{0}, total{0};  // the download's bytes so far, and all of them
bool wasTrusted = true;

// Asks the game's loop to read the game, and waits for it: it may be held up (a push over ArduinoOTA).
bool ask(Ask what) {
  asked = what;
  for (int i = 0; i < 200 && asked == what; i++) delay(10);
  int still = what;
  return !asked.compare_exchange_strong(still, NOTHING);
}

// A request to the Studio, carrying the stick's identity on a connection of its own.
bool open(HTTPClient &http, const String &path, uint16_t timeoutMs) {
  if (!http.begin(url + path)) return false;
  http.setReuse(false);
  http.setConnectTimeout(timeoutMs);
  http.setTimeout(timeoutMs);
  http.addHeader("X-Stick", mac);
  http.addHeader("X-Stick-Pet", PET_NAME);
  // The stick's saved token only goes to the Studio it was paired with, never to one found on the network.
  if (token.length() && url == savedUrl.c_str()) http.addHeader("Authorization", "Bearer " + token);
  return true;
}

// A short, sized answer, read here within 5 s: HTTPClient's getString() can wait forever on one that stops halfway.
bool readAnswer(HTTPClient &http, char *answer, size_t room) {
  int size = http.getSize();
  NetworkClient *body = size > 0 ? http.getStreamPtr() : nullptr;
  if (size < 0 || size >= (int)room || (size > 0 && !body)) return false;
  int at = 0;
  for (unsigned long from = millis(); at < size && millis() - from < 5000;) {
    int n = body->available() ? body->read((uint8_t *)answer + at, size - at) : 0;
    if (n > 0) at += n;
    else if (!body->connected()) break;
    else delay(5);
  }
  answer[at] = 0;
  return at == size;
}

// Pulls the offered image into the other app slot, hashing every byte as it is written, and finishes it only when its
// length and SHA-256 are the ones offered, telling the Studio it got it. Anything else aborts it: nothing changes, and
// the next hello tries again.
bool fetch(const char *sha, uint32_t bytes, const char *commit) {
  HTTPClient http;
  if (!open(http, String("/firmware/") + sha, 30000)) return false;
  int code = http.GET();
  if (code != 200 || http.getSize() != (int)bytes) {
    printf("link: the update didn't start (%d, %d bytes)\n", code, http.getSize());
    return false;
  }
  NetworkClient *body = http.getStreamPtr();  // nullptr once the connection is gone
  if (!body) return printf("link: the update's connection closed before its first byte\n"), false;
  if (!Update.begin(bytes)) return printf("link: the update didn't start: %s\n", Update.errorString()), false;
#ifdef SIM
  Update.commit = commit;  // a pretend image can't say which commit it is: the simulator keeps what the Studio said
#endif
  total = bytes, downloaded = 0, busy = true;
  mbedtls_sha256_context hash;
  mbedtls_sha256_init(&hash);
  mbedtls_sha256_starts(&hash, 0);
  static uint8_t chunk[1024];
  uint32_t done = 0;
  unsigned long lastByte = millis();
  while (done < bytes && millis() - lastByte < 30000) {
    int n = body->available() ? body->read(chunk, min(sizeof chunk, (size_t)(bytes - done))) : 0;
    if (n <= 0) {
      if (!body->connected()) break;
      delay(5);
      continue;
    }
    mbedtls_sha256_update(&hash, chunk, n);
    if (Update.write(chunk, n) != (size_t)n) break;
    done += n, downloaded = done, lastByte = millis();
  }
  http.end();
  uint8_t sum[32];
  char hex[65];
  mbedtls_sha256_finish(&hash, sum);
  mbedtls_sha256_free(&hash);
  for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", sum[i]);
  if (done != bytes || strcmp(hex, sha)) {
    printf("link: the update's %s didn't match: not installed\n", done != bytes ? "length" : "SHA-256");
    Update.abort();
    return false;
  }
  // Every byte is in and right: the Studio counts the offer as sent. If it doesn't hear, the next hello settles it.
  if (open(http, String("/got/") + sha, 5000)) http.POST(String()), http.end();
  if (!Update.end()) return printf("link: the update wasn't installed: %s\n", Update.errorString()), false;
  printf("link: update %s installed, restarting onto it\n", commit);
  return true;
}

void download(const char *sha, uint32_t bytes, const char *commit) {
  if (!net::claimUpdater(net::BY_LINK)) return void(printf("link: another update is running: not now\n"));
  if (fetch(sha, bytes, commit)) return void(installed = true);  // the loop saves and restarts; the claim stays
  busy = false;
  net::updater = net::FREE;
}

bool hello() {
  if (!ask(STATE)) return false;
  bool trusted = stateTrusted;
  HTTPClient http;
  if (!open(http, "/hello", 5000)) return false;
  http.addHeader("Content-Type", "text/plain");
  int code = http.POST(String(state));
  char answer[160];
  bool whole = code == 200 && readAnswer(http, answer, sizeof answer);
  http.end();
  if (code != 200) return printf("link: hello answered %d\n", code), false;
  if (!whole) return printf("link: hello's answer didn't come whole\n"), false;
  if (screen && ask(SCREEN) && open(http, "/screen", 5000)) {
    http.addHeader("Content-Type", "image/bmp");
    http.PUT(screen, SCREEN_BMP);
    http.end();
  }
  char sha[65], commit[41];
  unsigned bytes = 0;
  if (trusted && sscanf(answer, "update %64s %u %40s", sha, &bytes, commit) == 3 && strlen(sha) == 64)
    download(sha, bytes, commit);
  return true;
}

#ifndef SIM
String discover() {
  // ArduinoOTA starts the shared mDNS responder in net::loop(), before online is set in studio::loop().
  if (!MDNS.queryService("stickpets", "tcp")) return "";
  const auto address = MDNS.address(0);
  const auto port = MDNS.port(0);
  return address != INADDR_NONE && port ? "http://" + address.toString() + ":" + String(port) : String();
}
#endif

// The link's own task.
void run(void *) {
  unsigned long every = 60000, saidAt = 0;
#ifdef SIM
  if (const char *seconds = getenv("SIM_HELLO_SECONDS")) every = atoi(seconds) * 1000;  // sooner, for sim/link-check
#endif
  bool said = false;
#ifndef SIM
  unsigned failures = 0;
#endif
  for (;;) {
    delay(100);
    if (!online) continue;
    if (!helloNow.exchange(false) && said && millis() - saidAt < every) continue;
    said = true;
    saidAt = millis();
#ifndef SIM
    if (!url.length() || failures >= 3) {
      const String found = discover();
      url = found.length() ? found : savedUrl;
    }
    if (url.length() && hello()) failures = 0;
    else if (url != savedUrl && savedUrl.length()) {
      url = savedUrl;
      if (hello()) failures = 0;
      else if (failures < 3) failures++;
    } else if (failures < 3) failures++;
#else
    hello();
#endif
  }
}
}  // namespace

void begin(UpdatingScene &scene) {
  Preferences prefs;
  prefs.begin("studio", false);
#ifdef STUDIO_URL
  if (prefs.getString("url") != STUDIO_URL) prefs.putString("url", STUDIO_URL);
#endif
#ifdef STICK_TOKEN
  if (prefs.getString("token") != STICK_TOKEN) prefs.putString("token", STICK_TOKEN);
#endif
  savedUrl = prefs.getString("url"), url = savedUrl, token = prefs.getString("token");
  prefs.end();
#ifdef SIM
  if (const char *simUrl = getenv("SIM_STUDIO_URL")) savedUrl = url = simUrl, token = getenv("SIM_STICK_TOKEN") ?: "";
  if (!url.length()) return;
  mac = getenv("SIM_STICK_MAC") ?: "020000000001";
#else
  uint8_t bytes[6] = {};
  WiFi.macAddress(bytes);
  char hex[13];
  snprintf(hex, sizeof hex, "%02x%02x%02x%02x%02x%02x", bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5]);
  mac = hex;
#endif
  updating = &scene;
  screen = (uint8_t *)malloc(SCREEN_BMP);  // in PSRAM on the stick
  wasTrusted = net::trusted;
  xTaskCreatePinnedToCore(run, "link", 8192, nullptr, 1, nullptr, 0);  // the game's loop runs on the other core
}

void loop() {
  if (!updating) return;
  online = net::online();
  if (net::trusted && !wasTrusted) helloNow = true;  // a version on trial was just kept: tell the Studio at once
  wasTrusted = net::trusted;
  int what = asked;
  if (what == STATE) stateText(state, sizeof state), stateTrusted = net::trusted;
  if (what == SCREEN) screenBmp(screen);
  if (what) asked.compare_exchange_strong(what, NOTHING);
  static uint32_t shown = UINT32_MAX;  // the bytes the progress bar shows
  if (!busy) shown = UINT32_MAX;
  else {
    if (scene != updating) go(*updating);
    if (downloaded != shown) shown = downloaded, updating->showProgress(shown, total);
  }
  if (installed) save(), ESP.restart();
}

bool downloading() { return busy; }
}  // namespace studio
