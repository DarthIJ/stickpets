// The fonts of a stick in another language than English (fonts.h): Latin-1 faces when its pack asks for them, and the
// simulator's text audit.
#ifdef STICKPETS_LANGUAGE
#include "fonts.h"

#ifdef SIM
#include <stdint.h>
#include <stdio.h>
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <tuple>
#endif

namespace font {
#ifdef STICKPETS_LATIN1
namespace latin1 {
// Measured like the ASCII face it replaces: a line's height and baseline come from its ASCII letters, as M5GFX
// measures its own (0x20 to 0x7D), so text sits where the English sits and accents rise above the line.
struct GFXfont : lgfx::GFXfont {
  using lgfx::GFXfont::GFXfont;
  void getDefaultMetric(lgfx::FontMetrics *m) const override {
    lgfx::GFXfont::getDefaultMetric(m);
    int above = 0, below = 0;
    for (int i = 0; i < 0x7E - 0x20; i++) {
      int ab = -glyph[i].yOffset, bb = glyph[i].height - ab;
      if (ab > above) above = ab;
      if (bb > below) below = bb;
    }
    m->baseline = above, m->y_offset = -above, m->height = above + below;
  }
};
using lgfx::GFXglyph;
#ifndef PROGMEM
#define PROGMEM
#endif
#include "fonts/FreeSans7pt8b.h"
#include "fonts/FreeSans9pt8b.h"
#include "fonts/FreeSansBold12pt8b.h"
#include "fonts/FreeSansBold9pt8b.h"
#include "fonts/u8g2_5x8_tf.h"
const lgfx::U8g2font Small(u8g2_font_5x8_tf);
}  // namespace latin1
namespace faces {
const lgfx::IFont &title = latin1::FreeSansBold9pt8b, &big = latin1::FreeSansBold12pt8b,
                  &body = latin1::FreeSans7pt8b, &small = latin1::Small, &reading = latin1::FreeSans9pt8b;
}
#else
namespace faces {  // an ASCII language: English's fonts
const lgfx::IFont &title = fonts::FreeSansBold9pt7b, &big = fonts::FreeSansBold12pt7b, &body = fonts::Font2,
                  &small = fonts::Font0, &reading = fonts::FreeSans9pt7b;
}
#endif

#ifndef SIM
const lgfx::IFont *title() { return &faces::title; }
const lgfx::IFont *big() { return &faces::big; }
const lgfx::IFont *body() { return &faces::body; }
const lgfx::IFont *small() { return &faces::small; }
const lgfx::IFont *reading() { return &faces::reading; }
#else
// The audit: each font is wrapped, and every letter drawn is checked against the box it should stay in (the current
// font::Box, else the canvas). What goes past it, or has no letter in the font, is printed and written to
// $SIM_OUT/text-audit.txt; sim/check fails when that file isn't empty.
namespace {
int box[4] = {0, 0, 0, 0};  // left, top, right, bottom; right 0: the whole canvas
bool hasBox = false;
std::string run;  // the letters drawn one after another so far, for the message
int runX = -1, runY = -1;
std::string pending;  // what the current run did wrong: written at once, printed with its whole text when it ends
std::set<std::string> told;

void append(std::string &text, uint16_t code) {
  if (code < 0x80) text += (char)code;
  else if (code < 0x800) text += (char)(0xC0 | code >> 6), text += (char)(0x80 | (code & 0x3F));
  else text += (char)(0xE0 | code >> 12), text += (char)(0x80 | (code >> 6 & 0x3F)), text += (char)(0x80 | (code & 0x3F));
}

// Written to the file at once (the simulator may end with _exit), printed once.
void tell(const std::string &what, bool print = true) {
  if (!told.insert(what).second) return;
  if (print) printf("text audit: %s\n", what.c_str());
  const char *out = getenv("SIM_OUT");
  std::string path = std::string(out ? out : ".") + "/text-audit.txt";
  if (FILE *f = fopen(path.c_str(), "a")) fprintf(f, "%s\n", what.c_str()), fclose(f);
}

void report(const char *where) {  // a fault in the current run: written now, printed with its whole text later
  if (!pending.empty()) return;
  pending = where;
  tell(pending + run + "\"", false);
}

struct Ink {
  bool any;
  int x0, x1, y0, y1;  // from where drawChar was told to draw the letter; x1 and y1 just past it
};

struct Audited : lgfx::IFont {
  const lgfx::IFont &font;
  const char *name;
  mutable std::map<std::tuple<uint16_t, float, float>, Ink> inks;

