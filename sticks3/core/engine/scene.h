#pragma once

#include <Arduino.h>

struct Scene {
  const int id;  // reported by /state
  const bool buttonClicks;  // turn off the click when it would interrupt other audio

  explicit Scene(int id, bool buttonClicks = true) : id(id), buttonClicks(buttonClicks) {}
  virtual void enter() {}
  virtual void update(float dt) = 0;
  // This scene still draws after its update called go(). It can redraw, hand off the drawing, or keep the last frame.
  virtual void draw() = 0;
  virtual bool playing() const { return false; }
};

extern Scene *scene;
void go(Scene &next);

// frameAt is when this frame started; scene logic measures time from it.
extern unsigned long frameAt, sceneAt;
extern int choice;
extern bool menuOpen;

// Effects use the 64-bit microsecond clock, which never wraps.
struct Timed {
  int64_t at = 0, ms = 0;
  static int64_t nowMs() { return esp_timer_get_time() / 1000; }
  void start(unsigned long forMs) { at = nowMs(), ms = forMs; }
  unsigned long left() const { return (unsigned long)max<int64_t>(0, at + ms - nowMs()); }
};

extern String said;
extern Timed saying;
void say(const String &text, int ms = 2500);
