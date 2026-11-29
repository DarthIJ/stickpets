#pragma once
// Wi-Fi on the simulator: always connected, at the simulator's web address (see WebServer.h).
#include <Arduino.h>

enum { WIFI_OFF = 0, WIFI_STA = 1, WL_CONNECTED = 3 };

struct IPAddress {
  String toString() const;  // sim/src/web.cpp
};

class WiFiClass {
 public:
  void mode(int) {}
  void setHostname(const char *) {}
  void begin(const char *, const char *) {}
  bool disconnect(bool = false) { return true; }
  int status() { return WL_CONNECTED; }
  IPAddress localIP() { return {}; }
};
inline WiFiClass WiFi;
