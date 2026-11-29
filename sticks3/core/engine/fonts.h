#pragma once

// Fonts by what they're for. An English stick gets M5GFX's own fonts, exactly as before; a stick whose language pack
// says "fonts": "latin1" gets the same faces with Latin-1 letters (á, é, ñ, ¿, ¡, à, ò…), regenerated in fonts/.
//   title()    FreeSansBold9pt: headers, menu labels, bubbles
//   big()      FreeSansBold12pt: letter cards, big words
//   body()     Font2 (Latin-1: FreeSans 7pt, as wide): lists and longer lines
//   small()    Font0 (Latin-1: u8g2 5x8): hints such as "A: choose   B: next"
//   reading()  FreeSans9pt: a fact to read
// FreeSansBold24pt (countdowns and scores) is only ever digits, so it stays fonts::FreeSansBold24pt7b.
//
// Box: where the text drawn while it lives must stay, for the simulator's text audit (SIM_TEXT_AUDIT=1, which
// stickpets check sets for every language but English). Without one the text must stay on the screen.

#include <M5Unified.h>

#include <initializer_list>

#include "../stickpets/language.h"

namespace font {
#ifdef STICKPETS_LANGUAGE
const lgfx::IFont *title();
const lgfx::IFont *big();
const lgfx::IFont *body();
const lgfx::IFont *small();
const lgfx::IFont *reading();
#else
inline const lgfx::IFont *title() { return &fonts::FreeSansBold9pt7b; }
inline const lgfx::IFont *big() { return &fonts::FreeSansBold12pt7b; }
inline const lgfx::IFont *body() { return &fonts::Font2; }
inline const lgfx::IFont *small() { return &fonts::Font0; }
inline const lgfx::IFont *reading() { return &fonts::FreeSans9pt7b; }
#endif

// Sets the first of `choices` in which `text` fits `width` (else the last), so a longer translation falls back to a
// smaller font. Give it a width the English already fits in its first font, so English stays as it was.
inline void fit(M5Canvas &c, const char *text, int width, std::initializer_list<const lgfx::IFont *> choices) {
  for (const lgfx::IFont *choice : choices) {
    c.setFont(choice);
    if (c.textWidth(text) <= width) return;
  }
}

// fit for a translation only: an English stick keeps the first font, where its text has always been let run over.
inline void fitTranslation(M5Canvas &c, const char *text, int width,
                           std::initializer_list<const lgfx::IFont *> choices) {
  if (TRANSLATED) fit(c, text, width, choices);
  else c.setFont(*choices.begin());
}

#if defined(SIM) && defined(STICKPETS_LANGUAGE)
struct Box {
  Box(int left, int top, int right, int bottom);
  ~Box();
  int saved[4];
};
#else
struct Box {
  constexpr Box(int, int, int, int) {}
};
#endif
}  // namespace font
