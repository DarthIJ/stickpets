#pragma once

#include <Arduino.h>
#include <M5Unified.h>

#include "note.h"

// Short chiptune jingles, played a note at a time from loop() so nothing waits for them.

namespace jingle {
const Note click[] = {{2200, 12}, {0, 0}};
const Note chirp[] = {{1400, 40}, {1900, 60}, {0, 0}};
const Note crunch[] = {{220, 45}, {0, 35}, {200, 45}, {0, 35}, {240, 45}, {0, 0}};
const Note call[] = {{1046, 90}, {0, 60}, {1046, 90}, {0, 60}, {1318, 160}, {0, 0}};
const Note levelUp[] = {{523, 110}, {659, 110}, {784, 110}, {1046, 260}, {0, 80}, {784, 90}, {1046, 360}, {0, 0}};
const Note hatch[] = {{392, 80}, {523, 80}, {659, 80}, {784, 80}, {1046, 80}, {1318, 80}, {1568, 300}, {0, 0}};
const Note star[] = {{1568, 60}, {2093, 140}, {0, 0}};
const Note gameOver[] = {{784, 160}, {659, 160}, {523, 160}, {392, 400}, {0, 0}};
const Note goodNight[] = {{784, 220}, {659, 220}, {523, 220}, {392, 500}, {0, 0}};
const Note goodMorning[] = {{523, 120}, {659, 120}, {784, 120}, {1046, 220}, {0, 0}};
const Note sick[] = {{330, 180}, {311, 180}, {294, 360}, {0, 0}};
const Note splash[] = {{1800, 25}, {1200, 25}, {2200, 25}, {0, 0}};
const Note bump[] = {{140, 120}, {0, 0}};
const Note jump[] = {{600, 40}, {900, 60}, {0, 0}};
const Note nope[] = {{300, 90}, {0, 40}, {250, 140}, {0, 0}};
// An alarm clock ringing: brring-brring, twice.
const Note alarm[] = {{1760, 50}, {1480, 50}, {1760, 50}, {1480, 50}, {1760, 50}, {1480, 50}, {0, 200},
                      {1760, 50}, {1480, 50}, {1760, 50}, {1480, 50}, {1760, 50}, {1480, 50}, {0, 0}};
const Note stir[] = {{392, 70}, {440, 110}, {0, 0}};
// The Hot Potato boom: a thump that falls and fades. Small speakers play deep notes quietly, so it starts with a
// sharp click and a mid note before it rumbles down.
const Note boom[] = {{1800, 15}, {420, 70}, {300, 90}, {220, 110}, {170, 130}, {130, 160}, {105, 200}, {0, 0}};
// A good result that isn't a new best: cheerful and short (the old "game over" fall is for no luck at all).
const Note nice[] = {{659, 90}, {784, 90}, {1046, 220}, {0, 0}};
// A gentle "oops": two soft notes, down.
const Note oops[] = {{440, 110}, {349, 220}, {0, 0}};
// Time's up in a party game: a cheerful fall, not a growl.
const Note timesUp[] = {{988, 110}, {784, 110}, {587, 110}, {392, 300}, {0, 0}};
// A quick swish: skip, or a quick hop.
const Note swish[] = {{700, 25}, {500, 35}, {0, 0}};
const Note buzz[] = {{110, 250}, {90, 450}, {0, 0}};
// The sample when the sound setting changes: three rising notes, so the level can be judged.
const Note sample[] = {{784, 110}, {988, 110}, {1319, 200}, {0, 0}};
const Note la[] = {{659, 160}, {784, 160}, {880, 320}, {0, 0}};
}  // namespace jingle

struct Sound {
  const Note *notes = nullptr;
  unsigned long nextAt = 0;
  uint8_t volume = 2;
  bool muted = false;  // while the microphone has the audio chip: a tone would start the speaker under it

  void begin(uint8_t level) {
    M5.Speaker.begin();
    setVolume(level);
  }
  // The speaker's volume (of 255) for each setting: Off, Quiet, Normal, and optionally Loud.
  // Keep it under 75 % on battery: louder can reset the stick (M5Stack's note for
  // the StickS3), so Loud steps back to Normal while the battery is weak and not charging.
  static constexpr uint8_t THREE_LEVELS[] = {0, 70, 150};
  const uint8_t *levels = THREE_LEVELS;
  uint8_t levelCount = 3;
  bool weakBattery = false;
  void setVolume(uint8_t level) {
    volume = level < levelCount ? level : 2;
    M5.Speaker.setVolume(volume == 3 && weakBattery ? levels[2] : levels[volume]);
  }
  // A single tone, through the same rules as play(): Off and the microphone's turn are silent.
  void tone(uint16_t freq, uint32_t ms) {
    if (!volume || muted) return;
    M5.Speaker.tone(freq, ms);
  }
  void play(const Note *n) {
    if (!volume || muted) return;
    notes = n;
    nextAt = 0;
  }
  void update() {
    if (!notes || muted || millis() < nextAt) return;
    if (!notes->ms) {
      notes = nullptr;
      return;
    }
    if (notes->freq) M5.Speaker.tone(notes->freq, notes->ms);
    nextAt = millis() + notes->ms;
    notes++;
  }
  bool busy() const { return notes != nullptr; }
  void stop() {
    notes = nullptr;
    if (!muted) M5.Speaker.stop();
  }
};
