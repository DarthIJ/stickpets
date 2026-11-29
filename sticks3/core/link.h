#pragma once

struct UpdatingScene;

// The stick link (../studio/STICK-LINK.md): the stick calls the Studio, says hello with its /state, sends its screen,
// and pulls the version the Studio offers. See link.cpp.
namespace studio {
void begin(UpdatingScene &updating);  // after net::begin(): with a Studio paired, starts the link's own task
void loop();                          // on the game's loop, every frame
bool downloading();                   // an offered version is downloading, or in and about to start
}  // namespace studio
