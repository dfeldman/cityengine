# Light and performance

Collected from old docs on 30 December 2026, not checked in the game: many items, above all those marked "[status unknown]", are probably done. Look before you start on one.
The source stands after each; its line numbers are those of the archived file.

## Light, sky and colour

- Paris sky is too blue with cartoon clouds: more haze, paler horizon, an overcast day. [status unknown] (source: docs/archive/PANORAMAX-COMPARISON.md, row 10)
- Asphalt too dark and shiny in both views (lift about 15-25 percent); paving too tan, should be light grey; rail ballast grey-brown; Seine green-grey, not navy. [status unknown] (source: docs/archive/PANORAMAX-COMPARISON.md, row 3, A2, A5, A8, A9)
- Paris road paint: white only, no yellow; worn zebras; bike lanes mostly plain asphalt, not red or green. [status unknown] (source: docs/archive/PANORAMAX-COMPARISON.md, rows 1 and 12)
- A light and air of its own for each city: lower, warmer, hazier sun in Paris; harder, whiter light and cool fog in San Francisco. [status unknown] (source: docs/archive/VISUAL-UPGRADE-PLAN.md, item 2)
- Glass should reflect a skyline, with each pane tilted slightly and rooms behind; recessed windows; distinct zinc, slate, tile and gravel roofs. [status unknown] (source: docs/archive/VISUAL-UPGRADE-PLAN.md, items 3-5)
- Skyline haze too pale, and haze seen from height: owner to decide. [status unknown] (source: docs/archive/root/BUGS.md #278, line 10660; docs/archive/IMPROVEMENTS-2026-10-03.md line 326)
- Brick came out orange under the colour grade: owner to decide. [status unknown] (source: docs/archive/root/BUGS.md, #280, line 10692)
- White streaks on the far horizon at Ocean Beach; pale surfaces facing up burn out to white. [status unknown] (source: docs/archive/BUGFIX-2026-10-03.md, line 2537)
- A moving sun and time of day. [status unknown] (source: docs/archive/root/PLAN.md, line 2216)
- Litter, weeds, mud, wet footprints and graffiti by place and season, as designed; they were never checked at all quality levels. [status unknown] (source: docs/archive/LITTER-PLAN.md, line 60; docs/archive/LIFE-CENSUS.md, line 40)

## Performance

- View distance per city, a third level of detail and silhouettes, for flat cities above all; simpler buildings with distance; bridges in chunks with levels of detail. [status unknown] (source: docs/archive/root/PLAN.md lines 1179 and 2049; docs/archive/root/BUGS.md #154, line 4332)
- Never measured on a real iPhone 15, nor on a slow older computer. [status unknown] (source: docs/archive/PERFORMANCE.md, line 395; docs/archive/MAP-MEMORY.md, line 135)
- If shadows or shading in corners cost too much, limit them to the nearest tiles, at half resolution, and keep each under about 2 frames a second. [status unknown] (source: docs/archive/PERF-PLAN.md, line 280)
- [P3] observe from top of eiffel tower (source: docs/archive/root/PARIS_BUGS.md, #297, line 751)
- [P3] better support for long-distance views with small models? or prerenders (source: docs/archive/root/PARIS_BUGS.md, #298, line 752)

## Speed, memory, phone

- iPhone LOW: memory grew 1.6 to 1.8 GB in 15 minutes, to be explained. (source: docs/archive/runtime/CHECKLIST.md)
- Not landed for lack of proof: coarser shadow levels, "casts no shadow", automatic resolution. (source: docs/archive/runtime/CHECKLIST.md)
- Ride graph: columns read as needed instead of all edges at once, for phone memory (also in RUNTIME-LEFT, group 4). (source: docs/archive/runtime/RIDE-PORT.md)
- Far trees as cross-billboards per species; plants thinned everywhere on phones [status unknown]. (source: docs/archive/runtime/VEG-PORT.md)
- Build the ride graph on the phone only if the phone must ever bake. (source: docs/archive/runtime/SCOPE.md)

## Browser

- Still emptied for ever in the light shaders: wet streets, flower beds, clipped hedges, courts, Louvre, wall relief, kerb paint in 2 texts, marine look; Vincennes and the Seine roads not looked at [status unknown]. (source: runtime/notes/boisgrass.md)

## Trees, code

- On-device trees: no plantgen (flowers, tussocks, palms, cacti), no season or snow leaf pages. (source: docs/archive/runtime/TREEKIT-PORT.md)
- Landmarks use std::pow, which nothing guarantees equal to the browser's (cnitVault, salesforceTower); matters only while golden tests exist. (source: docs/archive/runtime/MODEL-EVAL.md)
