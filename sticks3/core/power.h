#pragma once

#include <M5PM1.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <Wire.h>
#include <driver/rtc_io.h>

// Deep sleep (a nap): the screen and almost everything else switch off, and only BtnA or BtnB wakes the stick, which
// then starts over from setup(). Shaking never wakes it: the motion sensor sleeps too, so the battery lasts. The clock
// keeps running, so the pet ages while the stick sleeps.
//
// What stays powered (M5Stack's StickS3 power levels, docs.m5stack.com/en/arduino/m5sticks3/m5pm1): the M5PM1, the
// ESP32-S3 in deep sleep and the buttons' pull-ups (L2), and the motion sensor (L1), put in its suspend mode. L3B, the
// LCD backlight, microphone, speaker and amplifier, goes off (M5PM1 G2); M5Unified powers it again at the next start.
namespace power {
const gpio_num_t BTN_A = GPIO_NUM_11, BTN_B = GPIO_NUM_12;
const uint8_t IMU = 0x68, PM1 = 0x6E;
const uint8_t PM1_GPIO_OUT = 0x11, L3B = 1 << 2;  // M5PM1 G2: PYG2_L3B_EN
const uint8_t IMU_PWR_CONF = 0x7C, IMU_PWR_CTRL = 0x7D;

inline bool imuWrite(uint8_t reg, uint8_t value) { return M5.In_I2C.writeRegister8(IMU, reg, value, 400000); }
// A register, or -1 when the chip didn't answer.
inline int readFrom(uint8_t chip, uint8_t reg) {
  uint8_t value;
  return M5.In_I2C.readRegister(chip, reg, &value, 1, 100000) ? value : -1;
}

enum Wake { COLD, BUTTON, TIMER };

// The last few naps, newest last, for /state: how each ended (B button, T timer, C cold start) and after how many
// seconds. These live in RTC memory, kept through a nap, and are defined once in power.cpp: GCC on Linux drops
// inline variables placed in a named section when several files include them, which broke the simulator's build.
extern char naps[96];
extern time_t sleptAt;
extern uint8_t pm1IdleSleep;
// How the last nap was set up, read back from the chips just before sleeping: the motion sensor's power registers
// (suspend: PWR_CTRL 00, PWR_CONF bit 0 set) and the M5PM1's GPIO outputs (L3B off: bit 2 clear). -1: not read
// (never napped, or the chip didn't answer). The wake mask is the one armed.
extern int sleptImuCtrl, sleptImuConf, sleptPm1Out;
extern uint32_t sleptWakeMask;

inline Wake wakeReason() {
  auto cause = esp_sleep_get_wakeup_cause();
  if (cause == ESP_SLEEP_WAKEUP_TIMER) return TIMER;
  return cause == ESP_SLEEP_WAKEUP_EXT1 ? BUTTON : COLD;
}

// Called first thing in setup(). Sleep hands the wake pins to the RTC; give them back to normal GPIO so the buttons
// read as usual. Then notes in `naps` how this start came about.
inline void afterWake() {
  Wake reason = wakeReason();
  if (reason != COLD) {
    for (gpio_num_t p : {BTN_A, BTN_B}) rtc_gpio_deinit(p);
    pinMode(BTN_A, INPUT), pinMode(BTN_B, INPUT);
  }
  char entry[40];
  int n = reason == COLD ? snprintf(entry, sizeof entry, "C")
                         : snprintf(entry, sizeof entry, "%c%ld", "CBT"[reason], (long)(time(nullptr) - sleptAt));
  if (reason == COLD) {
    // Why the M5PM1 powered up (1 timer, 2 USB, 4 power button, 8 reset button, 0x20 GPIO wake).
    Wire.begin(47, 48, 100000U);
    M5PM1 pm1;
    uint8_t w = 0xEE;
    if (pm1.begin(&Wire, M5PM1_DEFAULT_ADDR, 47, 48, M5PM1_I2C_FREQ_100K) == M5PM1_OK) {
      pm1.getWakeSource(&w, M5PM1_CLEAN_ALL);
      pm1.getI2cSleepTime(&pm1IdleSleep);
    }
    Wire.end();
    snprintf(entry + n, sizeof entry - n, "[w%02x]", w);
  }
  strcat(entry, " ");
  // Drop the oldest entries (each ends in a space) until the new one fits.
  while (strlen(naps) + strlen(entry) >= sizeof naps) {
    char *next = strchr(naps, ' ');
    if (!next) naps[0] = 0;
    else memmove(naps, next + 1, strlen(next + 1) + 1);
  }
  strcat(naps, entry);
}

// While awake nothing may reach the IMU's INT1: M5Unified maps data-ready (every sample) to it, and through the
// M5PM1 that turned a power-off with the power button straight back on. Switch the pin's output off rather than
// unmapping data-ready: M5Unified only reads a sample when the data-ready status is set, and that needs the mapping.
inline void quietImuPin() { imuWrite(0x53, 0x00); }

// True when USB power is plugged in (the stick then stays awake, so it can be updated over Wi-Fi).
inline bool plugged() {
#ifdef SIM
  return sim::usb();
#else
  return M5.Power.getVBUSVoltage() > 4000;
#endif
}

// Goes to sleep; never returns. Waits for the buttons to be let go first, so the press that chose sleep can't wake it.
inline void sleep() {
  M5.Display.setBrightness(0);
  M5.Display.sleep();
  M5.Speaker.end();  // the amplifier off
  M5.Mic.end();
  WiFi.disconnect(true), WiFi.mode(WIFI_OFF);
  while (!digitalRead(BTN_A) || !digitalRead(BTN_B)) delay(10);
  delay(100);
  // The motion sensor: accelerometer and gyroscope off, then advanced power save (its suspend mode, a few µA).
  imuWrite(IMU_PWR_CTRL, 0x00);
  delay(2);
  imuWrite(IMU_PWR_CONF, 0x03);
  delay(2);
  // L3B off. The M5PM1 may have dozed off on an idle bus; the first read wakes it, so try a few times.
  for (int i = 0; i < 3; i++) {
    int out = readFrom(PM1, PM1_GPIO_OUT);
    if (out >= 0 && !(out & L3B)) break;
    if (out >= 0) M5.In_I2C.bitOff(PM1, PM1_GPIO_OUT, L3B, 100000);
  }
  sleptImuCtrl = readFrom(IMU, IMU_PWR_CTRL), sleptImuConf = readFrom(IMU, IMU_PWR_CONF);
  sleptPm1Out = readFrom(PM1, PM1_GPIO_OUT);
  uint64_t mask = (1ULL << BTN_A) | (1ULL << BTN_B);
  // Never asleep without a way to wake: if the buttons can't be armed, start over instead.
  sleptWakeMask = 0;
  if (esp_sleep_enable_ext1_wakeup_io(mask, ESP_EXT1_WAKEUP_ANY_LOW) != ESP_OK) ESP.restart();
  sleptWakeMask = (uint32_t)mask;
  time(&sleptAt);
  for (gpio_num_t p : {BTN_A, BTN_B}) rtc_gpio_pullup_en(p), rtc_gpio_pulldown_dis(p);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  esp_deep_sleep_start();
}

// The last nap's setup, for /state.
inline String sleepText() {
  char hex[3][3], text[96];
  int values[] = {sleptImuCtrl, sleptImuConf, sleptPm1Out};
  for (int i = 0; i < 3; i++) values[i] < 0 ? snprintf(hex[i], 3, "?") : snprintf(hex[i], 3, "%02x", values[i]);
  snprintf(text, sizeof text, "wake %s%s imu pwrctrl %s pwrconf %s pm1 out %s (l3b %s)",
           sleptWakeMask >> BTN_A & 1 ? "a" : "", sleptWakeMask >> BTN_B & 1 ? "b" : "", hex[0], hex[1], hex[2],
           sleptPm1Out < 0 ? "?" : sleptPm1Out & L3B ? "on" : "off");
  return text;
}
}  // namespace power
