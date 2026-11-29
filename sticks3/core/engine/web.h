#pragma once

#include "scene.h"

struct UpdatingScene;
String clockText();

// The app formats its part of /state and can supply one extra /press command for testing.
void beginWeb(UpdatingScene &updating, void (*formatState)(char *, size_t),
              const char *extraKey = nullptr, bool (*extraPress)(const String &) = nullptr);

// What /state and /screen.bmp answer, for the stick link too (link.h). They read the game: call them on its loop only.
const size_t STATE_TEXT = 768;
extern const size_t SCREEN_BMP;
void stateText(char *text, size_t size);
void screenBmp(uint8_t *out);  // SCREEN_BMP bytes
