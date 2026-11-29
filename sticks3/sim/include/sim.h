#pragma once
// What the simulator (sim/src/sim.cpp) provides to the game and to the stand-in headers next to this one: its clock,
// the buttons and the wake line, the motion sensor, a hummed note, and sleep.
#include <cstdint>

namespace sim {
uint32_t millis();  // since this start, like the stick's
uint64_t micros();
void delay(uint32_t ms);
int pin(int gpio);     // a pin's level: the buttons (11, 12) and the power chip's wake line (13), low when active
[[noreturn]] void deepSleep(uint64_t ext1Mask, uint64_t timerUs);
[[noreturn]] void restart();
int wakeCause();  // ESP_SLEEP_WAKEUP_*
int resetReason();  // ESP_RST_*
bool trialCrashed();  // the pretend image on trial crashed as this start began (sim/src/ota.cpp)
uint64_t wakePins();
void clockSyncing(void (*done)(struct timeval *));  // configTzTime: the internet sets the clock soon after a start
const char *imageCommit();  // the commit of the pretend image that runs (sim/src/ota.cpp), or nullptr: its own build

// Seams in the game (#ifdef SIM).
void accel(float &ax, float &ay, float &az);         // the motion sensor, in g
bool usb();                                          // plugged in: then it never naps
// A window of the hummed note (silence in a script when nothing hums), or nullptr: then the Mac's microphone listens.
const int16_t *hum(int count, int rate);
void listeningFor(float hz);                         // the note Sing it back waits for, for "hum right"
}  // namespace sim