  const Ink &inkOf(uint16_t code, const lgfx::TextStyle *style, lgfx::FontMetrics metrics) const {
    auto key = std::make_tuple(code, style->size_x, style->size_y);
    auto found = inks.find(key);
    if (found != inks.end()) return found->second;
    // Room for the letter at its size on every side of where it is drawn, whatever its offsets.
    lgfx::FontMetrics face = {};
    font.getDefaultMetric(&face);
    font.updateFontMetric(&face, code);
    float scale = std::max(style->size_x, style->size_y);
    const int PAD = (int)((face.height + abs(face.y_offset) + face.width + face.x_advance + 8) * scale);
    const int SIZE = 2 * PAD;
    static lgfx::LGFX_Sprite scratch;
    if (scratch.width() < SIZE) {
      scratch.deleteSprite();
      scratch.setColorDepth(8);
      if (!scratch.createSprite(SIZE, SIZE)) {
        tell("no memory to measure a letter's ink");
        static const Ink none = {false, 0, 0, 0, 0};
        return none;
      }
    }
    scratch.fillScreen(0);
    lgfx::TextStyle lit = *style;
    lit.fore_rgb888 = lit.back_rgb888 = 0xFFFFFF;  // the same colours: drawn without a background
    int32_t filled = 0;
    font.drawChar(&scratch, PAD, PAD, code, &lit, &metrics, filled);
    Ink ink = {false, INT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN};
    for (int py = 0; py < scratch.height(); py++)
      for (int px = 0; px < scratch.width(); px++)
        if (scratch.readPixel(px, py)) {
          ink.any = true;
          ink.x0 = std::min(ink.x0, px - PAD), ink.x1 = std::max(ink.x1, px - PAD + 1);
          ink.y0 = std::min(ink.y0, py - PAD), ink.y1 = std::max(ink.y1, py - PAD + 1);
        }
    return inks[key] = ink;
  }
  Audited(const lgfx::IFont &font, const char *name) : font(font), name(name) {}
  font_type_t getType() const override { return font.getType(); }
  void getDefaultMetric(lgfx::FontMetrics *m) const override { font.getDefaultMetric(m); }
  // Measuring or drawing a letter the font lacks (M5GFX then draws it as nothing, code 0).
  bool updateFontMetric(lgfx::FontMetrics *m, uint16_t code) const override {
    bool known = font.updateFontMetric(m, code);
    if (!known && code > ' ') {
      char what[80];
      snprintf(what, sizeof what, "U+%04X has no letter in %s", code, name);
      tell(what);
    }
    return known;
  }
  size_t drawChar(lgfx::LGFXBase *gfx, int32_t x, int32_t y, uint16_t code, const lgfx::TextStyle *style,
                  lgfx::FontMetrics *m, int32_t &filled) const override {
    lgfx::FontMetrics glyph = *m, before = *m;
    bool known = font.updateFontMetric(&glyph, code);
    size_t width = font.drawChar(gfx, x, y, code, style, m, filled);
    if (x != runX || y != runY) {
      if (!pending.empty()) tell(pending + run + "\""), pending.clear();
      run.clear();
    }
    append(run, code);
    runX = x + width, runY = y;
    if (code == ' ') return width;
    // The letter's own ink: drawn once alone, its lit pixels measured.
    const Ink &ink = inkOf(code, style, before);
    if (!ink.any) return width;
    int x0 = x + ink.x0, x1 = x + ink.x1, y0 = y + ink.y0, y1 = y + ink.y1;
    int left = hasBox ? box[0] : 0, top = hasBox ? box[1] : 0;
    int right = hasBox ? box[2] : gfx->width(), bottom = hasBox ? box[3] : gfx->height();
    char where[160];
    if (known && (x0 < left || x1 > right || y0 < top || y1 > bottom)) {
      snprintf(where, sizeof where, "past its box (x %d..%d, y %d..%d; box x %d..%d, y %d..%d) in %s: \"", x0, x1,
               y0, y1, left, right, top, bottom, name);
      report(where);
    }
    return width;
  }
};

bool audited() {
  static const bool on = getenv("SIM_TEXT_AUDIT") && *getenv("SIM_TEXT_AUDIT") == '1';
  return on;
}

Audited auditTitle(faces::title, "title"), auditBig(faces::big, "big"), auditBody(faces::body, "body"),
    auditSmall(faces::small, "small"), auditReading(faces::reading, "reading");
}  // namespace

const lgfx::IFont *title() { return audited() ? &auditTitle : &faces::title; }
const lgfx::IFont *big() { return audited() ? &auditBig : &faces::big; }
const lgfx::IFont *body() { return audited() ? &auditBody : &faces::body; }
const lgfx::IFont *small() { return audited() ? &auditSmall : &faces::small; }
const lgfx::IFont *reading() { return audited() ? &auditReading : &faces::reading; }

Box::Box(int left, int top, int right, int bottom) {
  memcpy(saved, box, sizeof box);
  saved[0] = hasBox ? saved[0] : INT32_MIN;  // INT32_MIN: there was no box
  box[0] = left, box[1] = top, box[2] = right, box[3] = bottom, hasBox = true;
}

Box::~Box() {
  hasBox = saved[0] != INT32_MIN;
  memcpy(box, saved, sizeof box);
}
#endif
}  // namespace font
#endif
