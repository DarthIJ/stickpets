#pragma once
// Updates over the air don't apply to the simulator: rebuild it instead.
#include <functional>

class ArduinoOTAClass {
 public:
  void setHostname(const char *) {}
  void setPassword(const char *) {}
  void begin() {}
  void handle() {}
  void onStart(std::function<void()>) {}
  void onProgress(std::function<void(unsigned, unsigned)>) {}
};
inline ArduinoOTAClass ArduinoOTA;
