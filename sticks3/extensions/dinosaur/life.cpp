#include "creature.h"

#include "life/store.h"

namespace dinosaur {
namespace {
using namespace life;

void foodIcon(M5Canvas &c, int x, int y, uint16_t ink) { fern(c, x + 5, y + 3, 1, ink); }
void stompIcon(M5Canvas &c, int x, int y, uint16_t ink) { track(c, x + 5, y + 3, 1, ink); }
void cosyIcon(M5Canvas &c, int x, int y, uint16_t ink) { crescent(c, x + 5, y + 3, 4, ink, BASALT); }

const Need NEEDS[] = {
  {T("Food"), foodIcon, LICHEN, &Pet::food,       70, BEFORE_SLEEP, {5, 5}, 25, {12, 7}, {}},
  {T("Stomp"), stompIcon, SALMON, &Pet::stomp,    60, BEFORE_SLEEP, {6, 6}, 25, {}, {}},
  {T("Cosy"), cosyIcon, PERIWINKLE, &Pet::cosy,   68, BEFORE_SLEEP, {4, 4}, 25, {}, {}},
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {
  {{SICK, T("Feeling poorly")}, nullptr, [](const Pet &p) { return p.sick; }},
  {{HUNGRY, T("Any ferns?")}, &NEEDS[0]},
  {{SLEEPY, T("Need a nest")}, &NEEDS[2]},
  {{RESTLESS, T("Need to stomp!")}, &NEEDS[1]},
};
const MoodInfo HAPPY_MOOD{HAPPY, T("Feeling good!")};
const AgeStage STAGES[] = {{T("Dino egg"), 0}, {T("Baby dino"), 0}, {T("Young dino"), 1.0f / 3}, {T("Adult dino"), 1}};
const AdultForm FORMS[] = {
  {T("Adult dino"), "Adult", 0},  // reserved slot 0; every new adult gets one of the three forms below
  {T("Long-neck"), "Long-neck", 0.68f},
  {T("Spiky"), "Spiky", 0.37f},
  {T("Feathered"), "Feathered", 0},
};
const Need *const HURTS[] = {&NEEDS[0]};
float Pet::*const CARE[] = {&Pet::food, &Pet::stomp, &Pet::cosy};

PetSave saves;
struct Best { uint16_t version = 1, roar = 0, dash = 0; };
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], HAPPY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  HURTS, 1, nullptr, 0, CARE, sizeof CARE / sizeof CARE[0],
};
}  // namespace dinosaur

void Pet::save() {
  using namespace dinosaur;
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  Best best;
  best.roar = bestRoar;
  best.dash = bestDash;
  const life::Extra records[] = {life::extra("best", best)};
  saves.save(prefs, life::Snapshot::from(*this, rules), records, sizeof records / sizeof records[0]);
  prefs.end();
}

bool Pet::load() {
  using namespace dinosaur;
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
  bestRoar = best.roar;
  bestDash = best.dash;
  return true;
}
