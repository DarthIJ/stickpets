#pragma once

#include "life/rules.h"
#include "life/state.h"

namespace dinosaur {
inline constexpr char SAVE_SPACE[] = "dinosaur";
inline constexpr const char *NAMES[] = {"Pip", "Pebble", "Moss", "Tumble"};
enum Mood : uint8_t { HAPPY, HUNGRY, RESTLESS, SLEEPY, SICK, ROARING };
enum Stage : uint8_t { EGG, BABY, JUVENILE, ADULT };
enum Form : uint8_t { PLAIN, LONG_NECK, SPIKY, FEATHERED };
extern const life::Rules rules;
}  // namespace dinosaur

struct Pet : life::State {
  Pet() { setName(dinosaur::NAMES[0]); }
  float food = 0, stomp = 0, cosy = 0;
  uint16_t bestRoar = 0, bestDash = 0;

  void save();
  bool load();
};
