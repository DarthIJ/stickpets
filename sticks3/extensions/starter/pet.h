#pragma once

#include "life/rules.h"
#include "life/state.h"

namespace starter {
inline constexpr char SAVE_SPACE[] = "starter";  // Give each pet its own save namespace (up to 15 characters).
inline constexpr const char *NAMES[] = {"Puddle", "Pebble", "Dew"};
enum Mood : uint8_t { HAPPY, HUNGRY, BORED, TIRED, ASLEEP, SICK };
extern const life::Rules rules;
}  // namespace starter

struct Pet : life::State {
  Pet() { setName(starter::NAMES[0]); }
  float food = 0, fun = 0, energy = 0;  // filled by the need table at hatch
  uint16_t bestCatch = 0;

  void save();
  bool load();
};
