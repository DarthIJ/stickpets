#pragma once

#include "../engine/scene.h"

struct Note;
namespace m5gfx { class M5Canvas; }

namespace features {
struct Songbook {
  static constexpr uint16_t VERSION = 1;
  uint16_t version = VERSION;
  uint8_t songs = 0;  // the first songs of the pet's chosen list

  bool learn(int count) {
    if (songs >= count) return false;
    songs++;
    return true;
  }
};

struct Song {
  const char *name;
  const Note *notes;
};

struct SongStageSkin {
  int curtainTop;
  void (*drawSinger)(m5gfx::M5Canvas &c, unsigned long t);
  void (*drawTopBar)();
  void (*finish)(bool stopped);  // award, save, and return to the pet's room
};

struct SongStage : Scene {
  SongStage(int id, Scene &home, const Song *songs, const SongStageSkin &skin)
      : Scene(id, false), home(home), songs(songs), skin(skin) {}
  void perform(int index);
  void update(float) override;
  void draw() override;
  bool playing() const override { return true; }

private:
  Scene &home;
  const Song *songs;
  const SongStageSkin &skin;
  int selected = 0;
};

struct SongPicker : Scene {
  SongPicker(int id, Scene &home, SongStage &stage, const Songbook &book, const Song *songs,
             void (*drawItem)(bool back, const char *label, int index, int count))
      : Scene(id), home(home), stage(stage), book(book), songs(songs), drawItem(drawItem) {}
  void update(float) override;
  void draw() override;

private:
  Scene &home;
  SongStage &stage;
  const Songbook &book;
  const Song *songs;
  void (*drawItem)(bool back, const char *label, int index, int count);
};
}  // namespace features
