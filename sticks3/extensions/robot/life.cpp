#include "creature.h"

#include "life/store.h"

namespace {
using namespace life;

// Save order: battery, oil, fun. A morning and evening visit keeps most meters above half.
const Need NEEDS[] = {
  {T("Battery"), batteryIcon, MINT, &Pet::charge, 82, BEFORE_SLEEP, {4, 4}, 25, {12, 7}, {12, 45}},
  {T("Oil"),     oilIcon,      HONEY, &Pet::oil,   88, BEFORE_SLEEP, {3, 3}, 25, {10, 5}, {10, 45}},
  {T("Fun"),     funIcon,      PEACH, &Pet::fun,   80, BEFORE_SLEEP, {5, 5}, 25, {}, {12, 45}},
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {
  {{GLITCHY, T("I feel glitchy")}, nullptr, [](const Pet &p) { return p.sick; }},
  {{LOW_BATTERY, T("Charge, please!")}, &NEEDS[0]},
  {{SQUEAKY, T("Squeak! Need oil.")}, &NEEDS[1]},
  {{BORED, T("Can we play?")}, &NEEDS[2]},
};
const MoodInfo HAPPY_MOOD = {HAPPY, T("Ready to roll!")};
const AgeStage STAGES[] = {{T("Pod"), 0}, {T("Kit"), 0}, {T("Rookie"), 8 / 24.0f}, {T("Adult"), 1}};
const AdultForm FORMS[] = {
  {T("Adult"), "", 0},
  {T("Shiny"), T("Shiny"), 0.70f, 6},
  {T("Rusty-cool"), T("Rusty"), 0.40f},
  {T("Patched"), T("Patched"), 0},
};
const Need *const HURTS[] = {&NEEDS[0], &NEEDS[1]};
const MistakeRule MISTAKES[] = {{LOW_NEED, &NEEDS[0]}, {LOW_NEED, &NEEDS[1]}, {LOW_NEED, &NEEDS[2]}, {SICKNESS}};
float Pet::*const CARE[] = {&Pet::charge, &Pet::oil, &Pet::fun, &Pet::health};

PetSave saves;
struct Best { uint16_t version = 1, beep = 0, path = 0; };
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], HAPPY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  HURTS, sizeof HURTS / sizeof HURTS[0], MISTAKES, sizeof MISTAKES / sizeof MISTAKES[0],
  CARE, sizeof CARE / sizeof CARE[0],
};

void Pet::save() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  Best best;
  best.beep = bestBeep;
  best.path = bestPath;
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
  bestBeep = best.beep;
  bestPath = best.path;
  return true;
}
