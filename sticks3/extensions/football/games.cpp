#include "games.h"

#include "creature.h"
#include "engine/engine.h"

namespace football {
namespace {
constexpr int ATTEMPTS = 5;
constexpr uint16_t SAVE_RED = rgb(255, 153, 153), GLOVE = rgb(172, 137, 237);

void header(M5Canvas &c, const char *title, int score) {
  c.fillRect(0, 0, W, 30, NAVY);
  title = tr(title);
  font::fit(c, title, 90, {font::title(), font::body()});
  c.setTextDatum(middle_left);
  c.setTextColor(CHALK);
  {
    font::Box box(9, 0, 105, 30);
    c.drawString(title, 9, 14);
  }
  c.fillRoundRect(105, 5, 23, 20, 5, LIME);
  font::Box box(105, 5, 128, 25);
  centered(c, String(score).c_str(), 116, 15, DARK);
}

int starsFor(int score) { return score == ATTEMPTS ? 3 : score >= 3 ? 2 : score >= 1 ? 1 : 0; }

struct Penalty : games::Game {
  Penalty() : Game({T("Penalty"), T("Tilt to aim"), T("Shake: power  A: kick")}) {}
  void start() override {
    score = shots = power = 0;
    elapsed = phase = 0;
    aim = target = W / 2;
    justScored = false;
  }
  int stars() const override { return starsFor(score); }

  bool update(const games::Input &in, float dt) override {
    elapsed += dt;
    if (phase > 0) {
      phase += dt;
      if (phase >= flight && !judged) {
        judged = true;
        justScored = fabsf(target - keeperX()) > 15 - power * 2;
        if (justScored) ++score;
        sound.play(justScored ? jingle::star : jingle::bump);
      }
      if (phase >= flight + 0.65f) {
        phase = 0;
        power = 0;
      }
    } else if (shots < ATTEMPTS && elapsed < LIMIT) {
      if (!in.shake) aim += (W / 2 + in.tilt * 44 - aim) * min(1.0f, dt * 10);
      if (in.shake) {
        power = min(power + 1, 4);
        sound.play(jingle::chirp);
      }
      if (in.a) {
        target = aim;
        flight = 0.62f - power * 0.09f;
        judged = false;
        ++shots;
        phase = dt;
        sound.play(jingle::jump);
      }
    }
    return phase > 0 || (shots < ATTEMPTS && elapsed < LIMIT);
  }

