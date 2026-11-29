// The stick's two app slots on a pretend stick (SIM_STUDIO_URL set), kept in SIM_SAVE as the stick keeps its
// partitions: app0.bin and app1.bin are the images updates wrote, and otadata says which slot starts next and how each
// one's trial went. At first app0 holds the simulator's own build, which is no image (`-` on /state). Without
// SIM_STUDIO_URL there are no images at all, whatever the save folder holds.
//
// A pretend stick can't run a new image's code. Starting "onto" one (a restart, which starts this program again), it
// plays its own build as before, but names that image and its commit on /state, and the bootloader's trial and
// rollback below, with net.h's keepOrGoBack, run for real. With SIM_REJECT_UPDATES=1 every new image crashes on its
// trial instead.
#include <Update.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <unistd.h>

#include <fstream>
#include <mutex>
#include <vector>

namespace {
struct Slot {
  int state = ESP_OTA_IMG_UNDEFINED;
  std::string commit;  // the one the Studio named for its image
};
// The game's loop and the link's task both ask. The running slot's record doesn't change until the next start, so the
// commit imageCommit() hands out stays put.
std::recursive_mutex lock;
Slot slots[2];
int running = 0, boot = 0;  // the slot that runs now, and the one that starts next
bool pretend = false;
bool crashed = false;  // the image on trial crashed as this start began (SIM_REJECT_UPDATES=1)
const esp_partition_t partitions[2] = {{0}, {1}};

std::string saved(const std::string &name) {
  const char *dir = getenv("SIM_SAVE");
  return std::string(dir && *dir ? dir : "save") + "/" + name;
}
std::string imagePath(int slot) { return saved("app" + std::to_string(slot) + ".bin"); }
bool hasImage(int slot) { return pretend && access(imagePath(slot).c_str(), F_OK) == 0; }

void store() {
  std::ofstream file(saved("otadata"));
  file << "boot " << boot << "\n";
  for (int i = 0; i < 2; i++)
    file << "slot " << i << " " << slots[i].state << " " << (slots[i].commit.empty() ? "-" : slots[i].commit) << "\n";
}

void goBack(const char *why) {
  slots[boot].state = ESP_OTA_IMG_ABORTED, boot = 1 - boot;
  printf("sim: %s: back to the version before\n", why);
}

// What the bootloader does as the stick starts, once: a new image goes on trial; one still on trial from the start
// before wasn't kept (it crashed, or was switched off first), so it is turned down and the slot before starts instead.
void start() {
  static bool started = false;
  if (started) return;
  started = true;
  pretend = getenv("SIM_STUDIO_URL");
  if (!pretend) return;
  std::ifstream file(saved("otadata"));
  if (!file) return;
  std::string key, commit;
  for (int i; file >> key;) {
    if (key == "boot") file >> boot;
    else if (key == "slot" && file >> i && i >= 0 && i < 2) file >> slots[i].state >> commit, slots[i].commit = commit == "-" ? "" : commit;
  }
  Slot &next = slots[boot];
  if (next.state == ESP_OTA_IMG_PENDING_VERIFY) goBack("the version on trial wasn't kept");
  else if (next.state == ESP_OTA_IMG_NEW) {
    next.state = ESP_OTA_IMG_PENDING_VERIFY;
    const char *reject = getenv("SIM_REJECT_UPDATES");
    if (reject && !strcmp(reject, "1")) crashed = true, goBack("the new version crashed on its trial (SIM_REJECT_UPDATES=1)");
  }
  running = boot;
  store();
}

// As the stick checks an image before it starts it: its first byte, and the SHA-256 at its end over all before it.
bool looksRight(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  std::vector<uint8_t> image((std::istreambuf_iterator<char>(file)), {});
  if (image.size() < 64 || image[0] != 0xE9) return false;
  uint8_t sha[32];
  mbedtls_sha256_context hash;
  mbedtls_sha256_starts(&hash, 0);
  mbedtls_sha256_update(&hash, image.data(), image.size() - 32);
  mbedtls_sha256_finish(&hash, sha);
  return !memcmp(sha, image.data() + image.size() - 32, 32);
}

// Each call below holds the lock, and the stick has started first.
std::unique_lock<std::recursive_mutex> ready() {
  std::unique_lock<std::recursive_mutex> held(lock);
  start();
  return held;
}
}  // namespace

