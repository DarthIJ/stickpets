#include "engine/clock.h"
#include "engine/ui.h"
#include "features/bedtime.h"
#include "life/state.h"
#include "stickpets/registry.h"

namespace ext_bedtime {
namespace {
constexpr features::BedtimeHours HOURS{19 * 60 + 30, 20 * 60, 7 * 60, 7 * 60};
features::Bedtime bedtime;

void minute(life::State &pet, uint32_t t) {
  float rest = 1;  // the pet handles its own needs; only schedule the night's sleep
  if (!pet.asleep && bedtime.nightSleep) bedtime.nightSleep = false;  // the pet's own rule (or a child) woke it
  bedtime.minute(t, HOURS, pet.asleep, rest);
}

void drawStars(M5Canvas &c, const Pet &) {
  if (!features::Bedtime::nightAt(now(), HOURS)) return;
  drawStar(c, 26, 57, 4, TFT_WHITE);
  drawStar(c, 55, 63, 3, GOLDEN);
  drawStar(c, 114, 84, 3, TFT_WHITE);
}
}  // namespace

void registerExtension(stickpets::Registry &r) {
  r.record("bedtime", bedtime);
  r.minute(minute);
  r.room(drawStars);
  r.newEgg([] { bedtime = features::Bedtime(); });
  r.fullReset([] { bedtime = features::Bedtime(); });
  r.state([](char *text, size_t size) {
    snprintf(text, size, "bedtime nightSleep %d drowsy %d ", bedtime.nightSleep, bedtime.drowsy);
  });
}
}  // namespace ext_bedtime
