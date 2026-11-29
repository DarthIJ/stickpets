# Robot Buddy

Shake the pod or tap A to wake it, then pick a name. On the workshop screen, A says hello and B opens the menu. Charge and Oil refill the matching meters. Shake out bugs (or tap A six times) to raise Fun, or play a game:

- **Beep Sequence:** Watch the lights, then copy them with A for the circle and B for the diamond. Every round adds one beep. Two completed rounds earn a star.
- **Code Path:** A rolls forward one tile; B turns right without moving. Guide the arrow to the battery on three boards. Bumps cost nothing; each battery earns a star. Hold B to leave a game.

The Kit becomes a Rookie at eight hours and is old enough to become an adult at one day. Its care so far decides whether it's gold **Shiny**, copper **Rusty-cool**, or lavender **Patched** with a mint repair patch. Even a glitchy bot recovers with care. Stars are for games, not for buying parts.

## Adding a game

Put a row in `GAMES` in [`main.cpp`](main.cpp) with the game, picker label, icon, and best-score member. The shared [`PlayFlow`](../../core/games/play.h) handles the picker, countdown, round, result, and saving. Add new best-score fields to `pet.h` and the save/load code in `life.cpp`, as described in [Make your own pet](../../MAKE-A-PET.md).

Beep Sequence uses a Memory skin; [`CodePath`](games.cpp) implements `Game` for grid movement (`update` returns **false** at the end).

## What the recipe didn't show

Paths and lines below are relative to `sticks3/`.

- The robot snippet at `DESIGN.md:219` uses `I_PLUG`, but it isn't an engine icon. `core/life/actions.h:7–12` only forward-declares the icon type. `extensions/starter/main.cpp:10` showed how to define pet-local IDs. Likewise, M5GFX exports `ORANGE` (`.pio/libdeps/sim-robot/M5GFX/src/M5GFX.h:166`), which made the first palette fail to compile until I named the robot's shade `PEACH`.
- The plain form goes first, followed by earned forms; see the example in `extensions/starter/life.cpp`. `core/life/rules.cpp:92–100,110–117` skips the plain entry and picks an earned form *once*, after catching up to the current time, not to the birthday. The smoke script services Bolt halfway through its first day so it can grow up Shiny. `core/life/rules.cpp:10–15` combines a mood's need and extra predicate with **OR**. Robot uses one trigger per row.
- The robot accepts A or a shake for both hatching and shaking out bugs. `core/engine/engine.cpp:74–81,192–195` resets the shared picker state before the outgoing scene draws one more frame. Robot's name picker draws the incoming home screen on that transition. The shared Play picker only redraws its selection while it is still active.
- `core/games/memory.cpp:31,45` fixes the input time at two seconds per button; `core/games/memory.h:11–23` lets a skin change words and art but not timing. I kept that pace and the timer bar. The lit pad reached the template's A/B labels (`core/games/memory.cpp:76–86`), so Robot leaves those labels empty and draws them above the pads. The script transcribes its patterns from screenshots of a fresh seeded run (`sim/src/sim.cpp:691`).
- The shared countdown and result cards use a fixed pink title bar and bold title without a width check (`core/engine/ui.cpp:23–47`). Robot keeps their timing and score layout, then draws its own teal header with a smaller font for long titles using the countdown and result hooks. Countdown help is also one unwrapped line: “Copy the lights!” touched both screen edges, so the game now says “Copy me!”.
