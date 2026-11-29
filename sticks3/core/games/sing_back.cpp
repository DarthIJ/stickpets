#include "sing_back.h"

#include "../voice.h"

namespace games {

// How close a note must be, in semitones: from a bit over one down to half of one.
float SingBack::tolerance() const { return max(0.5f, 1.2f - score * 0.07f); }

void SingBack::start() {
  score = 0, lives = 3, noMic = false;
  nextRound();
}

void SingBack::stop() { voice::stop(); }

void SingBack::nextRound() {
  length = min(MAX_NOTES, 1 + score / 2);
  for (int i = 0; i < length; i++) tune[i] = random(STEPS);
  listen();
}

void SingBack::listen() {
  voice::stop();
  phase = SingPhase::LISTEN, playing = -1, timer = 0.6f, at = 0, held = 0, hearing = false;
}

bool SingBack::update(const Input &in, float dt) {
  timer -= dt;
  if (phase == SingPhase::LISTEN) {
    if (timer <= 0) {
      if (++playing < length) M5.Speaker.tone(SCALE[tune[playing]], 550), timer = 0.75f;
      else if (voice::start()) phase = SingPhase::SING, at = 0, held = 0, timer = 6;
      else return noMic = true, false;  // no microphone: end the game without counting it against the player
    }
  } else if (phase == SingPhase::SING) {
#ifdef SIM
    sim::listeningFor(SCALE[tune[at]]);  // for the simulator's hum key
#endif
    voice::update();
    if (voice::failed) return noMic = true, voice::stop(), false;
    hearing = voice::pitch > 0;
    if (hearing) heard = true, off = voice::semitonesOff(voice::pitch, SCALE[tune[at]]);
    // The note must be held without a break: silence or a wrong note starts the hold again.
    held = hearing && fabsf(off) <= tolerance() ? held + dt : 0;
    if (held >= 0.5f) {
      held = 0, timer = 6;
      if (++at == length) score++, phase = SingPhase::RIGHT, timer = 1.2f, voice::stop(), sound.play(jingle::star);
    } else if (in.b) {
      listen();
    } else if (timer <= 0) {
      lives--, phase = SingPhase::WRONG, timer = 1.4f, voice::stop(), sound.play(jingle::nope);
    }
  } else if (timer <= 0) {
    if (lives <= 0) return false;
    if (phase == SingPhase::RIGHT) nextRound();
    else listen();
  }
  return true;
}

void SingBack::draw(M5Canvas &c) {
  skin.drawBackground(c);
  c.setFont(font::title());
  c.setTextDatum(middle_center);
  c.setTextColor(skin.ink);
  c.drawString(tr(phase == SingPhase::LISTEN ? skin.listen : phase == SingPhase::SING ? skin.yourTurn :
                  phase == SingPhase::RIGHT ? skin.right : skin.wrong), W / 2, 12);
  c.setTextDatum(middle_left);
  c.drawString(String(score), 6, 32);
  for (int i = 0; i < 3; i++) drawHeart(c, W - 12 - i * 15, 30, 1, i < lives ? skin.fullHeart : skin.emptyHeart);
  // Draw the tune on a staff, marking the current note and any notes already sung.
  for (int i = 0; i < 5; i++) c.drawFastHLine(6, 50 + i * 8, W - 12, skin.staff);
  int gap = min(26, (W - 34) / length);
  for (int i = 0; i < length; i++) {
    bool now = phase == SingPhase::SING ? i == at : phase == SingPhase::LISTEN && i == playing;
    bool done = (phase == SingPhase::SING && i < at) || phase == SingPhase::RIGHT;
    drawMusicNote(c, 20 + i * gap, 86 - tune[i] * 5, done ? skin.correctInk : now ? skin.accent : skin.pendingNote);
  }
  if (phase == SingPhase::SING) {
    // The meter's zone is close enough; the needle shows the note being sung.
    int cx = W / 2, half = W / 2 - 14, zone = tolerance() / 3 * half;
    c.fillRoundRect(12, 104, W - 24, 12, 4, skin.meter);
    c.fillRect(cx - zone, 104, zone * 2, 12, skin.closeZone);
    bool close = hearing && fabsf(off) <= tolerance();
    if (hearing) {
      int nx = cx + constrain(off, -3.0f, 3.0f) / 3 * half;
      c.fillRect(nx - 1, 100, 3, 20, skin.needle);
      c.fillTriangle(nx - 5, 97, nx + 5, 97, nx, 103, skin.needle);
    }
    c.fillRect(12, 122, (W - 24) * min(1.0f, held / 0.5f), 3, skin.accent);
    c.fillRect(12, 127, (W - 24) * max(0.0f, timer) / 6, 2, timer < 2 ? skin.warningInk : skin.timerInk);
    c.setTextDatum(middle_center);
    c.setTextColor(close ? skin.correctInk : skin.ink);
    c.drawString(tr(!hearing ? skin.sing : close ? skin.hold : off < 0 ? skin.higher : skin.lower), W / 2, 144);
    c.setFont(font::small());
    c.setTextColor(skin.hintInk);
    c.drawString(tr(skin.replay), W / 2, 162);
  }
  skin.drawPlayer(c, phase, hearing);
}

}  // namespace games
