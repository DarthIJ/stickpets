#include "games.h"

#include "creature.h"
#include "engine/scene.h"
#include "games/sing_back.h"

namespace popstar {
namespace {

void singBackground(M5Canvas &c) {
  drawStage(c);
  c.fillRect(0, 0, W, 43, NIGHT);
  c.drawFastHLine(7, 42, W - 14, BERRY);
}

void singPlayer(M5Canvas &c, games::SingPhase phase, bool hearing) {
  using games::SingPhase;
  drawBird(c, W / 2 - 4, 228, 66, phase == SingPhase::WRONG ? HOARSE : HAPPY,
           static_cast<Form>(pet.form), pet.outfit, phase == SingPhase::LISTEN || hearing);
  c.drawFastVLine(103, 202, 26, LILAC);
  c.fillEllipse(103, 228, 6, 2, LILAC);
  c.fillRoundRect(99, 191, 8, 15, 4, PLUM);
  c.fillCircle(103, 195, 4, MINT);
  glint(c, 24, 196, 3, GOLD);
}

const games::SingBackSkin SING_SKIN = {
  {T("Sing it back"), T("Hum four tunes"), T("Hold B: quit")},
  T("My turn!"), T("Your turn!"), T("Nice voice!"), T("Try again!"),
  T("Hum a note"), T("Hold it!"), T("A bit higher"), T("A bit lower"), T("B: hear it again"),
  singBackground, singPlayer,
  CREAM, MINT, GOLD, CORAL, rgb(112, 83, 131), LILAC, rgb(196, 164, 217),
  FLOOR, rgb(45, 118, 108), TFT_WHITE, LILAC, CORAL, CREAM,
};
// End after four phrases, leaving the last success screen up before banking the score.
class ShortSingBack : public games::SingBack {
 public:
  ShortSingBack() : SingBack(SING_SKIN) {}

  void start() override {
    heard = false;
    SingBack::start();
  }

  bool update(const games::Input &in, float dt) override {
    if (score >= GOAL) return victory.left() != 0;
    const bool playing = SingBack::update(in, dt);
    if (score >= GOAL) victory.start(1100);
    return playing;
  }

 private:
  static constexpr int GOAL = 4;
  Timed victory;
};
ShortSingBack singGame;

// One original eight-beat chart. This is about timing, not memorising a sequence.
constexpr uint8_t BEATS[] = {0, 1, 0, 0, 1, 0, 1, 1};
constexpr int BEAT_COUNT = sizeof BEATS / sizeof BEATS[0];
constexpr float FIRST_BEAT = 1.7f, BEAT_GAP = 0.95f, TAP_WINDOW = 0.28f, LEAD_IN = 1.45f;
constexpr uint16_t PAD_COLORS[] = {MINT, LILAC};
constexpr int LANES[] = {31, 103};
constexpr int HIT_LINE = 169;
float beatTime(int i) { return FIRST_BEAT + i * BEAT_GAP; }

void beatSymbol(M5Canvas &c, int x, int y, int lane, uint16_t ink) {
  if (!lane) c.fillCircle(x, y, 4, ink);
  else {
    c.fillTriangle(x, y - 5, x + 5, y, x, y + 5, ink);
    c.fillTriangle(x, y - 5, x - 5, y, x, y + 5, ink);
  }
}

class RhythmTap : public games::Game {
 public:
  RhythmTap() : Game({T("Rhythm Tap"), T("Tap at the line!"), T("A: left   B: right")}) {}

  void start() override {
    score = 0;
    next = 0;
    elapsed = feedbackUntil = 0;
  }

