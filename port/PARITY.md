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

## Small life, one by one (audit of 23 December)

"seen" = in a picture today, not forced unless said. "-" = not photographed; it may well work. Sheets build/live/parity.jpg, pigeons.jpg, audit-paris.jpg, audit-sf.jpg (the audit sheets are from before the 10:55 light change).

| Feature | Paris | San Francisco |
|---|---|---|
| fire truck, bus | both seen | seen |
| police, garbage truck, ambulance | - | drawn nearby by the log, no picture |
| wheelchair, pram, skater | - | seen |
| dog on a lead | seen | logged, no picture |
| pigeons | seen at 2 m (new skin) | seen |
| gulls | - | seen |
| steam, bag | seen | seen |
| heron (forced), jackdaws, fox | seen | - |
| parrots | - | seen (forced) |
| helicopter, balloon (forced) | seen | balloon seen, helicopter - |
| fixed balloon, zoo animals | seen | - |
| volleyball, basketball, tennis | seen | seen |
| soccer, rugby, padel, handball | seen; bushes stand on the rugby pitch at 48.81979,2.33103 | padel seen |
| American football | none here | seen, ball not close up |
| table tennis, petanque, skate park players | tables and grounds seen EMPTY: likely because sim/extra_games.hpp was not included (now in people_port.cpp; not built or seen) | the same | (23 Dec night: petanque players SEEN in Paris; table tennis, skate and SF still not)
| runners (arms: hands held together in front, little swing) | seen | seen |
| cyclists, motorcycles | seen | cyclist seen |
| player's rider, his own view | rider seen (older build); own view not seen | dark jacket, not brown (pick 5 not proven applied); rider's eyes seen |
| squirrels, zoo (giraffe, lion, swan) | zoo seen; squirrel drawn by the log, not made out | - (zoo: nothing named found at 37.7321,-122.5015) |
| children, sea lions, beach people on sand | - | - (walkers by Aquatic Park: ordinary clothes) |
| scooters, buskers, cats, rats, murals, graffiti, playgrounds, markets, open doors, curtains | - (buskers: camera on them, none to be made out) | - (murals: logged, no picture) |

Numbers against the TypeScript: 698 constants share a name, 47 differ, nearly all unrelated; vehicle mixes and dog shares are equal. On purpose different: BIRD_TOWN .5 adds small parties of pigeons (and gulls in San Francisco) in streets; two-wheelers are drawn to 120 m, not 200.

## Open, seen in the game

- **White trees and leaves (ml1 only, likely the same on any Linux desktop GL):** ASTC textures are not supported there. Not seen on the Mac.
- **Night is washed out:** buildings and street near white after "Night" + "Restart ride" (looked at with rain on).
- **Cable car at California and Powell did not move for over 10 minutes with the rider in it.** Likely the end-of-track wait (as in `life.ts`: it stays while the rider is within
  160 m of both ends), not proven. The port's automatic get-off should release him; with the test's auto-boarding this could not be told apart from boarding again.
- **Tour start at the Ferry Building:** at 0 W the chase camera stood inside a wall until the rider moved.
- Two stale shader variants fail to bake now and then (`vPaint`), and the game then says it is baking missing shaders.
- The speed on the HUD keeps its last value while paused.
