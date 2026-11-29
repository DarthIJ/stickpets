#pragma once
// The I2C bus power.h opens next to M5Unified: nothing answers on it.
#include <Arduino.h>

class TwoWire {
 public:
  bool begin(int, int, uint32_t) { return true; }
  void end() {}
  void beginTransmission(uint8_t) {}
  size_t write(uint8_t) { return 1; }
  uint8_t endTransmission(bool = true) { return 2; }  // no acknowledgement
  uint8_t requestFrom(uint8_t, uint8_t) { return 0; }
  int read() { return -1; }
};
inline TwoWire Wire;
