# The C++ game becomes the main version (owner, 24 December 2026)
Done: master = port-traced (fast-forward, pushed). Old test copies removed on ml1 (37 GB) and the rented machine (42 GB).
Next, in this order, only when no helper is editing:
1. `git mv port game` (one commit, nothing else in it), then fix the paths: build scripts, tools/*.py lock and compile scripts, remote folders, ~/CityRide launchers, worker/upload scripts, .claude/launch.json, notes.
2. TypeScript GAME to `archive/typescript/`: index/dash/devmaps pages, vite, src/render, src/ui, src/game.ts, its tests and old plans. NOT archived, because the C++ game or the city bake still uses it: public/ (models, cities, landmarks), data/, src/city and src/map tables, the tables in src/render that C++ reads (about 30 references), the bake in tools/. First a list by grep and by a build with the rest moved away; then the move.
3. Proof before pushing: Mac, web and iPhone builds, the test suite, one bake of a mini city.
Open: branch versailles-detail-regions (100 commits not in master, plus uncommitted files of other sessions in the main checkout; three files conflict).
