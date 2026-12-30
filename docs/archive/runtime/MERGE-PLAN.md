# The C++ game becomes the main version (owner, 24 December 2026)
Done: master = port-traced (fast-forward, pushed). Old test copies removed on ml1 (37 GB) and the rented machine (42 GB).
Next, in this order, only when no helper is editing:
1. `git mv port game` (one commit, nothing else in it), then fix the paths: build scripts, tools/*.py lock and compile scripts, remote folders, ~/CityRide launchers, worker/upload scripts, .claude/launch.json, notes.
2. (owner, 24 Dec: yes) Move the 19 JSON tables the C++ game reads out of src/ (list: ~/cr-web-publish.tsv, g/data/src/) into the game's data folder; the bake and the packs read them there. No TypeScript is read by the game. Then the TypeScript GAME to `archive/typescript/`: pages, vite, src/render, src/ui, src/game.ts, its tests, old plans. NOT archived: public/, data/, the bake in tools/ with the src/city and src/map modules it imports.
3. Proof before pushing: Mac, web and iPhone builds, the test suite, one bake of a mini city.
Open: branch versailles-detail-regions (100 commits not in master, plus uncommitted files of other sessions in the main checkout; three files conflict).
Old worktrees, examined 24 December (line by line against master, versailles-detail-regions and the main checkout):
- seven agent-* : every change landed long ago; left over only superseded lines. amazing-kowalevski, strange-thompson: nothing of their own.
- loving-bhaskara (branch pont-royal-work): WORTH BRINGING: Pont Royal's five measured arches (deec65b2, feeab4c4, bridge-structures.ts); the C++ game has the older plain form.
- shop-interiors: painted shop atlas (77f6fc9a, e527dc37), superseded by the C++ rooms.
- gtb, deploy-gtb: Grand Theft Bicycle quirks (about 3,700 lines); GTB is not in the C++ game (owner). Pigeons, mime, bakery, cafe terrace could give ideas.
Deleting a worktree keeps its branch and commits.
- GTB discarded (owner, 24 December: "It was a quick experiment and was not actually fun"): worktrees and branches gtb (041fed55), deploy-gtb (4d3694bb) deleted; src/gtb goes when the TypeScript is archived.

## Under consideration (owner, 24 December): cities apart, bake reorganized. NOT started, not decided
- Game: a folder per city (rules, styles, furniture, signs, tours, landmarks, tables); shared code asks the city instead of its name (179 such questions in general files, counted 24 December). Step by step, output compared before and after.
- Bake: "Each city has some different data sources (on top of OSM and AWS lidar topo, which are universal). So the bakes will diverge more, for good reasons" (owner). So: a small shared core (OSM, terrain, roads, tile output, final checks) and one recipe per city that plugs in its own sources (Paris: IGN heights, BD TOPO roads), all ending in ONE output format, so the game never knows the source. Time the stages before moving anything to C++.
