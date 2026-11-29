#pragma once

#include <stdint.h>
#include <stdio.h>

namespace life {

// The in-memory state that life and saving share. This is not the on-disk layout.
struct State {
  uint8_t stage = 0, form = 0;
  float health = 100;
  bool asleep = false, sick = false;
  uint32_t born = 0, last = 0;
  uint32_t minutes = 0, goodMinutes = 0;
  uint16_t mistakes = 0;
  uint8_t lows = 0;  // a bit for each mistake that is still ongoing
  bool naming = false;
  char nameText[24] = {};
  uint16_t stars = 0;
  uint8_t volume = 2;  // 0 off, 1 quiet, 2 normal (3 loud for a pet with four levels: sound.h)

  const char *name() const { return nameText; }
  void setName(const char *text) { snprintf(nameText, sizeof nameText, "%s", text); }
};

}  // namespace life
