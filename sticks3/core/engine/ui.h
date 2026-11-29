#pragma once

#include <Arduino.h>
#include <M5Unified.h>

#include "../stickpets/language.h"
#include "fonts.h"

extern M5Canvas c;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }

inline constexpr int W = 135, H = 240;
inline constexpr uint16_t INK = rgb(58, 36, 64), PANEL = rgb(36, 30, 54), PANEL_HI = rgb(70, 60, 100);
inline constexpr uint16_t LEAF = rgb(70, 190, 80), GOLDEN = rgb(255, 205, 60);

inline void drawStar(M5Canvas &c, int x, int y, int r, uint16_t color) {
  float a = -PI / 2;
  int px[10], py[10];
  for (int i = 0; i < 10; i++, a += PI / 5) {
    float rr = i % 2 ? r * 0.45f : r;
    px[i] = x + cosf(a) * rr, py[i] = y + sinf(a) * rr;
  }
  for (int i = 0; i < 10; i += 2) {
    c.fillTriangle(x, y, px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10], color);
    c.fillTriangle(x, y, px[i], py[i], px[(i + 9) % 10], py[(i + 9) % 10], color);
  }
}

inline void drawHeart(M5Canvas &c, int x, int y, float s, uint16_t color) {
  c.fillCircle(x - 3 * s, y, 3.4f * s, color);
  c.fillCircle(x + 3 * s, y, 3.4f * s, color);
  c.fillTriangle(x - 6.3f * s, y + 1 * s, x + 6.3f * s, y + 1 * s, x, y + 8 * s, color);
}

// An eighth note, its head at (x, y).
inline void drawMusicNote(M5Canvas &c, int x, int y, uint16_t color) {
  c.fillEllipse(x, y, 4, 3, color);
  c.fillRect(x + 3, y - 12, 2, 12, color);
  c.fillTriangle(x + 4, y - 12, x + 10, y - 7, x + 4, y - 8, color);
}

inline void drawBattery(M5Canvas &c, int x, int y, int level, bool charging) {
  c.drawRect(x, y, 16, 8, TFT_WHITE);
  c.fillRect(x + 16, y + 2, 2, 4, TFT_WHITE);
  uint16_t color = level < 20 ? TFT_RED : level < 40 ? TFT_YELLOW : TFT_GREENYELLOW;
  c.fillRect(x + 2, y + 2, max(1, 12 * level / 100), 4, color);
  if (charging) c.fillTriangle(x + 9, y - 1, x + 5, y + 4, x + 9, y + 4, TFT_YELLOW), c.fillTriangle(x + 7, y + 3, x + 11, y + 3, x + 7, y + 9, TFT_YELLOW);
}

// A rounded speech bubble with a tail pointing down at (x, tailY), saying tr(text).
inline void drawBubble(M5Canvas &c, const char *text, int x, int tailY) {
  text = tr(text);
  font::fitTranslation(c, text, W - 18, {font::title(), font::body()});
  int w = min(W - 4, (int)c.textWidth(text) + 14), h = 22;
  int bx = constrain(x - w / 2, 2, W - w - 2), by = tailY - h - 6;
  c.fillRoundRect(bx - 1, by - 1, w + 2, h + 2, 9, INK);
  c.fillRoundRect(bx, by, w, h, 8, TFT_WHITE);
  c.fillTriangle(x - 5, by + h - 1, x + 5, by + h - 1, x, by + h + 6, TFT_WHITE);
  c.setTextColor(INK);
  c.setTextDatum(middle_center);
  font::Box box(bx, by, bx + w, by + h);
  c.drawString(text, bx + w / 2, by + h / 2 + 1);
}

// A progress bar, with low values shown in red.
inline void drawBar(M5Canvas &c, int x, int y, int w, float value, uint16_t color) {
  c.fillRoundRect(x, y, w, 7, 3, rgb(70, 60, 90));
  int fill = max(0.0f, value) * (w - 2) / 100;
  if (fill > 0) c.fillRoundRect(x + 1, y + 1, fill, 5, 2, value < 25 ? rgb(255, 80, 80) : color);
}

inline void drawPlayIcon(M5Canvas &c, int x, int y) {
  c.fillRoundRect(x - 13, y - 7, 26, 15, 6, rgb(120, 120, 140));
  c.fillRect(x - 9, y - 1, 7, 3, TFT_WHITE), c.fillRect(x - 7, y - 3, 3, 7, TFT_WHITE);
  c.fillCircle(x + 5, y + 2, 2, rgb(255, 80, 80)), c.fillCircle(x + 9, y - 2, 2, rgb(80, 200, 255));
}

inline void drawSleepIcon(M5Canvas &c, int x, int y) {
  c.fillCircle(x, y, 11, rgb(255, 235, 140));
  c.fillCircle(x + 6, y - 4, 10, PANEL_HI);
}

inline void drawStatsIcon(M5Canvas &c, int x, int y) {
  c.fillRect(x - 11, y + 2, 5, 9, LEAF), c.fillRect(x - 3, y - 4, 5, 15, GOLDEN), c.fillRect(x + 5, y - 10, 5, 21, rgb(255, 110, 140));
}

inline void drawSettingsIcon(M5Canvas &c, int x, int y) {
  for (int i = 0; i < 8; i++) c.fillCircle(x + cosf(i * PI / 4) * 10, y + sinf(i * PI / 4) * 10, 3, rgb(190, 190, 210));
  c.fillCircle(x, y, 9, rgb(190, 190, 210)), c.fillCircle(x, y, 4, PANEL_HI);
}

inline void drawBackIcon(M5Canvas &c, int x, int y) {
  c.fillTriangle(x - 10, y, x - 2, y - 8, x - 2, y + 8, TFT_WHITE);
  c.fillRect(x - 2, y - 3, 12, 6, TFT_WHITE);
}

// These show tr() of the words they're given.
void drawPickerFrame(int top);
void drawPickerLabel(int top, const char *label, int index, int count);
void drawCard(const char *title, uint16_t color);
void drawCountdown(const char *title, const char *help, const char *controls);
void drawResult(const char *title, int score, uint16_t best, bool newBest, int stars, uint16_t totalStars);
