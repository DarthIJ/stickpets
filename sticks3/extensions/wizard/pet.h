#pragma once

#include "features/bookshelf.h"
#include "life/rules.h"
#include "life/state.h"

inline constexpr char SAVE_SPACE[] = "wizard";
inline constexpr const char *NAMES[] = {"Quill", "Nimbus", "Pip", "Nova"};

enum Mood : uint8_t { HAPPY, HUNGRY, LOW_MANA, RESTLESS, SICK, DELIGHTED };
enum Stage : uint8_t { EGG, FAMILIAR, APPRENTICE, ADULT };
enum Form : uint8_t { PLAIN, SUN, STAR, MOON };

struct Pet : life::State {
  Pet() { setName(NAMES[0]); }
  float mana = 0, snacks = 0, curiosity = 0;
  uint16_t bestStir = 0, bestSpell = 0;
  features::Bookshelf shelf;

  void save();
  bool load();
};

extern const life::Rules rules;
