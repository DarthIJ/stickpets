#pragma once

#include "../link.h"
#include "scene.h"

// Play the countdown tones and return true when it's time to start.
bool countdownDone();

struct SensorsScene : Scene {
  SensorsScene(int id, Scene &back) : Scene(id), back(back) {}
  void update(float) override;
  void draw() override;

private:
  Scene &back;
  int jolts = 0;
  float peakJolt = 0;
};

// What a pet gives Settings' reset row. newEgg: a new egg and name, the stars kept. wipe: the whole game save back to
// a new pet's (stars, best scores, everything collected), committed in one go so a power cut can't leave half of it;
// the Wi-Fi and the Studio pairing stay. egg: the pet hasn't hatched yet (just reset, or never played).
struct PetReset {
  Scene &(*newEgg)();
  Scene &(*wipe)();
  bool (*egg)();
};

// Settings' reset row, in two levels, for every pet's Settings. Holding A for 3 s gives a new egg. On an egg, the same
// row is a full reset: after the hold it asks once more, and only A then wipes.
struct ResetRow {
  ResetRow(int confirmId, Scene &settings, const char *label, PetReset reset)
    : label(label), reset(reset), confirm(confirmId, settings, reset) {}
  // Call on every frame of Settings, with whether this row is chosen. Goes on once a hold is complete: true.
  bool update(bool chosen);
  String text() const;

private:
  struct Confirm : Scene {
    Confirm(int id, Scene &back, PetReset reset) : Scene(id), back(back), reset(reset) {}
    void update(float) override;
    void draw() override;
    Scene &back;
    PetReset reset;
  };
  const char *label;
  PetReset reset;
  Confirm confirm;
  uint32_t held = 0;
};

// The shared Settings. Back goes home, or to the egg while the pet is one.
struct SettingsScene : Scene {
  SettingsScene(int id, int sensorId, int confirmId, Scene &home, Scene &egg, uint8_t &volume, const char *resetLabel,
                PetReset reset)
    : Scene(id), home(home), egg(egg), volume(volume), sensor(sensorId, *this),
      reset(confirmId, *this, resetLabel, reset), isEgg(reset.egg) {}
  void update(float) override;
  void draw() override;

private:
  Scene &home, &egg;
  uint8_t &volume;
  SensorsScene sensor;
  ResetRow reset;
  bool (*isEgg)();
};

struct UpdatingScene : Scene {
  UpdatingScene(int id, Scene &back) : Scene(id), back(back) {}
  // OTA draws its progress directly, holding the loop up; the stick link downloads beside the loop, which draws its
  // progress (link.cpp). Once neither runs, return without redrawing in this frame.
  void update(float) override {
    if (!studio::downloading()) go(back);
  }
  void draw() override {}
  void showProgress(unsigned done, unsigned total);

private:
  Scene &back;
};
