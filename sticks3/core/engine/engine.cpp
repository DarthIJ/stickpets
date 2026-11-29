#include "engine.h"

#include <sys/time.h>

#include "../link.h"
#include "../net.h"
#include "../power.h"
#include "../stickpets/registry.h"
#include "input.h"
#include "ui.h"

#ifndef SIM
// The Arduino core would call a new version good as it starts; net::loop does, once it has been online (see net.h).
// C linkage, or the core's own weak one (which says no) is linked instead: device-check makes sure.
extern "C" bool verifyRollbackLater() { return true; }
#endif

M5Canvas c(&M5.Display);
Sound sound;
Scene *scene = nullptr;
static EngineHooks app;

unsigned long frameAt = 0, sceneAt = 0, lastInput = 0;
static unsigned long lastSave = 0;
int choice = 0;               // highlighted item in menus
bool menuOpen = false;
bool stayAwake = false;       // Settings > Stay awake: no napping, for updates over Wi-Fi
const int DIM = 20;
static bool dimmed = false;

String said;
Timed saying;
void say(const String &text, int ms) { said = text, saying.start(ms); }

// Battery, read every few seconds.
int battery = 100;
bool charging = false;
void readPower() {
  battery = M5.Power.getBatteryLevel();
  charging = power::plugged();
}

// The stand-in clock starts here (Nov 2023).
const uint32_t CLOCK_FLOOR = 1700000000;
static bool standIn = false;
static uint32_t standInClock = 0;
static unsigned long standInMillis = 0;

// At the first real clock reading, tell the app how far its saved timestamps need to move.
static void syncClock(uint32_t clock) {
  if (!standIn) return;
  if (clock < CLOCK_REAL) {
    standInClock = clock, standInMillis = millis();
    return;
  }
  standIn = false;
  uint32_t shift = clock - (standInClock + (millis() - standInMillis) / 1000);
  app.shiftClock(clock, shift);
  save();
}

void beginClock(uint32_t lastSavedTime) {
  // After a power-off the clock starts at 1970: carry on from the last save until the internet sets the time. With no
  // save to carry on from, the clock is a stand-in, and syncClock() moves the saved times along once it's real.
  if (now() < CLOCK_FLOOR) {
    timeval tv = {(time_t)max(lastSavedTime, CLOCK_FLOOR), 0};
    settimeofday(&tv, nullptr);
  }
  // A clock before CLOCK_REAL hasn't been set from the internet yet (since the last power-off), even when it carried
  // on through naps.
  standIn = now() < CLOCK_REAL;
  syncClock(now());
}

// A new scene gets a fresh idle time, so a result or a card is seen before the stick dims or naps.
void go(Scene &next) {
  if (scene != &next && app.leaveScene) app.leaveScene();
  scene = &next;
  sceneAt = lastInput = frameAt;
  choice = 0;
  menuOpen = false;
  next.enter();
}

void save() {
  app.save();
  lastSave = millis();
}

Frame in;
// Shake: one count per jolt.
float shakeLevel = 0;
static bool shakeArmed = true;

// The motion sensor, in g. In the desktop simulator (sim/), the keyboard and mouse move it.
void readAccel(float &ax, float &ay, float &az) {
#ifdef SIM
  sim::accel(ax, ay, az);
#else
  M5.Imu.getAccel(&ax, &ay, &az);
#endif
}

// Presses sent over Wi-Fi (http://sticks3.local/press?key=a), for trying the game from a computer.
char injected = 0;
int pressesA = 0, pressesB = 0, shakes = 0;