  bool update(const games::Input &in, float dt) override {
    elapsed += dt;
    if (next < BEAT_COUNT && elapsed > beatTime(next) + TAP_WINDOW) {
      ++next;
      feedback(T("Keep going!"), CREAM);
    }
    if ((in.a || in.b) && next < BEAT_COUNT) {
      int lane = BEATS[next];
      if (elapsed < beatTime(next) - TAP_WINDOW) {
        feedback(T("Wait for the line"), CREAM);
      } else if (lane ? in.b : in.a) {
        M5.Speaker.tone(lane ? 784 : 392, 90);
        ++score;
        ++next;
        feedback(T("On beat!"), MINT);
      } else {
        feedback(T("Other pad!"), GOLD);
      }
    }
    return elapsed < beatTime(BEAT_COUNT - 1) + 0.95f;
  }

  int stars() const override { return (score + 1) / 2; }

  void draw(M5Canvas &c) override {
    c.fillScreen(NIGHT);
    c.fillRoundRect(4, 4, W - 8, 25, 7, BERRY);
    c.setFont(font::title());
    c.setTextDatum(middle_center);
    c.setTextColor(CREAM);
    {
      font::Box box(4, 4, W - 4, 29);
      c.drawString(tr(text.title), W / 2, 16);
    }
    c.setFont(font::body());
    char label[32];
    snprintf(label, sizeof label, tr("%d / %d beats"), score, BEAT_COUNT);
    c.drawString(label, W / 2, 41);

    const bool inWindow = next < BEAT_COUNT && fabsf(beatTime(next) - elapsed) <= TAP_WINDOW;
    for (int lane = 0; lane < 2; ++lane) {
      int x = LANES[lane];
      c.fillRoundRect(x - 20, 55, 41, 130, 8, FLOOR);
      c.drawRoundRect(x - 20, 55, 41, 130, 8, rgb(102, 75, 137));
      c.drawFastVLine(x, 59, 101, rgb(112, 83, 131));
      c.fillRoundRect(x - 21, HIT_LINE - 6, 43, 13, 4, PLUM);
      c.drawFastHLine(x - 23, HIT_LINE, 47, PAD_COLORS[lane]);
      bool cue = inWindow && BEATS[next] == lane;
      c.fillRoundRect(x - 17, 189, 35, 22, 6, cue ? PAD_COLORS[lane] : FLOOR);
      c.drawRoundRect(x - 17, 189, 35, 22, 6, PAD_COLORS[lane]);
      c.setTextColor(cue ? NIGHT : CREAM);
      font::Box box(x - 17, 189, x + 18, 211);
      c.drawString(tr(lane ? "B" : "A"), x, 199);
    }
    drawBird(c, W / 2 + 1, 139, 43, HAPPY, static_cast<Form>(pet.form), pet.outfit);
    for (int i = next; i < BEAT_COUNT; ++i) {
      const float until = beatTime(i) - elapsed;
      if (until > LEAD_IN) break;
      int lane = BEATS[i], y = HIT_LINE - max(0.0f, until) * (HIT_LINE - 64) / LEAD_IN;
      int x = LANES[lane];
      c.fillRoundRect(x - 12, y - 7, 25, 15, 5, PAD_COLORS[lane]);
      beatSymbol(c, x, y, lane, NIGHT);
    }

    const bool hasFeedback = elapsed < feedbackUntil;
    const char *prompt = next < BEAT_COUNT ? T("Tap at the line") : T("That's a wrap!");
    if (inWindow) prompt = BEATS[next] ? T("Tap B!") : T("Tap A!");
    c.setTextColor(hasFeedback ? feedbackInk : CREAM);
    c.drawString(tr(hasFeedback ? line : prompt), W / 2, 224);
  }

 private:
  void feedback(const char *message, uint16_t color) {
    feedbackUntil = elapsed + 0.45f;
    line = message;
    feedbackInk = color;
  }

  int next = 0;
  float elapsed = 0, feedbackUntil = 0;
  const char *line = nullptr;
  uint16_t feedbackInk = CREAM;
};
RhythmTap rhythmGame;
}  // namespace

games::Game &sing = singGame, &rhythm = rhythmGame;

}  // namespace popstar
