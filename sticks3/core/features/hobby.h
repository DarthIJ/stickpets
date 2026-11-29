#pragma once

#include <stdint.h>

namespace features {
// The pet chooses what each job and project number means. Zero is no job or no news.
struct Hobby {
  static constexpr uint16_t VERSION = 1;
  uint16_t version = VERSION;
  uint8_t activity = 0, project = 0;
  float work = 0;
  uint8_t news = 0;  // a single slot: the latest completion that made news

  void start(uint8_t job, uint8_t item = 0);
  void stop() { activity = 0; }
  bool busy(bool asleep) const { return activity != 0 && !asleep; }
  // True when the pet should finish the job and give out its reward.
  bool minute(bool asleep, float drop, float speed, float &need, float &fun);
};
}  // namespace features