const esp_partition_t *esp_ota_get_running_partition() {
  auto held = ready();
  return hasImage(running) ? &partitions[running] : nullptr;
}

const esp_partition_t *esp_ota_get_last_invalid_partition() {
  auto held = ready();
  for (int i = 0; i < 2; i++)
    if ((slots[i].state == ESP_OTA_IMG_INVALID || slots[i].state == ESP_OTA_IMG_ABORTED) && hasImage(i)) return &partitions[i];
  return nullptr;
}

esp_err_t esp_ota_get_state_partition(const esp_partition_t *partition, esp_ota_img_states_t *state) {
  auto held = ready();
  if (!partition) return ESP_ERR_INVALID_ARG;
  *state = (esp_ota_img_states_t)slots[partition->slot].state;
  return ESP_OK;
}

// The image's own SHA-256, its last 32 bytes.
esp_err_t esp_partition_get_sha256(const esp_partition_t *partition, uint8_t *sha) {
  auto held = ready();
  FILE *f = partition ? fopen(imagePath(partition->slot).c_str(), "rb") : nullptr;
  bool read = f && !fseek(f, -32, SEEK_END) && fread(sha, 1, 32, f) == 32;
  if (f) fclose(f);
  return read ? ESP_OK : ESP_FAIL;
}

esp_err_t esp_ota_mark_app_valid_cancel_rollback() {
  auto held = ready();
  if (slots[running].state == ESP_OTA_IMG_PENDING_VERIFY) slots[running].state = ESP_OTA_IMG_VALID, store();
  return ESP_OK;
}

esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot() {
  auto held = ready();
  slots[running].state = ESP_OTA_IMG_INVALID, boot = 1 - running;
  store();
  printf("sim: the version on trial gave up: back to the version before\n");
  sim::restart();
}

bool sim::trialCrashed() {
  auto held = ready();
  return crashed;
}

const char *sim::imageCommit() {
  auto held = ready();
  return hasImage(running) && !slots[running].commit.empty() ? slots[running].commit.c_str() : nullptr;
}

bool UpdateClass::begin(size_t length) {
  auto held = ready();
  abort();
  slot = 1 - running, size = length, written = 0, error.clear();
  file = fopen(imagePath(slot).c_str(), "wb");
  if (!file) error = "can't write " + imagePath(slot);
  return file;
}

size_t UpdateClass::write(uint8_t *data, size_t length) { return file ? fwrite(data, 1, length, file) : 0; }

// Like the stick's, it takes the image only when all of it came and it would start; then the slot starts next, on
// trial. What runs now stays as it is until then.
bool UpdateClass::end(bool) {
  auto held = ready();
  if (!file) return false;
  written = ftell(file);
  fclose(file), file = nullptr;
  if (written != size) error = "only part of the image came";
  else if (!looksRight(imagePath(slot))) error = "not an ESP32 image with its SHA-256 at the end";
  if (!error.empty()) return remove(imagePath(slot).c_str()), slots[slot] = {}, store(), false;
  slots[slot] = {ESP_OTA_IMG_NEW, commit};
  boot = slot;
  store();
  return true;
}

void UpdateClass::abort() {
  auto held = ready();
  if (!file) return;
  fclose(file), file = nullptr;
  remove(imagePath(slot).c_str());
  if (slots[slot].state != ESP_OTA_IMG_UNDEFINED) slots[slot] = {}, store();  // the image it held is gone
}
