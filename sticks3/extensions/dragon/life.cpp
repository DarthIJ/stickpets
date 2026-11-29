#include "creature.h"

#include "life/store.h"

namespace {
using namespace life;
using namespace dragon;

void foodIcon(M5Canvas &c, int x, int y, uint16_t ink) { pepper(c, x + 5, y + 3, ink); }
void fireIcon(M5Canvas &c, int x, int y, uint16_t ink) { flame(c, x + 5, y + 4, 6, ink); }
void happyIcon(M5Canvas &c, int x, int y, uint16_t ink) { drawHeart(c, x + 5, y + 1, 0.8f, ink); }

const Need NEEDS[] = {
  {T("Food"), foodIcon, rgb(255, 150, 124), &Pet::food, 70, BEFORE_SLEEP, {5, 5}, 25, {12, 7}, {}},
  {T("Fire"), fireIcon, rgb(255, 193, 102), &Pet::fire, 48, BEFORE_SLEEP, {6, 6}, 25, {}, {}},
  {T("Joy"), happyIcon, rgb(255, 158, 208), &Pet::happy, 65, BEFORE_SLEEP, {4, 4}, 25, {}, {}},
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {
  {{SICK, T("Feeling poorly")}, nullptr, [](const Pet &p) { return p.sick; }},
  {{HUNGRY, T("Pepper time?")}, &NEEDS[0]},
  {{COLD, T("My fire is low!")}, &NEEDS[1]},
  {{LONELY, T("Play with me?")}, &NEEDS[2]},
};
const MoodInfo HAPPY_MOOD{CHEERY, T("Feeling toasty!")};
const AgeStage STAGES[] = {{T("Dragon egg"), 0}, {T("Hatchling"), 0}, {T("Fledgling"), 0.25f}, {T("Adult"), 1}};
const AdultForm FORMS[] = {
  {T("Adult"), "Adult", 0},
  {T("Golden dragon"), "Golden", 0.65f},
  {T("Storm dragon"), "Storm", 0.32f},
  {T("Mossy dragon"), "Mossy", 0},
};
const Need *const HURTS[] = {&NEEDS[0]};
float Pet::*const CARE[] = {&Pet::food, &Pet::fire, &Pet::happy};

PetSave saves;
struct Best { uint16_t version = 1, flame = 0, sky = 0; };
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], HAPPY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  HURTS, 1, nullptr, 0, CARE, sizeof CARE / sizeof CARE[0],
};

void Pet::save() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  Best best;
  best.flame = bestFlame;
  best.sky = bestSky;
  const life::Extra records[] = {life::extra("best", best)};
  saves.save(prefs, life::Snapshot::from(*this, rules), records, sizeof records / sizeof records[0]);
  prefs.end();
}

bool Pet::load() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, true)) return false;
  life::Snapshot snapshot{};
  Best best;
  const life::Extra records[] = {life::extra("best", best)};
  bool loaded = saves.load(prefs, snapshot, records, sizeof records / sizeof records[0]);
  prefs.end();
  if (!loaded) return false;
  snapshot.apply(*this, rules);
  if (form >= rules.formCount) form = PLAIN;
  bestFlame = best.flame;
  bestSky = best.sky;
  return true;
}
