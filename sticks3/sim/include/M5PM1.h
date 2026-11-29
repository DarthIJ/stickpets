#pragma once
// The StickS3's power chip, as power.h asks it why the stick switched on.
#include <Wire.h>

enum {
  M5PM1_OK = 0,
  M5PM1_DEFAULT_ADDR = 0x6E,
  M5PM1_I2C_FREQ_100K = 100000,
  M5PM1_CLEAN_ALL = 0xFF,
};

class M5PM1 {
 public:
  int begin(TwoWire *, int, int, int, int) { return M5PM1_OK; }
  int getWakeSource(uint8_t *v, int) { return *v = 0, M5PM1_OK; }
  int getI2cSleepTime(uint8_t *v) { return *v = 0, M5PM1_OK; }
};
