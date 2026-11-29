#include "songbook.h"

#include "../engine/engine.h"
#include "../engine/input.h"
#include "../engine/ui.h"

namespace features {
void SongPicker::update(float) {
  if (in.b) choice = (choice + 1) % (book.songs + 1);
  if (in.holdA || in.holdB) return go(home);
  if (!in.a) return;
  if (choice == book.songs) return go(home);
  stage.perform(choice);
}

void SongPicker::draw() {
  if (scene != this) {
    if (scene == &home) home.draw();
    return;
  }
  home.draw();
  bool back = choice == book.songs;
  drawItem(back, back ? T("Back") : songs[choice].name, choice, book.songs + 1);
}

void SongStage::perform(int index) {
  selected = index;
  go(*this);
  sound.play(songs[selected].notes);
}

void SongStage::update(float) {
  bool stopped = in.holdA || in.holdB;
  if (!stopped && (sound.busy() || frameAt - sceneAt < 1500)) return;
  sound.stop();
  skin.finish(stopped);
}

void SongStage::draw() {
  if (scene != this) return home.draw();
  unsigned long t = millis();
  c.fillScreen(rgb(25, 18, 45));
  c.fillTriangle(W / 2 - 8, skin.curtainTop, W / 2 + 8, skin.curtainTop, W / 2 - 50, 190, rgb(60, 50, 90));
  c.fillTriangle(W / 2 + 8, skin.curtainTop, W / 2 + 50, 190, W / 2 - 50, 190, rgb(60, 50, 90));
  c.fillRect(0, 186, W, H - 186, rgb(140, 85, 50));
  c.fillRect(0, 186, W, 3, rgb(190, 130, 80));
  c.fillEllipse(W / 2, 190, 50, 8, rgb(255, 235, 170));
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < 3; i++) c.fillRect(side ? W - 22 + i * 7 : i * 7, skin.curtainTop, 6, 168, i % 2 ? rgb(170, 30, 50) : rgb(200, 40, 60));
  c.fillRect(0, skin.curtainTop, W, 10, rgb(200, 40, 60));
  skin.drawSinger(c, t);
  for (int i = 0; i < 4; i++) drawStar(c, 30 + i * 25, 50 + (int)(sinf(t / 300.0f + i * 1.7f) * 6), 2, GOLDEN);
  skin.drawTopBar();
  const char *name = tr(songs[selected].name);
  c.setFont(font::title());
  if (c.textWidth(name) > W - 8) c.setFont(font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(TFT_WHITE);
  c.drawString(name, W / 2, 208);
  c.setFont(font::small());
  c.setTextColor(rgb(230, 200, 170));
  c.drawString(tr("Hold A: stop"), W / 2, 230);
}
}  // namespace features
