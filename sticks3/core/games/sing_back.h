#pragma once

#include "../engine/ui.h"
#include "game.h"

namespace games {

enum class SingPhase { LISTEN, SING, RIGHT, WRONG };

struct SingBackSkin {
  GameText text;
  const char *listen, *yourTurn, *right, *wrong;
  const char *sing, *hold, *higher, *lower, *replay;
  void (*drawBackground)(M5Canvas &c);
  void (*drawPlayer)(M5Canvas &c, SingPhase phase, bool hearing);
  uint16_t ink = TFT_WHITE, correctInk = LEAF, accent = GOLDEN;
  uint16_t fullHeart = rgb(240, 60, 90), emptyHeart = rgb(110, 100, 140);
  uint16_t staff = rgb(110, 100, 150), pendingNote = rgb(200, 195, 225);
  uint16_t meter = rgb(70, 60, 100), closeZone = rgb(60, 150, 80), needle = TFT_WHITE;
  uint16_t timerInk = rgb(120, 110, 160), warningInk = TFT_RED, hintInk = rgb(170, 160, 200);
};

// Listen, then sing back each note. Any octave counts; three misses and it's over.
class SingBack : public Game {
public:
  explicit SingBack(const SingBackSkin &skin) : Game(skin.text), skin(skin) {}
  void start() override;
  bool update(const Input &in, float dt) override;
  void draw(M5Canvas &c) override;
  int stars() const override { return score; }
  void stop() override;

private:
  const SingBackSkin &skin;
  static constexpr uint16_t SCALE[] = {523, 587, 659, 698, 784, 880};  // C5 through A5
  static constexpr int STEPS = 6, MAX_NOTES = 8;
  uint8_t tune[MAX_NOTES];
  int length = 0, at = 0, lives = 3, playing = 0;
  SingPhase phase = SingPhase::LISTEN;
  float timer = 0, held = 0, off = 0;
  bool hearing = false;
  float tolerance() const;
  void nextRound();
  void listen();
};

}  // namespace games
