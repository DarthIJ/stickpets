#pragma once

#include "../engine/ui.h"
#include "game.h"

namespace games {

struct CatchSkin {
  GameText text;
  void (*drawBackground)(M5Canvas &c);
  // variant is 0..5; use it for different looks or ignore it.
  void (*drawGood)(M5Canvas &c, float x, float y, bool bonus, uint8_t variant);
  void (*drawBad)(M5Canvas &c, float x, float y);
  // The player is centred on x. A falling thing counts as caught while its y is between 172 and 205 and it is within
  // 20 pixels of x, so draw the catcher (basket, hands, mouth) about there. hurt and reward are seconds left of the
  // reaction to the last hazard (0.6 at the start) and catch (0.3); both can be running at once. The game already
  // blinks the player while hurt: just draw a face for it.
  void (*drawPlayer)(M5Canvas &c, float x, float hurt, float reward);
  uint16_t ink = INK, fullHeart = rgb(240, 60, 90), emptyHeart = rgb(150, 150, 170);
  float seconds = 0;  // optional round limit in game time; 0 means no limit
};

// Tilt to catch falling objects. A bonus is worth three points; a hazard costs a life.
class Catch : public Game {
public:
  explicit Catch(const CatchSkin &skin) : Game(skin.text), skin(skin) {}
  void start() override;
  bool update(const Input &in, float dt) override;
  void draw(M5Canvas &c) override;
  int stars() const override { return score / 6; }
  float secondsLeft() const { return left; }  // with a skin's seconds limit, e.g. for a clock in drawBackground

private:
  const CatchSkin &skin;
  enum Kind : uint8_t { GOOD, BONUS, HAZARD };
  struct Thing {
    float x, y, speed;
    Kind kind;
    uint8_t variant;
    bool live;
  };
  Thing things[8];
  float x = W / 2, spawnIn = 0, hurt = 0, reward = 0, left = 0;
  int lives = 3;
};

}  // namespace games
