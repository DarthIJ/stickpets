#include "games.h"

#include "creature.h"
#include "games/catch.h"
#include "voice.h"

namespace dragon {
namespace {
constexpr const char *STOP = T("Hold B to stop");
constexpr uint16_t SKY = rgb(29, 48, 87), CLOUD = rgb(125, 131, 172);

void drawSky(M5Canvas &c) {
  c.fillScreen(SKY);
  c.fillRect(0, 84, W, 156, rgb(39, 62, 104));
  c.fillRect(0, 155, W, 85, rgb(54, 81, 122));
  c.fillCircle(99, 55, 19, rgb(240, 218, 177));
  c.fillCircle(106, 50, 16, SKY);
  c.fillCircle(26, 77, 1, MIST);
  c.fillCircle(55, 108, 1, MIST);
  c.fillCircle(100, 118, 1, MIST);
  c.fillTriangle(0, 222, 23, 157, 57, 222, ROCK);
  c.fillTriangle(18, 222, 67, 179, 99, 222, SLATE);
  c.fillTriangle(72, 222, 113, 160, 134, 204, ROCK);
  c.fillRect(0, 0, W, 26, NIGHT);
}

const games::CatchSkin SKY_SKIN = {
  {T("Sky Dodge"), T("Catch gems!"), STOP},
  drawSky,
  [](M5Canvas &c, float x, float y, bool bonus, uint8_t) {
    if (y >= 35) gem(c, x, y, bonus ? 8 : 5, bonus ? CREAM : rgb(113, 234, 210));
  },
  [](M5Canvas &c, float x, float y) {
    if (y < 35) return;  // leave the score and hearts clear of falling objects
    c.fillEllipse(x, y + 1, 10, 5, CLOUD);
    c.fillCircle(x - 3, y - 3, 4, CLOUD);
    c.fillCircle(x + 3, y - 3, 5, CLOUD);
    c.fillTriangle(x + 2, y, x - 4, y + 7, x + 1, y + 6, EMBER);
    c.fillTriangle(x - 1, y + 5, x + 4, y + 5, x - 2, y + 11, EMBER);
  },
  [](M5Canvas &c, float x, float hurt, float reward) {
    creature(c, x, 213, 0.42f, PLAIN, hurt > 0 ? COLD : CHEERY);
    if (reward > 0) gem(c, x, 170, 3, GOLDEN);
  },
  CREAM, rgb(255, 140, 171), SLATE,
};

// Keep the timer here rather than CatchSkin::seconds: this one skips collisions on the frame the time runs out.
class SkyDodge : public games::Catch {
public:
  SkyDodge() : Catch(SKY_SKIN) {}
  void start() override { Catch::start(); left = 20; }
  bool update(const games::Input &in, float dt) override {
    left -= dt;
    return left > 0 && Catch::update(in, dt);
  }
  void draw(M5Canvas &c) override {
    Catch::draw(c);
    {
      font::Box box(21, 0, W - 49, 26);
      label(c, T("Gems"), 47, 13, MIST);
    }
    c.fillRect(0, 218, W, 22, NIGHT);
    {
      font::Box box(0, 218, 84, H);
      label(c, T("Tilt to fly"), 34, 229, MIST);
    }
    char time[12];
    snprintf(time, sizeof time, tr("%ds"), max(0, (int)ceilf(left)));
    font::Box box(84, 218, W, H);
    label(c, time, 111, 229, CREAM, true);
  }
  int stars() const override { return score / 3; }
private:
  float left = 0;
} sky;

class FlameBreath : public games::Game {
public:
  FlameBreath() : Game({T("Flame Breath"), T("Light lanterns!"), STOP}) {}
  void start() override {
    score = 0, heard = false, ready = true, glow = 0, left = 12;
    listening = voice::start();
#ifdef SIM
    sim::listeningFor(440);  // makes the T key simulate a puff too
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
    left -= dt;
    glow = max(0.0f, glow - dt);
    if (score == LANTERNS) return glow > 0;
    if (left <= 0) return false;
    if (listening) {
      voice::update();
      if (voice::failed) stop();  // A still works and earns a result, so never set noMic.
    }
    int level = listening ? voice::level : 0;
    if (level < SOFT) ready = true;
    bool puffed = ready && level >= PUFF;
    if (glow <= 0 && (in.a || puffed)) {
      ++score;
      glow = 0.45f;
      ready = false;  // one lantern per puff; more volume or a longer blow doesn't help
      heard = puffed;  // only a sound counts as microphone input; the engine already sees A
    }
    return true;
  }
  void draw(M5Canvas &c) override {
    c.fillScreen(NIGHT);
    c.fillRect(0, 0, W, 30, ROCK);
    {
      font::Box box(0, 0, W, 30);
      label(c, T("Flame Breath"), W / 2, 15, CREAM, true);
    }
    label(c, T("LANTERNS"), W / 2, 46, MIST);
    for (int i = 0; i < LANTERNS; ++i) {
      int x = 24 + 22 * i;
      bool lit = i < score;
      c.fillRoundRect(x - 7, 59, 15, 19, 3, lit ? rgb(110, 68, 71) : ROCK);
      c.drawRoundRect(x - 7, 59, 15, 19, 3, lit ? EMBER : SLATE);
      if (lit) flame(c, x, 70, 5, GOLDEN);
    }
    const char *prompt = score == LANTERNS ? T("All lit!") : !listening ? T("Tap A") :
                         glow > 0 ? T("Nice puff!") : ready ? T("Soft puff!") : T("Take a breath");
    label(c, prompt, W / 2, 98, CREAM, true);
    c.fillEllipse(68, 186, 62, 12, ROCK);
    creature(c, 49, 188, 0.77f, PLAIN, glow > 0 ? HUNGRY : CHEERY);
    if (glow > 0) {
      c.fillTriangle(39, 165, 83, 146, 82, 166, EMBER);
      c.fillEllipse(81, 156, 10, 10, EMBER);
      c.fillTriangle(78, 147, 105, 137, 89, 157, EMBER);
      c.fillTriangle(84, 156, 105, 153, 87, 164, EMBER);
      c.fillTriangle(45, 165, 92, 149, 81, 161, GOLDEN);
      gem(c, 110, 141, 3, GOLDEN);
      c.fillCircle(109, 157, 1, EMBER);
    }
    c.fillRoundRect(12, 202, W - 24, 5, 2, SLATE);
    int length = (int)((W - 24) * max(0.0f, left) / 12);
    if (length > 0) c.fillRoundRect(12, 202, length, 5, 2, EMBER);
    label(c, listening ? T("Blow  /  A: puff") : T("A: puff   B: hold"), W / 2, 225, MIST);
  }
  int stars() const override { return (score + 1) / 2; }
private:
  static constexpr int LANTERNS = 5;
  static constexpr int SOFT = 450, PUFF = 850;  // RMS, with a quiet gap below SOFT before the next puff
  bool listening = false, ready = true;
  float left = 0, glow = 0;
} flameGame;
}  // namespace

games::Game &flameBreath = flameGame;
games::Game &skyDodge = sky;

}  // namespace dragon
