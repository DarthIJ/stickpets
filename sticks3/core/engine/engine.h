#pragma once

#include <M5Unified.h>

#include "../sound.h"
#include "clock.h"
#include "scene.h"

// What the app does with its saved data, and when it needs to give back a device such as the microphone.
struct EngineHooks {
  void (*save)();
  void (*shiftClock)(uint32_t clock, uint32_t shift);
  void (*tick)(uint32_t clock);
  void (*leaveScene)();
};

void beginDevice(Scene &home, const EngineHooks &hooks);
void readPower();
void runFrame(const Scene &updating);
void save();
void napNow();

extern Sound sound;
extern unsigned long lastInput;
extern bool stayAwake;
extern int battery;
extern bool charging;
const int BRIGHT = 110;
