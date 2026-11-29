#include "hobby.h"

#include <Arduino.h>

#include "../life/rules.h"

namespace features {
void Hobby::start(uint8_t job, uint8_t item) {
  if (activity != job || project != item) work = 0;
  activity = job;
  project = item;
}

bool Hobby::minute(bool asleep, float drop, float speed, float &need, float &fun) {
  const float perHour = life::PER_HOUR;
  if (!busy(asleep)) {
    need = max(0.0f, need - drop * perHour);
    return false;
  }
  need = min(100.0f, need + 40 * perHour);
  fun = min(100.0f, fun + 4 * perHour);
  work += perHour * speed;
  return work >= 1;
}
}  // namespace features
