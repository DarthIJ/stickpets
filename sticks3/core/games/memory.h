#pragma once

#include "../engine/ui.h"
#include "game.h"

namespace games {

enum class MemoryPhase { SHOW, PLAY, WRONG };

struct MemorySkin {
  GameText text;
  const char *watch, *yourTurn, *wrong;
  const char *lengthSuffix;  // appended to the number of steps, including any leading space
  const char *buttonA, *buttonB;
  void (*drawBackground)(M5Canvas &c, int score);
  void (*drawPlayer)(M5Canvas &c, int score, MemoryPhase phase, int lit);
  // step is 0 (A) or 1 (B), on the pads and in the sequence.
  void (*drawSymbol)(M5Canvas &c, int x, int y, int step, uint16_t ink);
  const uint16_t *sequenceColors;  // at least one colour; repeat them across the sequence
  int sequenceColorCount;
  uint16_t padBright[2] = {rgb(255, 120, 160), rgb(80, 170, 255)};
  uint16_t padDull[2] = {rgb(120, 50, 90), rgb(40, 70, 130)};
  uint16_t padLitInk = TFT_WHITE, buttonInk = rgb(200, 190, 230), promptInk = TFT_WHITE;
  uint16_t timerInk = GOLDEN, warningInk = TFT_RED;
};

// Watch an A/B sequence, then copy it. Each round adds a step and speeds up the display.
class Memory : public Game {
public:
  explicit Memory(const MemorySkin &skin) : Game(skin.text), skin(skin) {}
  void start() override;
  bool update(const Input &in, float dt) override;
  void draw(M5Canvas &c) override;
  int stars() const override { return score / 2; }

private:
  const MemorySkin &skin;
  uint8_t steps[64];
  int length = 0, pos = 0;
  MemoryPhase phase = MemoryPhase::SHOW;
  float timer = 0, wait = 0;
  int lit = -1;  // -1 none, 0 A, 1 B
  void next();
  void flash(int step);
};

}  // namespace games
