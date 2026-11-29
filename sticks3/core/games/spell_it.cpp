#include "spell_it.h"

#include "../sound.h"

extern Sound sound;

namespace games {
namespace {
// The stick's capital letters (its language pack's alphabet, A to Z in English), by code point.
struct Alphabet {
  uint16_t letters[40];
  int count = 0;
  Alphabet();
  bool has(uint16_t l) const {
    for (int i = 0; i < count; i++)
      if (letters[i] == l) return true;
    return false;
  }
};

// UTF-8 to code points (the fonts draw up to U+00FF): at most `room` of them.
int decode(const char *text, uint16_t *out, int room) {
  int n = 0;
  for (const unsigned char *s = (const unsigned char *)text; *s && n < room; s++) {
    if (*s < 0x80) out[n++] = *s;
    else if ((*s & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) out[n++] = (*s & 0x1F) << 6 | (s[1] & 0x3F), s++;
  }
  return n;
}

Alphabet::Alphabet() {
#ifdef STICKPETS_LANGUAGE
  count = decode(stickpets::ALPHABET, letters, 40);
#else
  for (int i = 0; i < 26; i++) letters[count++] = 'A' + i;
#endif
}

const Alphabet &alphabet() {
  static const Alphabet letters;
  return letters;
}

String letter(uint16_t l) {
  char text[3] = {(char)l, 0, 0};
  if (l >= 0x80) text[0] = (char)(0xC0 | l >> 6), text[1] = (char)(0x80 | (l & 0x3F));
  return String(text);
}
}  // namespace

void SpellIt::start() {
  score = 0, lives = 3;
  next();
}

// Words get longer as the score grows.
void SpellIt::next() {
  int pool = min(skin.wordCount, 10 + score * 3), from = min(max(0, skin.wordCount - 6), score * 2);
  const char *was = word;
  do word = skin.words[random(from, pool)];
  while (word == was);
  length = decode(tr(word), letters, LONGEST);
  at = 0, phase = SpellPhase::LOOK, timer = 0.6f + length * 0.18f;
  offer();
}

// Letters that are easy to mix up, so the wrong cards look right.
uint16_t SpellIt::lookalike(uint16_t l) {
  static const char *const groups[] = {"BDPR", "CGOQ", "EFT", "IJL", "MNW", "UVY", "KX", "HA", "SZ"};
  for (const char *g : groups)
    if (l < 0x80 && strchr(g, l)) return g[random(strlen(g))];
  return alphabet().letters[random(alphabet().count)];
}

// Four letters to choose from: the right one and three that look like it (or come from the word), in a random
// order. Time to pick gets shorter as the score grows. A lookalike outside the alphabet (K in Italian) is skipped.
void SpellIt::offer() {
  uint16_t right = letters[at];
  options[0] = right;
  for (int i = 1; i < 4; i++) {
    uint16_t l;
    bool taken;
    do {
      int how = random(3);
      l = how == 0 ? lookalike(right) : how == 1 ? letters[random(length)] : alphabet().letters[random(alphabet().count)];
      taken = l == right || (how == 0 && !alphabet().has(l));
      for (int j = 1; j < i; j++) taken |= options[j] == l;
    } while (taken);
    options[i] = l;
  }
  for (int i = 3; i > 0; i--) {
    int j = random(i + 1);
    uint16_t t = options[i];
    options[i] = options[j], options[j] = t;
  }
  option = 0;
  wait = max(2.5f, 5 - score * 0.25f);
}

bool SpellIt::update(const Input &in, float dt) {
  timer -= dt;
  if (phase == SpellPhase::LOOK) {
    if (timer <= 0 || in.a) phase = SpellPhase::SPELL;
  } else if (phase == SpellPhase::SPELL) {
    if ((wait -= dt) <= 0) {
      lives--, phase = SpellPhase::WRONG, timer = 1.0f;
      sound.play(jingle::nope);
      return true;
    }
    if (in.b) option = (option + 1) % 4, M5.Speaker.tone(660, 30);
    if (in.a) {
      if (options[option] == letters[at]) {
        M5.Speaker.tone(880 + at * 60, 80);
        if (++at == length) score++, phase = SpellPhase::RIGHT, timer = 1.2f, sound.play(jingle::star);
        else offer();
      } else {
        lives--, phase = SpellPhase::WRONG, timer = 1.0f;
        sound.play(jingle::nope);
      }
    }
  } else if (timer <= 0) {
    if (lives <= 0) return false;
    if (phase == SpellPhase::RIGHT) next();
    else phase = SpellPhase::SPELL, offer();
  }
  return true;
}

void SpellIt::draw(M5Canvas &c) {
  skin.drawBackground(c);
  int n = length, cell = min(17, (W - 8) / n), x0 = W / 2 - n * cell / 2;
  if (n > 8) c.setFont(font::body());
  else c.setFont(font::title());
  c.setTextDatum(middle_center);
  for (int i = 0; i < n; i++) {
    int x = x0 + i * cell + cell / 2;
    bool show = phase == SpellPhase::LOOK || i < at || phase == SpellPhase::RIGHT;
    c.setTextColor(i < at || phase == SpellPhase::RIGHT ? skin.correctInk : skin.ink);
    if (show) c.drawString(letter(letters[i]), x, 86);
    c.drawFastHLine(x - cell / 2 + 2, 96, cell - 4, i == at && phase == SpellPhase::SPELL ? skin.accent : skin.blank);
  }
  c.setTextColor(skin.ink);
  if (phase == SpellPhase::LOOK) {
    c.setFont(font::body());
    c.drawString(tr(skin.remember), W / 2, 120);
  } else {
    // The letter cards: B moves to the next one, A picks it. A bar shows the time left for this letter.
    if (phase == SpellPhase::SPELL) c.fillRect(8, 108, (W - 16) * wait / max(2.5f, 5 - score * 0.25f), 3,
                                              wait < 1.2f ? skin.warningInk : skin.timerInk);
    for (int i = 0; i < 4; i++) {
      int x = W / 2 - 48 + i * 32, y = 132;
      bool on = i == option && phase == SpellPhase::SPELL;
      c.fillRoundRect(x - 14, y - 17, 28, 34, 6, on ? skin.selectedCard : skin.card);
      c.drawRoundRect(x - 14, y - 17, 28, 34, 6, on ? skin.accent : skin.cardBorder);
      c.setFont(font::big());
      c.setTextColor(skin.ink);
      font::Box box(x - 14, y - 17, x + 14, y + 17);
      c.drawString(letter(options[i]), x, y + 1);
    }
    c.setFont(font::small());
    c.setTextColor(skin.hintInk);
    c.drawString(tr(skin.pick), W / 2, 160);
  }
  skin.drawPlayer(c, phase);
  c.setFont(font::big());
  c.setTextDatum(top_left);
  c.setTextColor(skin.ink);
  c.drawString(String(score), 20, 8);
  for (int i = 0; i < 3; i++) drawHeart(c, W - 12 - i * 15, 16, 1, i < lives ? skin.fullHeart : skin.emptyHeart);
  if (phase == SpellPhase::RIGHT) {
    c.setFont(font::title());
    c.setTextDatum(middle_center);
    c.setTextColor(skin.correctInk);
    c.drawString(tr(skin.wellDone), W / 2 + 14, 196);
  }
}

}  // namespace games
