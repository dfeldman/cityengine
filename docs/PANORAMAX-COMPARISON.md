# Panoramax vs game: 99 street pairs (2026-12-12)

## Method (scriptable, rerunnable)

1. `python3 -I tools/pmx-pairs/sample.py <dir> clusters=30 per=4 seed=N`: random points in the paris-centre box, kept
   only on v3 tiles with buildings and streets. Each point is searched ±110 m on Panoramax. Pictures kept are flat
   (not 360°), 2019 or later, with an azimuth and a field of view. At most one is taken per sequence, spaced 30 m+
   apart, with headings at least 25° apart. Each picture is cropped to 1.75:1 and its vertical FOV recorded. The
   search API takes ~20–55 s a query, so run 2–3 samplers with different seeds in parallel.
2. `node --experimental-strip-types tools/pmx-pairs/shoot.ts <dir>`: one look-at load per cluster, with the rider at
   the cluster centroid. Each photo gets one view: `from=` the photo position at CAM_H 2.4 m, aimed along the
   azimuth, with the photo's vFOV. The imajbox rig looks down 10° (`PITCH` in sample.py). About 20 s a cluster.
3. `python3 -I tools/pmx-pairs/sheets.py <dir> per=5`: numbered photo | game sheets, read by two Haiku readers with a
   fixed rubric.

This run lives in `tools/cache/pmx-pairs/`: `pairs.json`, `photo/`, `game/`, `sheets/`, and the per-pair notes in
`notes-a.md` (1–50) and `notes-b.md` (51–99).

15 of 99 pairs were misregistered: wrong GPS, a wall or the inside of a building, or a stairwell at La Défense. That
leaves **84 usable pairs**.

Harness artefacts to fix before the next run:
- Game traffic often sits right in front of the camera (a car or bus filling the lower half). Add `?traffic=0` or
  hide `car*` meshes in shoot.ts.
- Handheld/bike photos are not level, and pitch is only modelled for imajbox.

## Appearance improvements, by frequency (pairs out of 84)

