#pragma once

#include "../engine/scene.h"
#include "game.h"

struct Pet;
struct Note;

namespace games {

struct PlayEntry {
  Game &game;
  const char *label;
  uint8_t icon;
  uint16_t *best;
  void (*onResult)(int score) = nullptr;
};

// A row that opens a whole scene of its own (its own rules, screens and saves) instead of a Game. These rows come
// before the games in the picker; the scene goes back to the picker itself.
struct PlayScene {
  Scene &scene;
  const char *label;
  uint8_t icon;
};

struct PlayIds { int picker, countdown, game, result; };

struct PlayHooks {
  uint8_t backIcon;
  void (*drawPicker)(uint8_t icon, const char *label, int index, int count);  // drawn over home
  void (*drawResultExtra)() = nullptr;  // e.g. the pet's portrait below the scores
  void (*reward)(Pet &pet, int stars) = nullptr;  // replaces the default (just award stars)
  void (*drawCountdown)(const Game &game) = nullptr;  // your own countdown art instead of the shared card
  bool holdBLeaves = false;  // holding B leaves the countdown or a game (holding A+B always leaves a game)
  bool quietButtons = false;  // no click on A/B during the countdown and games, e.g. while listening
  const char *(*refuse)(const Pet &pet) = nullptr;  // why a game can't start now (e.g. asleep): said at home instead
  const Note *starsJingle = nullptr;  // for a result with stars but no new best (the default is the game-over jingle)
};

// Use this scene for the Play menu action. Keep the rows and their games alive alongside it.
class PlayFlow : public Scene {
public:
  PlayFlow(PlayIds ids, Pet &pet, Scene &home, const PlayEntry *entries, int count, PlayHooks hooks,
           const PlayScene *scenes = nullptr, int sceneCount = 0);
  void leaveScene();  // call from EngineHooks::leaveScene, including on a nap
  const PlayEntry &current() const { return entry(gameIndex); }  // the game picked last, e.g. for /state

private:
  void update(float) override;
  void draw() override;
  void stopGame();
  int games() const;  // the pet's games, then the extensions'
  const PlayEntry &entry(int i) const;

  struct Countdown : Scene {
    Countdown(int id, PlayFlow &flow, bool clicks) : Scene(id, clicks), flow(flow) {}
    bool playing() const override { return true; }
    void update(float) override;
    void draw() override;
    PlayFlow &flow;
  } countdown;
  struct Round : Scene {
    Round(int id, PlayFlow &flow, bool clicks) : Scene(id, clicks), flow(flow) {}
    bool playing() const override { return true; }
    void update(float dt) override;
    void draw() override;
    PlayFlow &flow;
  } round;
  struct Result : Scene {
    Result(int id, PlayFlow &flow) : Scene(id), flow(flow) {}
    void update(float) override {}
    void draw() override;
    PlayFlow &flow;
  } result;

  Pet &pet;
  Scene &home;
  const PlayEntry *const entries;
  const int count;
  const PlayHooks hooks;
  const PlayScene *const scenes;
  const int sceneCount;
  int gameIndex = 0, lastScore = 0, lastStars = 0;
  bool newBest = false, running = false;
};

}  // namespace games
