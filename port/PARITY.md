# The C++ game as a player uses it (2026-12-23)

Seen how: **game** = the windowless game on ml1 (Linux, GL), driven with keys, clicks and fingers, state read back and pictures looked at;
**soak** = headless `cityride --ride-smoke=600`; **no** = not tried. "ok" means only what the row says was seen.
Grand Theft Bicycle is left out. The older audit against the TypeScript game is in git (`PARITY.md` of 2026-12-22); it was code reading and is out of date.

| Feature | Paris | San Francisco | Seen how |
|---|---|---|---|
| Free ride hands off, 10 min, seeds 3, 11, 5 | ok | ok | soak: no NaN, no stall, longest standstill 4 s |
| Tour: pick, start, follow hands off | ok, all 7 stops and the end card (Seine) | ok to stop 4 of 9 (Embarcadero) | game |
| Delivery: offer, Y, pick up, drop off, pay, next offer | ok | ok (pay seen; next offer not watched) | game |
| Refuse an offer (X) | ok | no | game |
| Steer by hand, brake, let go | ok | no | game |
| Map: open, drag, zoom, search, "Go here" | ok; "Go here" jumps there, it does not ride there | no | game |
| Three views, fly mode, pause and look round | ok | no | game |
| Settings: every page walked, choices stepped | ok, no crash | no | game; values that wait for a restart were checked only for weather and time |
| Time of day, weather (after "Restart ride") | rain ok; night far too bright | no | game |
| Credits page (About > Everybody's work), 1000x625 and 390x844 | ok: keys, wheel, finger to the end | same page, not opened there | game |
| Change city from the menu | ok | ok | game |
| Ferris wheel: board, ride, put down | ok | n/a | game |
| Balloon: go up (O), come down | ok | n/a | game |
| Cable car: board, ride, get off; junctions turn green for it | n/a | ok; crawls in traffic; stood still at one spot (below) | game, `green=` rose 1223 -> 5863 while aboard |
| Streetcar | no | seen arriving, not boarded | game |
| Gondola, funicular | no | no | |
| Sound | none | none | not built |

## Open, seen in the game

- **White trees and leaves (ml1 only, likely the same on any Linux desktop GL):** ASTC textures are not supported there. Not seen on the Mac.
- **Night is washed out:** buildings and street near white after "Night" + "Restart ride" (looked at with rain on).
- **Cable car at California and Powell did not move for over 10 minutes with the rider in it.** Likely the end-of-track wait (as in `life.ts`: it stays while the rider is within
  160 m of both ends), not proven. The port's automatic get-off should release him; with the test's auto-boarding this could not be told apart from boarding again.
- **Tour start at the Ferry Building:** at 0 W the chase camera stood inside a wall until the rider moved.
- Two stale shader variants fail to bake now and then (`vPaint`), and the game then says it is baking missing shaders.
- The speed on the HUD keeps its last value while paused.
