#include "pet.h"

#include "creature.h"
#include "life/store.h"

namespace {
using namespace life;

void fuelIcon(M5Canvas &c, int x, int y, uint16_t color) { drawFuel(c, x + 5, y + 3, color); }
void snackIcon(M5Canvas &c, int x, int y, uint16_t color) { drawSnack(c, x + 5, y + 3, color); }
void funIcon(M5Canvas &c, int x, int y, uint16_t color) { drawStar(c, x + 5, y + 3, 5, color); }

const Need NEEDS[] = {
  // Save order. Fuel belongs to the ship, not to the alien's health.
  {T("Fuel"), fuelIcon, MINT, &Pet::fuel,      75, BEFORE_SLEEP, {4, 4}, 25, {}, {15, 40}},
  {T("Snacks"), snackIcon, PEACH, &Pet::snacks, 80, BEFORE_SLEEP, {5, 5}, 25, {}, {15, 40}},
  {T("Fun"), funIcon, LILAC, &Pet::fun,        70, BEFORE_SLEEP, {4, 4}, 25, {}, {15, 40}},
};
constexpr int NEED_COUNT = sizeof NEEDS / sizeof NEEDS[0];
static_assert(NEED_COUNT <= LifeSave::NEED_SLOTS, "too many needs for this save");

const MoodRule MOODS[] = {
  {{LOW_FUEL, T("Low on fuel!")}, &NEEDS[FUEL]},
  {{HUNGRY, T("Snack time?")}, &NEEDS[SNACKS]},
  {{BORED, T("Let's fly!")}, &NEEDS[FUN]},
};
const MoodInfo HAPPY_MOOD = {HAPPY, T("Ready to fly!")};
const AgeStage STAGES[] = {{T("Hatch pod"), 0}, {T("Cadet"), 0}, {T("Pilot"), 1}, {T("Adult"), 2}};
const AdultForm FORMS[] = {
  {T("Adult"), "", 0},
  {T("Captain"), T("Captain"), 0.7f, 3},
  {T("Explorer"), T("Explorer"), 0.4f},
  {T("Junk Pilot"), T("Junk Pilot"), 0},
};
const MistakeRule MISTAKES[] = {{LOW_NEED, &NEEDS[FUEL]}, {LOW_NEED, &NEEDS[SNACKS]}, {LOW_NEED, &NEEDS[FUN]}};
float Pet::*const CARE[] = {&Pet::fuel, &Pet::snacks, &Pet::fun};

PetSave saves;
struct FlightLog { uint16_t version = 1, drift = 0, signal = 0, trips = 0; };
}  // namespace

const life::Rules rules = {
  NEEDS, NEED_COUNT, MOODS, sizeof MOODS / sizeof MOODS[0], HAPPY_MOOD,
  STAGES, sizeof STAGES / sizeof STAGES[0], FORMS, sizeof FORMS / sizeof FORMS[0],
  nullptr, 0, MISTAKES, sizeof MISTAKES / sizeof MISTAKES[0], CARE, sizeof CARE / sizeof CARE[0],
};

void Pet::save() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, false)) return;
  FlightLog log;
  log.drift = bestDrift;
  log.signal = bestSignal;
  log.trips = trips;
  const life::Extra records[] = {life::extra("flight", log)};
  saves.save(prefs, life::Snapshot::from(*this, rules), records, sizeof records / sizeof records[0]);
  prefs.end();
}

bool Pet::load() {
  Preferences prefs;
  if (!prefs.begin(SAVE_SPACE, true)) return false;
  life::Snapshot snapshot{};
  FlightLog log;
  const life::Extra records[] = {life::extra("flight", log)};
  bool loaded = saves.load(prefs, snapshot, records, sizeof records / sizeof records[0]);
  prefs.end();
  if (!loaded) return false;
  if (log.trips > PLANET_COUNT) log = FlightLog{};  // an impossible record starts again; the pet stays
  snapshot.apply(*this, rules);
  bestDrift = log.drift;
  bestSignal = log.signal;
  trips = log.trips;
  return true;
}
