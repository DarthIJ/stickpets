#include "play.h"

#include "../engine/engine.h"
#include "../engine/input.h"
#include "../engine/screens.h"
#include "../engine/ui.h"
#include "../voice.h"
#include "../stickpets/registry.h"
#include "pet.h"

namespace games {

PlayFlow::PlayFlow(PlayIds ids, Pet &pet, Scene &home, const PlayEntry *entries, int count, PlayHooks hooks,
                   const PlayScene *scenes, int sceneCount)
  : Scene(ids.picker), countdown(ids.countdown, *this, !hooks.quietButtons), round(ids.game, *this, !hooks.quietButtons),
    result(ids.result, *this),
    pet(pet), home(home), entries(entries), count(count), hooks(hooks), scenes(scenes), sceneCount(sceneCount) {}

int PlayFlow::games() const { return count + stickpets::registry.playCount(); }

const PlayEntry &PlayFlow::entry(int i) const {
  return i < count ? entries[i] : stickpets::registry.playRow(i - count);
}

void PlayFlow::update(float) {
  int rows = sceneCount + games();
  if (in.b) choice = (choice + 1) % (rows + 1);
  if (in.holdA || in.holdB) return go(home);
  if (!in.a) return;
  if (choice == rows) return go(home);
  if (choice < sceneCount) return go(scenes[choice].scene);
  if (hooks.refuse)
    if (const char *line = hooks.refuse(pet)) return go(home), say(line), sound.play(jingle::nope);
  gameIndex = choice - sceneCount;  // go() resets the menu cursor, not the game being played
  go(countdown);
}

void PlayFlow::draw() {
  if (scene == this) {
    home.draw();
    int rows = sceneCount + games();
    if (choice == rows) hooks.drawPicker(hooks.backIcon, T("Back"), choice, rows + 1);
    else if (choice < sceneCount) hooks.drawPicker(scenes[choice].icon, scenes[choice].label, choice, rows + 1);
    else hooks.drawPicker(entry(choice - sceneCount).icon, entry(choice - sceneCount).label, choice, rows + 1);
  } else if (scene == &home) home.draw();
}

void PlayFlow::Countdown::update(float) {
  if (flow.hooks.holdBLeaves && in.holdB) return go(flow.home);
  if (!countdownDone()) return;
  flow.current().game.start();
  flow.running = true;
  go(flow.round);
}

void PlayFlow::Countdown::draw() {
  // Show the countdown even on the frame that starts the game.
  if (flow.hooks.drawCountdown) return flow.hooks.drawCountdown(flow.current().game);
  const auto &text = flow.current().game.text;
  drawCountdown(text.title, text.help, text.controls);
}

void PlayFlow::Round::update(float dt) {
  Input gi = {in.a, in.b, in.shake, in.tilt};
  const PlayEntry &entry = flow.current();
  Game &g = entry.game;
  if (M5.BtnA.pressedFor(1000) && M5.BtnB.pressedFor(1000)) return flow.stopGame(), go(flow.home);
  if (flow.hooks.holdBLeaves && in.holdB) return flow.stopGame(), go(flow.home);
  bool going = g.update(gi, dt);
  if (g.heard) lastInput = frameAt, g.heard = false;
  if (going) return;
  // A game that can't be played without the microphone says so; one with another way to play (A) just ends.
  if (g.noMic) return go(flow.home), say(T("No microphone?")), sound.play(jingle::nope);
  flow.stopGame();
  flow.lastScore = g.score;
  flow.lastStars = g.stars();
  uint16_t &best = *entry.best;
  flow.newBest = flow.lastScore > best;
  if (flow.newBest) best = flow.lastScore;
  if (flow.hooks.reward) flow.hooks.reward(flow.pet, flow.lastStars);
  else flow.pet.stars = min(999, flow.pet.stars + flow.lastStars);
  if (entry.onResult) entry.onResult(flow.lastScore);
  save();
  sound.play(flow.newBest ? jingle::levelUp : flow.lastStars && flow.hooks.starsJingle ? flow.hooks.starsJingle : jingle::gameOver);
  go(flow.result);
}

void PlayFlow::Round::draw() {
  if (scene == this) flow.current().game.draw(c);
}

void PlayFlow::Result::draw() {
  const PlayEntry &entry = flow.current();
  drawResult(entry.game.text.title, flow.lastScore, *entry.best, flow.newBest, flow.lastStars, flow.pet.stars);
  if (flow.hooks.drawResultExtra) flow.hooks.drawResultExtra();
  // The result is still on screen for the frame that dismisses it.
  if ((in.a || in.b) && frameAt - sceneAt > 800) go(flow.home);
}

void PlayFlow::stopGame() {
  if (running) current().game.stop(), running = false;
}

void PlayFlow::leaveScene() {
  if (scene == &round) stopGame();
}

}  // namespace games