| # | Issue | Pairs | Notes / where to look |
|---|---|---|---|
| 1 | **Coloured kerb/sidewalk/bike-lane paint** (red-brown, lime-green, yellow strips) where real is plain grey asphalt or paving | ~20 (3,6,9,20,25–27,33,34,38,39,67,68,70,87,88,91–93,98) | Paris bike lanes are mostly unpainted, with white lines and stencils; red/green surfacing is rare. Default the cycleway tint to grey, keep colour only where OSM `surface:colour` says so. road-material.ts |
| 2 | **Grass/lawn where real is paved or gravel** (verges, squares, cemetery paths, parks' allées) | 16 (9,13,17,20,33,37,42,48,49,51,52,60,61,81,82,84) | Paris squares, malls and terre-pleins are stabilised sand/gravel (beige "sable stabilisé") or paving, not lawn. Ground default `grass` (index.json) shows through in unclassified gaps. |
| 3 | **Asphalt too dark/glossy** vs real light mid-grey | 17 (4,7,9,10,12,16,31,42,57,59,69,70,72,74,79,90,96) | One road-material colour/roughness constant: lift albedo ~15–25 %, reduce sheen. |
| 4 | **Facades too saturated** (ochre, yellow, red brick, green) vs pale cream limestone/white render | 14 (5,16–20,39,47,57,69,71,78,91,98) | Desaturate the generic Paris palette toward Haussmann cream; in the suburbs (17–20) also white/grey render and slate/zinc roofs, not orange-tile farmhouses. facade-material.ts / hand-looks.ts |
| 5 | **Bollard rows everywhere** where real has few or none | 11 (3,6,14,16,18,19,26,34,38,44,46) | Check whether these come from OSM barrier=bollard or a procedural kerb rule; thin the procedural ones heavily. |
| 6 | **Cobbles (pavés) missing**: smooth asphalt where real is setts | 7 (66,67,73,76,77,89,95) | Use OSM `surface=sett/cobblestone/paving_stones` on roads and paths (cemetery and park allées too). |
| 7 | **Kerb parking sparse**: real streets have a continuous row of parked cars/vans | 6+ (63,76,87,88,92,97) | Raise parked-car density on residential streets; fewer moving cars in the middle of the lane. |
| 8 | **Car colours too saturated** (cyan, yellow, orange) | 8 (1,14,27,28,33,40,44,45) | The real fleet is white/grey/black/silver; weight the palette that way. |
| 9 | **Street trees missing or wrong form**: plane-tree rows on boulevards absent or replaced by round lollipop canopies | 9 (4,6,32,42,55,66,73,84,90) | Fill alignment trees on boulevards (OSM `tree_row`, Paris "arbres d'alignement" open data); broader, higher, sparser plane crowns. |
| 10 | **Sky too saturated blue with cartoon clouds** vs pale hazy Paris sky | 4+ (2,10,13,20; most photos are overcast/hazy) | More haze and a paler horizon; at least an overcast weather variant. |
| 11 | **Fewer pedestrians and two-wheelers** than real on busy streets | 8 (53,54,64,65,69,74,95,98) | Crowd density on commercial streets. |
| 12 | **Line paint**: yellow centre lines where Paris uses white, crosswalk bars too bold/clean | 6 (9,12,47,72–74) | France uses white only (yellow is temporary/works). Add wear to zebra bars. |

Seen by eye but not counted by the readers:
- Cemeteries (66, 67) render as open lawn with no tombs or walls.
- Suburban streets lack the hedges, high walls and gates that line them (17–20).

## Aerial pass: IGN orthophoto vs game top-down (same 99 spots)

- `python3 -I tools/pmx-pairs/aerial.py <dir>` fetches the IGN ortho (WMS-R, no key). The frame is centred 30 m along
  each photo's heading, north up, 210 × 120 m.
- `shoot.ts <dir> --aerial` shoots the game straight down over the same frame (45° lens from ~140 m) into `game-aerial/`.
- `sheets.py <dir> aerial=1` makes the sheets in `sheets-aerial/`. Notes are in `notes-aerial-a.md` and `notes-aerial-b.md`.

All 99 aerial pairs registered; GPS and heading errors don't matter from above. Counts are out of 99:

| # | Issue | Pairs | Notes |
|---|---|---|---|
| A1 | **Roof colour off.** Zinc/slate mansards render navy or dark blue-grey; flat roofs render cream/beige; terracotta is over-saturated orange. Real Paris roofs are light grey zinc, grey-white flat roofs, and muted terracotta. | ~65 (18 + 31 + 16 across the two readers' groupings) | The biggest single item from above; it also governs the skyline from street level. Roof palette in buildings.ts / cartoon-material.ts |
| A2 | **Road surface near-black** where the real one is mid/light grey | 38 | Agrees with street item 3 at twice the count: raise the asphalt albedo. |
| A3 | **Lawns lime or yellow-saturated** where real grass is duller, darker green | 37 | Grass shader tint/saturation (grass-glsl.ts); suburban gardens read ochre. |
| A4 | **Tree canopy too sparse, or flat lime blobs**, where real canopy is dense and dark: parks, block interiors, boulevard rows | 37 + 6 for street-tree rows | Confirms street item 9. Denser canopy in parks and courtyard gardens; darker leaf colour. |
| A5 | **Paving/plazas/sidewalks tan-beige or brown** where real is light grey | 32 | Default hardscape colour toward grey stone/asphalt; keep beige only for stabilised-sand allées. |
| A6 | **Courtyards green or tan** where real is grey paving with small gardens | 6 (+ sheet 13 by eye) | Block interiors should default to paved grey with a few trees. |
| A7 | **Cars too many/too colourful** from above | 12 | Agrees with street item 8. |
| A8 | **Rail ballast tan/white** where real is grey-brown | 5 | |
| A9 | **Water navy-black** where the Seine is green-grey | 3 | Water tint. |
| A10 | **Cemeteries are lawn plots**, where real is a dense grey mass of tombs with trees (Montparnasse 66–67); **sports pitches/courts are lawn** where real is clay/sand | 4 | Landuse=cemetery needs a tomb-field ground or instances; leisure=pitch should take its `surface`. |
| A11 | Missing or wrong-form buildings (domes, tents, U-blocks, small houses) | 4 | Few; massing is broadly right. |

The aerial lighting is a midday ortho, so treat exact brightness loosely. The hue directions (roofs too blue/cream,
grass too lime, paving too tan, roads too black) are consistent across both readers and both passes.

## Suggested order

Palette first: A1 roofs, 3/A2 asphalt, A3 grass, A5 paving, 4 facades, 1 lane paint, 8 car colours, 12 line paint. Items 1, 3, 4, 8 and 12 are constant/palette tweaks: cheap, city-wide, and they touch most frames. Items 2, 5 and 6
need data checks. Items 7, 9 and 11 are density work. After each change, rerun `shoot.ts` (it skips ids already shot,
so delete `game/` first) and `sheets.py`, and compare the same 84 pairs.
