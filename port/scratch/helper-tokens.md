# Tokens per helper, city modules refactor

Taken 2026-12-29 10:30, from the start of the work (28 December, 23:23). Made by `port/tools/helper-tokens.py`.

| Helper | Replies | Tool calls | Fresh input | Written to cache | Read from cache | Output | Largest context |
|---|---|---|---|---|---|---|---|
| City-name gate and inventory | 25 | 36 | 0 k | 281 k | 2.44 M | 56 k | 217 k |
| World snapshot safety net | 66 | 74 | 0 k | 287 k | 5.78 M | 53 k | 209 k |
| Engine layer free of city code | 53 | 64 | 0 k | 196 k | 7.83 M | 45 k | 200 k |
| One C++ city profile | 80 | 93 | 0 k | 411 k | 11.07 M | 81 k | 212 k |
| Shaders: fewer and faster compiles | 109 | 133 | 0 k | 356 k | 12.58 M | 92 k | 215 k |
| City data tables out of headers | 82 | 85 | 0 k | 198 k | 11.76 M | 72 k | 202 k |
| Profile values: people, traffic, light, sound | 45 | 55 | 0 k | 166 k | 5.32 M | 44 k | 170 k |
| Driving side, car density, transit, wildlife | 45 | 56 | 0 k | 162 k | 5.37 M | 37 k | 166 k |
| Transit, wildlife, remaining region tests | 43 | 45 | 0 k | 167 k | 5.49 M | 41 k | 170 k |
| Language system for signs and pictures | 32 | 42 | 0 k | 149 k | 3.37 M | 47 k | 153 k |
| Signs, shops and pictures by language | 56 | 61 | 0 k | 230 k | 7.90 M | 65 k | 217 k |
| Remaining data tables, part 2 | 99 | 100 | 0 k | 229 k | 14.73 M | 72 k | 217 k |
| Last city checks: ground, plants, furniture | 73 | 85 | 0 k | 281 k | 6.37 M | 60 k | 216 k |
| Surfaces: plazas, holes, decks, tunnels | 59 | 75 | 0 k | 241 k | 7.92 M | 79 k | 217 k |
| Last small tables and city checks | 74 | 84 | 0 k | 279 k | 7.80 M | 66 k | 213 k |
| Proof: Montreal and Tokyo by data only | 46 | 62 | 0 k | 189 k | 5.99 M | 40 k | 193 k |
| Finish city checks and small tables | 129 | 153 | 0 k | 453 k | 16.60 M | 116 k | 216 k |
| Few landmarks, one list, tower rows | 87 | 103 | 0 k | 315 k | 8.98 M | 79 k | 217 k |
| Merge, then city-free tools | 94 | 110 | 0 k | 318 k | 9.99 M | 76 k | 215 k |
| Same-named types across files (ODR) | 79 | 85 | 0 k | 178 k | 9.96 M | 52 k | 181 k |
| Declared file lists for packs | 71 | 89 | 0 k | 391 k | 9.07 M | 88 k | 210 k |
| Full test run after the refactor | 7 | 6 | 0 k | 24 k | 123 k | 3 k | 24 k |
| Web version from declared files | 24 | 33 | 0 k | 140 k | 2.14 M | 24 k | 144 k |
| (main session) | 144 | 127 | 0 k | 497 k | 33.63 M | 90 k | 379 k |
| **All** | | | 4 k | 6.14 M | 212.18 M | 1.48 M | |
