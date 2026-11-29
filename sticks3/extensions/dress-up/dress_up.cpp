#include "engine/engine.h"
#include "engine/ui.h"
#include "pet.h"
#include "stickpets/registry.h"

namespace ext_dress_up {
namespace {
enum Hat : uint16_t { NONE, SUN_HAT, STAR_CAP, HAT_COUNT };
constexpr const char *HATS[] = {T("No hat"), T("Sun hat"), T("Star cap")};
constexpr uint16_t BAND = rgb(216, 85, 103), STRAW = rgb(255, 226, 127);
constexpr uint16_t CAP = rgb(143, 114, 222), VISOR = rgb(199, 176, 255);

struct Outfit {
  uint16_t version = 1, hat = NONE;
} outfit;

uint16_t hat() { return outfit.hat < HAT_COUNT ? outfit.hat : uint16_t(NONE); }
const char *hatName() { return HATS[hat()]; }

void drawIcon(M5Canvas &c, int x, int y) {
  c.fillRoundRect(x - 7, y - 7, 15, 9, 3, GOLDEN);
  c.fillEllipse(x, y + 2, 11, 3, STRAW);
}

void drawHat(M5Canvas &c, stickpets::Anchor head) {
  const int x = head.x, y = head.y + head.width / 10;  // the brim overlaps the crown of the head
  const auto s = [head](int n) { return max(1, (n * head.width + 28) / 56); };
  if (hat() == SUN_HAT) {
    c.fillRoundRect(x - s(13), y - s(15), s(27), s(17), s(6), INK);
    c.fillRoundRect(x - s(11), y - s(13), s(23), s(15), s(5), GOLDEN);
    c.fillRect(x - s(11), y - s(5), s(23), s(4), BAND);
    c.fillEllipse(x, y + 1, s(22), s(4), INK);
    c.fillEllipse(x, y, s(20), s(2), STRAW);
  } else if (hat() == STAR_CAP) {
    c.fillEllipse(x - s(3), y - s(5), s(16), s(11), INK);
    c.fillEllipse(x - s(3), y - s(5), s(14), s(9), CAP);
    c.fillRoundRect(x - s(10), y, s(32), s(6), s(3), INK);
    c.fillRoundRect(x - s(8), y + 1, s(28), s(3), 1, VISOR);
    drawStar(c, x - s(3), y - s(6), s(5), GOLDEN);
  }
}

void cycleHat(Pet &) {
  outfit.hat = (hat() + 1) % HAT_COUNT;
  say(hatName());
  sound.play(jingle::chirp);
  save();
}
}  // namespace

void registerExtension(stickpets::Registry &r) {
  r.record("dress-up", outfit);
  r.menu({"dress-up", T("Dress up"), r.icon(drawIcon), nullptr, cycleHat,
          [](const Pet &p) -> const char * { return p.asleep ? T("Zzz...") : nullptr; }},
         "sleep");
  r.worn(drawHat);
  r.newEgg([] { outfit = Outfit(); });
  r.fullReset([] { outfit = Outfit(); });
  r.state([](char *text, size_t size) { snprintf(text, size, "dress-up hat %s ", hatName()); });
}
}  // namespace ext_dress_up