static void readInput() {
  M5.update();
  M5.Imu.update();
  in.a = M5.BtnA.wasClicked() || injected == 'a';
  in.b = M5.BtnB.wasClicked() || injected == 'b';
  in.holdA = M5.BtnA.wasHold() || injected == 'A';
  in.holdB = M5.BtnB.wasHold() || injected == 'B';
  float ax, ay, az;
  readAccel(ax, ay, az);
  float g = sqrtf(ax * ax + ay * ay + az * az);
  float jolt = g < 0.2f ? 0 : fabsf(g - 1);  // the first readings after a start are all 0: not a shake
  shakeLevel = jolt;
  in.shake = injected == 's';
  injected = 0;
  if (shakeArmed && jolt > 0.8f) in.shake = true, shakeArmed = false;
  if (!shakeArmed && jolt < 0.3f) shakeArmed = true;
  float tilt = -ax * 2.2f;
  in.tilt = fabsf(tilt) < 0.12f ? 0 : constrain(tilt, -1, 1);
  // Tilting counts as play when the angle changes, not while the stick just lies on its side.
  static float lastTilt = 0;
  bool tilted = fabsf(in.tilt - lastTilt) > 0.25f;
  if (tilted) lastTilt = in.tilt;
  if (in.a || in.b || in.holdA || in.holdB || in.shake || tilted || M5.BtnA.isPressed() || M5.BtnB.isPressed()) {
    lastInput = frameAt;
    if (dimmed) M5.Display.setBrightness(BRIGHT), dimmed = false;
  }
  if ((in.a || in.b) && scene->buttonClicks) sound.play(jingle::click);
  pressesA += M5.BtnA.wasClicked(), pressesB += M5.BtnB.wasClicked(), shakes += in.shake;
}

void napNow() {
  if (!net::trusted) return;  // a new version on trial stays awake until it is kept (net.h)
  if (app.leaveScene) app.leaveScene();
  // No more clock changes from the internet from here: if one landed while getting ready to sleep, the saved times
  // and the clock kept through sleep would disagree. Take its last change into account, then save.
  esp_sntp_stop();
  syncClock(now());
  save();
  for (int i = BRIGHT; i > 0; i -= 6) {
    M5.Display.setBrightness(i);
    delay(15);
  }
  power::sleep();
}

void beginDevice(Scene &home, const EngineHooks &hooks) {
  scene = &home;
  app = hooks;
  stickpets::registry.start(home);  // the extensions in this stick's setup file, before the pet loads its save
  net::checkTrial();
  power::afterWake();
  auto config = M5.config();
  config.internal_rtc = false;  // the StickS3 has no RTC chip; the time comes from the ESP32's clock and the internet
  M5.begin(config);
  power::quietImuPin();
  frameAt = millis();
  M5.Display.setRotation(0);
  M5.Display.setBrightness(BRIGHT);
  c.setPsram(true);
  c.setColorDepth(16);
  c.createSprite(W, H);
  M5.BtnA.setHoldThresh(700);
  M5.BtnB.setHoldThresh(700);

  setenv("TZ", net::TIMEZONE, 1), tzset();  // local time for bedtime, already for the catch-up below
}

void runFrame(const Scene &updating) {
  static unsigned long lastFrame = millis(), lastPowerCheck = 0;
  unsigned long t = frameAt = millis();
  float dt = min(0.1f, (t - lastFrame) / 1000.0f);
  lastFrame = t;
  readInput();
  // Fix any clock jump before the app catches up, so it sees only the time that really passed.
  uint32_t clock = now();
  syncClock(clock);

  app.tick(clock);
  // Power, every second while M5Unified owns the I2C bus, in every scene.
  if (t - lastPowerCheck > 1000) {
    lastPowerCheck = t;
    readPower();
  }
  // millis(), not t: a save in tick() above (growing up) is newer than t, and t - lastSave would wrap around.
  if (millis() - lastSave > 120000) save();

  // A transition starts a new scene, but the outgoing scene decides what to show for this frame.
  Scene &shown = *scene;
  shown.update(dt);
  shown.draw();
  c.pushSprite(0, 0);
  sound.update();
  net::loop();
  studio::loop();

  // Left alone, the screen dims after 10 s, and on battery the stick naps after 20 s. Plugged in, or with Stay awake
  // on, it stays on for updates over Wi-Fi.
  // Games (played by tilting too, which doesn't count as input) neither dim nor nap until left for 90 s.
  unsigned long idle = t - lastInput;
  bool playing = scene->playing();
  bool canNap = !charging && !stayAwake && scene != &updating && net::trusted;
  if (canNap && idle > (playing ? 90000UL : 20000UL)) napNow();
  if (!playing && idle > 10000 && !dimmed) M5.Display.setBrightness(DIM), dimmed = true;

  unsigned long spent = millis() - t;
  if (spent < 33) delay(33 - spent);
}
