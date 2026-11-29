# Touchline Club

A football fox with a ball-patterned egg. Shake it 12 times (A works too), pick a name, and raise it from Rookie to Striker after one day and to Legend, Pro or Free-styler after two. Care over time decides its adult kit; there's no required game score. Every kit keeps the same actions and games.

- **Pasta** and **Rest** refill Energy. Rest is a quick water break instead of a sleep mode. **Train** improves Skill and spends some Energy. **Cheer** lifts Spirit. A on the pitch gives the fox a high paw.
- **Penalty:** tilt the crosshair away from the moving keeper, shake up to four times for a faster kick, and press A to shoot. You get five kicks or 22 seconds. You can kick without shaking.
- **Keepy-uppy:** tilt the fox under the landing ring to head the ball back up. A miss starts a fresh drop, so there's no wait for a new game. Each round gives you five chances to touch the ball.
- Completed rounds give a little Skill (Penalty) or Spirit (Keepy-uppy) even if you don't score. Successful play earns stars and records a best score for each game.

## Notes from following the kit

- `MAKE-A-PET.md:7` gets a Catch reskin running, not a new game's rules. `DESIGN.md:123–130` explains why changing a skin won't change scoring or timing, but there isn't a worked example of a game that implements `Game` from scratch. I used `core/games/game.h:19–30` for the contract and kept both football games in `games.cpp`: Catch doesn't return the same ball to the air, and Shake Meter has no aiming or shot.
- Both custom games use the same `PlayFlow` as the starter. Each [`GAMES` row in `main.cpp`](main.cpp) gives the game, picker label and icon, saved best field, and what to do on a completed round. The shared flow handles the picker, countdown, round, result, and saving scores and stars. Holding B during the countdown or game returns home without banking a result.
- The first adult form is reserved, as in `extensions/starter/life.cpp`. In `core/life/rules.cpp`, a good minute means the care fields average above 55. The form thresholds compare fractions of good minutes, not the latest needs. I used Energy, Skill and Spirit as the care fields, with no sickness or mistake penalties.
- `core/life/rules.cpp` combines a mood’s need and extra rule with OR, so each fox mood has a single trigger.
- `NAVY` collided with the device build's global M5GFX colour. Keeping the rendering code and icons in the `football` namespace avoids this; both action and game rows take icon IDs as `uint8_t`.
- The countdown and result drawing hooks keep the shared timer and score layouts but let this pet paint navy titles, put a second control hint on the countdown, and show the fox on the result. At 135 pixels the first egg prompt ran edge to edge and the Keepy-uppy title ran into its score; the final screens shorten the prompt and use a smaller font for the longer game title.
- An `expect` immediately after `clock` can see the old state. `sim/src/sim.cpp:306–316` moves the clock without advancing a frame, and `core/engine/engine.cpp:181–186` ticks life on the next frame. Like `extensions/starter/check.sim:15–16`, the replay waits after a clock jump. `sim/src/sim.cpp:289–304` also adds time after presses and shakes, which matters when timing kicks against the moving keeper.
