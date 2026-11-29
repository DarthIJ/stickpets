#pragma once

#include "../engine/scene.h"

namespace m5gfx { class M5Canvas; }

namespace features {
struct Bookshelf {
  static constexpr uint16_t VERSION = 1;
  uint16_t version = VERSION;
  uint16_t books = 0;

  void finishBook() { books++; }
  // The index wraps even when the saved count rolls over from 65,535 to zero.
  int latestFact(int factCount) const { return (books + factCount - 1) % factCount; }
};

// One book per fact, up to nine on the shelf. The pet chooses its position and palette.
void drawShelf(m5gfx::M5Canvas &c, const Bookshelf &book, int x, int y, const uint16_t *colors, int colorCount);

struct FactCard : Scene {
  FactCard(int id, Scene &home, const Bookshelf &shelf, const char *const *facts, int factCount)
      : Scene(id), home(home), shelf(shelf), facts(facts), factCount(factCount) {}
  void showLatest();
  void draw() override;
  void update(float) override;

private:
  Scene &home;
  const Bookshelf &shelf;
  const char *const *facts;
  int factCount, factIndex = 0;
};
}  // namespace features
