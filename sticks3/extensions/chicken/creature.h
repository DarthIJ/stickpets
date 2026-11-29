#pragma once

#include "engine/ui.h"
#include "pet.h"

namespace chicken {

inline constexpr uint16_t BLUSH = rgb(255, 166, 163);

void drawMeadow(M5Canvas &c, bool night);
void drawEgg(M5Canvas &c, int shakes);
void drawChick(M5Canvas &c, int x, int footY, Mood mood);
void drawHen(M5Canvas &c, int x, int footY, Mood mood);

}  // namespace chicken
