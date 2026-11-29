#pragma once

#include <Preferences.h>
#include <stdint.h>

struct Pet;
namespace stickpets { class Registry; }

namespace life {
struct Rules;

struct LifeSave {
  static constexpr uint16_t VERSION = 2;
  static constexpr int NEED_SLOTS = 8;
  uint16_t version = VERSION;
  uint8_t stage, form;
  float needs[NEED_SLOTS], health;  // slots are in this pet's need-table order
  uint32_t born, last, minutes, goodMinutes;
  uint16_t mistakes;
  uint8_t lows;
  uint8_t asleep, sick, naming;
  char name[24];
};

struct PlayerSave {
  static constexpr uint16_t VERSION = 1;
  uint16_t version = VERSION;
  uint16_t stars;
  uint8_t volume;
};

// Call only when the pet's need table fits in LifeSave::NEED_SLOTS.
LifeSave saveLife(const Pet &pet, const Rules &rules);
void loadLife(Pet &pet, const Rules &rules, const LifeSave &saved);

uint32_t crc32(const void *data, size_t length, uint32_t crc = 0);
bool readRecord(Preferences &prefs, const char *key, void *record, size_t size);
bool writeRecord(Preferences &prefs, const char *key, const void *record, size_t size);

// One of a pet's own saved records, beside life and player: a plain struct that starts with a uint16_t version.
// Make one with extra("key", record). Once a record has been saved, don't change its fields; add a new one instead.
constexpr size_t MAX_EXTRA_SIZE = 252;
class Extra {
  const char *key;
  void *data;
  size_t size;
  constexpr Extra() : key(nullptr), data(nullptr), size(0) {}
  constexpr Extra(const char *key, void *data, size_t size) : key(key), data(data), size(size) {}
  template <size_t N, typename T> friend constexpr Extra extra(const char (&key)[N], T &record);
  friend struct PetSave;
  friend struct ExtensionRecords;
  friend class stickpets::Registry;  // an extension's records, saved after the pet's own
};

template <size_t N, typename T>
constexpr Extra extra(const char (&key)[N], T &record) {
  static_assert(N - 1 >= 1 && N - 1 <= 13, "a record's key has 1 to 13 letters (.a and .b are added)");
  static_assert(sizeof(T) >= sizeof(uint16_t) && sizeof(T) <= MAX_EXTRA_SIZE,
                "a record has 2 to 252 bytes and starts with a uint16_t version");
  return Extra(key, &record, sizeof record);
}

struct Snapshot {
  LifeSave lifeState;
  PlayerSave player;

  static Snapshot from(const Pet &pet, const Rules &rules);
  bool read(Preferences &prefs, uint8_t generation);
  bool writePlayer(Preferences &prefs, uint8_t generation) const;
  bool writeLife(Preferences &prefs, uint8_t generation) const;
  uint32_t checksum() const;
  void apply(Pet &pet, const Rules &rules) const;
};

// One marker commits a complete set of records. Its layout is shared with earlier firmware.
struct SaveCopies {
  static constexpr uint16_t VERSION = 2;
  uint16_t version = VERSION;
  uint8_t generation = 1;  // start with .a when there is no marker
  uint8_t committed = 0;
  uint32_t snapshotCrc[2] = {};
  uint32_t legacyCrc = 0;  // optional identity for pets that import an old save
  uint16_t legacyLength = 0;

  // The reader checks the records and checksum before accepting a generation.
  template <typename Read>
  bool load(Preferences &prefs, Read read) {
    SaveCopies marker{};
    bool complete = false;
    if (readRecord(prefs, "active", &marker, sizeof marker) && marker.version == VERSION && marker.generation < 2) {
      for (int attempt = 0; attempt < 2; attempt++, marker.generation ^= 1) {
        uint8_t g = marker.generation;
        if ((marker.committed & (1 << g)) && read(g, marker.snapshotCrc[g])) {
          complete = true;
          break;
        }
      }
    }
    *this = complete ? marker : SaveCopies{};
    return complete;
  }

  // Only overwrite the inactive set, and switch to it after all its writes succeed: true once it is committed.
  template <typename Write>
  bool save(Preferences &prefs, Write write) {
    SaveCopies next = *this;
    next.generation ^= 1;
    next.committed |= 1 << next.generation;
    if (!write(next.generation, next.snapshotCrc[next.generation]) ||
        !writeRecord(prefs, "active", &next, sizeof next)) return false;
    *this = next;
    return true;
  }
};

// The extensions' records (stickpets/registry.h) for a pet that keeps a save of its own instead of PetSave.
// Written with each set, after the pet's own records: a list of the keys written, then each record as its
// bytes and a checksum of them, that list and the set's checksum, but never part of the set's checksum: so the pet's save loads exactly as before whatever extensions it
// has, and a record that is missing, damaged, of another size or version, or from another save keeps its starting
// values. An extension added to the stick starts fresh; one taken out leaves its record unread.
struct ExtensionRecords {
  static bool write(Preferences &prefs, uint8_t generation, uint32_t setCrc);  // false: a write failed
  static void read(Preferences &prefs, uint8_t generation, uint32_t setCrc);
};

// A pet's save: life, player and its own records, in two sets. Each save writes a list of its number and the records
// it wrote, committed with its set, and every record carries a checksum of its bytes, that list, life and player. A
// record that is missing, damaged, of another size or version, not on the list, or left by an interrupted save keeps
// its starting values. So a pet can gain a record while a child is playing it, and older firmware after
// a rollback still loads the pet (without what it doesn't know).
struct PetSave {
  SaveCopies copies;
  uint32_t number = 0;

  // Up to 16 records, with the extensions' (stickpets/registry.h) after the pet's own. Keys use lowercase letters, digits or -, each once, and not life, player, save or active;
  // the simulator stops if they don't.
  void save(Preferences &prefs, const Snapshot &snapshot, const Extra *extras, int count);
  // Fills the records that match the loaded set; the others keep the values they had. A pet can pass valid() to
  // refuse a set whose life it can't use (say, a stage it doesn't have); the other set is tried instead.
  bool load(Preferences &prefs, Snapshot &snapshot, const Extra *extras, int count,
            bool (*valid)(const Snapshot &) = nullptr);

private:
  static bool keysOk(const Extra *extras, int count);
  static int withExtensions(const Extra *own, int count, Extra *all);
};
}  // namespace life
