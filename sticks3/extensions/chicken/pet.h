#pragma once

#include "life/rules.h"
#include "life/state.h"

namespace chicken {
inline constexpr char SAVE_SPACE[] = "chicken";
inline constexpr const char *NAMES[] = {"Pip", "Peep", "Sunny"};
enum Mood : uint8_t { HAPPY, HUNGRY, BORED, TIRED, ASLEEP, SICK };
enum Stage : uint8_t { EGG, CHICK, HEN };
extern const life::Rules rules;
}  // namespace chicken

struct Pet : life::State {
  Pet() { setName(chicken::NAMES[0]); }
  float food = 0, fun = 0, energy = 0;  // filled by the need table at hatch
  uint16_t bestCatch = 0;

  void save();
  bool load();
};
