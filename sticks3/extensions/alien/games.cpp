#include "games.h"

#include "creature.h"
#include "engine/scene.h"
#include "games/catch.h"
#include "games/sing_back.h"

namespace {
constexpr int FLIGHT_SECONDS = 40;

void driftSky(M5Canvas &c) {
  drawSky(c);
  c.drawArc(17, 145, 83, 82, 249, 352, DASH);
  c.drawArc(17, 145, 95, 94, 247, 347, DASH);
  drawPlanet(c, 23, 142, 13, 2);
}

void fuelCell(M5Canvas &c, float x, float y, bool bonus, uint8_t) {
  if (y < 27) return;  // keep the template's score and hearts clear of new drops
  uint16_t color = bonus ? PEACH : MINT;
  c.fillRoundRect(x - 6, y - 7, 13, 15, 3, color);
  c.fillRoundRect(x - 4, y - 5, 9, 11, 2, DEEP);
  drawFuel(c, x, y, color);
  if (bonus) drawStar(c, x + 9, y - 6, 4, PEACH);
}

void rock(M5Canvas &c, float x, float y) {
  if (y < 27) return;
  constexpr uint16_t STONE = rgb(196, 111, 132), SHADE = rgb(110, 61, 95);
  c.fillTriangle(x - 8, y - 2, x - 1, y - 10, x + 8, y - 4, STONE);
  c.fillTriangle(x - 8, y - 2, x + 8, y - 4, x + 5, y + 7, STONE);
  c.fillTriangle(x - 8, y - 2, x + 5, y + 7, x - 5, y + 6, STONE);
  c.fillCircle(x - 2, y - 3, 3, SHADE);
  c.fillCircle(x + 4, y, 2, SHADE);
}

const games::CatchSkin DRIFT = {
  {T("Asteroid Drift"), T("Tilt for fuel cells"), T("Dodge the rocks!")},
  driftSky, fuelCell, rock,
  [](M5Canvas &c, float x, float hurt, float reward) {
    drawShip(c, x, 194, 24, hurt > 0 ? LOW_FUEL : HAPPY, PLAIN, reward > 0);
  },
  MILK, COSMIC_ROSE, DASH, FLIGHT_SECONDS,
};

struct Drift : games::Catch {
  Drift() : Catch(DRIFT) {}
  void draw(M5Canvas &c) override {
    Catch::draw(c);
    // Paint the flight timer after the template's drops, not behind them in its background.
    c.drawFastHLine(0, 216, W, DASH);
    c.fillRect(0, 217, W, 23, DEEP);
    c.setFont(font::body());
    c.setTextColor(MILK);
    {
      font::Box box(0, 217, W - 36, H);
      c.setTextDatum(middle_left);
      c.drawString(tr(text.title), 6, 228);
    }
    // The same clock that ends the round, so the flight is over when this shows 0s.
    char timer[16];
    snprintf(timer, sizeof timer, tr("%ds"), (int)ceilf(max(0.0f, secondsLeft())));
    font::Box box(W - 36, 217, W, H);
    c.setTextDatum(middle_right);
    c.drawString(timer, W - 7, 228);
  }
} drift;

void radioSky(M5Canvas &c) {
  drawSky(c);
  c.fillEllipse(W / 2, H + 15, 98, 55, rgb(46, 42, 88));
  c.drawFastHLine(14, 173, W - 28, DASH);
  c.drawFastHLine(14, 172, 8, DUST);
  c.drawFastHLine(W - 22, 172, 8, DUST);
}

void radioPlayer(M5Canvas &c, games::SingPhase phase, bool hearing) {
  using games::SingPhase;
  Mood mood = phase == SingPhase::WRONG ? LOW_FUEL : phase == SingPhase::LISTEN || hearing ? HUNGRY : HAPPY;
  c.fillEllipse(W / 2, 230, 39, 5, DEEP);
  drawShip(c, W / 2, 218, 31, mood);
  uint16_t wave = phase == SingPhase::LISTEN || hearing ? MINT : DASH;
  for (int r = 6; r <= 14; r += 4) c.drawArc(28, 198, r, r, 225, 318, wave);
  c.fillCircle(28, 198, 2, wave);
}

const games::SingBackSkin SIGNAL = {
  {T("Signal Home"), T("Hum the note back"), T("Any octave counts")},
  T("Incoming..."), T("Send it back!"), T("Signal sent!"), T("Signal lost!"),
  T("Hum now!"), T("Hold that hum!"), T("Hum higher"), T("Hum lower"), T("B: hear it again"),
  radioSky, radioPlayer,
  MILK, MINT, PEACH, COSMIC_ROSE, DASH, DASH,
};
games::SingBack signalGame(SIGNAL);
}  // namespace

games::Game &asteroidDrift = drift;
games::Game &signalHome = signalGame;
