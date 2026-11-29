#pragma once

#include <stdint.h>
#include <time.h>

const uint32_t CLOCK_REAL = 1750000000;  // a clock past this has been set from the internet
inline uint32_t now() { return time(nullptr); }

inline int clockMinute(uint32_t t) {  // -1 when the clock isn't real yet
  if (t < CLOCK_REAL) return -1;
  time_t tt = t;
  tm local;
  localtime_r(&tt, &local);
  return local.tm_hour * 60 + local.tm_min;
}

void beginClock(uint32_t lastSavedTime);
