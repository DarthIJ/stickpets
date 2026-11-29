#include "bookshelf.h"

#include "../engine/engine.h"
#include "../engine/input.h"
#include "../engine/ui.h"

namespace features {
void drawShelf(M5Canvas &c, const Bookshelf &book, int x, int y, const uint16_t *colors, int colorCount) {
  if (!book.books) return;
  c.fillRect(x, y, 40, 3, rgb(160, 110, 70));
  for (int i = 0; i < min((int)book.books, 9); i++) {
    int h = 10 + (i * 7) % 5;
    c.fillRect(x + 2 + i * 4, y - h, 3, h, colors[(i * 2 + 1) % colorCount]);
    c.drawFastHLine(x + 2 + i * 4, y - h + 2, 3, TFT_WHITE);
  }
}

void FactCard::showLatest() {
  factIndex = shelf.latestFact(factCount);
  sound.play(jingle::levelUp);
  go(*this);
}

void FactCard::draw() {
  if (scene != this) return home.draw();
  drawCard(T("Did you know?"), rgb(80, 160, 255));
  c.setFont(font::reading());
  c.setTextColor(TFT_WHITE);
  c.setTextDatum(top_left);
  // Word-wrap the fact into the card, above the book line.
  {
    font::Box box(0, 30, W, H - 14);
    String text = tr(facts[factIndex]), lineText;
    int y = 40;
    while (text.length()) {
      int cut = text.indexOf(' ');
      String word = cut < 0 ? text : text.substring(0, cut);
      text = cut < 0 ? "" : text.substring(cut + 1);
      String trial = lineText.length() ? lineText + " " + word : word;
      if (c.textWidth(trial) > W - 12 && lineText.length()) c.drawString(lineText, 6, y), y += 20, lineText = word;
      else lineText = trial;
    }
    if (lineText.length()) c.drawString(lineText, 6, y);
  }
  c.setFont(font::small());
  c.setTextColor(rgb(170, 160, 200));
  c.setTextDatum(bottom_center);
  char book[40];
  snprintf(book, sizeof book, tr("Book %u   A: OK"), (unsigned)shelf.books);
  c.drawString(book, W / 2, H - 4);
}

void FactCard::update(float) {
  if (in.a || in.b || in.holdA || in.holdB) go(home);
}
}  // namespace features
