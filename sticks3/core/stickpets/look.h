#pragma once

#include <stdint.h>

namespace m5gfx { class M5Canvas; }

namespace stickpets {

enum class Expression : uint8_t { HAPPY, NEUTRAL, SAD, SICK, ASLEEP };
struct Anchor { int x, y, width; };

// Each pet supplies these. Size 1 is its size at home; fixed-size art can ignore size.
void drawPet(m5gfx::M5Canvas &c, int x, int foot, float size, Expression e);
Anchor petHead(int x, int foot, float size);  // where a hat can sit on that portrait

enum class Reward : uint8_t { FUN, FOOD, REST };
void reward(Reward kind, float amount);  // the pet adjusts its needs; the caller saves

}  // namespace stickpets
