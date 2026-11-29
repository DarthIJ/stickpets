#pragma once

#include <M5Unified.h>

#include "../stickpets/language.h"

namespace games {

struct Input {
  bool a, b;       // clicked this frame
  bool shake;      // one shake (a jolt), counted once
  float tilt;      // sideways tilt, -1 (left) .. 1 (right)
};

struct GameText {
  const char *title;
  const char *help;
  const char *controls = T("Hold A+B to stop");
};

struct Game {
  explicit Game(const GameText &text) : text(text) {}

  const GameText text;
  int score = 0;
  bool heard = false;  // singing counts as input, so the stick stays awake
  bool noMic = false;  // set when the round ended because the microphone failed: no result, no stars
  virtual void start() = 0;
  virtual bool update(const Input &in, float dt) = 0;  // false when the game is over
  virtual void draw(M5Canvas &c) = 0;
  virtual int stars() const = 0;
  virtual void stop() {}  // give back what the game took (the microphone)
  virtual ~Game() = default;
};

}  // namespace games
