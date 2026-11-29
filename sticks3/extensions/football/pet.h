#pragma once

#include "life/rules.h"
#include "life/state.h"

inline constexpr char SAVE_SPACE[] = "football";
inline constexpr const char *NAMES[] = {"Boots", "Zip", "Pip", "Pepper"};

enum Mood : uint8_t { READY, TIRED, RUSTY, FLAT };
enum Stage : uint8_t { EGG, ROOKIE, STRIKER, ADULT };
enum Form : uint8_t { PLAIN, LEGEND, PRO, FREESTYLER };

struct Pet : life::State {
  Pet() { setName(NAMES[0]); }
  float energy = 0, skill = 0, spirit = 0;
  uint16_t bestPenalty = 0, bestKeepy = 0;

  void save();
  bool load();
};

extern const life::Rules rules;
