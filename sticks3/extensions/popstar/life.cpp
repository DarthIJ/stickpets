#include "pet.h"

#include "engine/ui.h"
#include "life/store.h"

namespace {
using namespace life;

void voiceIcon(M5Canvas &c, int x, int y, uint16_t color) {
  c.fillEllipse(x + 3, y + 6, 3, 2, color);
  c.fillRect(x + 5, y - 1, 2, 7, color);
  c.fillTriangle(x + 6, y - 1, x + 9, y + 3, x + 6, y + 2, color);
}
void fansIcon(M5Canvas &c, int x, int y, uint16_t color) { drawHeart(c, x + 5, y + 3, 0.65f, color); }
void snackIcon(M5Canvas &c, int x, int y, uint16_t color) {
  c.fillTriangle(x + 1, y + 1, x + 9, y + 1, x + 5, y + 9, color);
  c.fillCircle(x + 3, y + 1, 2, color);
  c.fillCircle(x + 7, y + 1, 2, color);
}
void styleIcon(M5Canvas &c, int x, int y, uint16_t color) { drawStar(c, x + 5, y + 4, 5, color); }

const Need NEEDS[] = {  // Saves use this order. Rates are per hour awake/asleep.
  {T("Voice"), voiceIcon, rgb(113, 222, 222), &Pet::voice, 78, BEFORE_SLEEP, {7, -38}, 25, {}, {}},
  {T("Fans"), fansIcon, rgb(255, 145, 178), &Pet::fans, 60, BEFORE_SLEEP, {4, 1}, 25, {}, {}},
  {T("Snacks"), snackIcon, rgb(255, 200, 123), &Pet::snacks, 70, BEFORE_SLEEP, {6, 2}, 25, {15, 6}, {}},
  {T("Style"), styleIcon, rgb(208, 176, 255), &Pet::style, 65, BEFORE_SLEEP, {3, 1}, 25, {}, {}},
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {
  {{ASLEEP, T("Dreaming of beats")}, nullptr, [](const Pet &p) { return p.asleep; }},
  {{SICK, T("Needs some care")}, nullptr, [](const Pet &p) { return p.sick; }},
  {{HUNGRY, T("Snack break?")}, &NEEDS[2]},
  {{HOARSE, T("Voice needs rest")}, &NEEDS[0]},
  {{LONELY, T("Miss my fans!")}, &NEEDS[1]},
  {{PLAIN_FEATHERS, T("New outfit?")}, &NEEDS[3]},
};
const MoodInfo HAPPY_MOOD = {HAPPY, T("Ready to rock!")};
const AgeStage STAGES[] = {{T("Encore Egg"), 0}, {T("Chick"), 0}, {T("Teen"), 1}, {T("Adult"), 3}};
const AdultForm FORMS[] = {
  {T("Adult"), "", 0},  // Slot 0 is the engine's unset form.
  {T("Superstar"), T("Superstar"), 0.65f},
  {T("Indie"), T("Indie"), 0.35f},
  {T("Busker"), T("Busker"), 0},
};
const Need *const HURTS[] = {&NEEDS[2]};
float Pet::*const CARE[] = {&Pet::voice, &Pet::fans, &Pet::snacks, &Pet::style};

void sleepMinute(Pet &p, uint32_t) {
  if (p.asleep && p.voice >= 100) p.asleep = false;
}

PetSave saves;
struct Backstage {
  uint16_t version = 1, sing = 0, rhythm = 0, outfit = 0;
};
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], HAPPY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  HURTS, 1, nullptr, 0, CARE, sizeof CARE / sizeof CARE[0], nullptr, sleepMinute,
};

void Pet::save() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  Backstage backstage;
  backstage.sing = bestSing;
  backstage.rhythm = bestRhythm;
  backstage.outfit = outfit;
  const life::Extra records[] = {life::extra("backstage", backstage)};
  saves.save(prefs, life::Snapshot::from(*this, rules), records, sizeof records / sizeof records[0]);
  prefs.end();
}

bool Pet::load() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, true)) return false;
  life::Snapshot snapshot{};
  Backstage backstage;
  const life::Extra records[] = {life::extra("backstage", backstage)};
  bool loaded = saves.load(prefs, snapshot, records, sizeof records / sizeof records[0]);
  prefs.end();
  if (!loaded) return false;
  if (backstage.outfit >= OUTFITS) backstage = Backstage{};  // an impossible record starts again; the pet stays
  snapshot.apply(*this, rules);
  bestSing = backstage.sing;
  bestRhythm = backstage.rhythm;
  outfit = backstage.outfit;
  return true;
}
