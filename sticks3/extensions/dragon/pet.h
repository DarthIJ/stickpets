#pragma once

#include "life/rules.h"
#include "life/state.h"

inline constexpr char SAVE_SPACE[] = "dragon";
inline constexpr const char *NAMES[] = {"Ember", "Cinder", "Pip", "Noodle"};

enum Stage : uint8_t { EGG, HATCHLING, FLEDGLING, ADULT };
enum Form : uint8_t { PLAIN, GOLD_FORM, STORM, MOSS };
enum Mood : uint8_t { CHEERY, HUNGRY, COLD, LONELY, SICK, DOZING };

struct Pet : life::State {
  Pet() { setName(NAMES[0]); }
  float food = 0, fire = 0, happy = 0;  // filled by the need table at hatch
  uint16_t bestFlame = 0, bestSky = 0;

  void save();
  bool load();
};

extern const life::Rules rules;
