#pragma once

// What an extension can add to a stick. A stick's setup file (family/sticks/<stick>.json) names its extensions;
// stick.py generates registerExtensions(), which calls each one's registerExtension(Registry &) in that order, so
// that order is the order of their rows. Everything here is filled once at start-up, before the first frame.
// A firmware without a setup file has no extensions, and then nothing here changes what the pet does.

#include <stddef.h>
#include <stdint.h>

#include "../games/play.h"
#include "../life/actions.h"
#include "../life/store.h"
#include "language.h"
#include "look.h"

struct Pet;
struct Scene;
namespace life { struct State; }

namespace stickpets {

class Registry {
public:
  static constexpr int MAX_ROWS = 8, MAX_RECORDS = 16, MAX_HOOKS = 8, MAX_ICONS = 8;  // records: PetSave's limit
  static constexpr int FIRST_SCENE = 100;
  static constexpr uint8_t FIRST_ICON = 200;

  // Each a Play row after the pet's own games. The best score lives in the extension's own record.
  void play(games::Game &game, const char *label, uint8_t icon, uint16_t &best);
  // A home-menu row, after the pet's row with id `afterId` (or last, when the pet has none).
  void menu(const life::Action &action, const char *afterId);
  // A record saved with the pet, keyed "<extension>" or "<extension>-x". A save without it keeps its starting values.
  template <size_t N, typename T>
  void record(const char (&key)[N], T &data) {
    addRecord(life::extra(key, data));
  }
  // Run before the pet's own new egg or full reset, which then save.
  void newEgg(void (*hook)());
  void fullReset(void (*hook)());
  // Drawn in the pet's room, over its background and behind the pet.
  void room(void (*draw)(m5gfx::M5Canvas &c, const Pet &pet));
  // Drawn over the pet at its head anchor, on the home scene only.
  void worn(void (*draw)(m5gfx::M5Canvas &c, Anchor head));
  // Run each life minute, after the pet's sleep rule.
  void minute(void (*hook)(life::State &pet, uint32_t t));
  // Appended to /state, e.g. "fact-book books 2 ".
  void state(void (*format)(char *text, size_t size));
  // An icon for a row: draw it centred on x, y.
  uint8_t icon(void (*draw)(m5gfx::M5Canvas &c, int x, int y));
  int scene();  // an id for a scene of the extension's own, from 100 up
  Scene &home() const { return *homeScene; }

  // For core and the pet.
  void start(Scene &home);  // from beginDevice
  void begin(const char *extension);  // from the generated registerExtensions
  int playCount() const { return plays; }
  const games::PlayEntry &playRow(int i) const { return *playRows[i]; }
  int recordCount() const { return records; }
  const life::Extra &record(int i) const { return recordList[i]; }
  int menuCount() const { return menus; }
  const life::Action &menuRow(int i) const { return menuRows[i].action; }
  const char *menuAnchor(int i) const { return menuRows[i].afterId; }
  void runNewEgg() const;
  void runFullReset() const;
  void drawRoom(m5gfx::M5Canvas &c, const Pet &pet) const;
  void drawWorn(m5gfx::M5Canvas &c, int x, int foot, float size) const;
  void runMinute(life::State &pet, uint32_t t) const;
  void formatState(char *text, size_t size) const;
  bool drawIcon(m5gfx::M5Canvas &c, uint8_t icon, int x, int y) const;  // false when the icon isn't an extension's

private:
  void addRecord(const life::Extra &extra);
  bool owns(const char *key, char after) const;
  void stop(const char *what, const char *key) const;

  struct MenuRow {
    life::Action action;
    const char *afterId;
  };
  Scene *homeScene = nullptr;
  const char *current = "";
  const games::PlayEntry *playRows[MAX_ROWS] = {};
  MenuRow menuRows[MAX_ROWS] = {};
  life::Extra recordList[MAX_RECORDS] = {};  // = {}: Debian's GCC 14 crashes on its constant initialization without
  void (*newEggs[MAX_HOOKS])() = {}, (*fullResets[MAX_HOOKS])() = {};
  void (*rooms[MAX_HOOKS])(m5gfx::M5Canvas &, const Pet &) = {};
  void (*wornDraws[MAX_HOOKS])(m5gfx::M5Canvas &, Anchor) = {};
  void (*minutes[MAX_HOOKS])(life::State &, uint32_t) = {};
  void (*states[MAX_HOOKS])(char *, size_t) = {};
  void (*icons[MAX_ICONS])(m5gfx::M5Canvas &, int, int) = {};
  int plays = 0, menus = 0, records = 0, eggHooks = 0, resetHooks = 0, roomHooks = 0, wornHooks = 0, minuteHooks = 0,
      stateHooks = 0, iconCount = 0, scenes = 0;
};

extern Registry registry;
// Generated per stick by stick.py; a firmware without a setup file gets an empty one.
void registerExtensions(Registry &r);

// The pet's home menu with the extensions' rows placed after their anchors. Use it where the menu array was used.
class HomeMenu {
public:
  HomeMenu(const life::Action *rows, int count) : base(rows), baseCount(count) {}
  int count() const { return build(), total; }
  const life::Action &operator[](int i) const { return build(), *rows[i]; }

private:
  void build() const;
  const life::Action *base;
  int baseCount;
  mutable const life::Action *rows[16] = {};
  mutable int total = -1;
};

}  // namespace stickpets
