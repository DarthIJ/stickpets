#include "memory.h"

#include "../sound.h"

extern Sound sound;

namespace games {

void Memory::start() {
  score = 0, length = 0;
  steps[length++] = random(2), steps[length++] = random(2);
  next();
}

void Memory::next() {
  steps[length++] = random(2);
  pos = 0, phase = MemoryPhase::SHOW, timer = 0.9f, lit = -1;
}

void Memory::flash(int step) {
  lit = step;
  M5.Speaker.tone(step ? 784 : 523, 220);
}

bool Memory::update(const Input &in, float dt) {
  timer -= dt;
  if (phase == MemoryPhase::SHOW) {
    if (timer <= 0) {
      if (lit >= 0) {
        lit = -1, pos++, timer = max(0.08f, 0.16f - length * 0.008f);
        if (pos >= length) phase = MemoryPhase::PLAY, pos = 0, wait = 2;
      } else {
        flash(steps[pos]);
        timer = max(0.16f, 0.4f - length * 0.02f);
      }
    }
  } else if (phase == MemoryPhase::PLAY) {
    if (timer <= 0) lit = -1;
    if ((wait -= dt) <= 0) {
      phase = MemoryPhase::WRONG, timer = 1.4f;
      sound.play(jingle::nope);
      return true;
    }
    if (in.a || in.b) {
      wait = 2;
      int step = in.b ? 1 : 0;
      flash(step);
      timer = 0.25f;
      if (step != steps[pos]) {
        phase = MemoryPhase::WRONG, timer = 1.4f;
        sound.play(jingle::nope);
      } else if (++pos == length) {
        score = length - 2;
        if (length == 64) return false;
        next();
        timer = 1.0f;
      }
    }
  } else if (timer <= 0) {
    return false;
  }
  return true;
}

void Memory::draw(M5Canvas &c) {
  skin.drawBackground(c, score);
  // Show the most recent steps that were displayed or copied this round.
  int shown = phase == MemoryPhase::SHOW ? pos + (lit >= 0) : phase == MemoryPhase::PLAY ? pos : length;
  for (int i = 0; i < min(shown, 10); i++) {
    int stepIndex = i + max(0, shown - 10);
    skin.drawSymbol(c, W / 2 - 45 + i * 10, 62, steps[stepIndex], skin.sequenceColors[stepIndex % skin.sequenceColorCount]);
  }
  skin.drawPlayer(c, score, phase, lit);
  c.setFont(font::title());
  c.setTextDatum(middle_center);
  for (int pad = 0; pad < 2; pad++) {
    int px = pad ? W - 22 : 22, py = 218;
    bool on = lit == pad;
    c.fillCircle(px, py, on ? 19 : 15, on ? skin.padBright[pad] : skin.padDull[pad]);
    skin.drawSymbol(c, px, py, pad, on ? skin.padLitInk : skin.padBright[pad]);
  }
  // The skin's drawSymbol may change the text settings: set them again for the template's own words.
  c.setFont(font::small());
  c.setTextDatum(middle_center);
  c.setTextColor(skin.buttonInk);
  c.drawString(tr(skin.buttonA), 22, 236), c.drawString(tr(skin.buttonB), W - 22, 236);
  c.setFont(font::title());
  c.setTextColor(skin.promptInk);
  c.drawString(tr(phase == MemoryPhase::SHOW ? skin.watch : phase == MemoryPhase::PLAY ? skin.yourTurn : skin.wrong), W / 2, 14);
  c.drawString(String(length) + tr(skin.lengthSuffix), W / 2, 34);
  if (phase == MemoryPhase::PLAY) c.fillRect(W / 2 - 30, 44, 60 * max(0.0f, wait) / 2, 3,
                                            wait < 0.7f ? skin.warningInk : skin.timerInk);
}

}  // namespace games
