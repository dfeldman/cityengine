# Notes that outlive the to-do list
**Open work: RUNTIME-LEFT.md, the only list.** What was written here until 29 December 2026: `git show 4080c264:runtime/NOTES.md`.
The bake: BAKE-CHOICES.md, on hold. Notes per subject: local/helper-notes-2026-12.md (one file, on the Mac, not in git).

## Checks by subject
- Hills: `tests/hills_check.cpp` (layers, cars); `free_rider_test hills san-francisco` (rider, camera).
- Tunnels and decks: `tests/tunnel_check.cpp` (rays against the drawn tubes); `free_rider_test tunnels CITY`; `tests/under_check.cpp` (every street under a deck).
- Banks painted as stone: `tests/wall_check.cpp` (FAR_OFF=4). Raising CLIFF_GRADE_* does not help the near-vertical ones: they need a wall line or a wall at run time.
- Bridge ground: no rule for the whole city (24 views, nothing gained); go place by place. The tried patch: build/live/upper2/aside/wide.patch.
- Traffic: `tests/traffic_flow_test.cpp minutes=10`; `verbose=1` prints each contact with street, lane and place.
- Switches for before and after: GP_OLDPOTS=1, GP_NOCARRY=1, GP_LINEUP (people in a row), STEPWALLS=1, `TUNE_plaza_PLAZAS=1`, GP_HIDE=fence,hedge,... (find what draws a thing).

## AddressSanitizer: before each merge into the main line
- `tools/asan-far.sh` (from any worktree; compiles and runs on builder.internal, in ~/snap-asan, a link to /scratch: its 15 GB fill the home disk): world_snap and a hands-off ride in both cities, then all of check.sh. `game` or `tests` for one half; `ONLY='regex'`, `RIDE=600`, `J=4`. With J=8 about 70 minutes (the tests 50, the game 20), 20 more after a change in a header the landmarks share.
- It finds what looks right by luck: freed memory, a dead temporary (the statues of 29 December: empty on the Mac, still there on Linux), an index past its table. Each fault once, with file and line, where the memory was freed and made. It ends with 1 for a fault, with 2 when something did not build or run.
- Cure a fault, do not silence it. `tools/asan-known.txt` is only for other people's code, each with its reason. A failed comparison of check.sh is not a fault and does not count here; an exception nobody caught does (ABRT).
- A test without its golden ends at once and checks nothing: look at the failed ones in runtime/build/asan/check.log there.
- It also sends the tree species files (treekit_test). With them the game grows its trees, as on the Mac: a world-snap baseline made in the same folder without them then shows Paris trees as changed.
- Not covered: drawing (no GPU: `--headless`), the window, sound, the Mac, iOS and web files, values never set (MemorySanitizer), two threads on one value (ThreadSanitizer), leaks.
- The tools there: libclang-rt-18-dev in /scratch/ce/tools/clang; llvm-symbolizer (package llvm-18) with a small starter in ~/asan-rt/llvm.

## Machines and builds
- After a new source file: `cmake -S runtime/engine -B runtime/build/engine`, then `cmake --build runtime/build/engine -j 4` (files are listed at configure time), or the link fails.
- Do not edit headers during a build: the game then crashes (CastFleet::begin). Rebuild, ride, only then `tools/try-build.sh`.
- ml1: while /scratch/ce/game/gpu-busy exists no game or studio starts there. /scratch runs full: prune the compile cache cc/ (files over 2 h old).
- Rented machine: after a far jump the city needs more than 120 s; an empty city there is the machine, not a fault.
- After every bake, and after new posters: `tools/ad-plan.sh`. After every props pack.py: `tools/stones.py`.
- Web upload: `tools/web-upload.sh files` (checks at its end), `heads`, `pages`; only with the owner's yes. The token in .env could not deploy Workers on 24 December.
- Local branch `port-b-packs-draft` (1d982adf, not merged): drafts of city_files.py, start-lists.py, splash and trainer from the city's data.

## Driving on the left (before Tokyo)
- Contacts (29 December). Cause of the jump in San Francisco seed 2 (162 car-to-car, 31 rider touches): Market Street. 120 of the 162 were there, all along it: its one-way carriageways run beside the main line in the direction of a map that keeps right, so the kerb lane of a car that keeps left lay against the oncoming lane. Now such a carriageway's cars keep to its far edge (`oncomingAtKerb` in geo/traffic/side.hpp, `Traffic::laneOf`; never asked where one keeps right). A map drawn for the left does not have the problem. Rides of 10 minutes, `tests/traffic_flow_test.cpp minutes=10`, car-to-car contacts / rider touches (each ride goes its own way, so a few more or less mean nothing):

  | seed | SF right | SF left before | SF left now | Paris right | Paris left before | Paris left now |
  |---|---|---|---|---|---|---|
  | 1 | 48 / 2 | 54 / 1 | 41 / 3 | 6 / 0 | 5 / 1 | 5 / 1 |
  | 2 | 39 / 2 | 162 / 31 | 67 / 0 | 12 / 1 | 20 / 0 | 16 / 0 |
  | 3 | 12 / 0 | 31 / 2 | 18 / 0 | 14 / 12 | 21 / 4 | 21 / 4 |
  | 4 | 12 / 0 | 28 / 2 | 20 / 3 | 15 / 3 | 17 / 2 | 23 / 1 |

  Left (also in RUNTIME-LEFT.md): Market Street's side carriageways are too near the two-way line for two cars to pass everywhere; lane paint there is not moved. `verbose=1` prints every contact with street, lane and place.
- One-way streets, roundabouts, mast-arm signals and mapped tram tracks still keep right: list in CITY-MODULES.md, "Driving side".
