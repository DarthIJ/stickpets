#include "screens.h"

#include "../net.h"
#include "../stickpets/registry.h"
#include "engine.h"
#include "input.h"
#include "ui.h"

bool countdownDone() {
  unsigned long t = millis() - sceneAt;
  static int lastBeep = -1;
  int n = 3 - t / 700;
  if (n != lastBeep && n > 0) M5.Speaker.tone(660, 90), lastBeep = n;
  if (t < 2100) return false;
  lastBeep = -1;
  M5.Speaker.tone(1320, 200);
  return true;
}

bool ResetRow::update(bool chosen) {
  // Deliberate: hold A for 3 seconds.
  if (!chosen || !M5.BtnA.isPressed()) return held = 0, false;
  if (!held) held = millis();
  if (millis() - held <= 3000) return false;
  held = 0;
  if (reset.egg()) return go(confirm), true;
  stickpets::registry.runNewEgg();  // the extensions' records first: the pet's new egg saves
  go(reset.newEgg());
  return true;
}

String ResetRow::text() const {
  char text[40];
  if (held) return snprintf(text, sizeof text, tr("Hold... %lu"), 3 - (millis() - held) / 1000), text;
  return tr(reset.egg() ? T("Full reset (hold A)") : label);
}

// Asked once more, after the hold: A wipes, B keeps. A button still held from the hold doesn't count.
void ResetRow::Confirm::update(float) {
  if (in.b || in.holdB) return go(back);
  if (in.a && frameAt - sceneAt > 500) stickpets::registry.runFullReset(), go(reset.wipe());
}

void ResetRow::Confirm::draw() {
  if (scene != this) return;
  drawCard(T("Full reset?"), rgb(150, 60, 70));
  c.setFont(font::body());
  c.setTextDatum(middle_center);
  c.setTextColor(TFT_WHITE);
  const char *lines[] = {T("Wipe all stars,"), T("best scores and"), T("everything saved?")};
  for (int i = 0; i < 3; i++) c.drawString(tr(lines[i]), W / 2, 64 + i * 20);
  c.setTextColor(rgb(170, 160, 200));
  c.drawString(tr("Wi-Fi stays."), W / 2, 136);
  c.setFont(font::small());
  c.setTextColor(rgb(255, 150, 150));
  c.drawString(tr("A: wipe everything"), W / 2, 196);
  c.setTextColor(TFT_WHITE);
  c.drawString(tr("B: keep it"), W / 2, 212);
}

void SettingsScene::update(float) {
  Scene &back = isEgg() ? egg : home;
  if (in.b) choice = (choice + 1) % 5;
  if (in.holdB) return go(back);
  if (reset.update(choice == 3)) return;
  if (!in.a) return;
  if (choice == 0) volume = (volume + 1) % 3, sound.setVolume(volume), save(), sound.play(jingle::chirp);
  if (choice == 1) stayAwake = !stayAwake;
  if (choice == 2) go(sensor);
  if (choice == 4) go(back);
}

void SettingsScene::draw() {
  if (scene != this) return;
  drawCard(T("Settings"), rgb(90, 90, 120));
  c.setFont(font::body());
  c.setTextDatum(middle_left);
  static const char *const SOUND_NAMES[] = {T("Off"), T("Quiet"), T("Normal")};
  String rows[] = {String(tr("Sound: ")) + tr(SOUND_NAMES[volume]),
                   String(tr("Stay awake: ")) + (stayAwake ? tr("On") : tr("Off")), tr("Sensor test"), reset.text(),
                   tr("Back")};
  for (int i = 0; i < 5; i++) {
    int y = 46 + i * 25;
    if (i == choice) c.fillRoundRect(3, y - 11, W - 6, 22, 6, PANEL_HI);
    c.setTextColor(i == 3 ? rgb(255, 150, 150) : TFT_WHITE);
    font::Box box(3, y - 11, W - 3, y + 11);
    font::fit(c, rows[i].c_str(), W - 13, {font::body(), font::small()});
    c.drawString(rows[i], 10, y);
  }
  c.setTextColor(rgb(170, 160, 200));
  c.setFont(font::small());
  c.setTextDatum(top_left);
  c.drawString(tr("Wi-Fi: sticks3.local"), 6, 170);
  c.drawString(tr(net::address().c_str()), 6, 182);
  c.drawString(tr("A: choose   B: next"), 6, 210);
  c.drawString(tr("Hold B: back"), 6, 222);
}

// Sensor test: the motion sensor live.
void SensorsScene::update(float) {
  if (in.shake) jolts++;
  peakJolt = max(peakJolt * 0.98f, shakeLevel);
  if (in.holdB) return go(back);
}

void SensorsScene::draw() {
  if (scene != this) return;
  drawCard(T("Sensor test"), rgb(60, 140, 120));
  float ax, ay, az;
  readAccel(ax, ay, az);
  c.setFont(font::body());
  c.setTextDatum(top_left);
  c.setTextColor(TFT_WHITE);
  const char *axes[] = {"x", "y", "z"};
  float values[] = {ax, ay, az};
  for (int i = 0; i < 3; i++) {
    c.drawString(String(axes[i]) + " " + String(values[i], 2), 6, 36 + i * 17);
    int mid = 98, len = constrain(values[i], -1.5f, 1.5f) * 22;
    c.drawFastVLine(mid, 40 + i * 17, 9, rgb(120, 110, 150));
    c.fillRect(min(mid, mid + len), 41 + i * 17, abs(len), 7, i == 0 ? rgb(255, 140, 40) : i == 1 ? LEAF : rgb(110, 180, 255));
  }
  // A ball that rolls with the tilt.
  c.drawRoundRect(6, 92, W - 12, 34, 8, rgb(120, 110, 150));
  int bx = constrain(W / 2 + in.tilt * (W / 2 - 18), 18, W - 18);
  c.fillCircle(bx, 109, 9, GOLDEN);
  c.drawString(String(tr("Tilt ")) + String(in.tilt, 2), 6, 130);
  {
    font::Box box(0, 140, 68, 160);  // the shake bar starts at 70
    String shakes = String(tr("Shakes ")) + jolts;
    font::fitTranslation(c, shakes.c_str(), 62, {font::body(), font::small()});
    c.drawString(shakes, 6, 148);
  }
  drawBar(c, 70, 152, 58, min(100.0f, peakJolt * 50), peakJolt > 0.8f ? GOLDEN : rgb(120, 230, 220));
  c.setFont(font::small());
  c.setTextColor(rgb(170, 160, 200));
  c.drawString(tr("Hold B: back"), 6, 222);
}

void UpdatingScene::showProgress(unsigned done, unsigned total) {
  M5.Display.setBrightness(BRIGHT);
  c.fillScreen(PANEL);
  c.setFont(font::title());
  c.setTextColor(TFT_WHITE);
  c.setTextDatum(middle_center);
  c.drawString(tr("Updating..."), W / 2, 100);
  drawBar(c, 12, 124, W - 24, done * 100.0f / total, GOLDEN);
  c.pushSprite(0, 0);
}
