#include "shake_meter.h"

#include "../sound.h"

extern Sound sound;

namespace games {

void ShakeMeter::start() {
  score = 0, left = 8, pop = 0, blockIn = 1.5f + random(100) / 100.0f, blockFor = 0;
}

bool ShakeMeter::update(const Input &in, float dt) {
  left -= dt;
  pop = max(0.0f, pop - dt * 4);
  if (blockFor > 0) blockFor -= dt;
  else if ((blockIn -= dt) <= 0) blockFor = 0.6f + random(60) / 100.0f, blockIn = 0.8f + random(150) / 100.0f, M5.Speaker.tone(220, 120);
  if (in.shake && blocked()) {
    score = max(0, score - 2);
    sound.play(jingle::bump);
  } else if (in.shake) {
    score++;
    pop = 1;
    static const uint16_t notes[] = {523, 587, 659, 698, 784, 880, 988, 1046};
    M5.Speaker.tone(notes[score % 8], 40);
  }
  return left > 0;
}

void ShakeMeter::draw(M5Canvas &c) {
  skin.drawBackground(c);
  skin.drawMeter(c, score, pop, blocked());
  skin.drawPlayer(c, score, pop);
  c.setFont(font::big());
  c.setTextDatum(top_center);
  c.setTextColor(skin.ink);
  c.drawString(String(score), W / 2, 6);
  c.setFont(font::title());
  c.drawString(String((int)ceilf(max(0.0f, left))) + "s", W - 18, 8);
}

}  // namespace games
