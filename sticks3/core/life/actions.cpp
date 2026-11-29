#include "actions.h"

#include "../engine/engine.h"

namespace life {
void runAction(const Action &action, Pet &p) {
  const char *line = action.refusal ? action.refusal(p) : nullptr;
  if (line) {
    say(line);
    sound.play(jingle::nope);
  } else if (action.scene) {
    go(*action.scene);
  } else {
    action.effect(p);
  }
}
}  // namespace life