  void draw(M5Canvas &c) override {
    c.fillScreen(TURF);
    c.fillRect(0, 30, W, 28, rgb(132, 199, 211));
    c.fillRect(0, 102, W, 27, STRIPE);
    c.fillRect(0, 153, W, 30, STRIPE);
    c.drawLine(10, 101, 0, 166, PITCH_LINE);
    c.drawLine(W - 11, 101, W - 1, 166, PITCH_LINE);
    c.drawFastHLine(1, 166, W - 2, PITCH_LINE);
    c.fillRect(11, 52, 113, 54, rgb(39, 85, 87));
    for (int x = 17; x < 123; x += 9) c.drawFastVLine(x, 53, 53, rgb(72, 123, 122));
    for (int y = 61; y < 106; y += 8) c.drawFastHLine(12, y, 111, rgb(72, 123, 122));
    c.fillRect(10, 50, 115, 3, CHALK);
    c.fillRect(10, 50, 3, 57, CHALK);
    c.fillRect(122, 50, 3, 57, CHALK);

    int keeper = keeperX();
    c.fillRoundRect(keeper - 13, 80, 26, 8, 3, GLOVE);
    c.fillRoundRect(keeper - 8, 77, 16, 17, 4, GLOVE);
    c.fillCircle(keeper, 74, 7, DARK);
    c.fillCircle(keeper, 74, 5, CREAM);
    c.drawPixel(keeper - 2, 73, DARK);
    c.drawPixel(keeper + 2, 73, DARK);
    c.fillEllipse(W / 2, 188, 15, 4, rgb(34, 108, 88));

    if (phase == 0) {
      int x = aim;
      c.drawCircle(x, 81, 9, LIME);
      c.drawFastHLine(x - 12, 81, 6, LIME);
      c.drawFastHLine(x + 6, 81, 6, LIME);
      c.drawFastVLine(x, 69, 6, LIME);
      c.drawFastVLine(x, 87, 6, LIME);
      drawBall(c, W / 2, 178, 11);
    } else {
      float t = min(1.0f, phase / flight);
      drawBall(c, W / 2 + (target - W / 2) * t, 178 - 97 * t, 11 - 6 * t);
      if (judged) {
        c.fillRoundRect(39, 123, 57, 22, 6, NAVY);
        font::Box box(39, 123, 96, 145);
        centered(c, justScored ? T("GOAL!") : T("Saved!"), W / 2, 134, justScored ? LIME : SAVE_RED);
      }
    }

    header(c, text.title, score);
    char label[32];
    snprintf(label, sizeof label, tr("Kicks left: %d"), ATTEMPTS - shots);
    centered(c, label, W / 2, 40, DARK);
    c.fillRect(0, 199, W, H - 199, NAVY);
    {
      font::Box box(0, 199, 56, 219);
      centered(c, T("POWER"), 29, 209, MIST);
    }
    for (int i = 0; i < 4; i++) c.fillRoundRect(56 + i * 10, 205, 7, 8, 2, i < power ? LIME : PANEL_BLUE);
    {
      font::Box box(94, 199, W, 219);
      c.setFont(font::small());
      c.setTextDatum(middle_right);
      c.setTextColor(CHALK);
      snprintf(label, sizeof label, tr("%ds"), max(0, (int)ceilf(LIMIT - elapsed)));
      c.drawString(label, 129, 209);
    }
    font::Box box(0, 219, W, H);
    centered(c, text.controls, W / 2, 227);
  }

private:
  static constexpr float LIMIT = 22;
  int shots = 0, power = 0;
  float elapsed = 0, phase = 0, flight = 0, aim = 0, target = 0;
  bool judged = false, justScored = false;
  float keeperX() const { return W / 2 + 37 * sinf(elapsed * 1.7f); }
} penaltyRound;

struct Keepy : games::Game {
  Keepy() : Game({T("Keepy-uppy"), T("Meet the ball!"), T("Tilt to move")}) {}
  void start() override {
    score = attempt = 0;
    x = from = W / 2;
    time = 0;
    dropping = true;
  }
  int stars() const override { return starsFor(score); }

  bool update(const games::Input &in, float dt) override {
    x += (W / 2 + in.tilt * 43 - x) * min(1.0f, dt * 9);
    time += dt;
    if (time < PERIOD) return true;
    bool hit = fabsf(x - LANDING[attempt]) <= 15;
    if (hit) ++score;
    sound.play(hit ? jingle::jump : jingle::bump);
    from = LANDING[attempt];
    dropping = !hit;
    time -= PERIOD;
    return ++attempt < ATTEMPTS;
  }

  void draw(M5Canvas &c) override {
    // The outgoing game can draw one more time after the last bounce.
    int i = min(attempt, ATTEMPTS - 1), target = LANDING[i];
    float t = time / PERIOD;
    drawPracticePitch(c);
    c.drawEllipse(target, 189, 14, 5, CHALK);
    c.fillTriangle(target - 4, 195, target + 4, 195, target, 200, LIME);
    int lift = !dropping && t < 0.20f ? (int)(5 * sinf(t * PI / 0.20f)) : 0;
    drawFox(c, x, 182 - lift, 0.53f, READY);
    drawBall(c, from + (target - from) * t, dropping ? 52 + 90 * t * t : 142 - 85 * 4 * t * (1 - t), 8);

    header(c, text.title, score);
    c.fillRect(0, 204, W, H - 204, NAVY);
    for (int n = 0; n < ATTEMPTS; n++) {
      int px = W / 2 + 11 * (n - 2);
      if (n == i) c.fillCircle(px, 213, 3, LIME);
      else c.drawCircle(px, 213, 2, n < i ? MIST : PANEL_BLUE);
    }
    font::Box box(0, 217, W, H);
    centered(c, text.controls, W / 2, 229);
  }

private:
  static constexpr float PERIOD = 2.0f;
  static constexpr int LANDING[ATTEMPTS] = {W / 2, 34, 100, 49, 83};
  int attempt = 0;
  float x = 0, from = 0, time = 0;
  bool dropping = true;
} keepyRound;
}  // namespace

games::Game &penalty = penaltyRound;
games::Game &keepy = keepyRound;
}  // namespace football
