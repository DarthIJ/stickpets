#pragma once

#include "life/rules.h"
#include "life/state.h"

inline constexpr char SAVE_SPACE[] = "popstar";
inline constexpr const char *NAMES[] = {"Pip", "Tempo", "Fizz", "Sunny"};

enum Stage : uint8_t { EGG, CHICK, TEEN, ADULT };
enum Form : uint8_t { PLAIN, SUPERSTAR, INDIE, BUSKER };
enum Mood : uint8_t { HAPPY, HOARSE, LONELY, HUNGRY, PLAIN_FEATHERS, ASLEEP, SICK };
enum Outfit : uint8_t { RIBBON, BOW_TIE, STAR_PIN, OUTFITS };

struct Pet : life::State {
  Pet() { setName(NAMES[0]); }
  float voice = 0, fans = 0, snacks = 0, style = 0;
  uint16_t bestSing = 0, bestRhythm = 0;
  uint8_t outfit = RIBBON;

  void save();
  bool load();
};

extern const life::Rules rules;
