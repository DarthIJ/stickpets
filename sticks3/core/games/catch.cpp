#include "catch.h"

#include "../sound.h"

extern Sound sound;

namespace games {

void Catch::start() {
  score = 0, lives = 3, x = W / 2, spawnIn = 0.5f, hurt = reward = 0;
  left = skin.seconds;
  for (auto &t : things) t.live = false;
}

bool Catch::update(const Input &in, float dt) {
  x = constrain(x + in.tilt * 260 * dt, 24, W - 24);
  hurt = max(0.0f, hurt - dt), reward = max(0.0f, reward - dt);
  // Faster and busier as the score grows, with more hazards, some of them swinging sideways.
  float level = 1 + score / 10.0f;
  spawnIn -= dt;
  if (spawnIn <= 0) {
    spawnIn = max(0.22f, 0.9f - score * 0.025f);
    for (auto &t : things)
      if (!t.live) {
        int r = random(100);
        // The same variant picks a look for a good object and offsets a hazard's swing.
        t = {(float)random(12, W - 12), 8.0f, (80 + random(50)) * level, r < 6 ? BONUS : r < 35 + min(score, 35) ? HAZARD : GOOD,
             (uint8_t)random(6), true};
        break;
      }
  }
  for (auto &t : things) {
    if (!t.live) continue;
    t.y += t.speed * dt;
    if (t.kind == HAZARD && score >= 10) t.x = constrain(t.x + sinf(t.y / 18 + t.variant) * 70 * dt, 10, W - 10);
    if (t.y > 172 && t.y < 205 && fabsf(t.x - x) < 20) {
      t.live = false;
      if (t.kind == HAZARD) {
        lives--, hurt = 0.6f;
        sound.play(jingle::bump);
      } else {
        score += t.kind == BONUS ? 3 : 1, reward = 0.3f;
        sound.play(t.kind == BONUS ? jingle::star : jingle::click);
      }
    }
    if (t.y > H) t.live = false;
  }
  if (skin.seconds > 0) left -= dt;
  return lives > 0 && (skin.seconds <= 0 || left > 0);
}

void Catch::draw(M5Canvas &c) {
  skin.drawBackground(c);
  for (auto &t : things) {
    if (!t.live) continue;
    if (t.kind == HAZARD) skin.drawBad(c, t.x, t.y);
    else skin.drawGood(c, t.x, t.y, t.kind == BONUS, t.variant);
  }
  if (hurt <= 0 || (int)(hurt * 10) % 2) skin.drawPlayer(c, x, hurt, reward);
  c.setFont(font::big());
  c.setTextDatum(top_left);
  c.setTextColor(skin.ink);
  c.drawString(String(score), 6, 4);
  for (int i = 0; i < 3; i++) drawHeart(c, W - 12 - i * 15, 12, 1, i < lives ? skin.fullHeart : skin.emptyHeart);
}

}  // namespace games
