#include "registry.h"

#include <string.h>

#include "../engine/scene.h"
#include "../engine/ui.h"

namespace stickpets {

Registry registry;

// A firmware built without a setup file (custom_pet only) has no generated registry.cpp, so no extensions.
__attribute__((weak)) void registerExtensions(Registry &) {}

void Registry::start(Scene &home) {
  homeScene = &home;
  registerExtensions(*this);
  current = "";
}

void Registry::begin(const char *extension) { current = extension; }

// stick.py checks these before the build; the simulator stops on anything it let through.
void Registry::stop(const char *what, const char *key) const {
#ifdef SIM
  fprintf(stderr, "extension %s: %s %s\n", current, what, key);
  abort();
#endif
}

// The key is the extension's name, or starts with it and `after` (- for records).
bool Registry::owns(const char *key, char after) const {
  size_t n = strlen(current);
  return strncmp(key, current, n) == 0 && (key[n] == 0 ? after == '-' : key[n] == after && key[n + 1]);
}

void Registry::play(games::Game &game, const char *label, uint8_t icon, uint16_t &best) {
  if (plays == MAX_ROWS) return stop("too many Play rows at", label);
  playRows[plays++] = new games::PlayEntry{game, label, icon, &best};
}

void Registry::menu(const life::Action &action, const char *afterId) {
  if (menus == MAX_ROWS) return stop("too many menu rows at", action.label);
  menuRows[menus++] = {action, afterId};
}

void Registry::addRecord(const life::Extra &extra) {
  if (!owns(extra.key, '-')) return stop("record key isn't <extension> or <extension>-x:", extra.key);
  if (records == MAX_RECORDS) return stop("too many records at", extra.key);
  recordList[records++] = extra;
}

void Registry::newEgg(void (*hook)()) {
  if (eggHooks < MAX_HOOKS) newEggs[eggHooks++] = hook;
}
void Registry::fullReset(void (*hook)()) {
  if (resetHooks < MAX_HOOKS) fullResets[resetHooks++] = hook;
}
void Registry::room(void (*draw)(M5Canvas &, const Pet &)) {
  if (roomHooks < MAX_HOOKS) rooms[roomHooks++] = draw;
}
void Registry::worn(void (*draw)(M5Canvas &, Anchor)) {
  if (wornHooks < MAX_HOOKS) wornDraws[wornHooks++] = draw;
}
void Registry::minute(void (*hook)(life::State &, uint32_t)) {
  if (minuteHooks < MAX_HOOKS) minutes[minuteHooks++] = hook;
}
void Registry::state(void (*format)(char *, size_t)) {
  if (stateHooks < MAX_HOOKS) states[stateHooks++] = format;
}

uint8_t Registry::icon(void (*draw)(M5Canvas &, int, int)) {
  if (iconCount == MAX_ICONS) return stop("too many icons", ""), 0;
  icons[iconCount] = draw;
  return FIRST_ICON + iconCount++;
}

int Registry::scene() { return FIRST_SCENE + scenes++; }

void Registry::runNewEgg() const {
  for (int i = 0; i < eggHooks; i++) newEggs[i]();
}
void Registry::runFullReset() const {
  for (int i = 0; i < resetHooks; i++) fullResets[i]();
}
void Registry::drawRoom(M5Canvas &c, const Pet &pet) const {
  for (int i = 0; i < roomHooks; i++) rooms[i](c, pet);
}

void Registry::drawWorn(M5Canvas &c, int x, int foot, float size) const {
  if (!wornHooks || ::scene != homeScene) return;  // at home only, not under the Play picker that draws home behind it
  const auto head = petHead(x, foot, size);
  for (int i = 0; i < wornHooks; i++) wornDraws[i](c, head);
}
void Registry::runMinute(life::State &pet, uint32_t t) const {
  for (int i = 0; i < minuteHooks; i++) minutes[i](pet, t);
}

// One line of its own, so the firmware line after it still starts a line (the Studio reads it).
void Registry::formatState(char *text, size_t size) const {
  size_t used = 0;
  for (int i = 0; i < stateHooks && used < size; i++) states[i](text + used, size - used), used += strlen(text + used);
  if (used && used + 1 < size) text[used] = '\n', text[used + 1] = 0;
}

bool Registry::drawIcon(M5Canvas &c, uint8_t icon, int x, int y) const {
  if (icon < FIRST_ICON || icon >= FIRST_ICON + iconCount) return false;
  icons[icon - FIRST_ICON](c, x, y);
  return true;
}

void HomeMenu::build() const {
  if (total >= 0) return;
  const int max = sizeof rows / sizeof rows[0];
  bool added[max] = {};
  total = 0;
  for (int i = 0; i < baseCount && total < max; i++) rows[total++] = &base[i];
  for (int e = 0; e < registry.menuCount() && total < max; e++) {
    int at = total;  // no such row: last
    for (int i = 0; i < total; i++)
      if (!added[i] && strcmp(rows[i]->id, registry.menuAnchor(e)) == 0) at = i + 1;
    while (at < total && added[at]) at++;  // after the rows already placed after that anchor, in manifest order
    for (int i = total; i > at; i--) rows[i] = rows[i - 1], added[i] = added[i - 1];
    rows[at] = &registry.menuRow(e), added[at] = true;
    total++;
  }
}

}  // namespace stickpets
