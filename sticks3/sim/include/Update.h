#pragma once
// Arduino's Update on the simulator: writes an image into the other app slot, a file in SIM_SAVE (sim/src/ota.cpp).
#include <Arduino.h>

class UpdateClass {
 public:
  String commit;  // the commit the image was built from: the simulator can't read it from an image it can't run
  bool begin(size_t size);
  size_t write(uint8_t *data, size_t length);
  bool end(bool evenIfRemaining = false);
  void abort();
  const char *errorString() { return error.c_str(); }

 private:
  FILE *file = nullptr;
  int slot = 0;
  size_t size = 0, written = 0;
  std::string error;
};
inline UpdateClass Update;
