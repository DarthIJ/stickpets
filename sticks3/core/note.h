#pragma once

#include <stdint.h>

// One note of a tune: a frequency and how long it sounds, in milliseconds.
struct Note {
  uint16_t freq, ms;  // freq 0 is a rest
};
