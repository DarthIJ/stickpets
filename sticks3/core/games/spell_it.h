#pragma once

#include "../engine/ui.h"
#include "game.h"

namespace games {

enum class SpellPhase { LOOK, SPELL, RIGHT, WRONG };

struct SpellItSkin {
  GameText text;
  const char *const *words;  // two or more distinct words in capitals, shorter ones first: T("MOON"), shown as tr()
  int wordCount;
  const char *remember, *pick, *wellDone;
  void (*drawBackground)(M5Canvas &c);
  void (*drawPlayer)(M5Canvas &c, SpellPhase phase);
  uint16_t ink = INK, correctInk = LEAF, accent = rgb(255, 140, 40), blank = rgb(150, 140, 160);
  uint16_t selectedCard = GOLDEN, card = TFT_WHITE, cardBorder = rgb(190, 180, 200);
  uint16_t hintInk = rgb(120, 110, 140), timerInk = GOLDEN, warningInk = TFT_RED;
  uint16_t fullHeart = rgb(240, 60, 90), emptyHeart = rgb(150, 150, 170);
};

// Memorize a word, then pick its letters in order with A and B. Three mistakes and it's over.
class SpellIt : public Game {
public:
  explicit SpellIt(const SpellItSkin &skin) : Game(skin.text), skin(skin) {}
  void start() override;
  bool update(const Input &in, float dt) override;
  void draw(M5Canvas &c) override;
  int stars() const override { return score; }

private:
  const SpellItSkin &skin;
  static constexpr int LONGEST = 16;
  const char *word = "";
  uint16_t letters[LONGEST];  // the word on the screen (its translation) by code point, so Ñ is one letter
  int length = 0, at = 0, lives = 3, option = 0;
  uint16_t options[4];
  float wait = 0, timer = 0;
  SpellPhase phase = SpellPhase::LOOK;
  void next();
  void offer();
  static uint16_t lookalike(uint16_t l);
};

}  // namespace games
