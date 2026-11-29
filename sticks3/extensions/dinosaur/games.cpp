#include "games.h"

#include "creature.h"
#include "games/catch.h"
#include "voice.h"

namespace dinosaur {
namespace {
constexpr const char *STOP = T("Hold B to stop");
constexpr uint16_t CINDER = rgb(110, 64, 96), OBSIDIAN = rgb(59, 41, 69);
constexpr uint16_t EVENING = rgb(51, 47, 82), ECHO = rgb(129, 116, 178);

void ashfall(M5Canvas &c) {
  c.fillScreen(OBSIDIAN);
  c.fillCircle(98, 80, 24, rgb(139, 84, 104));
  c.fillTriangle(0, 194, 50, 89, 107, 194, CINDER);
  c.fillTriangle(44, 195, 112, 111, 134, 195, rgb(91, 57, 89));
  c.fillTriangle(40, 111, 50, 89, 67, 120, rgb(203, 103, 112));
  c.fillTriangle(44, 111, 57, 107, 50, 130, rgb(162, 87, 108));
  c.fillTriangle(0, 207, 27, 160, 82, 207, rgb(79, 49, 75));
  c.fillRect(0, 185, W, 31, rgb(66, 44, 66));
  c.drawFastHLine(0, 209, W, CINDER);
  for (int i = 0; i < 6; ++i) c.drawFastHLine(3 + i * 23, 200 + (i * 3 % 7), 8, CINDER);
  for (int i = 0; i < 8; ++i) c.fillCircle(9 + i * 17, 48 + (i * 11 % 102), 1, CINDER);
  c.fillRect(0, 0, W, 30, BASALT);
}

const games::CatchSkin DASH_SKIN = {
  {T("Volcano Dash"), T("Tilt for eggs!"), STOP},
  ashfall,
  [](M5Canvas &c, float x, float y, bool bonus, uint8_t) {
    if (y < 40) return;  // keep new drops out of the score strip
    egg(c, x, y, bonus ? 0.32f : 0.25f, 0, bonus);
    if (bonus) drawStar(c, x + 9, y - 6, 4, WHEAT);
  },
  [](M5Canvas &c, float x, float y) {
    if (y < 40) return;
    c.fillTriangle(x - 9, y + 1, x - 4, y - 8, x + 6, y - 6, SALMON);
    c.fillTriangle(x - 9, y + 1, x + 6, y - 6, x + 8, y + 5, SALMON);
    c.fillTriangle(x - 9, y + 1, x + 8, y + 5, x - 4, y + 8, CINDER);
    c.fillTriangle(x - 8, y + 1, x - 3, y - 6, x + 6, y - 5, WHEAT);
    c.fillCircle(x + 2, y, 2, CINDER);
  },
  [](M5Canvas &c, float x, float hurt, float reward) {
    // Catch tests drops at y = 172–205, so the mouth sits inside that band.
    drawDino(c, x, 210 - (reward > 0 ? 3 : 0), 0.48f, PLAIN, hurt > 0 ? RESTLESS : reward > 0 ? ROARING : HAPPY);
    if (reward > 0) drawStar(c, x, 165, 6, WHEAT);
  },
  PARCHMENT, SALMON, THISTLE, 18,
};

class VolcanoDash : public games::Catch {
public:
  VolcanoDash() : Catch(DASH_SKIN) {}
  void draw(M5Canvas &c) override {
    Catch::draw(c);
    {
      font::Box box(30, 0, W - 49, 30);
      label(c, T("Eggs"), 55, 14, PARCHMENT);
    }
    c.fillRect(0, 215, W, 25, BASALT);
    c.drawFastHLine(0, 215, W, CINDER);
    {
      font::Box box(0, 216, 100, H);
      label(c, text.title, 49, 227, PARCHMENT);
    }
    c.fillRoundRect(100, 219, 29, 17, 6, THISTLE);
    char time[8];
    snprintf(time, sizeof time, tr("%ds"), (int)ceilf(secondsLeft()));
    font::Box box(100, 219, 129, 236);
    label(c, time, 115, 227, WHEAT);
  }
  int stars() const override { return (score + 2) / 3; }
} dash;

class DinoRoar : public games::Game {
public:
  DinoRoar() : Game({T("Dino Roar"), T("Soft roar or tap A"), STOP}) {}
  void start() override {
    score = 0, heard = false, ready = true, echoFor = 0, left = SECONDS;
    listening = voice::start();
#ifdef SIM
    sim::listeningFor(440);  // T and `hum right` make an audible window in the simulator
#endif
  }
  void stop() override {
#ifdef SIM
    sim::listeningFor(0);
#endif
    voice::stop();
    listening = false;
  }
  bool update(const games::Input &in, float dt) override {
    echoFor = max(0.0f, echoFor - dt);
    if (score == ECHOES) return echoFor > 0;
    left -= dt;
    if (left <= 0) return false;
    if (listening) {
      voice::update();
      if (voice::failed) stop();  // A remains playable and still goes to a normal result
    }
    int level = listening ? voice::level : 0;
    if (level < QUIET_RMS) ready = true;
    bool roared = ready && level >= ROAR_RMS;
    if (echoFor <= 0 && (in.a || roared)) {
      ++score;
      echoFor = 0.65f;
      ready = false;  // a held sound can't score again until there has been a quiet gap
      heard = roared;  // only a sound counts as microphone input; the engine already sees A
    }
    return true;
  }
  void draw(M5Canvas &c) override {
    c.fillScreen(EVENING);
    c.fillEllipse(71, 136, 59, 106, rgb(62, 57, 98));
    c.fillTriangle(4, 0, 21, 0, 13, 114, BASALT);
    c.fillTriangle(109, 0, 132, 0, 121, 109, BASALT);
    c.fillEllipse(66, 185, 66, 19, THISTLE);
    c.fillRect(0, 0, W, 30, BASALT);
    {
      font::Box box(0, 0, W, 30);
      label(c, text.title, W / 2, 15, PARCHMENT, true);
    }

    label(c, T("Wake the echoes!"), W / 2, 46, PERIWINKLE);
    for (int i = 0; i < ECHOES; ++i) {
      const int x = 23 + 22 * i;
      c.fillCircle(x, 70, 8, score > i ? WHEAT : BASALT);
      drawStar(c, x, 70, 5, score > i ? BASALT : ECHO);
    }
    const char *prompt = score == ECHOES ? T("Cave chorus!") : echoFor > 0 ? T("Nice roar!") :
                         !listening ? T("Tap to roar!") : ready ? T("Your turn!") : T("Take a breath");
    label(c, prompt, W / 2, 98, PARCHMENT, true);
    drawDino(c, 51, 182, 0.86f, PLAIN, echoFor > 0 ? ROARING : HAPPY);
    if (echoFor > 0) {
      for (int i = 0; i < 3; ++i) {
        int r = 11 + i * 6;
        c.drawArc(83, 148, r, r - 2, 310, 360, i == 1 ? SALMON : WHEAT);
        c.drawArc(83, 148, r, r - 2, 0, 34, i == 1 ? SALMON : WHEAT);
      }
      drawStar(c, 115, 127, 5, WHEAT);
    }
    c.fillRoundRect(12, 196, W - 24, 5, 2, BASALT);
    int width = (int)((W - 24) * max(0.0f, left) / SECONDS);
    if (width) c.fillRoundRect(12, 196, width, 5, 2, PERIWINKLE);
    c.fillRect(0, 209, W, 31, BASALT);
    font::Box box(0, 209, W, H);
    label(c, listening ? text.help : T("A: roar"), W / 2, 217, PARCHMENT);
    label(c, STOP, W / 2, 232, PERIWINKLE);
  }
  int stars() const override { return (score + 1) / 2; }

private:
  static constexpr int ECHOES = 5, SECONDS = 12;
  static constexpr int QUIET_RMS = 450, ROAR_RMS = 850;  // use loudness, not pitch
  bool listening = false, ready = true;
  float echoFor = 0, left = 0;
} roar;
}  // namespace

games::Game &dinoRoar = roar;
games::Game &volcanoDash = dash;
}  // namespace dinosaur
