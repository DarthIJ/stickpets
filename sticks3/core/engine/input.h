#pragma once

struct Frame {
  bool a, b, holdA, holdB, shake;
  float tilt;
};

extern Frame in;
extern float shakeLevel;

// Button presses from the web page, and counts for /state.
extern char injected;
extern int pressesA, pressesB, shakes;

void readAccel(float &ax, float &ay, float &az);
