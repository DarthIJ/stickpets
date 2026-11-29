#include "store.h"

#include <string.h>

#include "../stickpets/registry.h"
#include "rules.h"
#include "pet.h"

namespace life {
LifeSave saveLife(const Pet &pet, const Rules &rules) {
  LifeSave saved{};
  saved.stage = pet.stage;
  saved.form = pet.form;
  for (int i = 0; i < rules.needCount; i++) saved.needs[i] = pet.*(rules.needs[i].field);
  saved.health = pet.health;
  saved.born = pet.born;
  saved.last = pet.last;
  saved.minutes = pet.minutes;
  saved.goodMinutes = pet.goodMinutes;
  saved.mistakes = pet.mistakes;
  saved.lows = pet.lows;
  saved.asleep = pet.asleep;
  saved.sick = pet.sick;
  saved.naming = pet.naming;
  snprintf(saved.name, sizeof saved.name, "%s", pet.name());
  return saved;
}

void loadLife(Pet &pet, const Rules &rules, const LifeSave &saved) {
  pet.stage = saved.stage;
  pet.form = saved.form;
  for (int i = 0; i < rules.needCount; i++) pet.*(rules.needs[i].field) = saved.needs[i];
  pet.health = saved.health;
  pet.born = saved.born;
  pet.last = saved.last;
  pet.minutes = saved.minutes;
  pet.goodMinutes = saved.goodMinutes;
  pet.mistakes = saved.mistakes;
  pet.lows = saved.lows;
  pet.asleep = saved.asleep;
  pet.sick = saved.sick;
  pet.naming = saved.naming;
  pet.setName(saved.name);
}

uint32_t crc32(const void *data, size_t length, uint32_t crc) {
  const auto *bytes = static_cast<const uint8_t *>(data);
  crc = ~crc;
  while (length--) {
    crc ^= *bytes++;
    for (int bit = 0; bit < 8; bit++) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
  }
  return ~crc;
}

bool readRecord(Preferences &prefs, const char *key, void *record, size_t size) {
  return prefs.getBytesLength(key) == size && prefs.getBytes(key, record, size) == size;
}

bool writeRecord(Preferences &prefs, const char *key, const void *record, size_t size) {
  return prefs.putBytes(key, record, size) == size;
}


Snapshot Snapshot::from(const Pet &pet, const Rules &rules) {
  return {saveLife(pet, rules), {PlayerSave::VERSION, pet.stars, pet.volume}};
}

namespace {
constexpr const char *LIFE_KEYS[] = {"life.a", "life.b"};
constexpr const char *PLAYER_KEYS[] = {"player.a", "player.b"};
}  // namespace

bool Snapshot::read(Preferences &prefs, uint8_t g) {
  return readRecord(prefs, LIFE_KEYS[g], &lifeState, sizeof lifeState) &&
         lifeState.version == LifeSave::VERSION && memchr(lifeState.name, '\0', sizeof lifeState.name) &&
         readRecord(prefs, PLAYER_KEYS[g], &player, sizeof player) && player.version == PlayerSave::VERSION;
}

bool Snapshot::writePlayer(Preferences &prefs, uint8_t g) const {
  return writeRecord(prefs, PLAYER_KEYS[g], &player, sizeof player);
}

bool Snapshot::writeLife(Preferences &prefs, uint8_t g) const {
  return writeRecord(prefs, LIFE_KEYS[g], &lifeState, sizeof lifeState);
}

uint32_t Snapshot::checksum() const { return crc32(&player, sizeof player, crc32(&lifeState, sizeof lifeState)); }

void Snapshot::apply(Pet &pet, const Rules &rules) const {
  loadLife(pet, rules, lifeState);
  pet.stars = player.stars;
  pet.volume = player.volume;
}

namespace {
// What a save wrote: its number and the keys of the records it wrote. A record counts only if its save lists it, so
// one that firmware without it left behind never does, whatever its checksum.
struct SaveList {
  static constexpr int MAX = 16;
  uint16_t version = 1, count = 0;
  uint32_t number = 0;
  uint32_t keys[MAX] = {};  // crc32 of each key
  size_t size() const { return 8 + 4 * count; }
};
constexpr const char *LIST_KEYS[] = {"save.a", "save.b"};

bool readList(Preferences &prefs, const char *key, SaveList &list) {
  size_t length = prefs.getBytesLength(key);
  return length >= 8 && length <= sizeof list && prefs.getBytes(key, &list, length) == length && list.version == 1 &&
         list.size() == length;
}

uint32_t keyHash(const char *key) { return crc32(key, strlen(key)); }

// A record is stored as its bytes followed by crc32(bytes, the set's checksum).
uint8_t extraBuffer[MAX_EXTRA_SIZE + sizeof(uint32_t)];

void extraKey(char (&key)[16], const char *name, uint8_t g) { snprintf(key, sizeof key, "%s.%c", name, 'a' + g); }
}  // namespace

// One spelling for every key (the simulator's files ignore case), distinct, and not one of the shared records.
bool PetSave::keysOk(const Extra *extras, int count) {
  static const char *const SHARED[] = {"life", "player", "save", "active"};
  if (count < 0 || count > SaveList::MAX) {
#ifdef SIM
    fprintf(stderr, "%d saved records: a pet has 0 to %d\n", count, SaveList::MAX);
    abort();
#endif
    return false;
  }
  for (int i = 0; i < count; i++) {
    const char *key = extras[i].key;
    bool ok = true;
    for (const char *k = key; *k; k++) ok = ok && ((*k >= 'a' && *k <= 'z') || (*k >= '0' && *k <= '9') || *k == '-');
    for (const char *shared : SHARED) ok = ok && strcmp(key, shared);
    for (int j = 0; j < i; j++) ok = ok && strcmp(key, extras[j].key);
    if (!ok) {
#ifdef SIM
      fprintf(stderr, "saved record key \"%s\": use lowercase letters, digits or -, once each, not life, player, "
                      "save or active\n", key);
      abort();
#endif
      return false;
    }
  }
  return true;
}

// The pet's records, then the extensions': the total, which keysOk refuses when it is more than fit.
int PetSave::withExtensions(const Extra *own, int count, Extra *all) {
  int total = count + stickpets::registry.recordCount();
  for (int i = 0; i < total && i < SaveList::MAX; i++)
    all[i] = i < count ? own[i] : stickpets::registry.record(i - count);
  return total;
}

void PetSave::save(Preferences &prefs, const Snapshot &snapshot, const Extra *own, int ownCount) {
  Extra extras[SaveList::MAX];
  int count = withExtensions(own, ownCount, extras);
  if (!keysOk(extras, count)) return;
  SaveList list;
  list.number = ++number;
  list.count = count;
  for (int i = 0; i < count; i++) list.keys[i] = keyHash(extras[i].key);
  copies.save(prefs, [&](uint8_t g, uint32_t &crc) {
    crc = crc32(&list, list.size(), snapshot.checksum());
    if (!snapshot.writePlayer(prefs, g) || !snapshot.writeLife(prefs, g) ||
        !writeRecord(prefs, LIST_KEYS[g], &list, list.size())) return false;
    char key[16];
    for (int i = 0; i < count; i++) {
      size_t size = extras[i].size;
      uint32_t check = crc32(extras[i].data, size, crc);
      memcpy(extraBuffer, extras[i].data, size);
      memcpy(extraBuffer + size, &check, sizeof check);
      extraKey(key, extras[i].key, g);
      if (!writeRecord(prefs, key, extraBuffer, size + sizeof check)) return false;
    }
    return true;
  });
}

bool PetSave::load(Preferences &prefs, Snapshot &snapshot, const Extra *own, int ownCount,
                   bool (*valid)(const Snapshot &)) {
  Extra extras[SaveList::MAX];
  int count = withExtensions(own, ownCount, extras);
  if (!keysOk(extras, count)) return false;
  // Number the next save past both sets, so an interrupted save's records can't pass for the next one's.
  for (const char *key : LIST_KEYS) {
    SaveList seen;
    if (readList(prefs, key, seen)) number = max(number, seen.number);
  }
  return copies.load(prefs, [&](uint8_t g, uint32_t crc) {
    SaveList list;
    if (!snapshot.read(prefs, g) || !readList(prefs, LIST_KEYS[g], list) ||
        crc32(&list, list.size(), snapshot.checksum()) != crc) return false;
    if (valid && !valid(snapshot)) return false;  // before any record is copied in
    char key[16];
    for (int i = 0; i < count; i++) {
      size_t size = extras[i].size;
      uint32_t check, hash = keyHash(extras[i].key);
      bool listed = false;
      for (int k = 0; k < list.count; k++) listed = listed || list.keys[k] == hash;
      extraKey(key, extras[i].key, g);
      if (!listed || !readRecord(prefs, key, extraBuffer, size + sizeof check)) continue;
      memcpy(&check, extraBuffer + size, sizeof check);
      // The same version as the starting values, and written by this very save.
      if (memcmp(extraBuffer, extras[i].data, sizeof(uint16_t)) || crc32(extraBuffer, size, crc) != check) continue;
      memcpy(extras[i].data, extraBuffer, size);
    }
    return true;
  });
}

// Each set lists the extension records it wrote (an empty list too), and every record's checksum includes that list:
// a record left from an earlier save, or by firmware that had the extension when this one doesn't, never counts.
constexpr const char *EXTENSION_LIST_KEYS[] = {"ext_list.a", "ext_list.b"};  // _ : no extension's key has one

bool ExtensionRecords::write(Preferences &prefs, uint8_t g, uint32_t setCrc) {
  SaveList list;
  list.count = stickpets::registry.recordCount();
  for (int i = 0; i < list.count; i++) list.keys[i] = keyHash(stickpets::registry.record(i).key);
  if (!writeRecord(prefs, EXTENSION_LIST_KEYS[g], &list, list.size())) return false;
  uint32_t listCrc = crc32(&list, list.size(), setCrc);
  char key[16];
  for (int i = 0; i < list.count; i++) {
    const Extra &record = stickpets::registry.record(i);
    uint32_t check = crc32(record.data, record.size, listCrc);
    memcpy(extraBuffer, record.data, record.size);
    memcpy(extraBuffer + record.size, &check, sizeof check);
    extraKey(key, record.key, g);
    if (!writeRecord(prefs, key, extraBuffer, record.size + sizeof check)) return false;
  }
  return true;
}

void ExtensionRecords::read(Preferences &prefs, uint8_t g, uint32_t setCrc) {
  SaveList list;
  if (!readList(prefs, EXTENSION_LIST_KEYS[g], list)) return;
  uint32_t listCrc = crc32(&list, list.size(), setCrc);
  char key[16];
  for (int i = 0; i < stickpets::registry.recordCount(); i++) {
    const Extra &record = stickpets::registry.record(i);
    uint32_t check, hash = keyHash(record.key);
    bool listed = false;
    for (int k = 0; k < list.count; k++) listed = listed || list.keys[k] == hash;
    extraKey(key, record.key, g);
    if (!listed || !readRecord(prefs, key, extraBuffer, record.size + sizeof check)) continue;
    memcpy(&check, extraBuffer + record.size, sizeof check);
    if (memcmp(extraBuffer, record.data, sizeof(uint16_t)) || crc32(extraBuffer, record.size, listCrc) != check) continue;
    memcpy(record.data, extraBuffer, record.size);
  }
}
}  // namespace life
