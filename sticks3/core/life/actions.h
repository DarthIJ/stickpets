#pragma once

#include <stdint.h>

struct Pet;
struct Scene;

namespace life {
struct Action {
  const char *id;  // stable lowercase id, never translated
  const char *label;
  uint8_t icon;  // a pet or extension icon
  Scene *scene;  // open a scene, or run an effect in place
  void (*effect)(Pet &) = nullptr;
  const char *(*refusal)(const Pet &) = nullptr;  // null result means the action is allowed
};

void runAction(const Action &action, Pet &p);
}  // namespace life
