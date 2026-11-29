#pragma once

#include <stdint.h>

namespace m5gfx { class M5Canvas; }

namespace features {
struct BedtimeHours {
  int sleepy, bed, wakeFrom, up;  // minutes after local midnight
};

struct Bedtime {
  static constexpr uint16_t VERSION = 1;
  uint16_t version = VERSION;
  bool drowsy = false, nightSleep = false;
  uint32_t wokeAt = 0;

  static bool nightAt(uint32_t t, const BedtimeHours &hours);
  void minute(uint32_t t, const BedtimeHours &hours, bool &asleep, float &energy);
  void wake(uint32_t now, bool &asleep);
  const char *lights(uint32_t now, const BedtimeHours &hours, bool &asleep, float energy);
  void syncClock(uint32_t clock, uint32_t shift, const BedtimeHours &hours, bool asleep);
};

void drawAlarmClock(m5gfx::M5Canvas &c, int x, int y, int hh, int mm, bool ringing);
}  // namespace features
