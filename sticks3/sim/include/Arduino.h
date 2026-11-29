#pragma once
// Just enough of Arduino-ESP32 for the game, on the simulator's clock.
#include <sys/time.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

#include "esp_sleep.h"
#include "sim.h"

// macOS's <math.h> defines these System V error codes, which clash with the game's names.
#undef SING
#undef DOMAIN
#undef OVERFLOW
#undef UNDERFLOW
#undef TLOSS
#undef PLOSS

using std::max;
using std::min;

inline unsigned long millis() { return sim::millis(); }
inline unsigned long micros() { return sim::micros(); }
inline void delay(unsigned long ms) { sim::delay(ms); }
inline int64_t esp_timer_get_time() { return sim::micros(); }

// Random numbers from one fixed generator, the same on every computer, so a script gives the same screens on a Mac
// and in Linux (the C library's rand() differs between them). It is the Park-Miller generator, which macOS's rand()
// uses, so the screens recorded on a Mac stay the same.
namespace sim {
inline uint64_t randomState = 1;
inline void seed(unsigned long seed) { randomState = seed % 2147483647 ? seed % 2147483647 : 123459876; }
inline long next() { return randomState = randomState * 16807 % 2147483647; }
}  // namespace sim
inline long random(long hi) { return hi > 0 ? sim::next() % hi : 0; }
inline long random(long lo, long hi) { return hi > lo ? lo + sim::next() % (hi - lo) : lo; }
inline void randomSeed(unsigned long seed) { sim::seed(seed); }
template <class T, class L, class H> inline T constrain(T x, L lo, H hi) { return x < lo ? lo : x > hi ? hi : x; }
template <class T> inline T sq(T x) { return x * x; }
#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif

enum { INPUT = 1, INPUT_PULLUP = 5 };
inline void pinMode(int, int) {}
inline int digitalRead(int pin) { return sim::pin(pin); }

struct EspClass {
  [[noreturn]] void restart() { sim::restart(); }
};
inline EspClass ESP;

// RTC memory: kept through a nap (deep sleep), or also through a restart, but not a power-off. sim.cpp carries these
// sections over when it starts the program again.
#ifdef __APPLE__
#define RTC_DATA_ATTR __attribute__((section("__DATA,__rtc_data")))
#define RTC_NOINIT_ATTR __attribute__((section("__DATA,__rtc_noinit")))
#else
#define RTC_DATA_ATTR __attribute__((section("rtc_data")))
#define RTC_NOINIT_ATTR __attribute__((section("rtc_noinit")))
#endif

class String : public std::string {
 public:
  String() {}
  String(const char *s) : std::string(s ? s : "") {}
  String(const std::string &s) : std::string(s) {}
  String(char c) : std::string(1, c) {}
  String(int v) : std::string(std::to_string(v)) {}
  String(unsigned v) : std::string(std::to_string(v)) {}
  String(long v) : std::string(std::to_string(v)) {}
  String(unsigned long v) : std::string(std::to_string(v)) {}
  String(float v, int decimals = 2) { format(v, decimals); }
  String(double v, int decimals = 2) { format(v, decimals); }
  operator const char *() const { return c_str(); }
  String substring(size_t from) const { return from < size() ? String(substr(from)) : String(); }
  String substring(size_t from, size_t to) const { return from < size() && to > from ? String(substr(from, to - from)) : String(); }
  int indexOf(char c, size_t from = 0) const { return pos(find(c, from)); }
  int indexOf(const char *s, size_t from = 0) const { return pos(find(s, from)); }
  long toInt() const { return atol(c_str()); }
  String &operator+=(const String &s) { append(s); return *this; }
  String &operator+=(const char *s) { append(s); return *this; }
  String &operator+=(char c) { push_back(c); return *this; }
  template <class T> String operator+(const T &v) const { String s(*this); s += String(v); return s; }
  bool operator==(const char *s) const { return strcmp(c_str(), s) == 0; }
  bool operator!=(const char *s) const { return !(*this == s); }

 private:
  static int pos(size_t i) { return i == npos ? -1 : (int)i; }
  void format(double v, int decimals) {
    char s[32];
    snprintf(s, sizeof s, "%.*f", decimals, v);
    assign(s);
  }
};
inline String operator+(const char *a, const String &b) { return String(a) + b; }
