#pragma once

#include "engine/ui.h"
#include "pet.h"

namespace football {

inline constexpr uint16_t NAVY = rgb(18, 35, 51), DARK = rgb(10, 24, 38), PANEL_BLUE = rgb(35, 57, 73);
inline constexpr uint16_t CHALK = rgb(247, 251, 233), MIST = rgb(175, 203, 209), LIME = rgb(221, 247, 126);
inline constexpr uint16_t TURF = rgb(49, 138, 105), STRIPE = rgb(55, 149, 111), PITCH_LINE = rgb(147, 204, 158);
inline constexpr uint16_t FOX = rgb(250, 156, 58), FOX_SHADE = rgb(224, 109, 50), CREAM = rgb(255, 231, 174);

inline void centered(M5Canvas &c, const char *text, int x, int y, uint16_t color = CHALK) {
  c.setFont(font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(color);
  c.drawString(tr(text), x, y);
}

inline void pentagon(M5Canvas &c, int x, int y, int r, uint16_t color) {
  int a = r * 95 / 100, b = r * 31 / 100, d = r * 59 / 100, e = r * 81 / 100;
  c.fillTriangle(x, y - r, x + a, y - b, x - a, y - b, color);
  c.fillTriangle(x - a, y - b, x + a, y - b, x - d, y + e, color);
  c.fillTriangle(x - d, y + e, x + a, y - b, x + d, y + e, color);
}

inline void drawBall(M5Canvas &c, int x, int y, int r) {
  c.fillCircle(x, y, r, DARK);
  c.fillCircle(x, y, r - 1, CHALK);
  if (r >= 7) {
    c.drawLine(x - r + 2, y - 3, x, y, NAVY);
    c.drawLine(x + 2, y, x + r - 2, y - 2, NAVY);
    c.drawFastVLine(x, y + 1, r - 2, NAVY);
  }
  pentagon(c, x, y, max(2, r / 2), NAVY);
}

inline void drawPracticePitch(M5Canvas &c) {
  c.fillScreen(rgb(153, 215, 219));
  c.fillRect(0, 30, W, 28, rgb(180, 230, 227));
  c.fillCircle(105, 69, 16, rgb(253, 234, 156));
  for (int side : {10, 117}) {
    c.fillRect(side + 3, 68, 2, 37, PANEL_BLUE);
    c.fillRoundRect(side - 1, 65, 12, 6, 2, PANEL_BLUE);
    c.drawFastHLine(side + 1, 67, 8, CHALK);
  }
  c.fillRect(0, 94, W, 13, rgb(61, 125, 141));
  for (int i = 0; i < W; i += 8) {
    c.fillRect(i, 98 - i % 3, 5, 3, i % 24 ? MIST : LIME);
  }
  c.fillRect(0, 106, W, H - 106, TURF);
  c.fillRect(0, 115, W, 19, STRIPE);
  c.fillRect(0, 153, W, 29, STRIPE);
  c.drawLine(33, 107, 5, 181, PITCH_LINE);
  c.drawLine(W - 34, 107, W - 6, 181, PITCH_LINE);
  c.drawFastHLine(15, 154, W - 30, PITCH_LINE);
  c.drawEllipse(W / 2, 154, 41, 18, PITCH_LINE);
}

inline void drawEgg(M5Canvas &c, int shakes) {
  int x = W / 2 + (shakes % 2 ? 2 : 0), y = 127;
  c.fillEllipse(W / 2, 167, 32, 7, rgb(34, 108, 88));
  c.fillEllipse(x, y + 2, 28, 37, DARK);
  c.fillEllipse(x, y + 2, 26, 35, MIST);
  c.fillEllipse(x - 2, y - 1, 23, 32, CHALK);
  c.drawLine(x - 4, y - 31, x, y - 5, NAVY);
  c.drawLine(x - 23, y - 7, x - 2, y, NAVY);
  c.drawLine(x + 23, y - 4, x + 3, y, NAVY);
  c.drawLine(x, y + 8, x - 15, y + 27, NAVY);
  c.drawLine(x + 4, y + 8, x + 15, y + 29, NAVY);
  pentagon(c, x, y, 12, NAVY);
  c.fillTriangle(x - 24, y - 14, x - 17, y - 7, x - 25, y + 5, NAVY);
  c.fillTriangle(x + 24, y - 12, x + 17, y - 4, x + 25, y + 7, NAVY);
  c.fillTriangle(x - 20, y + 24, x - 10, y + 24, x - 11, y + 34, NAVY);
  c.fillTriangle(x + 20, y + 24, x + 10, y + 27, x + 11, y + 36, NAVY);
  if (shakes >= 4) {
    c.drawLine(x + 10, y - 34, x + 5, y - 25, FOX_SHADE);
    c.drawLine(x + 5, y - 25, x + 11, y - 21, FOX_SHADE);
  }
  if (shakes >= 8) {
    c.drawLine(x + 11, y - 21, x + 4, y - 15, FOX_SHADE);
    c.drawLine(x + 5, y - 25, x - 1, y - 26, FOX_SHADE);
  }
}

inline void drawFox(M5Canvas &c, int x, int foot, float scale, Mood mood, Form form = PLAIN) {
  auto s = [scale](int n) { return (int)roundf(n * scale); };
  auto px = [&](int n) { return x + s(n); };
  auto py = [&](int n) { return foot + s(n); };
  auto ellipse = [&](int dx, int dy, int rx, int ry, uint16_t color) {
    c.fillEllipse(px(dx), py(dy), max(1, s(rx)), max(1, s(ry)), color);
  };
  auto tri = [&](int ax, int ay, int bx, int by, int cx, int cy, uint16_t color) {
    c.fillTriangle(px(ax), py(ay), px(bx), py(by), px(cx), py(cy), color);
  };
  auto line = [&](int ax, int ay, int bx, int by, uint16_t color) {
    c.drawLine(px(ax), py(ay), px(bx), py(by), color);
  };
  auto roundBox = [&](int dx, int dy, int w, int h, int r, uint16_t color) {
    c.fillRoundRect(px(dx), py(dy), max(1, s(w)), max(1, s(h)), max(1, s(r)), color);
  };

  const uint16_t kit = form == LEGEND ? LIME : form == PRO ? rgb(65, 105, 202)
                         : form == FREESTYLER ? rgb(183, 154, 239) : rgb(79, 203, 188);
  const uint16_t trim = form == PRO ? CHALK : NAVY;
  ellipse(0, 0, 37, 5, rgb(36, 106, 89));
  ellipse(27, -15, 16, 10, DARK);
  ellipse(26, -16, 15, 8, FOX_SHADE);
  ellipse(37, -18, 8, 9, DARK);
  ellipse(37, -18, 6, 7, CREAM);
  ellipse(-11, -3, 10, 5, DARK);
  ellipse(11, -3, 10, 5, DARK);
  line(-15, -3, -9, -3, CHALK);
  line(9, -3, 15, -3, CHALK);
  ellipse(-18, -14, 7, 7, DARK);
  ellipse(-18, -14, 5, 5, FOX);
  ellipse(16, -13, 7, 7, DARK);
  ellipse(16, -13, 5, 5, FOX);
  roundBox(-17, -29, 34, 24, 8, DARK);
  roundBox(-15, -28, 30, 20, 7, kit);
  if (form == LEGEND) drawStar(c, x, py(-14), max(2, s(5)), trim);
  else {
    line(-4, -17, 3, -17, trim);
    line(3, -17, -1, -10, trim);
  }

  // Tall ears and a split cream muzzle keep its silhouette recognisable in the games.
  tri(-29, -41, -28, -72, -7, -54, DARK);
  tri(29, -41, 28, -72, 7, -54, DARK);
  tri(-27, -44, -26, -68, -9, -53, FOX_SHADE);
  tri(27, -44, 26, -68, 9, -53, FOX_SHADE);
  tri(-24, -49, -24, -63, -13, -53, CREAM);
  tri(24, -49, 24, -63, 13, -53, CREAM);
  ellipse(0, -40, 30, 21, DARK);
  ellipse(0, -41, 28, 19, FOX);
  ellipse(-13, -34, 14, 10, CREAM);
  ellipse(13, -34, 14, 10, CREAM);
  ellipse(0, -30, 12, 8, CREAM);
  line(-4, -54, -1, -51, FOX_SHADE);
  line(4, -54, 1, -51, FOX_SHADE);
  if (form != PLAIN) {
    roundBox(-25, -54, 51, 5, 2, kit);
    if (form == FREESTYLER) tri(23, -52, 39, -58, 29, -47, kit);
    if (form == LEGEND) drawStar(c, x, py(-53), max(2, s(6)), trim);
  }

  for (int side : {-1, 1}) {
    int eye = side * 11;
    if (mood == TIRED) {
      line(eye - 4, -41, eye + 4, -41, NAVY);
      line(eye - 3, -42, eye + 3, -42, NAVY);
    } else {
      ellipse(eye, -42, 4, mood == READY ? 6 : 4, NAVY);
      ellipse(eye - 1, -44, 1, 1, CHALK);
    }
    if (mood == FLAT) line(eye - side * 4, -51, eye + side * 4, -48, NAVY);
    ellipse(side * 18, -34, 3, 2, rgb(249, 165, 140));
  }
  tri(-4, -37, 4, -37, 0, -33, NAVY);
  if (mood == READY) {
    ellipse(0, -29, 5, 4, NAVY);
    ellipse(0, -27, 2, 1, FOX_SHADE);
  } else if (mood == TIRED) {
    ellipse(0, -28, 3, 3, NAVY);
  } else if (mood == RUSTY) {
    line(-4, -29, 4, -29, NAVY);
  } else {
    line(-4, -27, 0, -30, NAVY);
    line(0, -30, 4, -27, NAVY);
  }
}

}  // namespace football
