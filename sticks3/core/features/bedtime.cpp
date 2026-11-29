#include "bedtime.h"

#include <Arduino.h>

#include "../engine/clock.h"
#include "../engine/ui.h"
#include "../life/rules.h"

namespace features {
namespace {
constexpr uint32_t DROWSY_FOR = 10 * 60;
bool nightAtMinute(int m, const BedtimeHours &hours) { return m >= 0 && (m >= hours.bed || m < hours.wakeFrom); }
}  // namespace

bool Bedtime::nightAt(uint32_t t, const BedtimeHours &hours) { return nightAtMinute(clockMinute(t), hours); }

void Bedtime::minute(uint32_t t, const BedtimeHours &hours, bool &asleep, float &energy) {
  int clock = clockMinute(t);
  bool night = nightAtMinute(clock, hours);
  if (asleep) {
    energy = min(100.0f, energy + 20 * life::PER_HOUR);
    if (night) nightSleep = true;
    // Get up after a night's sleep in the morning, or after a daytime nap when rested.
    bool morning = clock >= hours.up && clock < hours.sleepy;
    bool day = clock < 0 || (clock >= hours.up && clock < hours.bed);
    if (nightSleep ? morning : day && energy >= 100) wake(t, asleep);
  } else if (energy <= 0 || night) {
    asleep = true, nightSleep = night;
  }
  drowsy = !asleep && ((clock >= hours.sleepy && clock < hours.bed) || (wokeAt && t - wokeAt < DROWSY_FOR));
}

void Bedtime::wake(uint32_t now, bool &asleep) { asleep = false, nightSleep = false, wokeAt = now, drowsy = true; }

const char *Bedtime::lights(uint32_t now, const BedtimeHours &hours, bool &asleep, float energy) {
  if (asleep && nightAt(now, hours)) return T("It's night! Shh");
  if (!asleep && energy > 85 && clockMinute(now) < hours.sleepy) return T("Not tired!");
  if (asleep) wake(now, asleep);
  else asleep = true, drowsy = false, nightSleep = clockMinute(now) >= hours.sleepy;
  return asleep ? T("Good night!") : T("Good morning!");
}

void Bedtime::syncClock(uint32_t clock, uint32_t shift, const BedtimeHours &hours, bool asleep) {
  if (wokeAt && wokeAt < CLOCK_REAL) wokeAt += shift;
  int m = clockMinute(clock);
  if (asleep && (m >= hours.bed || m < hours.up + 60)) nightSleep = true;
}

// A little digital alarm clock standing on the floor at (x, y), rattling when it rings.
void drawAlarmClock(M5Canvas &c, int x, int y, int hh, int mm, bool ringing) {
  if (ringing) x += (millis() / 40) % 2 ? 1 : -1;
  uint16_t body = rgb(230, 90, 110), bell = rgb(250, 200, 80);
  c.fillCircle(x - 12, y - 19, 4, bell), c.fillCircle(x + 12, y - 19, 4, bell);
  c.fillRect(x - 13, y - 2, 3, 3, body), c.fillRect(x + 10, y - 2, 3, 3, body);
  c.fillRoundRect(x - 18, y - 18, 36, 17, 4, body);
  c.fillRoundRect(x - 15, y - 15, 30, 11, 2, rgb(20, 30, 25));
  char text[6];
  snprintf(text, sizeof text, "%d:%02d", hh, mm);
  c.setFont(font::small());
  c.setTextDatum(middle_center);
  c.setTextColor(rgb(120, 255, 150));
  c.drawString(text, x, y - 9);
}
}  // namespace features
