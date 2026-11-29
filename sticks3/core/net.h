#pragma once

#include <ArduinoOTA.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <esp_sntp.h>
#include <esp_system.h>
#include <time.h>

#include <atomic>

#include "stickpets/language.h"

#include "secrets.h"

#ifndef FIRMWARE_COMMIT
#define FIRMWARE_COMMIT "unknown"
#endif

// Home Wi-Fi in the background: the clock from the internet, and firmware updates over the air
// (pio run -e ota -t upload, password OTA_PASSWORD) at sticks3.local. The Studio's updates come over the stick link
// instead, which the stick starts (link.cpp).
//
// The Wi-Fi name and password live in the stick's own storage (NVS), which updates leave alone: a build that has them
// (the Mac's, from the Secrets panel) saves them, and a build without them (the Studio's) uses the saved ones. With
// none saved, the game plays offline.
namespace net {
inline bool started = false;
inline WebServer web(80);
inline bool wifiSaved = false;

// Local time for bedtime: UK time, GMT in winter and BST (+1) from the last Sunday of March to the last of October.
inline constexpr const char *TIMEZONE = "GMT0BST,M3.5.0/1,M10.5.0";
inline uint32_t syncedAt = 0;  // when the internet last set the clock, for /state

inline void begin() {
  Preferences prefs;
  prefs.begin("wifi", false);
#ifdef WIFI_SSID
  if (sizeof WIFI_SSID > 1 && (prefs.getString("ssid") != WIFI_SSID || prefs.getString("pass") != WIFI_PASSWORD))
    prefs.putString("ssid", WIFI_SSID), prefs.putString("pass", WIFI_PASSWORD);
#endif
  String ssid = prefs.getString("ssid"), pass = prefs.getString("pass");
  prefs.end();
#ifdef SIM
  wifiSaved = true;  // the simulator's internet is its own switch
#else
  wifiSaved = ssid.length() > 0;
#endif
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("sticks3");
  if (wifiSaved) WiFi.begin(ssid.c_str(), pass.c_str());
  // The clock is set at every start, so it's right again after each nap (the chip's sleep clock drifts), and then hourly.
  sntp_set_time_sync_notification_cb([](timeval *tv) { syncedAt = tv->tv_sec; });
  configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");
  ArduinoOTA.setHostname("sticks3");
  ArduinoOTA.setPassword(OTA_PASSWORD);
}

inline bool online() { return wifiSaved && WiFi.status() == WL_CONNECTED; }

// A new version over the air is on trial: it is kept once it has been online for 5 s in a row, so it can take the
// next fix. If it restarts first (a crash), or isn't kept within a minute, the bootloader goes back to the version
// before. While on trial it takes no update (that would overwrite the version before) and doesn't nap (engine/engine.cpp).
// /state names images by the start of the SHA-256 each carries at its end: `image`, the running one, and `rejected`,
// the one the bootloader last turned down (crashed or gave up on its trial), which needn't have run a line for it.
// The Studio compares them with what it built, and never sends a rejected image again.
// `why` says how the rejected image ended, as seen at the first start after it, and kept in NVS (`trial`) until another
// is rejected: `gave-up` (not online 5 s in a row within its minute) or `aborted` (restarted while on trial), then how
// that start came about: `panic` is a crash, `power-on` the power button or a flat battery, `brownout` a battery dip.
inline bool trusted = true;
inline String image = "-", rejected = "-", why;
// The simulator runs these too, on pretend images (sim/src/ota.cpp).
// `-`: no such image; `?`: there is one, but its digest couldn't be read.
inline String digest(const esp_partition_t *partition) {
  uint8_t sha[32];
  if (!partition) return "-";
  if (esp_partition_get_sha256(partition, sha) != ESP_OK) return "?";
  char hex[17];
  for (int i = 0; i < 8; i++) snprintf(hex + 2 * i, 3, "%02x", sha[i]);
  return hex;
}

inline const char *startedBy(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_EXT: return "reset-pin";
    case ESP_RST_SW: return "restart";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "watchdog";
    case ESP_RST_DEEPSLEEP: return "nap";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_USB: return "usb";
    default: return "other";
  }
}

inline void checkTrial() {
  const esp_partition_t *running = esp_ota_get_running_partition(), *bad = esp_ota_get_last_invalid_partition();
  esp_ota_img_states_t state;
  trusted = esp_ota_get_state_partition(running, &state) != ESP_OK || state != ESP_OTA_IMG_PENDING_VERIFY;
  image = digest(running);
  rejected = digest(bad);
  esp_reset_reason_t reason = esp_reset_reason();
  printf("trial: started by %s, image %s%s, rejected %s\n", startedBy(reason), image.c_str(),
         trusted ? "" : " on trial", rejected.c_str());
  if (!bad) return void(why = "");
  Preferences prefs;
  prefs.begin("trial", false);
  if (prefs.getString("image") != rejected.c_str()) {
    bool gaveUp = esp_ota_get_state_partition(bad, &state) == ESP_OK && state == ESP_OTA_IMG_INVALID;
    prefs.putString("why", String(gaveUp ? "gave-up " : "aborted ") + startedBy(reason));
    prefs.putString("image", rejected);
  }
  why = prefs.getString("why");
  prefs.end();
}

inline void keepOrGoBack() {
  static bool connected = false;
  static unsigned long since = 0;
  if (trusted) return;
  unsigned long now = millis();
  if (!online()) connected = false;
  else if (!connected) connected = true, since = now;
  if (connected && now - since > 5000 && esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
    trusted = true;
    printf("trial: kept, %lu s after the start\n", now / 1000);
  } else if (now > 60000) {
    printf("trial: not online 5 s in a row within a minute: going back\n");
    esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}

// The updater (Update) has one owner at a time: an ArduinoOTA push from a developer's Mac, which runs from start to
// finish inside one ArduinoOTA.handle() on the game's loop, or the stick link's download in its own task (link.cpp).
// Each claims it before it begins, and lets go when it gives up; one that installs keeps it through the restart.
enum Updater { FREE, BY_OTA, BY_LINK };
inline std::atomic<int> updater{FREE};
inline bool claimUpdater(Updater who) {
  int free = FREE;
  return updater.compare_exchange_strong(free, who);
}

// The commit this version was built from. A pretend image on the simulator carries the one the Studio named for it.
inline const char *firmware() {
#ifdef SIM
  if (const char *commit = sim::imageCommit()) return commit;
#endif
  return FIRMWARE_COMMIT;
}

inline void loop() {
  if (!started && online()) {
    ArduinoOTA.begin();
    web.begin();
    started = true;
  }
  keepOrGoBack();
  if (started) web.handleClient();
  // ArduinoOTA begins the updater before its onStart could refuse, so while the link holds it, it isn't asked at all.
  if (started && trusted && claimUpdater(BY_OTA)) ArduinoOTA.handle(), updater = FREE;
}

inline String address() { return online() ? WiFi.localIP().toString() : String(T("offline")); }
}  // namespace net
