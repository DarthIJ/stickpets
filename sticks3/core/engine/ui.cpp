#include "ui.h"

#include "scene.h"

// A bottom panel with one item: arrows, its icon and its name, and dots for where it is in the list.
void drawPickerFrame(int top) {
  c.fillRect(0, top, W, H - top, PANEL);
  c.fillRoundRect(4, top + 3, W - 8, 30, 8, PANEL_HI);
}

void drawPickerLabel(int top, const char *label, int index, int count) {
  label = tr(label);
  c.setFont(font::title());
  if (c.textWidth(label) > W - 46) font::fitTranslation(c, label, W - 46, {font::body(), font::small()});  // long: smaller
  c.setTextDatum(middle_left);
  c.setTextColor(TFT_WHITE);
  font::Box box(42, top + 3, W - 4, top + 33);
  c.drawString(label, 42, top + 18);
  for (int i = 0; i < count; i++) {
    int x = W / 2 - (count - 1) * 4 + i * 8;
    c.fillCircle(x, H - 6, i == index ? 2 : 1, i == index ? TFT_WHITE : rgb(120, 110, 150));
  }
}

void drawCard(const char *title, uint16_t color) {
  c.fillScreen(PANEL);
  c.fillRoundRect(0, 0, W, 30, 0, color);
  title = tr(title);
  font::fitTranslation(c, title, W - 4, {font::title(), font::body()});
  c.setTextDatum(middle_center);
  c.setTextColor(TFT_WHITE);
  font::Box box(0, 0, W, 30);
  c.drawString(title, W / 2, 15);
}

void drawCountdown(const char *title, const char *help, const char *controls) {
  drawCard(title, rgb(255, 120, 160));
  c.setTextDatum(middle_center);
  c.setTextColor(TFT_WHITE);
  help = tr(help);
  font::fitTranslation(c, help, W - 4, {font::title(), font::body(), font::small()});
  c.drawString(help, W / 2, 70);
  c.setFont(&fonts::FreeSansBold24pt7b);
  c.drawString(String(max(1, 3 - (int)((millis() - sceneAt) / 700))), W / 2, 140);
  c.setFont(font::small());
  c.setTextColor(rgb(170, 160, 200));
  c.drawString(tr(controls), W / 2, 220);
}

void drawResult(const char *title, int score, uint16_t best, bool newBest, int stars, uint16_t totalStars) {
  drawCard(title, rgb(255, 120, 160));
  c.setTextDatum(middle_center);
  c.setTextColor(TFT_WHITE);
  c.setFont(font::body());
  c.drawString(tr("Score"), W / 2, 44);
  c.setFont(&fonts::FreeSansBold24pt7b);
  c.drawString(String(score), W / 2, 74);
  c.setFont(font::body());
  if (newBest && millis() / 300 % 2) c.setTextColor(GOLDEN);
  char text[48];
  snprintf(text, sizeof text, tr("Best %u"), (unsigned)best);
  c.drawString(newBest ? tr("NEW BEST!") : text, W / 2, 104);
  c.setTextColor(TFT_WHITE);
  for (int i = 0; i < min(stars, 10); i++) drawStar(c, W / 2 - (min(stars, 10) - 1) * 6 + i * 12, 126, 5, GOLDEN);
  snprintf(text, sizeof text, stars == 1 ? tr("+%d star") : tr("+%d stars"), stars);
  c.drawString(stars ? text : tr("No stars this time"), W / 2, 146);
  c.setTextColor(rgb(170, 160, 200));
  snprintf(text, sizeof text, tr("You have %u"), (unsigned)totalStars);
  c.drawString(text, W / 2, 162);
  c.setTextColor(TFT_WHITE);
}
