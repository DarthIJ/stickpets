// A Read row on the home menu: the pet reads a book, shows a "Did you know?" card with the next fact, and puts the
// book on a shelf in its room. The books are saved in the extension's own record.
#include "engine/engine.h"
#include "engine/ui.h"
#include "features/bookshelf.h"
#include "pet.h"
#include "stickpets/look.h"
#include "stickpets/registry.h"

namespace ext_fact_book {
namespace {
constexpr uint16_t COVER = rgb(255, 166, 163);
constexpr uint16_t COVERS[] = {COVER, GOLDEN, TFT_WHITE};

features::Bookshelf shelf;  // saved as its own record: a pet that never read starts with an empty shelf
features::FactCard *card;
// The facts, one per book in this order; after the last one they start again. About 50 letters fit the card.
constexpr const char *FACTS[] = {
  T("Octopuses have three hearts and blue blood."),
  T("A snail can sleep for three years."),
  T("Bees dance to tell each other where flowers are."),
  T("The Sun is a star. It is the closest star to us."),
  T("Sea otters hold hands when they sleep."),
};

void drawIcon(M5Canvas &c, int x, int y) {
  c.fillRoundRect(x - 8, y - 6, 17, 12, 2, COVER);
  c.drawFastVLine(x, y - 5, 10, TFT_WHITE);
}

void readBook(Pet &) {
  shelf.finishBook();
  stickpets::reward(stickpets::Reward::FUN, 15);
  save();  // count the book even if nothing else changed
  card->showLatest();
}
}  // namespace

void registerExtension(stickpets::Registry &r) {
  static features::FactCard factCard(r.scene(), r.home(), shelf, FACTS, sizeof FACTS / sizeof FACTS[0]);
  card = &factCard;
  r.record("fact-book", shelf);
  r.menu({"fact-book", T("Read"), r.icon(drawIcon), nullptr, readBook,
          [](const Pet &p) -> const char * { return p.asleep ? T("Zzz...") : nullptr; }},
         "play");
  r.room([](M5Canvas &c, const Pet &) { features::drawShelf(c, shelf, 6, 66, COVERS, 3); });
  r.newEgg([] { shelf = features::Bookshelf(); });
  r.fullReset([] { shelf = features::Bookshelf(); });
  r.state([](char *text, size_t size) { snprintf(text, size, "fact-book books %u ", (unsigned)shelf.books); });
}
}  // namespace ext_fact_book
