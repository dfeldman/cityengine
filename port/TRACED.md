# The new renderer moves into port/ (branch `port-traced`, started 2026-12-22)

The owner's decision: the look of `research/teststreet` (traced sun, bounced light, reflections, scanned materials, real cars and people) REPLACES the port's drawing. Everything else in the port stays: map, search, tours, deliveries, traffic, transit, animals, aircraft, landmarks, bridges, furniture. The rider becomes FREE.

**Where.** Work only in this working copy: `/Users/dfeldman/cityengine/.claude/worktrees/port-traced`. The main checkout is other people's: read only. City data and assets are not in git: read them from `/Users/dfeldman/cityengine` (`ENGINE_REPO`, or absolute paths; never copy them, the disk has 40 GB left). The test street's sources are in `/Users/dfeldman/cityengine/research/teststreet`.
**Builds.** One build folder each: `port/build/<helper>` (a few GB at most; never `port/build/engine`, that is the integrator's). At most 4 threads each.
**Commits.** Only the integrator commits, and only on `port-traced`. Nothing is pushed.
**Shared files.** `app.cpp`, `app.hpp`, `CMakeLists.txt`, `options.cpp`: small edits only, each marked by what it is for; re-read right before you edit.

## Pieces
| Piece | Owner | New files |
|---|---|---|
| Lighting: height-grid tracing for sun, sky and reflections, probes, frame blending, adapting exposure, in `engine/src` | integrator | `engine/src/traced.*`, `engine/shaders/traced*` |
| The height grid that follows the rider, from the port's own tiles: ground, buildings, tree crowns, deck layer | grid helper | `geo/trace_grid.hpp`, `tests/trace_grid_test.cpp` |
| Free rider with self-riding when no one steers | ride helper | `geo/ride/free_rider.hpp`, `tests/free_rider_test.cpp` |
| Traffic, buses, people react to a free rider; good-looking lights | traffic helper | `geo/sim/free_watch.hpp`, `tests/free_watch_test.cpp` |

## Riding (owner's words: "Keep the free-riding style though. I'd like to be able to follow tours and delivery routes when there is no user input (since often the user will be hands-off when it's on a real trainer).")
- Any steering, braking or pedalling puts the person in control at once: free movement, full collision, jump, kerbs, slopes.
- A short while after the last steering (a constant, about 2.5 s) the bike steers itself back, smoothly and by real bike motion, never by jumping: along the tour or delivery route if there is one, else sensibly along the streets. Speed comes from the trainer's power or the kept cruising power.
- No time limit. It must ride for ever with no hands, and never get stuck: every hold has a release.

## Owner's list for later
- Shop mannequins just behind the glass of clothing shops, in front of the painted interior: simple low-detail versions of our outfits on a plain mannequin, posed, reached by people's bake (`research/teststreet/tools/bake_people.cpp`). Restaurants with outdoor tables and the room shaders stay.
- Three views: first person, close, far; the far one gives way by itself (free rider's helper).
- Recoloured clothes (done in the people's bake). Ordinary beachwear for the SF beach crowd.
- Small tile files like bikenyc's.
