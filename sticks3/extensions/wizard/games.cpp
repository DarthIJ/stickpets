#include "games.h"

#include "creature.h"
#include "games/shake_meter.h"
#include "games/spell_it.h"

namespace {
void stirBackground(M5Canvas &c) {
  c.fillScreen(ROOM);
  c.fillRect(0, 0, W, 33, NIGHT);
  c.drawFastHLine(0, 32, W, EDGE);
  drawSigil(c, 48, 16, 4, HONEY);
  c.fillRect(0, 188, W, H - 188, rgb(56, 41, 75));
  c.drawFastHLine(0, 188, W, EDGE);
  c.setFont(font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(MUTED);
  font::Box box(50, 189, W, H);
  c.drawString(tr("Potion Stir"), 92, 211);
}

void stirMeter(M5Canvas &c, int score, float pop, bool blocked) {
  constexpr uint16_t CORAL = rgb(255, 155, 158);
  uint16_t bright = blocked ? CORAL : MINT;
  c.fillRoundRect(8, 45, W - 16, 23, 7, NIGHT);
  c.drawRoundRect(8, 45, W - 16, 23, 7, bright);
  c.setFont(font::title());
  c.setTextDatum(middle_center);
  c.setTextColor(bright);
  {
    font::Box box(8, 45, W - 8, 68);
    c.drawString(blocked ? tr("WAIT!") : tr("SHAKE!"), W / 2, 57);
  }
  c.setFont(font::body());
  c.setTextColor(PAPER);
  c.drawString(blocked ? tr("Let it settle") : tr("Stir the potion"), W / 2, 82);

  c.fillEllipse(73, 187, 44, 9, NIGHT);
  c.fillCircle(44, 168, 8, NIGHT);
  c.fillCircle(100, 168, 8, NIGHT);
  c.fillEllipse(72, 150, 37, 34, NIGHT);
  c.fillEllipse(72, 150, 34, 31, rgb(88, 81, 119));
  c.fillEllipse(72, 131, 39, 13, NIGHT);
  c.fillEllipse(72, 129, 34, 9, bright);
  c.drawEllipse(71, 129, 25, 5, blocked ? rgb(174, 83, 127) : rgb(65, 167, 173));
  c.drawLine(85, 128, 101, 98, HONEY);
  c.drawLine(86, 128, 102, 98, HONEY);
  c.fillCircle(102, 98, 3, HONEY);
  for (int i = 0; i < 3; i++) {
    int yy = 121 - 5 * i - (int)(pop * (6 + i));
    c.drawCircle(57 + 8 * i, yy, (blocked ? 5 : 2) + i, bright);
  }
  for (int i = 0; i < 10; i++) {
    c.fillCircle(54 + 4 * i, 157, 1, i < score % 10 ? HONEY : EDGE);
  }
  drawSigil(c, 72, 169, 5, HONEY);
}

void stirPlayer(M5Canvas &c, int, float pop) {
  drawWizard(c, 26, 226 - (int)(pop * 3), 0.56f, DELIGHTED, static_cast<Form>(pet.form));
}

constexpr const char *WORDS[] = {
  T("SUN"), T("OWL"), T("DEW"), T("MOON"), T("STAR"), T("WAND"), T("DUST"), T("MIST"),
  T("GLOW"), T("RUNE"), T("COMET"), T("CHARM"), T("LUNAR"), T("SPARK"),
};
constexpr uint16_t PAGE = rgb(255, 238, 204), BOOK_INK = rgb(70, 45, 85);

void spellBackground(M5Canvas &c) {
  c.fillScreen(ROOM);
  c.fillRoundRect(2, 2, W - 4, H - 4, 12, rgb(121, 80, 105));
  c.fillRoundRect(4, 4, W - 8, H - 8, 11, PAGE);
  c.drawRoundRect(7, 7, W - 14, H - 14, 8, rgb(219, 183, 153));
  c.drawFastHLine(15, 54, W - 30, rgb(219, 183, 153));
  drawSigil(c, 14, 17, 4, BOOK_INK);
  drawSigil(c, 18, 40, 4, rgb(156, 112, 143));
  drawSigil(c, W - 18, 40, 4, rgb(156, 112, 143));
  c.setTextDatum(middle_center);
  c.setFont(font::title());
  c.setTextColor(BOOK_INK);
  font::Box box(23, 27, W - 23, 54);  // Between the two runes, above the rule.
  c.drawString(tr("Spell Cast"), W / 2, 40);
}

void spellPlayer(M5Canvas &c, games::SpellPhase phase) {
  Mood mood = phase == games::SpellPhase::RIGHT ? DELIGHTED : phase == games::SpellPhase::WRONG ? HUNGRY : HAPPY;
  drawWizard(c, 28, 222, 0.47f, mood, static_cast<Form>(pet.form));
  drawBook(c, 45, 211, LILAC);
}

const games::ShakeMeterSkin STIR_SKIN = {
  {T("Potion Stir"), T("Shake to stir"), T("Pause on WAIT!")}, stirBackground, stirMeter, stirPlayer, PAPER,
};
const games::SpellItSkin SPELL_SKIN = {
  {T("Spell Cast"), T("Learn the word"), T("B: next   A: pick")}, WORDS, sizeof WORDS / sizeof WORDS[0],
  T("Remember it!"), T("B: next   A: pick"), T("It glows!"), spellBackground, spellPlayer,
  BOOK_INK, rgb(38, 105, 80), rgb(159, 78, 84), rgb(142, 103, 123),
  rgb(244, 193, 124), PAPER, rgb(166, 132, 144), BOOK_INK, rgb(137, 89, 145), rgb(171, 41, 67),
  rgb(188, 56, 101), rgb(175, 151, 158),
};

class ApprenticeSpellIt : public games::SpellIt {
public:
  using SpellIt::SpellIt;
  bool update(const games::Input &in, float dt) override {
    return SpellIt::update(in, dt * 0.6f);  // Give new readers more time to look and pick.
  }
};

games::ShakeMeter stir(STIR_SKIN);
ApprenticeSpellIt spell(SPELL_SKIN);
}  // namespace

games::Game &potionStir = stir;
games::Game &spellCast = spell;
