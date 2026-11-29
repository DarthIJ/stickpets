#pragma once

#include "../engine/ui.h"
#include "game.h"

namespace games {

struct ShakeMeterSkin {
  GameText text;
  void (*drawBackground)(M5Canvas &c);
  void (*drawMeter)(M5Canvas &c, int score, float pop, bool blocked);
  void (*drawPlayer)(M5Canvas &c, int score, float pop);
  uint16_t ink = INK;
};

// Shake to build a score over eight seconds, pausing when blocked.
class ShakeMeter : public Game {
public:
  explicit ShakeMeter(const ShakeMeterSkin &skin) : Game(skin.text), skin(skin) {}
  void start() override;
  bool update(const Input &in, float dt) override;
  void draw(M5Canvas &c) override;
  int stars() const override { return score / 10; }

private:
  const ShakeMeterSkin &skin;
  float left = 0, pop = 0, blockIn = 0, blockFor = 0;
  bool blocked() const { return blockFor > 0; }
};

}  // namespace games
