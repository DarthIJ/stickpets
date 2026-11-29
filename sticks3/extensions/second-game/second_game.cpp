// Glow Bugs, a second game in Play: watch the circle and the star light up, then copy them with A and B.
// The best score is saved in the extension's own record.
#include "engine/ui.h"
#include "games/memory.h"
#include "stickpets/look.h"
#include "stickpets/registry.h"

namespace ext_second_game {
namespace {
constexpr uint16_t SKY = rgb(34, 43, 68), LIME = rgb(173, 239, 122), BUG = rgb(92, 72, 58);
constexpr uint16_t TRAIL[] = {rgb(230, 241, 224)};

// Saved as its own record, so a pet that never had it starts at zero.
struct Best {
  uint16_t version = 1, score = 0;
} best;

void drawSymbol(M5Canvas &c, int x, int y, int step, uint16_t ink) {
  int r = y < 100 ? 4 : 8;  // the sequence has only 10 pixels per symbol
  if (step == 0) c.fillCircle(x, y, r - 1, ink);
  else drawStar(c, x, y, r, ink);
}

void drawBug(M5Canvas &c, int x, int foot, bool glowing) {
  int y = foot - 4;
  if (glowing) c.fillCircle(x, y, 6, rgb(90, 120, 70));
  c.fillEllipse(x, y, 4, 3, glowing ? LIME : rgb(110, 140, 90));
  c.fillCircle(x, y - 4, 3, BUG);
  c.drawLine(x - 1, y - 6, x - 3, y - 9, BUG);
  c.drawLine(x + 1, y - 6, x + 3, y - 9, BUG);
}

void drawIcon(M5Canvas &c, int x, int y) {
  c.fillCircle(x - 5, y, 3, LIME);
  drawStar(c, x + 5, y, 6, GOLDEN);
}

void drawBackground(M5Canvas &c, int) {
  c.fillScreen(SKY);
  c.fillRoundRect(12, 52, W - 24, 21, 7, PANEL);
  c.fillEllipse(W / 2, 177, 83, 29, rgb(53, 91, 87));
  c.fillRect(0, 181, W, H - 181, PANEL);
  // The lit pads reach the template's usual labels, so A and B go above them.
  c.setFont(font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(TFT_WHITE);
  c.drawString("A", 22, 190);
  c.drawString("B", W - 22, 190);
}

void drawPlayer(M5Canvas &c, int, games::MemoryPhase, int lit) {
  constexpr int x = W / 2, foot = 177;
  constexpr float size = 0.85f;
  stickpets::drawPet(c, x, foot, size, stickpets::Expression::HAPPY);
  const auto head = stickpets::petHead(x, foot, size);
  drawBug(c, head.x, head.y, lit >= 0);
  drawSymbol(c, 25, 112, 0, lit == 0 ? LIME : rgb(91, 124, 96));
  drawSymbol(c, W - 25, 112, 1, lit == 1 ? GOLDEN : rgb(142, 113, 71));
}

games::Memory *game;
}  // namespace

void registerExtension(stickpets::Registry &r) {
  static const games::MemorySkin skin = {
    {T("Glow Bugs"), T("Copy me!"), T("Use A and B")},
    T("Watch!"), T("Your turn!"), T("Nice try!"), T(" lights"), "", "",
    drawBackground, drawPlayer, drawSymbol, TRAIL, 1,
    {LIME, GOLDEN}, {rgb(68, 106, 77), rgb(122, 87, 56)}, INK,
  };
  static games::Memory memory(skin);
  game = &memory;
  r.record("second-game", best);
  r.play(memory, T("Glow Bugs"), r.icon(drawIcon), best.score);
  // A new egg and a full reset start the best again, like the pet's own games.
  r.newEgg([] { best = Best(); });
  r.fullReset([] { best = Best(); });
  r.state([](char *text, size_t size) {
    snprintf(text, size, "second-game best %u score %d ", (unsigned)best.score, game->score);
  });
}
}  // namespace ext_second_game
