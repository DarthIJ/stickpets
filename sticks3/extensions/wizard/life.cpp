#include "creature.h"

#include "life/store.h"

namespace {
using namespace life;

void manaIcon(M5Canvas &c, int x, int y, uint16_t color) { drawSigil(c, x + 5, y + 3, 4, color); }
void snackIcon(M5Canvas &c, int x, int y, uint16_t) { drawCookie(c, x + 5, y + 3, 4); }
void curiosityIcon(M5Canvas &c, int x, int y, uint16_t color) { drawBook(c, x + 8, y + 3, color); }

const Need NEEDS[] = {
  // Keep the saved order. Rates are per hour; only missed snacks affect health.
  {T("Mana"), manaIcon, MINT, &Pet::mana, 80, BEFORE_SLEEP, {4, 4}, 25, {}, {}},
  {T("Snacks"), snackIcon, HONEY, &Pet::snacks, 75, BEFORE_SLEEP, {5, 5}, 25, {10, 6}, {}},
  {T("Curiosity"), curiosityIcon, LILAC, &Pet::curiosity, 70, BEFORE_SLEEP, {4, 4}, 25, {}, {}},
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {
  {{SICK, T("Under the weather")}, nullptr, [](const Pet &p) { return p.sick; }},
  {{HUNGRY, T("Snack, please!")}, &NEEDS[1]},
  {{LOW_MANA, T("Need a brew!")}, &NEEDS[0]},
  {{RESTLESS, T("Read with me?")}, &NEEDS[2]},
};
const MoodInfo HAPPY_MOOD = {HAPPY, T("Feeling sparkly")};
const AgeStage STAGES[] = {{T("Rune Egg"), 0}, {T("Little Familiar"), 0}, {T("Apprentice"), 1}, {T("Wizard"), 2}};
const AdultForm FORMS[] = {
  {T("Wizard"), "", 0},  // Plain adult is the shared table's reserved slot 0.
  {T("Sun Path"), T("Sun"), 0.75f},
  {T("Star Path"), T("Star"), 0.40f},
  {T("Moon Path"), T("Moon"), 0},
};
const Need *const HURTS[] = {&NEEDS[1]};
float Pet::*const CARE[] = {&Pet::mana, &Pet::snacks, &Pet::curiosity, &Pet::health};

PetSave saves;
struct Best { uint16_t version = 1, stir = 0, spell = 0; };
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], HAPPY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  HURTS, sizeof HURTS / sizeof HURTS[0], nullptr, 0, CARE, sizeof CARE / sizeof CARE[0],
};

void Pet::save() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  Best best;
  best.stir = bestStir;
  best.spell = bestSpell;
  features::Bookshelf savedShelf = shelf;
  const life::Extra records[] = {
    life::extra("best", best),
    life::extra("shelf", savedShelf),
  };
  saves.save(prefs, life::Snapshot::from(*this, rules), records, sizeof records / sizeof records[0]);
  prefs.end();
}

bool Pet::load() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, true)) return false;
  life::Snapshot snapshot{};
  Best best;
  features::Bookshelf savedShelf;
  const life::Extra records[] = {
    life::extra("best", best),
    life::extra("shelf", savedShelf),
  };
  bool loaded = saves.load(prefs, snapshot, records, sizeof records / sizeof records[0], [](const life::Snapshot &s) {
    return s.lifeState.stage < rules.stageCount && s.lifeState.form < rules.formCount;  // else try the other set
  });
  prefs.end();
  if (!loaded) return false;
  snapshot.apply(*this, rules);
  bestStir = best.stir;
  bestSpell = best.spell;
  shelf = savedShelf;
  return true;
}
