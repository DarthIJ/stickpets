#include "pet.h"

#include "engine/ui.h"
#include "life/store.h"

namespace chicken {
namespace {
using namespace life;

constexpr uint16_t FOOD = rgb(255, 185, 110), FUN = rgb(255, 130, 175), ENERGY = rgb(135, 200, 255);
void foodIcon(M5Canvas &c, int x, int y, uint16_t color) { c.fillCircle(x + 5, y + 3, 4, color); }
void funIcon(M5Canvas &c, int x, int y, uint16_t color) { drawHeart(c, x + 5, y + 2, 0.55f, color); }
void energyIcon(M5Canvas &c, int x, int y, uint16_t color) { drawStar(c, x + 5, y + 3, 5, color); }

const Need NEEDS[] = {
  // Name, icon, colour, field,    at hatch, decay, {drop per hour awake/asleep}, low, {hurt below, amount}, {mistake}
  {"Food", foodIcon, FOOD, &Pet::food,     65, BEFORE_SLEEP, { 8,   3}, 25, {15, 10}, {}},
  {"Fun", funIcon, FUN, &Pet::fun,         70, BEFORE_SLEEP, {10,   1}, 25, {}, {}},
  {"Energy", energyIcon, ENERGY, &Pet::energy, 75, BEFORE_SLEEP, {6, -24}, 25, {}, {}},  // sleep gives energy back
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {  // first match wins
  {{ASLEEP, "Zzz..."}, nullptr, [](const Pet &p) { return p.asleep; }},
  {{SICK, "Not well"}, nullptr, [](const Pet &p) { return p.sick; }},
  {{HUNGRY, "Hungry!"}, &NEEDS[0]},
  {{BORED, "Let's play!"}, &NEEDS[1]},
  {{TIRED, "Sleepy..."}, &NEEDS[2]},
};
const MoodInfo HAPPY_MOOD = {HAPPY, "Happy"};
const AgeStage STAGES[] = {{"Egg", 0}, {"Chick", 0}, {"Hen", 1}};
const Need *const HURTS[] = {&NEEDS[0]};
float Pet::*const CARE[] = {&Pet::food, &Pet::fun, &Pet::energy};

PetSave saves;
// The pet's own saved records, beside life and player: each a struct that starts with its version.
struct Best { uint16_t version = 1, score = 0; };
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], HAPPY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], nullptr, 0,  // no adult forms
  HURTS, 1, nullptr, 0, CARE, sizeof CARE / sizeof CARE[0],  // no mistakes
};
}  // namespace chicken

void Pet::save() {
  using namespace chicken;
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  Best best;
  best.score = bestCatch;
  // To save something new: a record above, its line here and in load(), and copy its fields both ways like best.
  const life::Extra records[] = {life::extra("best", best)};
  saves.save(prefs, life::Snapshot::from(*this, rules), records, sizeof records / sizeof records[0]);
  prefs.end();
}

bool Pet::load() {
  using namespace chicken;
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, true)) return false;
  life::Snapshot snapshot{};
  Best best;  // a record this save doesn't have keeps these starting values
  const life::Extra records[] = {life::extra("best", best)};
  bool loaded = saves.load(prefs, snapshot, records, sizeof records / sizeof records[0]);
  prefs.end();
  if (loaded) snapshot.apply(*this, rules), bestCatch = best.score;
  return loaded;
}
