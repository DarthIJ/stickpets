#pragma once

#include "life/rules.h"
#include "life/state.h"

inline constexpr char SAVE_SPACE[] = "alien";
inline constexpr const char *NAMES[] = {"Orbit", "Pip", "Zuzu", "Nova"};

enum Mood : uint8_t { HAPPY, LOW_FUEL, HUNGRY, BORED };
enum NeedIndex { FUEL, SNACKS, FUN };
enum Form : uint8_t { PLAIN, CAPTAIN, EXPLORER, JUNK_PILOT };

struct Pet : life::State {
  Pet() { setName(NAMES[0]); }
  float fuel = 0, snacks = 0, fun = 0;  // filled by the need table at hatch
  uint16_t bestDrift = 0, bestSignal = 0;
  uint8_t trips = 0;  // number of planet stamps, in route order

  void save();
  bool load();
};

extern const life::Rules rules;
