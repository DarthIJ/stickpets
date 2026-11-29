#pragma once

#include "life/rules.h"
#include "life/state.h"

inline constexpr char SAVE_SPACE[] = "robot";
inline constexpr const char *NAMES[] = {"Pip", "Bolt", "Pixel", "Sprocket"};

enum Mood : uint8_t { HAPPY, LOW_BATTERY, SQUEAKY, BORED, GLITCHY };
enum Stage : uint8_t { EGG, KIT, ROOKIE, ADULT };
enum Form : uint8_t { PLAIN, SHINY, RUSTY_COOL, PATCHED };

struct Pet : life::State {
  Pet() { setName(NAMES[0]); }
  float charge = 0, oil = 0, fun = 0;
  uint16_t bestBeep = 0, bestPath = 0;

  void save();
  bool load();
};

extern const life::Rules rules;
