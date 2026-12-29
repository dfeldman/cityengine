# DREGS. Purpose: small low-priority OPEN items to run when spare weekly quota is left over, most valuable to a rider first.
**29 December: its open items moved to RUNTIME-LEFT.md; "TODO nnn" below means a line of the old TODO.md (`git show 4080c264:port/TODO.md`).**
One fresh helper per item (no reuse of a helper between items).
One commit per item, and only the files that item needs.
Never two items touching the same file at once.
Tick an item only when a test or a picture has shown it fixed; "file: find" means look it up before editing.
Status: DRAFT. The owner has not approved yet.

- [ ] Bike console shows 88 88 instead of the speed (Cliff House picture) | file: find | picture of the HUD at riding speed | OWNER 131
- [ ] Bike console: MPH/KM/H follows the city, not the unit setting | file: find | set units in options, check the console in both cities | TODO 182
- [ ] Paris 48.8790,2.3398: white strip and violet patch on the ground | file: find | picture at that spot | TODO 181
- [ ] Downtown glass fault at 37.792174,-122.401369 (7 m up, facing 7) and 37.790816,-122.404891 (8 m up, facing 281) | file: find | day pictures at both spots | OWNER 115-116; TODO 177
- [ ] Floating glass cube near the Cliff House, 37.778753,-122.514166 (7 m up, facing 164) | file: find | picture at that spot | OWNER 133
- [ ] Cliff House: door hangs above the ground; windows are plain black slits | file: find | picture of the terrace | OWNER 131
- [ ] Ocean Beach promenade: dark triangle where ground steps 0.5 m under one paving corner, 37.7710,-122.5113 | file: find | picture at that spot, no triangle showing | TODO 185, 192
- [ ] Filbert Steps end 1.7 m above the street; raw wall end and ragged bank top at 37.8020,-122.4046 | file: find | picture and height check at that spot | TODO 196, 192, 222
- [ ] Telegraph Hill: green streak on the wall top at 37.8041,-122.4067 | file: find | picture at that spot | TODO 185
- [ ] Mount Sutro: dark opening beside the path; let the fill run out in a slope where the path ends in a 1.4 m step (37.75696,-122.45756) | file: find (StreetGrade) | picture at that spot, grade test | TODO 148
- [ ] Streets leaning: service street 2.0 m edge to edge at 37.80207,-122.41899; Larkin at 37.80349,-122.42162 (0.58 m) | file: find | height check at both spots | TODO 100
- [ ] Tuileries: a spear railing stretch stands inside a hedge (no coordinates given; find it first) | file: find | picture; fences tests unchanged | TODO 129
- [ ] Paris: the yellow wall letter box is missing from the game | file: find | picture of one wall box in Paris | TODO 132
- [ ] Cone at 48.881931,2.341205 too near a lane; kerb_test FAILs 1 in Paris | file: find (kerb_test, works_test) | kerb_test and works_test pass | OWNER 85; TODO 154, 163
- [ ] Kiosk stands against a bus shelter near 48.8713,2.3430 (keep kiosks apart by rule) | file: find | count kiosk clashes before and after; picture | TODO 230, 239
- [ ] Metro tunnel slab across the street near 48.8622,2.3290: the street cuts its tube too shallow | file: find | picture at that spot | TODO 242
- [ ] Bercy: invented walls at ground steps; close the gaps, move the line to the pavement edge, 0 ride-edge crossings (steep triangles 1,565 -> 871 before) | file: geo/step_walls.hpp | count steep triangles and crossings; picture | TODO 126
- [ ] Salesforce Park: water above the deck; judge from deck level (ponds rebuilt 24 Dec, seen only from 50 m) | file: find (salesforce-water) | picture from the deck | OWNER 18
- [ ] Japanese Garden: hard-edged flat light-green lawn triangle on the tea garden pond's near bank | file: find | picture at the bank | TODO 139
- [ ] Strawberry Hill: pale torn sheets left of the falls | file: find | picture from the path | TODO 139
- [ ] Jardin des Plantes: ground 0.3-0.7 m above its pond's water | file: find | height check against the water; picture | TODO 140
- [ ] Runners wear sports clothes | file: find (clothes) | picture of a runner at 2.6 m | OWNER 43
- [ ] Camera inside walls: Geary underpass 37.78501,-122.43147 and Palace of Fine Arts 37.80201,-122.44816 (trees and trucks not checked) | file: find | saddle pictures; fix only where the camera is inside a wall | OWNER 57; TODO 147
- [ ] Alexander Avenue 37.84656,-122.47838: judge once from the saddle (house came 1.1 m out through the road, cured by numbers only) | file: city_data.hpp (lowerUnderStreets) | one saddle picture | OWNER 54; TODO 149
- [ ] Bois de Boulogne floor: check whether the wood-in-park rule turned it green; run grade_test, city_roads_test, city_ground_test (not run since the wooden-ramp and beach-path rules) | file: find | those three tests pass; picture of the floor | TODO 150, 152
- [ ] Browser: road texts KERB 2 and TRAIL 3 missing | file: lite_shaders.py | browser picture of a kerb and a trail | TODO 228
- [ ] Shop sign at Xin Gainian: check by day for doubled text (cure in place, not yet seen) | file: geo/shop_signs.hpp | picture; fix only if still doubled | TODO 229; OWNER 162
- [ ] Keys Z, N, Backspace, Shift with up/down and ? are built but never pressed | file: find | input test presses each and checks its action | TODO 70
- [ ] Riders' carried things: colours after the winding fix | file: find (GP_LINEUP test row) | GP_LINEUP test row; picture | TODO 156
- [ ] Luxembourg: grass showing through paths (second cure not seen) | file: find | picture of two paths | TODO 155
- [ ] Golden Gate Bridge: its own distance levels (LM_LEVELS); it draws 186,000 triangles at every distance | file: find (LM_LEVELS) | triangle count per distance; picture from the saddle | TODO 232
- [ ] Quays cite-mini fails since 762be35b: six tiles without wall meshes, two without trees | file: find | quays cite-mini passes | TODO 220
- [ ] San Francisco hand-built hedges on paths: count before and after (Paris already done) | file: find | count over SF; picture | TODO 237; OWNER 163
- [ ] Tests garden_roses (1,1) and city_furniture (-3,2) fail | file: find | both tests pass | TODO 109
- [ ] city_street meshes with normals 2.46 long (also lampglow) | file: find | city_street test passes | TODO 109

## Left out, needs the owner
- Foch patina lighter (taste, finish.py GREEN .40 .48 .44); TODO 238 says Foch stands, OWNER 164 says it has no model (conflict).
- Cliff House torn green patches: no coordinates given (TODO 222).
- Turn ribbons: redesign as soft arrows, owner's yes needed (TODO 186).
- Steel bollard at 48.862568,2.310942 on the ridden line: remove or move (TODO 163).
- Sight card and delivery card overlap: which one holds back (TODO 167).
- Drizzle and downpour rain modes, splashes in tunnels (OWNER 135, 158): feature decisions.
- Mission Bay Blvd sidewalk inside the carriageway: needs a rebake (TODO 162).
- Holes at bridges, Seine walls, Isle House shimmer (OWNER 26; TODO 175, 244): large, cause not settled.
- Garden Buddha and photo statues (OWNER 34; TODO 233): need ml1 and the owner's picks.
- ml1 /scratch cleanup of old test goldens (TODO 189): needs the owner's yes.
