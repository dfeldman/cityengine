# Briefs of the San Francisco landmarks, October to December 2026

Was `docs/sf-batches/MODEL-*.md`. What stayed open is in `todo/LANDMARKS-SAN-FRANCISCO.md`. Each former file stands whole under a line `<!-- ======== NAME.md ======== -->`: search for the name. Code comments and tables may still give the old path.


<!-- ======== MODEL-1015-VANNESS.md ======== -->

# Model: 1015–1035 Van Ness Avenue at Geary (Art Deco-revival block)

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/1015-vanness/EVIDENCE.md`. A generic box today; the
photo pass flagged it ("fluted piers standing proud of the wall with a stepped crown"). Nothing else modelled within
30 m (checked). The glass towers either side in the photos are neighbours — not yours.

## Every source can be wrong — the photographs are the ground truth

## What it is

An eight-storey block on the south-west corner of Van Ness and Geary: **buff/sand-coloured** walls ruled by
**tall vertical piers** that stand proud of the wall and run the full height, between them recessed windows with
**darker spandrel panels**; at the top the piers rise above the roofline as a **sawtooth crown of little stepped
pier-heads** (an Art Deco skyline); a darker storefront base.

## Data (claims)

- OSM way/256479475: `height=25`, address 1015–1035 Van Ness; ~860 m²; plan in `EVIDENCE.md`.
- LiDAR 201006.0003496 (the outline): median **25.3 m**, max **29.9 m** (the pier-heads).
- Streets, measured: **Van Ness 30 m EAST (bearing 81°)** — the main front; **Geary 28 m NORTH (351°)**.

## Photographs — `docs/shots/refs/notable/1015-vanness/` (open every one)

- `way-256479475-02.jpg` — THE reference: the Van Ness front head-on — piers, spandrels, the sawtooth crown.
- `way-256479475-01.jpg`, `-03.jpg` — the corner and the long side.

Colours: walls/piers sand ≈ `#d5c19a` (code it greyer: `[0.7, 0.64, 0.52]`); spandrels ≈ `#9a8a6e`; glass dark;
storefront ≈ `#3a3c3e`.

## What the model must show

1. An eight-storey block (~25 m) on the outline.
2. On the street fronts: **proud vertical piers** (~0.4 m out) every ~3 m, full height, recessed windows with darker
   spandrels between, a dark storefront storey.
3. The **crown**: each pier rising ~2–4 m above the roof as a stepped pier-head (alternating heights).

## Orientation

`"front": 81` (Van Ness) on local −z; Geary is the adjacent edge facing ~351°. Render with `--front=81` and explicit
views (`--view=<name>:-1.5708,1.4,70,0,14,0`).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `decoBlock_1015_VanNess` (grep first; read the builders there).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/256479475"], "name": "1015 Van Ness (Deco block)", "procedural": "decoBlock_1015_VanNess", "front": 81, "height": 28, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server, browser pane.

## Check before you report

- Render; a side-by-side next to `way-256479475-02.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 4 k triangles.

Report in 3–5 lines.


<!-- ======== MODEL-1650-MISSION.md ======== -->

# Model: 1650 Mission Street (the former SF Planning Department building), at Otis / Gough

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/1650-mission/EVIDENCE.md`. Unmodelled (a generic
box); flagged model-worthy by the photo pass ("curved glass crown wrapping the corner over grey stone cladding").
Nothing else modelled within 40 m (checked).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A ~1990 five-storey civic office block filling a corner site between Mission, Otis and Gough. Its walls are
**grey stone/precast in horizontal bands** (light and darker grey courses) with **long horizontal ribbon windows**;
the main **corner is a big quarter-round curve**; the **top storey is a band of blue glass** that **wraps the
curved corner** under a thin projecting roof edge; a taller **glass stair/elevator section** with a vertical grid
on the Otis side.

## Data (claims)

- OSM way/288794276: `height=22`, address 1650 Mission; a 4 070 m² 21-vertex plan (in `EVIDENCE.md`) — check where
  its curved corner vertices are (consecutive short edges turning together).
- LiDAR 201006.0000403 (the outline): median **21.8 m**, max **28.0 m** (a rooftop penthouse/the glass section).
- Streets, measured: **Otis Street 32 m NORTH-WEST (bearing 318°)**, **Mission Street 46 m EAST-SOUTH-EAST (111°)**;
  Gough meets Otis at the north. The curved corner in the photos is at **Otis/Gough**.

## Photographs — `docs/shots/refs/notable/1650-mission/` (open every one)

- `mapillary-1.jpg`, `mapillary-2.jpg` — THE references: the curved corner, grey banded stone, ribbon windows, the
  blue glass top storey wrapping it; the glass grid section to the right.
- `way-288794276-02.jpg`, `-03.jpg` — the long Otis front with the glass section and the corner.
- `way-288794276-01.jpg` — the curved corner up close. `mapillary-0.jpg` — the neighbour's brown wall on the right
  half — ignore that half.

Colours: stone light ≈ `#b9b6ae`, dark bands ≈ `#8f8c86`; ribbon windows dark blue-grey ≈ `#3d4f5e`; top glass blue
≈ `#3e6187`; roof edge pale ≈ `#d6d4cf`.

## What the model must show

1. A five-storey block (~22 m) on the plan, the **curved corner** rounded (custom arc segments where the plan has
   them, or a smooth arc if OSM has a square corner there).
2. **Horizontal bands** of grey stone with **ribbon windows** between, on all street sides.
3. The **blue glass top storey** wrapping the corner under a thin projecting roof edge.
4. The **glass grid section** rising a little higher (~26 m) on the Otis front.

## Orientation

`"front": 318` (Otis) on local −z. The shot tool's auto cameras look from +z — check with explicit views
(`--view=<name>:-1.5708,1.4,90,0,10,0` and a corner view).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `planningBuilding_1650_Mission` (grep first; read the
  builders there — `zyngaHQ_650_Townsend` / `fugaziBank_4_Columbus` have rounded corners).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/288794276"], "name": "1650 Mission Street", "procedural": "planningBuilding_1650_Mission", "front": 318, "height": 23, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `mapillary-1.jpg` and `mapillary-2.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, where the curved corner is and how you found it, side-by-side path.


<!-- ======== MODEL-2-FOLSOM.md ======== -->

# Model: 2 Folsom Street — Gap Inc. headquarters (Robert A.M. Stern Architects, 2001), the Embarcadero at Folsom

Evidence pack, 2026-10-16. Raw data in `docs/shots/refs/notable/2-folsom/`: `EVIDENCE.md` (OSM plan in local metres,
LiDAR footprint, assessor), `PARTS.md` (every building:part POLYGON in the same frame), `lidar-heights.png` (USGS
3DEP LiDAR: max height above ground per 2 m cell, numbers every 10 m, OSM outline and parts drawn in black; north up,
x east). The owner (2026-10-16): "we need a good model of 2 Folsom, current one is plain brick while it is an
interesting and prominent building". It is one of the buildings that make the waterfront skyline.

## Every source can be wrong — the photographs are the ground truth

OSM's parts, its `height=91`, the assessor's 15 storeys, the LiDAR (a few years old) are claims. Piece the building
together from several photographs; where a number disagrees with them, follow the photographs and say so.

## What it is (from the photographs)

A Postmodern-classical office complex filling the block, stepping up in three masses:

1. **The base**, ~28 m (six storeys), over the whole outline: **red-brown brick** framed by a **cream limestone grid**
   (stone piers and spandrel bands between big square glazed bays, each bay subdivided by dark mullions), a
   **two-storey cream limestone ground floor** (tall shopfront windows, a fluted/ribbed stone band over them —
   Mapillary m0/m3), a stone cornice band at the top with **roof terraces behind glass balustrades and planting**.
   On the Embarcadero side a taller **all-limestone entrance pavilion** with very tall narrow glazed bays and a flat
   stone attic (Commons `c-GAPheadquartersfromt.jpg`, right of centre).
2. **The middle block**, the diamond in the plan's middle (OSM way/944981401), up to ~72 m in the LiDAR: brick with
   the same stone grid, its lower storeys and upper storeys set back from each other in **terraced steps** (glass
   balustrades on each terrace) — `c-TheGapheadquartersjp.jpg` shows a 4-storey brick tier stepping back to a
   9–10-storey brick tier with a stone cornice.
3. **The tower**, a **cream limestone** shaft at the north-east corner of the middle block (OSM ways 1487162810,
   1487162811; LiDAR peak 88 m): punched windows in a stone grid, giant stone pilasters at its corners, and a
   **stepped crown** — two setbacks with tall windows in a stone frame, like a small Art Deco top
   (`c-GAPheadquartersfromt.jpg` top centre, `c-TheGapheadquartersjp.jpg` top left).

Colours: brick ≈ `#8e4a32` — **code it about 30 % darker than the photo** (brick renders orange in the city):
about `[0.42, 0.22, 0.15]`; limestone cream ≈ `#e6e0d2` → `[0.86, 0.84, 0.78]` (cream turns yellow in the city:
keep it grey-ish); glass dark blue-grey `[0.22, 0.27, 0.31]` with dark mullions; terrace balustrade glass pale.

## Data (claims)

- OSM way/93817368 (the outline, 6 344 m², 20 vertices; plan in EVIDENCE.md), `building:levels=15`, `height=91`.
- Parts (PARTS.md polygons): relation/12734155 = the base (6 levels, the outline minus the middle diamond);
  way/944981401 = middle block (10 levels); way/1487162810 (13 levels) and way/1487162811 (14 levels) = the tower
  and its crown stage.
- LiDAR (`lidar-heights.png`): base 27–33 m; the middle diamond ~72–73 m with 45–68 m cells at its edges (the
  steps); the tower 82–88 m. Ground ~3.5 m NAVD (flat site).
- Assessor: built 2000, 15 storeys.
- Streets, measured against the street graph: **The Embarcadero 51 m to the north-east (bearing 53°)** — the main
  front; **Folsom Street 57 m south-east (135°)**; **Spear Street 55 m south-west (225°)**.

## The existing model — replace it

`twoFolsom` in `src/render/landmarks/sf/embarcadero-south.ts` (a dark red-brown granite grid, 62 m — wrong height,
wrong massing). Its entry is in `public/landmarks/san-francisco/fidi-4.json`. A placeholder in `prominent.json`
claims 1487162810/1487162811 so they are not drawn twice — leave it.

## Orientation — do NOT infer a face from the ring's vertex order

The city puts the manifest `front` bearing on local **−z** (`fitAt`, src/render/landmarks.ts). Use `"front": 53`
(the Embarcadero). Find faces from the fit frame, and place the parts by transforming PARTS.md's polygons into the
fit frame (the plan is in metres, x east z north, centred on the EVIDENCE origin — work out the transform from the
outline vs `fit.ring`, e.g. Procrustes on the 20 outline vertices; check it). `tools/model-shots.ts` needs
`--front=53`, and its auto cameras look from **+z** (the back) — use explicit views:
`--view=front:-1.5708,1.4,170,0,35,0` (the Embarcadero front) and a corner view `--view=corner:-0.9,1.3,190,0,35,0`.
One view per run.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `gapHQ_2_Folsom` and register it in `NOTABLE` (read two or
  three builders there first for helpers, ring handling, surfaces — `surfaceTag('brick')`, `'ashlar'`, `'glass'` —
  and comment style; `ecPodium_Davis` and `office_235_Second` are short examples).
- `src/render/landmarks/sf/embarcadero-south.ts` — DELETE `twoFolsom` (and its key in `EMBARCADERO_SOUTH`, and its
  line in the header comment); `tests/audit-builders.test.ts` fails on unreferenced builders.
- `public/landmarks/san-francisco/fidi-4.json` — the ONE "2 Folsom Street" entry: `procedural: "gapHQ_2_Folsom"`,
  `"front": 53`, `"height": 88`, a new short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, no bake, no dev server (one runs on localhost:5200 — leave it), no browser pane.

## Check before you report

- Render the front and corner views; make a side-by-side of your corner view next to `c-GAPheadquartersfromt.jpg`
  (Python PIL) and READ it. The three masses, their heights relative to each other, brick vs limestone, the
  terraces and the stepped crown must all be recognisable.
- `npx vitest run tests/landmarks.test.ts tests/audit-builders.test.ts` and `node tools/typecheck.js` pass.
- Aim ≤ 15 k triangles.

Report in 4–6 lines: what you built, triangles, how you placed the parts, the side-by-side's path.


<!-- ======== MODEL-200-BRANNAN.md ======== -->

# Model: 200 Brannan Street (apartments, South Beach) — OSM way/113103853

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/w113103853/EVIDENCE.md`. Unmodelled (a generic 26 m
brutalist box); flagged model-worthy by the photo pass ("brick block with a glass corner tower under a crown of
canopy fins"). Nothing else modelled within 40 m (checked).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A ~2000s nine-storey apartment block filling a South Beach block (Brannan / Delancey / Federal / 1st): long fronts
alternating **pale grey-white panel sections** with big multi-pane windows and **red-brown brick sections** (tall
brick piers/bays), a set-back top storey; at the **Brannan/Delancey corner** a **glass corner tower** (green-grey
curtain wall in a grid) rising a storey above the rest and topped by a **crown of thin steel canopy fins/louvres**
radiating out over its roof.

## Data (claims)

- OSM way/113103853: `building=residential`, `building:levels=9`, `height=26`, address 200 Brannan; a 4 314 m²
  outline of 55 vertices with a saw-tooth (zigzag) stretch along one side — the bays (plan in `EVIDENCE.md`).
- No LiDAR footprint on the site and no Assessor record matched — height from OSM and the photos: ~26 m, the
  corner tower to ~30 m plus the fins.
- Streets, measured: **Brannan Street 59 m to the SOUTH-EAST (bearing 135°)**, **Delancey Street 63 m NORTH-EAST
  (45°)**. The glass corner tower is at the **Brannan/Delancey (east) corner**.

## Photographs — `docs/shots/refs/notable/w113103853/` (open every one)

- `way-113103853-01.jpg` — THE corner tower: glass grid tower at the corner with its fin crown, brick to the left.
- `way-113103853-02.jpg` — a long front: alternating grey panel bays and brick bays, the set-back top.
- `way-113103853-03.jpg` — brick sections and the fin crown from along the street.
- `mapillary-0/1/2.jpg` — the grey panel and brick sections at street level, multi-pane windows, a dark base.

Colours: panels ≈ `#c9cccc`; brick ≈ `#8c3e30` (code ~30 % darker: `[0.37, 0.17, 0.13]`); glass ≈ `#6b7f80`;
window frames white; fins/steel grey ≈ `#5a5f63`.

## What the model must show

1. A nine-storey block (~26 m) on the outline, the zigzag bays kept as they are in the plan.
2. Street fronts alternating **grey panel sections** and **brick sections**, regular multi-pane windows, a set-back
   top storey, a dark ground storey.
3. The **glass corner tower** at Brannan/Delancey (~12 × 12 m, to ~30 m) and its **fin crown** (a ring of thin
   radiating steel blades slightly above and beyond its roof).

## Orientation

`"front": 135` (Brannan) on local −z; Delancey is the adjacent edge facing ~45°. Find the east corner from the plan
mapped onto `fit.ring` (Procrustes, as `templeEmanuEl` does). The shot tool's auto cameras look from +z — check with
explicit views (`--view=<name>:-1.5708,1.4,100,0,12,0` and a corner view).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `brannanApartments_200_Brannan` (grep first).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/113103853"], "name": "200 Brannan apartments", "procedural": "brannanApartments_200_Brannan", "front": 135, "height": 30, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `way-113103853-01.jpg` and `-02.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 8 k triangles.

Report in 4–6 lines: what you built, triangles, where the corner tower went and how you found it, side-by-side path.


<!-- ======== MODEL-235-SECOND.md ======== -->

# Model: 235 Second Street (former CBS Interactive / CNET building, 2001), SoMa

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/w80296730/EVIDENCE.md`. Unmodelled (a generic box);
flagged model-worthy by the photo pass ("brick base with a glass tower set back and canopied above it — the wall
is stepped in two materials"). Nothing else modelled within 40 m (checked).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A 2001 office building on 2nd Street between Howard and Folsom: **brick-clad blocks** (warm red-brown brick,
regular square windows with stone sills, a **round-arched loggia** at street level on one corner) interlocked with
**dark-green glass curtain-wall sections** that rise as towers through the brick and finish in **deep overhanging
flat canopy roofs** (thin slabs projecting ~2 m) — a stepped, mixed silhouette.

## Data (claims)

- OSM way/80296730: `building=commercial`, `building:levels=5`, `height=27`; a 3 824 m² ten-vertex plan (in
  `EVIDENCE.md`).
- LiDAR 201006.0000404 (the outline): median **26.7 m**, max **30.8 m**.
- Assessor: built 2001, office.
- Streets, measured: **2nd Street 34 m SOUTH-WEST (bearing 225°)** — the main front; **Tehama Street 32 m
  NORTH-WEST (315°)**; Folsom 91 m south-east.

## Photographs — `docs/shots/refs/notable/w80296730/` (open every one)

- `way-80296730-02.jpg` — THE reference: a brick block with square windows beside a **dark glass tower section**
  under a projecting flat canopy roof.
- `way-80296730-03.jpg` — the corner: brick wings with the **arched loggia** at the base, glass sections rising
  between them, canopy roofs.
- `way-80296730-01.jpg`, `mapillary-0/1/2.jpg` — more of the brick and glass, stone base, street trees.

Colours: brick ≈ `#a2563e` (code ~30 % darker: `[0.42, 0.21, 0.15]`); glass ≈ `#3d5a55` (dark green); stone
base/sills ≈ `#d4ccbc`; canopy slabs ≈ `#5a5d60`.

## What the model must show

1. A five-to-six-storey block (~27 m) on the plan.
2. Split along the street fronts into **brick blocks** (square punched windows, stone sills, a stone base) and
   **glass curtain-wall sections** that rise ~3 m higher (to ~30 m) under **projecting flat canopy roofs**.
3. An **arched loggia** (a row of round arches) at the base of the brick on the 2nd Street corner.

## Orientation

`"front": 225` (2nd Street) on local −z; Tehama is the adjacent edge facing ~315°. The shot tool's auto cameras
look from +z — check with explicit views (`--view=<name>:-1.5708,1.4,90,0,12,0` and a corner view).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `office_235_Second` (grep first; read the builders there —
  e.g. `stripeHQ_510_Townsend`, `rialtoBuilding_116_NewMontgomery` — for brick blocks from the fit frame).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/80296730"], "name": "235 Second Street (former CBS Interactive)", "procedural": "office_235_Second", "front": 225, "height": 30, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `way-80296730-02.jpg` and `-03.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-2400-PACIFIC.md ======== -->

# Model: 2400 Pacific Avenue (apartments, Pacific Heights), at Fillmore

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/2400-pacific/EVIDENCE.md`. Unmodelled (a generic
box); flagged model-worthy by the photo pass ("steep dark mansard with dormers and gabled pavilions"). Nothing else
modelled within 35 m (checked).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A ~1920s luxury apartment building on the corner of Pacific and Fillmore: eight storeys of **cream stucco** with
**stacked angled bay windows** up the fronts, iron balconettes, a **grand round-arched entrance** with a balcony
over it at the corner, a **fire escape** on the side; on top a **dark slate mansard** with dormers and **curved
(scrolled) gables** at the corners and bays — a French-flavoured roofline. The site slopes steeply (Pacific Heights).

## Data (claims)

- OSM way/262128047: `height=27`, address 2400 Pacific; a 948 m², 28-vertex plan (the bays show as jogs) — plan in
  `EVIDENCE.md`.
- LiDAR 201006.0003017 (the outline): median **26.6 m**, max **30.7 m**.
- Steep site (ground ~76 m): use `fit.grade` / `fit.groundAt` so the base meets the street on each side.
- Streets, measured: **Pacific Avenue 19 m SOUTH (bearing 171°)** — the main front; **Fillmore Street 27 m EAST
  (81°)** — the side. The arched entrance is at the **Pacific/Fillmore (south-east) corner**.

## Photographs — `docs/shots/refs/notable/2400-pacific/` (open every one)

- `way-262128047-01.jpg` — THE corner: the arched entrance, the balcony over it, cream bays rising to the mansard
  with scrolled gables.
- `way-262128047-02.jpg`, `-03.jpg` — the long side with stacked bays, the **red-brown fire escape**, garage door.
- `mapillary-0/1/2.jpg` — the roofline from down the hill: the **dark mansard**, dormers, chimneys, gables.

Colours: stucco ≈ `#e8dfcd`; trim ≈ `#f2ece0`; mansard slate ≈ `#4b4f56`; fire escape ≈ `#8a3b2c`; windows dark.

## What the model must show

1. An eight-storey cream block (~25 m to the eaves) on the plan, its **bays** projecting as the plan shows.
2. A **dark mansard** to ~30 m with dormers and **scrolled gables** over the bays/corners, chimneys.
3. The **arched corner entrance** with a balcony above, a fire escape on the side, regular windows with trim.

## Orientation

`"front": 171` (Pacific) on local −z; Fillmore is the adjacent edge facing ~81°. The shot tool's auto cameras look
from +z — check with explicit views (`--view=<name>:-1.5708,1.4,70,0,14,0` and a south-east corner view).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `apartments_2400_Pacific` (grep first; `theChateau_2701_VanNess`
  is the closest example — cream block, mansard, dormers, fire escapes — read it, do not change it).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/262128047"], "name": "2400 Pacific Avenue", "procedural": "apartments_2400_Pacific", "front": 171, "height": 30, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `way-262128047-01.jpg` and `mapillary-1.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-8TH-BRANNAN.md ======== -->

# Model: the zinc-and-timber apartment block at 8th & Brannan (OSM relation/7814535), SoMa

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/w15629071/EVIDENCE.md` (the relation is packed as
id 15629071 in the bake). Unmodelled (a generic 24 m brick box); flagged model-worthy by the photo pass ("undulating,
curved zinc-metal facade with bowed bays"). Nothing else modelled within 40 m (checked). 650 Townsend (Zynga) is the
next block south — not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A ~2010s six-storey apartment complex filling a corner block, round an inner courtyard. Its street fronts alternate
two materials in long vertical sections:
- **zinc/grey standing-seam metal** sections whose wall **bows outward in gentle curves** (bays that swell out and
  back, the corner itself a big **rounded bow**), with tall narrow windows and some white-framed balconies;
- **dark brown timber/rust-coloured fin** sections — a flat wall faced in close vertical boards/fins with deep
  punched windows.
A glazed ground floor with shops (Peet's, Trek) runs under both.

## Data (claims)

- OSM relation/7814535: `building=apartments`, `building:levels=6`; outer ring 5 540 m² (38 vertices) with a
  **courtyard hole** of 529 m²; plan in `EVIDENCE.md`.
- No LiDAR footprint on the site (built after 2010); height from the 6 levels and photos: ~21–23 m.
- Streets, measured: **Brannan Street 42 m NORTH-WEST (bearing 315°)**, **8th Street 58 m SOUTH-WEST (226°)**. The
  big rounded corner in the photos is the **8th/Brannan (west) corner**.

## Photographs — `docs/shots/refs/notable/w15629071/` (open every one)

- `way-15629071-01.jpg` — THE corner: the rounded zinc bow at 8th/Brannan, six storeys over the shop floor.
- `way-15629071-02.jpg` — a **brown fin section** beside a **zinc bowed section**, along the street.
- `way-15629071-03.jpg` — the zinc section's **undulating bays** (two bows side by side) with a rust panel beyond.
- `mapillary-1/2/3.jpg` — the brown fin sections along the street at ground level; `mapillary-0.jpg` — a neighbour
  (white block, Trek shop) — ignore.

Colours: zinc ≈ `#7d8388` with lighter seams; timber/fins ≈ `#5a3226` (render dark — it reads bright in the city);
window glass dark ≈ `#2b3036`; balcony frames white; shopfront glass ≈ `#4a5d68`.

## What the model must show

1. A six-storey block (~22 m) on the outer ring, open courtyard hole kept (use `capPolygonWithHoles` for the roof).
2. Street fronts split into alternating **zinc bowed sections** (wall curving out up to ~1.5 m in shallow arcs —
   build these as custom polygon strips, not flat kit walls) and **brown fin sections** (flat wall + many thin
   vertical fins).
3. The **rounded zinc corner** at 8th/Brannan.
4. A glazed shop storey under everything; plain grey courtyard walls.

## How

- The courtyard hole is not in `fit.ring`: map the evidence plan onto `fit.ring` by Procrustes (as `templeEmanuEl`
  does) and transform the hole through it.
- Faces: `"front": 315` (Brannan) on local −z. The shot tool's auto cameras look from +z — check with explicit views
  (`--view=<name>:-1.5708,1.4,120,0,10,0` and a corner view).
- Budget ≤ 12 k triangles (fins as long thin boxes, shared).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `zincApartments_8th_Brannan` (grep first).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["relation/7814535"], "name": "Zinc-and-timber apartments, 8th & Brannan", "procedural": "zincApartments_8th_Brannan", "front": 315, "height": 22, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `way-15629071-01.jpg` and `way-15629071-02.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`.

Report in 4–6 lines: what you built, triangles, how you placed the corner and the hole, side-by-side path.


<!-- ======== MODEL-ALHAMBRA.md ======== -->

# Redo: Alhambra Theatre, 2330 Polk Street (now Crunch Fitness)

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/alhambra/EVIDENCE.md`, history `wiki.txt`.

The current model `b6_theatre_206662303` (in `batches/b6.ts`, entry in `b6.json`) is a generic stone box. You write
a NEW builder; the old one stays.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

**Moorish Revival movie palace**, opened 1926, **Miller & Pflueger** (Timothy Pflueger — the Castro, the
Paramount); SF Landmark 1996; a Crunch Fitness gym since, still with its marquee and blade sign.

## Data (claims)

- OSM way/206662303: `height=14`; a ~1 130 m² deep rectangle (auditorium behind a street front); plan in
  `EVIDENCE.md`.
- LiDAR 201006.0002505 (same outline): median **14.1 m**, max **19.1 m** (the minarets/sign).

## Photographs — `docs/shots/refs/notable/alhambra/` (open every one)

- `wiki-image.jpg` — THE reference (from the south-west along Polk): a **cream stucco** street front under a deep
  **tiled eave on carved brackets**; **two slender minarets** — tall square shafts with a ribbed onion/cone cap —
  rising above the roof at the front corners; a tall **vertical blade sign "ALHAMBRA"** projecting over the
  sidewalk; a **marquee** across the entrance.
- `mapillary-0.jpg` — the marquee close up: a deep box with a **scalloped, coloured crest** ("ALHAMBRA") over the
  sign panels; a **band of star/lattice panels** in the frieze above; small **pointed Moorish arched windows**.
- `mapillary-2.jpg` — the blade sign and bracketed eave from the side.
- `mapillary-1/3.jpg` — mostly neighbours; the side of the minaret in mapillary-3.

Colours: stucco ≈ `#e6d4b6`; tile eave ≈ `#9a5a3c`; minaret caps ≈ `#d9c3a0` with darker ribs; marquee crest teal
≈ `#4a8f8a` and red ≈ `#b0403a`; sign white/blue panel.

## What the model must show

1. A ~14 m street block (the auditorium behind can be a plain stucco box at the same or slightly lower height).
2. On **Polk Street**: the bracketed **tile eave**, the **two minarets** (~19 m) at the front corners, the vertical
   **blade sign**, the **marquee** with its crest, a star-panel frieze, pointed arched windows.
3. Cream stucco throughout.

## Orientation

Choose faces by the fit frame (Pacific Exchange lesson). 2330 Polk is on the WEST side of Polk Street, so the
front faces **east** — `"front": 90`; the Polk front is the ring edge facing local −z. Render with `--front=90`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `alhambraTheatre_2330_Polk` (grep first; the other builders
  there show helpers, surfaces and comment style — and `EMIT` from `src/render/models.ts` for the sign/marquee).
- `public/landmarks/san-francisco/b6.json` — in the ONE entry named "Alhambra Theatre", change `procedural` to
  `alhambraTheatre_2330_Polk`, add `"front": 90` and a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Alhambra Theatre" --front=90 --out=docs/shots/models/notable`;
  a side-by-side next to `wiki-image.jpg` and `mapillary-0.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-AUDIFFRED.md ======== -->

# Redo: The Audiffred Building, 100 The Embarcadero at Mission Street

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/audiffred/EVIDENCE.md`, history `wiki.txt`.

The current model is `H4.h4_audiffredBuilding` (in `batches/h4.ts`) — a glass-base box with no mansard. You write a
NEW builder; the old one stays. The neighbour way/193054135 ("Steuart Street block", a chicago restyle) is not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

1889, built for Hippolite d'Audiffret; SF Landmark No. 7; Boulevard restaurant today. Wikipedia: "of brick, with
projecting brick quoins on the corners of the second floor… emulates the Second Empire style… There are three
floors, the third being within a wood-framed tiled **mansard roof decorated with a diamond pattern**." One of the
few surviving waterfront buildings on the land side of the Embarcadero.

## Data (claims)

- OSM way/193054136: `building:levels=3`, `roof:shape=mansard`, no height; ~550 m² on the Mission/Embarcadero
  corner; plan in `EVIDENCE.md`.
- LiDAR 201006.0006070 (same outline): median **15.4 m**, max **19.2 m**.
- Assessor: built 1889, masonry.

## Photographs — `docs/shots/refs/notable/audiffred/` (open every one)

- `wiki-image.jpg` — THE reference (the Embarcadero and Mission fronts): two storeys of **red brick** with **white
  stone quoins and window surrounds** (segmental/arched heads), a **dark storefront band** at ground level with a
  cornice lettered "The Audiffred Building", then a steep **grey-blue slate mansard** with a row of **pedimented
  dormers** and a light cornice/cresting at the top; a small corner turret-like dormer cluster at the corner.
- `mapillary-2.jpg`, `mapillary-3.jpg` — the same, today, from the street corners.
- `mapillary-0/1.jpg` — mostly trees; ignore.

Colours: brick ≈ `#8f3f2e`; trim ≈ `#ece6d8`; mansard slate ≈ `#5d6670`; storefront dark ≈ `#2a2c2e`.

## What the model must show

1. Two brick storeys over a dark storefront band, ~10–11 m, with white quoins and window surrounds.
2. A **steep mansard** (third storey) rising to ~15 m, slate-grey, with a row of **dormers** on each street front,
   and a light cornice/cresting — the defining shape. The tower grammar has a mansard crown; use it or build the
   mansard yourself.
3. A slightly emphasised corner.

## Orientation — do NOT infer a face from the ring's vertex order

Lesson from the Pacific Exchange: choose faces by the fit FRAME. The main front faces **the Embarcadero, bearing
≈ 45°** — set `"front": 45` and put the main front on the ring edge facing local −z; the Mission Street front is the
adjacent edge. Render with `--front=45`. Here both street fronts get the full treatment anyway; the back walls
(neighbours) can be plain brick.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `audiffredBuilding_100_Embarcadero` (grep first; read the
  other builders there for helpers, surfaces and comment style).
- `public/landmarks/san-francisco/h4.json` — in the ONE entry named "The Audiffred Building", change `procedural`
  to `audiffredBuilding_100_Embarcadero`, add `"height": 16`, `"front": 45` and a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="The Audiffred Building" --front=45 --out=docs/shots/models/notable`;
  a side-by-side next to `wiki-image.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-BOHEMIAN.md ======== -->

# Redo: Bohemian Club (city clubhouse), 624 Taylor Street at Post

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/bohemian/EVIDENCE.md`.

The current model is `H2.bohemianClub` = `fromRecipe('edwardian-terracotta', {})` — a grey office recipe. You write
a NEW builder; the old one stays (do not edit `batches/h2.ts`). The neighbour way/48995284 has its own brick restyle
(`reface-tall-05.json`) — not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

The Bohemian Club's city clubhouse: "a six-story masonry building at the corner of Post Street and Taylor Street"
(Wikipedia), 1934 (Lewis P. Hobart). Red-brown **brick**, restrained 1930s detailing; famous for the **ivy** that
mantles much of its Post and Taylor fronts; flags over the corner; an arched entrance.

## Data (claims)

- OSM way/48995281: `height=27`, ~1 740 m² corner footprint; plan in `EVIDENCE.md` (Taylor runs N–S on the west,
  Post E–W on the south — check against the plan).
- LiDAR 201006.0001455 (same outline): median **26.8 m**, max 36.7 m (rooftop structures).
- Assessor: built 1934, masonry.

## Photographs — `docs/shots/refs/notable/bohemian/` (open every one; not all show the club)

- `mapillary-3.jpg` — the club: **red-brown brick** with stone trim, regular punched windows, and a **thick ivy
  mantle** climbing the lower storeys.
- `mapillary-2.jpg` (right half) — the club's brick block from down the street, **flags** on the roof corner,
  ~6 storeys plus a top storey/cornice.
- `mapillary-5.jpg` (right) — the brick corner with a tall **arched doorway** at street level.
- `mapillary-0.jpg` — ivy and brick at the base.
- **`mapillary-4.jpg` (Dakota Hotel) and `mapillary-1.jpg` are neighbours — ignore them.**

Colours: brick ≈ `#8e4a36`; trim/stone ≈ `#d8cdb8`; ivy green ≈ `#4f7a3a` (dark) / `#6f9a4a` (light).

## What the model must show

1. A **six-storey red-brick block** filling the corner footprint, ~27 m, with a cornice/parapet line.
2. **Regular punched windows** with light stone trim; a stone base course.
3. The **ivy**: large irregular green patches over the lower 2–4 storeys of the street fronts (flat panels just
   off the wall with a leafy surface/colour, ragged top edges — not a uniform band).
4. An **arched entrance** at the corner/Taylor side; a couple of **flagpoles** on the roof corner.

## How

- Read the builders in `src/render/landmarks/sf/districts/notable.ts` (plan alignment, finding edges, surfaces,
  comment style). Identify the Post and Taylor street fronts from the plan mapped onto `fit.ring`.


## Orientation — do NOT infer a face from the ring's vertex order

Lesson from the Pacific Exchange (2026-10-15): the baked city ring can start at a different vertex than the shot
tool's, so a builder that picks its front by vertex index put the colonnade on the back wall in the city. Choose
faces by the fit FRAME: set a numeric `"front"` (the bearing from the building to its main street) in the entry,
and put the main front on the ring edge facing local −z. Render with `--front=<that bearing>` (the shot tool needs
the flag to build the ring in that frame). Procrustes alignment of an irregular plan is fine for interior features.

Here: the corner sits at Post (south) and Taylor (west); use `"front": 180` (Post) and find Taylor as the edge facing local ±x accordingly — check which in a shot.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `bohemianClub_624_Taylor` (grep first).
- `public/landmarks/san-francisco/h2.json` — in the ONE entry named "Bohemian Club", change `procedural` to
  `bohemianClub_624_Taylor`, add `"height": 27` and a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Bohemian Club" --out=docs/shots/models/notable`;
  a side-by-side next to `mapillary-3.jpg` and `mapillary-2.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, how you found the street fronts, side-by-side path.


<!-- ======== MODEL-CHATEAU.md ======== -->

# Model: The Chateau, 2701 Van Ness Avenue at Greenwich

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/chateau/EVIDENCE.md`. Unmodelled (a generic box);
flagged model-worthy by the photo pass ("steep dark hipped roof with dormers and gables"). The Comfort Inn next door
(way/33808671, a restyle) is not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A ~1920s **French Château-style** apartment building: seven storeys of **cream/ivory stucco** with regular windows,
iron balconettes, **fire escapes** on the street fronts, a rusticated base with **round-arched entrances**, and on top
a **steep dark slate mansard/hipped roof** with **pedimented dormers** and **gabled pavilions** at the corners,
tall chimneys — a château roofline on Van Ness.

## Data (claims)

- OSM way/69707522: "The Chateau", `building:levels=8`, `height=26`; plan in `EVIDENCE.md`.
- LiDAR 201006.0002702 (the outline): median **26.0 m**, max **30.3 m** (the roof peaks/chimneys).
- Streets, measured: **Van Ness Avenue 24 m EAST (bearing 81°)** — the main front; **Greenwich Street 29 m SOUTH
  (171°)** — the side. The corner is the south-east corner.

## Photographs — `docs/shots/refs/notable/chateau/` (open every one)

- `way-69707522-01.jpg`, `-02.jpg`, `-03.jpg` — THE references: the cream block, the steep dark mansard with dormers
  and corner gables, chimneys, fire escapes, the arched entrance.
- `mapillary-0/1.jpg` — the base and arched doors; `mapillary-2.jpg` (scaffolded wall, green neighbour) — context.

Colours: stucco ≈ `#e6dcc8`; trim lighter ≈ `#f1ebdf`; roof slate ≈ `#4a4e55`; fire escapes dark ≈ `#3a3a3a`.

## What the model must show

1. A ~7-storey cream block to the eaves (~23 m) on the outline.
2. A **steep dark mansard** (~5–7 m tall) all round with a row of **pedimented dormers**, **gabled pavilions** rising
   at the street corners, and chimneys — to ~30 m.
3. Regular windows with trim, **fire escapes** on the Van Ness and Greenwich fronts, a rusticated base with **arched
   entrances**.

## Orientation

`"front": 81` (Van Ness) on local −z; Greenwich is the adjacent edge facing ~171°. The shot tool's auto cameras look
from +z — check with explicit views (`--view=<name>:-1.5708,1.4,70,0,14,0` and a corner view).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `theChateau_2701_VanNess` (grep first; `audiffredBuilding_100_Embarcadero`
  has a dormered mansard, `whittierMansion_2090_Jackson` roofs and gables — read them, do not change them).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/69707522"], "name": "The Chateau (2701 Van Ness)", "procedural": "theChateau_2701_VanNess", "front": 81, "height": 30, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `way-69707522-02.jpg` and `-03.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-CHINA-BASIN.md ======== -->

# Model: China Basin Landing, 185 Berry Street — two long buildings (Berry Street Building, Wharfside Building)

Evidence pack, 2026-10-15. Raw data (BOTH plans): `docs/shots/refs/notable/china-basin/EVIDENCE.md`.
Unmodelled (generic boxes); flagged model-worthy by the photo pass ("glass wall with an arched portico and
setbacks"). Nothing else modelled within 80 m except a brick restyle on way/679290110 — not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A converted 1920s Southern Pacific warehouse complex on China Basin, rebuilt as offices: two **very long (~250 m)
five-storey blocks** side by side along Berry Street and the water. Each is a **pale grey-white concrete frame**
(piers and floor bands) filled with **big gridded glass windows** (blue-grey, fine white mullions), and punctuated
at intervals by **entrance pavilions**: a solid white tower bay rising a little above the roof with a **large
round-arched window** at the top, square punched openings beside it, and a stair up from the street.

## Data (claims)

- OSM way/46264110 "China Basin – Berry Street Building": `building:levels=5`, `height=25`, 7 163 m².
- OSM way/46264108 "China Basin – Wharfside Building": `height=23`, 7 624 m² (the long rectangle on the water side).
- Both plans in `EVIDENCE.md` (each a long thin rectangle ~250 × 30 m running SW–NE).
- Streets, measured from the Berry Street Building: **Berry Street 21 m to the NORTH-WEST (bearing 315°)** — its
  front. The Wharfside Building's front faces the water (bearing ~135°) — its back faces the Berry Street Building.

## Photographs — `docs/shots/refs/notable/china-basin/` (open every one)

- `way-46264110-02.jpg` — THE reference: the Berry Street front — white concrete frame, glass grid, an entrance
  pavilion with its big arched window, steps and a railing along the base.
- `way-46264110-01/03.jpg`, `way-46264108-0*.jpg`, `mapillary-0..3.jpg` — more of the same and the context; some
  frames show neighbours (brick on the right of mapillary-3) — ignore those parts.

Colours: frame white/pale grey ≈ `#d9dbdc`; glass ≈ `#6d8392` with white mullions; pavilion white ≈ `#e9eaea`.

## What the model must show

ONE builder used by BOTH entries (a shared builder is correct here — the two blocks are one design; say so in both
notes). For each block, on its own footprint:
1. A five-storey (~23–25 m) concrete-frame block with a regular **glass grid** between piers and floor bands, on
   all four sides.
2. **Entrance pavilions** every ~60 m along the long FRONT side: a solid white bay ~8 m wide, ~2 m taller than the
   roof, with a **round-arched window** at the top storey, two square openings, and steps at the base.
3. A plain railing/plinth band along the base.

## Orientation

Front on the ring edge facing local −z (the city puts the entry's `front` bearing there). Berry Street Building:
`"front": 315`; Wharfside Building: `"front": 135`. The shot tool's auto cameras look from +z — check with an
explicit `--view=<name>:-1.5708,1.35,180,0,12,0`. Keep it cheap: these are long (≤ 8 k triangles each).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `chinaBasinLanding_185_Berry` (grep first; read the builders
  there for blocks from the fit frame, surfaces and style).
- `public/landmarks/san-francisco/notable.json` — ADD two entries:
  `{"osm": ["way/46264110"], "name": "China Basin Landing – Berry Street Building", "procedural": "chinaBasinLanding_185_Berry", "front": 315, "height": 25, "note": "…"}`
  `{"osm": ["way/46264108"], "name": "China Basin Landing – Wharfside Building", "procedural": "chinaBasinLanding_185_Berry", "front": 135, "height": 23, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render the Berry Street entry; side-by-side next to `way-46264110-02.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`.

Report in 4–6 lines: what you built, triangles per building, orientation, side-by-side path.


<!-- ======== MODEL-CITY-HALL-DOME.md ======== -->

# Model: the dome of San Francisco City Hall (Arthur Brown Jr., 1915)

Evidence pack, 2026-10-26, for the dome stage of `cityHall` in `src/render/landmarks/sf/city-hall.ts` (the block,
portico and pavilions were already modelled; the dome, drum and lantern were a kit `dome()` over a prism and were
rebuilt from these photographs). Manifest entry: `public/landmarks/san-francisco.json`, OSM relation/7261820,
`front: 90` (the Polk Street portico faces the plaza on local −z), `height: 94`.

## Photographs (Wikimedia Commons; reference only, never material)

| file | what it shows | author · licence · date |
|---|---|---|
| [Dome of San Francisco City Hall - San Francisco, CA - DSC01290.JPG](https://commons.wikimedia.org/wiki/File:Dome_of_San_Francisco_City_Hall_-_San_Francisco,_CA_-_DSC01290.JPG) | the whole dome stage three-quarter from the plaza corner: drum, attic, dome, lantern and spire with the block's cornice and a pavilion pediment | Daderot · CC0 · 2013-11-05 |
| [Dome of San Francisco City Hall - San Francisco, CA - DSC01299.JPG](https://commons.wikimedia.org/wiki/File:Dome_of_San_Francisco_City_Hall_-_San_Francisco,_CA_-_DSC01299.JPG) | the dome stage close, straight on: the paired columns, pedimented windows, the garland attic with its urn pedestals, the ribs, cartouches and oculi, the crown balustrade and the lantern | Daderot · CC0 · 2013-11-05 |
| [San Francisco City Hall - Dec. 2025.jpg](https://commons.wikimedia.org/wiki/File:San_Francisco_City_Hall_-_Dec._2025.jpg) | the Polk Street front in elevation (long lens): the dome over the portico, used for the stage heights | 9yz · CC BY-SA 4.0 · 2025-12-23 |
| [San Francisco City Hall dome.jpg](https://commons.wikimedia.org/wiki/File:San_Francisco_City_Hall_dome.jpg) | the dome from the far end of Civic Center Plaza, as a rider sees it: what has to read at 300 m | Torbjörn Jörgensen (Flickr) · CC BY-SA 2.0 · 2009-12-18 |

All four opened and looked at. No wraps or scaffolding in any; the 2009, 2013 and 2025 pictures agree.

## What the dome is, top down (from the photographs)

1. **Finial and spire.** A gilt urn-and-ball finial on a slim dark lead spire, octagonal, with a gilt ornament collar
   where it leaves the lantern roof.
2. **Lantern.** A small square tempietto: gilt columns in pairs at its four corners (eight), a dark lead core with an
   arched opening on each face, a gilt entablature, gilt urns at the corners, then a concave lead roof rising into
   the spire.
3. **Crown.** A gilt-and-blue iron balustrade rings the dome's top round the lantern's foot.
4. **The dome.** Lead-grey (pale blue-grey in sun), taller than a hemisphere, rising nearly vertically off its foot. Its
   ribs are gilt mouldings in PAIRS — two gilt lines about a metre apart over each column pair — so 16 rib pairs.
   Between them, in each of the 16 panels, a round oculus with a gilt frame high up and a gilt cartouche with
   swags below it. A gilt band runs round the foot of the dome, and the ribs' feet stand on it.
5. **The attic.** A plain stone band above the entablature with a sculpted garland panel in each bay and, over each
   column pair, a pedestal carrying a tall stone urn; the dome's foot is set in from the attic.
6. **The drum.** SIXTEEN bays (counted from the Dec. 2025 elevation: window centres at 0°, ±22.5°, ±45°, ±67.5°):
   a window with a triangular pediment in each bay between PAIRS of fluted Doric columns standing proud of the
   drum wall, each pair under its own break (ressaut) in the entablature. A stone balustrade rings the foot of the
   drum on the podium.
7. **The podium.** A square base with a pedestal at each corner carrying an urn, on the block's roof.

## Measurements used

Total 93.7 m (307 ft) to the finial. Dome diameter about 34 m across the drum, taken as: dome foot 32 m across
(r 16), drum wall r 17, column ring r 18.6, entablature r 18.2 / 19.1 over the pairs, foot balustrade r 20.4.

Stage heights read off the Dec. 2025 elevation in proportion (block cornice to finial = 1155 px = 65.2 m,
0.0565 m/px), rounded and fitted to the builder's block (roof attic at 28.5 m):

| stage | metres | from |
|---|---|---|
| podium (square base and corner pedestals) | 28.5 – 36.5 | 160 px |
| drum plinth and foot balustrade | 36.5 – 39.5 | 50 px |
| colonnade (paired Doric, 16 pairs) | 39.5 – 51.5 | 220 px |
| entablature | 51.5 – 54 | 45 px |
| attic (garlands, urn pedestals; urns to 61) | 54 – 58 | 70 px |
| dome, foot band to crown rim | 58 – 72.8 | 220 px foreshortened; built taller than a hemisphere (rise 14.8 on r 16) |
| crown balustrade and lantern foot | 72.8 – 74.5 | 30 px |
| lantern (columns 74.5–80, entablature to 81.5, roof to 84.5) | 74.5 – 84.5 | 195 px |
| spire | 84.5 – 91.5 | 90 px |
| finial | 91.5 – 93.7 | 65 px |

Colours: gilt `[0.82, 0.66, 0.24]` (the `GILT` the other SF builders use); the dome's lead `[0.5, 0.55, 0.62]`;
the spire and lantern roof a darker lead `[0.38, 0.42, 0.48]`; stone as the block's `GRANITE`.

## Recognisability test (written before the first screenshot)

1. a lead-grey dome with gilt ribs, taller than a hemisphere, over a colonnaded drum;
2. paired columns with pedimented windows between them, and urns on the attic over the pairs;
3. a gilt tempietto lantern with a dark spire and gilt finial.

## Cost

`tests/landmarks.test.ts` holds every builder under 25,000 triangles; the whole of City Hall, dome included, must
stay under it (it was 16,464 with the kit dome).


<!-- ======== MODEL-CLARKE-MANSION.md ======== -->

# Model: the Clarke Mansion ("Nobby Clarke's Folly"), 250 Douglass Street at Caselli Avenue

Evidence pack, 2026-10-26. Builder `clarkeMansion_250_Douglass` in `src/render/landmarks/sf/clarke-mansion.ts`
(replacing the 2026-10-16 photo-pass sketch that lived in `districts/notable.ts`); manifest entry in
`public/landmarks/san-francisco/photo-pass-1016.json` (edited in place — first entry wins and that fragment is
included before `notable.json`).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

Alfred E. "Nobby" Clarke's 1891–92 mansion at the head of Eureka Valley: a four-storey **Baroque Queen Anne** house in
**pale grey-white painted wood** (fish-scale shingle bands over clapboard, white trim) on a **dark grey rusticated
basement storey**, set on a lot that rises above the street behind a retaining wall. San Francisco Landmark 80; the
Victor Apartments since 1909. Not cream, not a single corner tower: see below.

## Data (claims)

- OSM way/263884980 (`addr 250 Douglass Street`, `height=14`, `wikidata=Q4722577`), 24 vertices, 311 m². Centroid
  37.759605, −122.439573. Extents 24.0 m east–west × 18.1 m north–south; the long edges bear 86°/266° (the city grid
  here, 4° off east–west). The only round corner OSM drew is the **south-east** one (vertices v6–v11, a 6-facet bay
  ~5 m across); the north and west edges carry 1–2 m jogs.
- Streets, measured from the extract: **Caselli Avenue ~10 m NORTH of the north wall** (bearing 266 along the
  house); **Douglass Street ~20 m EAST** of the east wall. The lot corner is the north-east corner.
- Baked terrain (model metres, lower is lower): Douglass at Caselli −28.3, Douglass east of the house −25.2,
  Douglass at 19th −16.3; Caselli 60 m west of Douglass −23.1. Under the house: north edge −25.4, south edge −22.7.
  So Douglass falls northward to Caselli, Caselli rises westward, and the lot rises ~2.7 m from Caselli to its back.
- The bake has no named landmark for this way, so `"front": "street"` would fall through to the long-axis fit;
  the entry carries a numeric bearing.

## Photographs — `docs/shots/refs/notable/clarke-mansion/` (open every one)

| file | what it shows | licence |
|---|---|---|
| `commons-0.jpg` | the CONICAL tower on its round bay, seen from Douglass; the east side, 2-storey wing with balcony to the left | CC0, BriefEdits, 2024 (Commons "250 Douglass Street, exterior … 01") |
| `commons-1.jpg` | THE reference: the whole Caselli front from the north-east — both bell domes, porch, gable, cupola, conical tower behind-left, "250" gate | CC0, BriefEdits, 2024 (… 02) |
| `commons-2.jpg` | the front square-on: porch columns, balcony with urns, gridded ornament, gable with striped panels, chimney | CC0, BriefEdits, 2024 (… 03) |
| `commons-3.jpg` | the front from the east end, the right bell bay, the annex and garage at the west end | CC0, BriefEdits, 2024 (… 04) |
| `commons-4.jpg` | the front from further east: the dark basement, retaining wall, planted strip, garage at the right | CC0, BriefEdits, 2024 (… 05) |
| `commons-5.jpg` | the west end: the right bell bay over the garage, the neighbour attached beyond | CC0, BriefEdits, 2024 (… 06) |
| `commons-6.jpg` | the roofscape from the north-west, elevated: ridge, cupola, chimney, bell dome, hipped side bay | CC BY-SA 2.0, Kevin Collins, 2009 ("The Caselli Mansion, San Francisco (3720041013)") |

Mapillary: `tools/sf-photos.ts` found no frame for the way (the house stands back from the street behind trees).

Colours (from the photographs): walls ≈ `#d7dadd` pale grey-white; trim ≈ `#f2f2f0`; ornament stripes ≈ `#6e7276`;
basement ≈ `#5c6064`; roof slate ≈ `#474a4e`; bell domes and cone lead-grey ≈ `#8d8f88` (the cone paler, slate
shingle); finial balls gold; chimney red brick ≈ `#9c4a38`; windows dark.

## Which way it faces — the photographs overrule the brief

The brief assumed the front faced Douglass. It faces **Caselli, north**:

1. In `commons-4`/`commons-5` the street rises to the viewer's RIGHT: at the left end the main floor stands a
   retaining wall plus a full basement storey above the pavement (~4.3 m), at the right end a garage door's height
   (~2.7 m). Caselli rises westward; Douglass falls northward. Only a north-facing front has its right end uphill.
2. A neighbour is **attached** at the right end of the front (`commons-5`): west along Caselli there are houses; east
   of the house is Douglass Street.
3. Viewed from the front, the conical tower is at the rear-LEFT — south-east — which is exactly the one round bay
   OSM drew. `commons-0` shows that tower from Douglass with the east wing beside it.
4. `commons-6`, elevated, is taken from the hill to the north-west and sees the front gable on its left.

So the manifest carries `"front": 356` (the north edge's outward normal), the address being Douglass only because the
gate is there.

## Part by part (what the model must show)

Three things that make it recognisable from across the street: **(a) twin ribbed bell domes with gold balls on round
bays flanking the front; (b) a tall slate cone with a gold ball on a round tower at the back-left, rising a storey
above the eaves; (c) a square louvred cupola with a pyramidal cap and a red brick chimney over a big striped front
gable.** If a screenshot shows none of these, it has failed.

- **Basement**: a full dark grey rusticated storey (barred windows) over the whole plan, buried on the uphill
  (south) side; a dark retaining wall with an iron fence at the pavement, a planted strip, a stair up to the porch.
- **Main floor** (~4.1 m): clapboard, tall white-framed sashes; a one-storey **porch** across the middle of the front
  on four fluted Corinthian columns, balustraded between the columns, a deep bracketed cornice; the front door
  behind it.
- **Second floor** (~3.6 m): fish-scale shingles, same sashes; over the porch a **balcony** with a turned balustrade
  and four **urns** on its posts, and behind it a wall panel of square-gridded ornament under a dentilled band.
- **Round bays** at both front corners, three storeys from the basement to a dentilled cornice above the main eaves,
  each capped by a **ribbed lead-grey bell (ogee) dome** with a gold ball.
- **Conical tower** at the rear-left (south-east) corner: a round bay three storeys up, a dentilled cornice above the
  eaves, a short glazed belvedere stage, then a tall slate-shingled **cone** with a gold ball and a spike.
- **Roof**: a steep dark slate hip, ridge running east–west; a big **front gable** at the centre with white bargeboards,
  a pair of windows and vertical striped (stick-work) panels, a small balustrade before it; a segmental-arched dormer
  beside it; gabled dormers on the sides; two roof lights.
- **Cupola**: square, white, louvred, on the ridge just behind the gable, with a pyramidal slate cap and a spike;
  the **chimney** red brick with four pots, on the ridge to the right of the gable; a smaller white stack at the back.
- **Annex** at the front-right (north-west): a lower two-storey shingled piece with a hipped roof, the **garage door**
  at the pavement; the lot's neighbour adjoins beyond it.
- Fire escapes (white iron) on the front and the east side: skipped — invisible at 25 km/h.

## Outcome (2026-10-27)

Built: `clarkeMansion_250_Douglass` in `src/render/landmarks/sf/clarke-mansion.ts` (the 2026-10-16 sketch removed from
`districts/notable.ts`), **6,884 triangles**; the manifest entry in `photo-pass-1016.json` edited in place to `front: 356`.
Parts in a design frame measured off the OSM ring as the city fits it (hx 11.6, hz 8.6; −z Caselli, −x Douglass):
the dark basement from 3 m underground to the main floor, clapboard and shingle storeys, the two round bays with ribbed
lathed bells and gold balls, the south-east tower with its glazed belvedere and cone, the hip with the striped front
gable, segmental and gabled dormers, the louvred cupola (`spireOn`, four sides) and the brick chimney, the porch
(`colonnade`, fluted Corinthian, modillions) with its balustrades, balcony and urns, the gridded ornament panel, the
lower annex under its own hip, and along Caselli the retaining wall on `fit.groundAt` with an iron fence, gate piers and
the flight up to the porch. Shots: `docs/shots/models/notable/clarkeMansion_250_Douglass-{front,corner,street,top}.png`.
Checked in the city from Caselli, from Douglass and from the air (views/san-francisco.json "Clarke Mansion — from
Caselli at Douglass"): all three recognisable features read from across the street. Approximated or skipped: the
fire escapes, the garage door at the west end (the pavement there is nearly at lot level in the bake), the exact
24-vertex jogs of the plan, the planted strip (never plant anything).


<!-- ======== MODEL-DE-YOUNG.md ======== -->

# The de Young Museum and its garden (2026-10-27)

Owner's brief: "our current version has grass and trees on top (there are not trees; i think the grass is supposed to
be skylights …). We won't do the whole sculpture garden, but we have the giant safety pin and a few others … there are
big bright hedges nearby that should be modeled." Then: Three Gems ("a tunnel leading to a hemispherical underground
chamber, with a hole in the top … a 'press O to observe' option might make sense here") and the Gazing Ball ("a
reflective ball with an embedded rift", with a photograph).

## Sources

- **OSM**: relation/1652482 (two outers: way/23867087 main block, way/888799026 wing; five inner rings = courtyards),
  the Hamon Tower's eight `building:part` slices way/1418750068 … with min_height/height (13 → 51 m), Three Gems
  way/705001032, the sculpture garden hedges way/705001026/028/033/035, Pomodoro node/9828842238, Corridor Pin
  node/6621511985. Fetched by `tools/deyoung/rings.py` (cached in cache/deyoung/) into
  `src/render/landmarks/sf/de-young-rings.ts`.
- **The owner's satellite screenshot** (Google Maps, in the chat): skylight bands, the hedge stripes along the south-east
  front, the courtyard wedges. Registered to OSM with an affine fit on seven shared points (Rideout Fountain, Cervantes,
  the pin, Three Gems, the café, the building's east and south corners): residuals 2–6 m. A first two-point
  registration drifted 14–18 m west at the museum's far end and put a fictitious "canopy" over Three Gems — use the
  affine fit for anything else read off this picture.
- **The owner's photograph** of the Pomodoro sphere on its cube.

## What was wrong

The old builder drew three green "courtyards" on the roof as `decks` with `trees: true`; the city planted them. Neither
the courtyards nor the skylights are grass. The Corridor Pin stood 120 m off, on the museum's north-west side.

## What is drawn (`de-young.ts`, `de-young-garden.ts`)

| piece | how |
|---|---|
| roof | `capPolygonWithHoles` over each OSM outer, the courtyards cut through; no decks |
| walls | copper from 4.4 m to the roof; the ground floor glazed and set back 1.4 m under a copper soffit |
| courtyards | OSM's inner rings: glass walls facing in, a copper band under the roof edge, a dark floor |
| skylights | three bands of 4 × 5 m glass panels along the long axis, dropped where a panel would hit a court or the edge |
| Hamon Tower | the eight slices' outlines lofted into one ruled copper skin (drawn as slices it read as a stack of turned boxes), the glazed observation floor 46–50 m under an overhanging lid |
| hedge rows | `deYoungHedges`: rows run out 3–19 m from the south-east face in lime / crimson / orange / dark green / gold, two groups on the main block, one on the wing, clear of the sphinxes; the garden's OSM hedges dark and head-high |
| Three Gems | `threeGems`: grassed mound on OSM's ring, concrete passage and portal, domed chamber with bench, cove light (glows after dark) and oculus; inside faces wound by their true normal and lit as facing up (lit truly they were near black) |
| Pomodoro's sphere | `pomodoroSphere`: polished bronze (metal, smooth normals) on a grey cube; a ragged tear, a dark core with teeth, the shell lined inside |

Triangles: museum ~400, hedges 1 600, Three Gems ~1 100, sphere ~4 300.

## Press O

`game.ts` OBSERVE has a `skyspace` entry: from 100 m (the garden's paths are not on the ride network) the pill offers
"sit in Three Gems"; O puts the eye 1.3 m over the chamber floor looking up through the oculus, a drag turns round the
sky (`OrbitLook.pitchRange` allows looking up only here). Checked in the running game: pill, view, drag.

## Guesses, plainly

- Which way the hedge rows run (out from the facade) and their colours: read off a satellite picture only.
- Three Gems' passage bearing (112°) and the rift's bearing (150°): not in any picture.
- The chamber floor is at grade; the real one is sunk.

## Shots

`tools/model-shots.ts --views=deyoung | gems | sphere` (showcase); city views by `tools/look.ts` over 37.7712, −122.4689.


<!-- ======== MODEL-EMANU-EL.md ======== -->

# Model: Temple Emanu-El (Congregation Emanu-El), 2 Lake Street at Arguello Boulevard

Evidence pack, gathered 2026-10-15. Everything below was checked by hand; where two sources disagree it says so.

## Every source here can be wrong — the photographs are the ground truth

The owner, 2026-10-15: "our data can be wrong, or OSM data can be wrong… buildings can be labeled as other things,
the difference between buildings and building parts is inconsistent, sometimes heights are in feet or storeys
instead of meters… every data source we have is imperfect. The ground truth is Mapillary images, but it's often
difficult to see a whole building in one image."

So treat every number below as a claim to check against the pictures, not a fact:

- **OSM**: outlines can be out of date or merged with neighbours; a `building:part` may be the whole building or
  vice versa; tags can say the wrong thing (Temple Emanu-El's dome part is drawn today as an apartment block).
- **LiDAR** (2010): heights are a footprint's median and maximum — a median over a stepped building is neither the
  wall nor the roof, and anything rebuilt since 2010 is missing. The 2025 renovation here added floors *below*
  ground, so the 2010 survey should still hold above ground.
- **Assessor**: storeys are a record keeper's count (4 here, for a building whose sanctuary is one enormous room).
- **Wikipedia**: "45 m dome" may be to the finial, from the street, or rounded.

Where the photographs and a number disagree, believe the photographs, and say so in your report. Several frames
show only part of the building — piece the whole together from all of them (count storeys and window rows, compare
the dome's width with the drum and the wall below it) rather than trusting any one view.

## What it is

Synagogue, dedicated April 1926. Architect **Arthur Brown Jr.** (Bakewell & Brown, the City Hall architects) with
Sylvain Schnaittacher. **Byzantine Revival / Mediterranean Revival**, inspired by Hagia Sophia (Wikidata Q5160642;
German Wikipedia: "Die Kuppel mit Terrakottaziegeln ist 45 Meter hoch … Der Bau ist von der Hagia Sophia inspiriert.
Im Innenhof befindet sich ein Kreuzgang mit offenen Säulengängen."). AIA's most beautiful building in Northern
California, 1927. A $97 M renovation finished 2025 added floors below street level and a third classroom floor;
the domed sanctuary was not altered. Texts: `docs/shots/refs/notable/emanu-el/wiki.txt`, `dewiki.txt`.

## OSM (the bake's input)

- **relation/3654752** — `building=synagogue`, multipolygon: outer way/274565593 (25 nodes), inner way/274565594
  (the courtyard, a hole). `ele=68`. No height tag. In the package this building's id is **7309505** (a relation is
  packed as 2·id+1) — an earlier batch looked `way/7309505` up on the OSM API, found a Finnish road, and dropped the
  building as "stale". **Use `relation/3654752` in the manifest.**
- **way/1153003006** — `building:part=yes`, `roof:shape=dome`, no height: the dome's footprint, a circle of radius
  ~12.9 m (20 vertices). It is in the package as its own building (drawn today as a 20 m `sfapartment`), so the
  entry must claim it too.
- Neighbours, NOT this building: St John's Presbyterian (way/274615294, 201 Arguello, already modelled as
  `stJohnsPresbyterian`), the Presidio Terrace houses to the west and north (9–11 m).

Plan in metres, x east, z north, from (37.78740, −122.45980), **in OSM's vertex order** (outer ring):

    outer: (-45.9,-17.8) (-44.8,-37.4) (-44.2,-37.9) (-43.9,-44.6) (28.4,-40.7) (26.0,0.9) (26.5,0.9) (26.1,7.3)
           (25.8,7.3) (23.9,44.4) (15.3,44.0) (15.2,46.4) (-4.5,45.4) (-4.4,43.1) (-12.2,42.7) (-11.8,35.1)
           (-12.1,35.1) (-10.2,-1.0) (-9.8,-0.9) (-8.9,-15.9) (-35.9,-17.4) (-35.9,-16.6) (-45.5,-17.1)
           (-45.5,-17.8)                                                       area ≈ 4 125 m²
    courtyard (hole): (0.1,-12.3) (17.2,-11.3) (18.4,-31.6) (1.3,-32.6)        area ≈ 348 m²
    dome: centre (7.6, 17.8), radius 12.9

So: an L. The **sanctuary** is the tall east block, x −12…26, z −1…46 (about 38 × 47 m), with the dome over its
middle. South of it the **front range** x −9…28, z −44…−1 wraps the **courtyard** (an open cloister, ~17 × 20 m).
The **west wing** x −46…−9, z −44…−17 (about 37 × 27 m) is the school/office block. Lake Street runs along the south
(z ≈ −50), Arguello Boulevard along the east (x ≈ +35). The entrance is through the courtyard from Lake Street.

**`fit.ring` is only the outer ring, in the model's own rotated, recentred frame — the hole and the dome are not in
it.** To place the courtyard and dome, map the plan above onto `fit.ring`: it is the same polygon (possibly reversed
to run anticlockwise, possibly starting at another vertex), so solve for the rotation + translation that best
matches the two vertex lists (try both orders and every starting offset, keep the smallest residual; a 2-D
Procrustes/Kabsch on 24 points), then transform the courtyard and dome through it. Do this at build time inside the
builder so it holds however the fit is oriented, and fall back to the ring's own bounding box if the residual is
over ~2 m or `fit.ring` is undefined (print nothing; just fall back). The stub's shots came out as a box of about
the L's bounding box, so check early (a temporary `console.log` you remove before reporting) whether the shot tool
hands you a ring, and what the residual is.

## LiDAR (DataSF building footprints, 2010 survey; heights above ground)

| footprint | where | median | max |
|---|---|---|---|
| 201006.0000786 (3 114 m²) | the sanctuary and front range | 18.3 m | **44.1 m** (dome top) |
| 201006.0002842 (1 018 m²) | the west wing | 16.5 m | 21.9 m |
| 201006.0176433 / 0176435 (3 m² each) | inside the courtyard | 8.2 m / 7.5 m | 9.9 / 9.2 m |

Ground under the building ~65–69 m (it falls toward the south-east). Wikipedia (de): dome **45 m**. So: dome top
44–45 m; sanctuary walls and the stepped blocks round the drum mostly ~18–28 m; west wing ~16–22 m; courtyard
arcade ~8–9 m.

## Assessor (2025 roll)

One parcel point inside the outline: built **1926**, **4 storeys**, use COMM, construction type **A** (steel frame).

## Photographs (look at every one) — `docs/shots/refs/notable/emanu-el/`

- `commons-Congregation_Emanu_El__San_Francisco.jpg.jpg` / `commons-Sinagoga_…` — from Arguello/Lake, the whole
  pile: the **terracotta-tiled dome** with fine ribs, on a **tall octagonal-ish drum ringed with round-arched windows**,
  stepped down through square **buttress blocks** to the sanctuary walls; the gable of a cross-arm with a **huge
  round-arched window** in a recessed arch; the lower front range with a blue awning.
- `commons-Congregation_Emanu_El.jpg.jpg` — Arguello side: the drum and dome over a **gabled front with a deep
  round-arched portal**, and the long low **west/south range** with a terracotta **tile roof** and chimney.
- `commons-Temple_Emanu_El__dedicated_in_1926…` — inside the courtyard: the **monumental arched portal** (a tall
  round arch framing a recessed, richly carved entrance), the cloister arcade, a fountain.
- `commons-Exterior_of_Temple…` — close-up of the carved portal.
- `commons-Synagogue_near_Julius_Kahn_Park…` / `commons-Presidio_Terrace…` — the dome over the neighbourhood: it is
  THE skyline object of Presidio Heights; the dome and drum read from far away.
- `mapillary-0…5.jpg` — 2023–25 street views from Lake, Arguello and Presidio Terrace: the cubic stepped massing,
  **cream/pale-buff stucco** everywhere, cornices edged with small **terracotta tile** brackets (a dentil-like band
  under each eave), gabled ends, the arcaded courtyard wall on Lake Street with round arches. (Construction fencing
  in 2025 frames — ignore it.)

Colours from the photographs: walls warm cream stucco ≈ `#e8dcc6` (sunlit) — it reads slightly pink in some light;
dome terracotta tile ≈ `#a9603f` with lighter ribs; roof tiles on the gables and the west range terracotta
≈ `#9c5236`; window glass dark; the portal's carved surround the same cream.

## What the model must show (the gist, in order of importance)

1. The **dome** — terracotta, 45 m to the top, on its **drum of round-arched windows** — over the sanctuary at the
   dome centre. This is what people see from blocks away.
2. The **stepped cubic massing** around the drum (square buttress blocks stepping down, Hagia-Sophia-like) and the
   **gabled cross-arm ends** with the giant round-arched window in each.
3. The **courtyard** open to the sky, ringed by a low **round-arched arcade** (~8–9 m), with the **great arched
   portal** on its north side (the sanctuary's entrance).
4. The **west wing**: a plainer ~16–20 m block, terracotta tile roof edge, punched arched windows.
5. Cream stucco walls everywhere; terracotta tile on the dome, gables and eaves.

Not needed: interior, the fountain, carving detail, the 2025 below-grade floors.

## How (read these first)

- `docs/archive/sf-batches/BRIEF.md` — the general modelling brief (materials, checking, quality bar). Its "Your files"
  section is replaced by the one below.
- The kit: `src/render/landmarks/church.ts` (`church()`; Temple Sherith Israel, a 1905 domed synagogue, is
  `sherithIsrael` in `src/render/landmarks/sf/kit-churches.ts` — a useful comparison, but Emanu-El is far bigger and
  is NOT a nave church), `src/render/landmarks/tower.ts`, `src/render/landmarks/parts.ts` (look for dome/cupola/drum
  helpers), `src/render/landmarks/models.ts` (`box`, `prism`, …), `surfaceTag` in `src/render/cartoon-material.ts`.
  City Hall (`src/render/landmarks/sf/city-hall.ts`) has a drum and dome built by hand — read how.
- The kit works well for square-ish blocks with setbacks; the dome, drum and arcade will be your own polygons. Use
  the kit where it fits (the west wing, the sanctuary walls) and build the rest directly.
- A circle-ish footprint part is NOT a reason to model a cylinder tower: the dome sits on the sanctuary roof.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — `NOTABLE.templeEmanuEl` is a STUB (a plain box, so the entry and
  the shot tool could be proven to work); replace it with your builder, keeping the name. Comment it like the others: building, year,
  architect, what the model shows and why, citing the photos.
- `public/landmarks/san-francisco/notable.json` — the entry is already there
  (`{"osm": ["relation/3654752", "way/1153003006"], "name": "Temple Emanu-El", "procedural": "templeEmanuEl", "front": "street", "height": 45, …}`);
  replace only its `note` with yours.
- `docs/shots/models/notable/` — your screenshots.

Do NOT edit any other file. Do not run git, bakes, or a dev server (one runs on http://localhost:5200 with hot
reload). Do not use a browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Temple Emanu-El" --out=docs/shots/models/notable`
  — four views on the real footprint. **Read them and compare with the photographs**, and iterate until the dome,
  drum, stepped massing, courtyard and wings read as this building. Check the dome sits over the right part of the
  plan (north-middle of the sanctuary, NOT over the courtyard or the west wing).
- `npx vitest run tests/landmarks.test.ts` — under 25 k triangles (aim ≤ 15 k).
- `node tools/typecheck.js` — clean.

Report: what you built (and which parts are kit vs your own geometry), the triangle count, the transform residual
you got when mapping the plan onto `fit.ring`, the screenshot paths, and anything you could not do.


<!-- ======== MODEL-FOURTH-CHURCH.md ======== -->

# Model: Fourth Church of Christ, Scientist — now the Internet Archive, 300 Funston Avenue (Richmond District)

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/fourth-church/EVIDENCE.md`.

Unmodelled today (a generic box). Nothing else stands within 40 m (checked).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

1923, a Christian Science church in the form of a **Greek temple**; since 2009 the headquarters of the Internet
Archive. White, neoclassical: a **giant colonnade of fluted columns** on the main front under a deep entablature and
a raised **attic**, a stepped podium with wide **steps**, plain white side walls with tall windows and pilasters.

## Data (claims)

- OSM way/38092130: `building=church`, `height=15`, ~1 320 m²; plan in `EVIDENCE.md`.
- LiDAR 201006.0002068 (same outline): median **15.2 m**, max **16.7 m**.
- Assessor: built 1922, masonry.
- Streets, measured against the street graph: **Funston Avenue 30 m to the WEST (bearing 267°)** — the main
  colonnaded front; **Clement Street 41 m to the NORTH (357°)** — the side, also columned in the photos.

## Photographs — `docs/shots/refs/notable/fourth-church/` (open every one)

- `wiki-image.jpg` — THE reference (from the Funston/Clement corner): the white temple; **six giant Ionic/Corinthian
  columns** across the main front between end bays, a deep plain entablature with an inscribed frieze, a raised
  attic block with acroteria/urns at its corners; the side (Clement) front with **engaged columns/pilasters** and
  tall arched windows; wide steps up to the portico; a low modern annex beside it (not yours).
- `mapillary-0/1/2.jpg` — the portico and side close up: columns full-height, steps, white everywhere.
- `mapillary-3.jpg` — mostly hedge; ignore.

Colours: white/ivory ≈ `#efece4`; shadowed recess ≈ `#c8c6c0`; doors dark.

## What the model must show

1. A white temple block, ~15 m to the cornice, attic a little above.
2. On **Funston** (west): the **giant colonnade** (six columns, full height, `prism`) in front of a recessed wall
   with tall doors, wide **steps**, entablature + attic with corner ornaments.
3. On **Clement** (north): engaged columns/pilasters with tall windows between.
4. Plain white rear/side walls.

## Orientation

Choose faces by the fit frame (measured): `"front": 267` (Funston); Clement is the adjacent edge facing north.
Render with `--front=267`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `fourthChurchScientist_300_Funston` (grep first; read
  `pacificExchange_301_Pine` — the closest example, a colonnaded temple front from the fit frame — and the others).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/38092130"], "name": "Internet Archive (Fourth Church of Christ, Scientist)", "procedural": "fourthChurchScientist_300_Funston", "front": 267, "height": 16, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Internet Archive (Fourth Church of Christ, Scientist)" --front=267 --out=docs/shots/models/notable`;
  a side-by-side next to `wiki-image.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 5 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-FUGAZI.md ======== -->

# Redo: Fugazi Bank Building, 4 Columbus Avenue (Columbus at Montgomery/Washington)

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/fugazi-bank/EVIDENCE.md`, history `wiki.txt`.

The current model is `H2.fugaziBank` = `fromRecipe('edwardian-terracotta', {})` — a generic grey office recipe.
You write a NEW builder; the old one stays (do not edit `batches/h2.ts`).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.
**NOT "Club Fugazi"** (Green Street, `clubFugazi` in tierA-2.json) — a different building.

## What it is

1909, Charles Peter Paff, for John Fugazi's Banca Popolare Operaia Italiana; later the first Transamerica HQ
("Old Transamerica Building"); Jackson Square Historic District; SF Landmark. A **flatiron**: the wedge between
Columbus Avenue and Montgomery Street, its sharp end **rounded** into a curved prow. Originally two storeys with a
cupola on the point; the cupola is gone and a **third storey was added**. **White glazed terra cotta**.

## Data (claims)

- OSM way/32946083: `building:levels=2` (out of date — three storeys stand), `height=16`, start_date 1909. 606 m²
  wedge; plan in `EVIDENCE.md`. The OSM corner at the point may be sharp — the building's is rounded.
- LiDAR 201006.0005711 (same outline): median **15.9 m**, max **20.7 m**.
- Assessor: built 1911, 4 storeys (a mezzanine/basement count), office use.

## Photographs — `docs/shots/refs/notable/fugazi-bank/` (open every one)

- `wiki-image.jpg` — THE prow: the **curved rounded corner** with the entrance (dark bronze doors) at its foot, a
  flagpole on top, three storeys, the long side running away.
- `mapillary-1.jpg` — the long side: **tall round-arched windows** on the ground floor (rusticated base),
  rectangular windows with surrounds on floors 2–3, a heavy **cornice**, a **balustraded attic/parapet** above,
  the rounded prow at the right.
- `mapillary-0.jpg` — the long Columbus side under the Transamerica Pyramid ("…america Corporation" lettering in
  the frieze).
- **`mapillary-2/3/4.jpg` are close-ups of neighbouring walls — ignore them.**

Colours: white/ivory terra cotta ≈ `#ece7dc`; window frames dark; doors dark bronze.

## What the model must show

1. The **wedge** filling the footprint, three storeys (~15–16 m to the cornice, parapet a little above).
2. The **rounded prow** at the sharp end, with the entrance at its foot — build this curve yourself (custom
   polygon segments), the kit's walls are flat.
3. **Arched ground-floor windows** on a rusticated base; punched windows above; cornice + balustrade.
4. White terra cotta.

## How

- Read `templeEmanuEl` / `ritzCarlton_600_Stockton` in `src/render/landmarks/sf/districts/notable.ts` (helpers,
  plan alignment by Procrustes, surfaces, comment style), `src/render/models.ts`, `src/render/landmarks/tower.ts`.
- Find the sharp end from the plan mapped onto `fit.ring` (the vertex with the smallest interior angle).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `fugaziBank_4_Columbus` (grep first).
- `public/landmarks/san-francisco/h2.json` — in the ONE entry named "Fugazi Bank Building", change `procedural`
  from `fugaziBank` to `fugaziBank_4_Columbus` and add `"height": 16` and a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Fugazi Bank Building" --out=docs/shots/models/notable`;
  then a side-by-side of a shot next to `wiki-image.jpg` and `mapillary-1.jpg` (Python PIL), and READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, how you found the prow, side-by-side path.


<!-- ======== MODEL-GARFIELD-COTTAGE-DAHLIAS.md ======== -->

# Garfield Monument, Millwright's Cottage, Dahlia Dell (2026-10-27)

Owner: "Improve the first 3" — the Garfield monument (was the generic `figureOnPedestal`), the Dahlia Garden ("we'll
need a plant model for dahlias") and the Millwright's Cottage ("not sure if we have the millwright cottage" — we did not).

## Garfield Monument — `garfield.ts`, `sights.json`
Commons "Garfield Monument - Golden Gate Park - San Francisco, CA" 01–08, scaled by the Adirondack chair in 01. Pink
granite curb round a lawn terrace (0.8 m), three grey steps, the die (GARFIELD raised, bronze eagle-and-flags trophies on
the sides, a starred frieze), a two-course cornice, the bronze Garfield (3.2 m, frock coat, hands clasped), and the
seated hooded mourner with sword (her right, the viewer's left) and wreath at the front. ~1 400 triangles. **Guess:**
`front` 225, towards the JFK/Pelosi junction — no photograph is geotagged.

## Millwright's Cottage — `millwright.ts`, `parks.json`
OSM way/287927007 (16.1 × 7.5 m). SF Public Works: two storeys, brick bearing walls, slate pitched roof, ~2,560 sq ft.
Commons photographs of the Murphy Windmill (March 2018) show it behind: red brick, white frieze, steep hipped grey slate
roof, white gabled dormers, a brick chimney, white 6-over-6 sashes. Front 232 (the long side towards the mill). 374
triangles. The showcase needs `--fit=8.05,3.75,7.6` (its `--size` is one number; `16.1,7.5` made NaN walls).

## Dahlia Dell — `dahlia-dell.ts`, `parks.json`; the `dahlia` species in assetkit
- **Species**: assetkit `tools/plantgen` (`library-dahlia.json`, `species/dahlia.json`, `paint.py` `dahlia_page`,
  `plantkit.py` `bush()` gains optional keys): 16 entries — decorative, cactus, pompon and bicolour heads, crimson to
  white, 0.9–1.6 m, 274–408 triangles at LOD0. Built into `~/assetkit/public/plants` and its index; **not uploaded**:
  the live game needs `npm run assets:upload` in assetkit, `?assets=local` until then. Not in `OWN_SIZE` (it keeps the
  leafy core, like hydrangea and azalea).
- **Layout — a placeholder**: OSM has only node/3077094260 and the footways round it. Four ring beds round the point,
  cross walks at the quarters, two staggered rows each, 3 m clear of the footways; the entry per plant is picked by the
  loader's hash, so colours mix. Wants a picture of the real beds.


<!-- ======== MODEL-MALLOCH.md ======== -->

# Model: Malloch Building (Malloch Apartments), 1360 Montgomery Street, Telegraph Hill

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/malloch/EVIDENCE.md`; history: `wiki.txt` there.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

**Streamline Moderne** apartments, 1936–37, designed by Irvin Goldstine for the Mallochs; the "Ocean-Liner House";
the apartment in *Dark Passage* (1947). From Wikipedia: four storeys of apartments start at street level on the
upper (west, Montgomery Street) side, and **two more floors — a garage and a sub-basement — sit below, jutting out
to the EAST because of the slope**. On the **west façade, two ~12 m-tall silvery sgraffito figures** (a worker
holding a globe over the Bay Bridge; a Spanish explorer with a telescope) flank the entrance; a third (a robed
woman before a map of California) is on the north side.

## Data (claims)

- OSM **way/262076706**: `building=yes`, `height=14`, address 1360 Montgomery, wikidata Q6744242. 469 m², 14
  vertices — a stepped, notched rectangle; OSM's corners are square even where the real ones are **rounded**.
- **LiDAR** footprint 201006.0007938 (459 m², the same outline): median **13.8 m**, max **16.8 m**.
- **Steep site**: ground under the building ~49 m, but the LiDAR grounds of neighbours run from ~62 m (uphill,
  west) to ~38 m (downhill, east) within 40 m. The model's base is the LOWEST ground under the footprint; use
  `fit.grade` / `fit.groundAt(x, z)` so the Montgomery entrance is at street level and the east end shows the
  extra garage floors below. Check the shots from the downhill side.
- **Assessor**: 1936, 12 condominium records (storeys 0–2 — per-unit, ignore).
- Nothing else is modelled within 40 m (checked).

## Photographs — `docs/shots/refs/notable/malloch/` (open every one)

- `commons-3.jpg` — THE reference: the whole building from the street below. **White** walls; **rounded
  corners**; floors tied by **horizontal balcony bands with thin pipe rails** ("speed lines") that wrap the
  corners; **ribbon windows** with thin dark frames; a roof terrace with railings; a slim **vertical tower**
  (stair/elevator) rising above the roof; the tall **silver-grey mural figure** on the west wall.
- `commons-1.jpg` — the mural figures on the white wall, and the north side.
- `commons-2.jpg` — the entrance: "1360 MONTGOMERY ST." lettering on a horizontally ribbed panel, glass block.
- `mapillary-0…3.jpg` — mostly trees; `mapillary-1` shows the building from the street (white, 4–5 storeys).
  Use them only for massing.

Colours: walls white ≈ `#f2f1ec`; mural figures silver-grey ≈ `#b9bcbf` (a flat painted panel is enough); window
frames dark; rails white/light grey.

## What the model must show

1. A **white, flat-roofed, four-storey block** at street level on Montgomery (west), with the **extra one or two
   floors exposed below on the downhill east side** — the ship's prow.
2. **Rounded corners** and **wrap-around horizontal balcony bands with pipe rails** — the Streamline signature.
   OSM's footprint corners are square: round the main corners yourself (custom polygons — the kit's flat walls
   cannot curve).
3. The **tall silver mural panels** on the west façade either side of the entrance.
4. The stair/elevator tower and roof railings.

## How

- Read `docs/archive/sf-batches/BRIEF.md` (general brief; its "Your files" is replaced below), `templeEmanuEl` in
  `src/render/landmarks/sf/districts/notable.ts` (helpers, plan alignment, comment style), `src/render/models.ts`
  (`box`, `prism`), and `src/render/landmarks/fit.ts` (`grade`, `groundAt`).
- Identify the west (Montgomery) edge from the plan mapped onto `fit.ring` — not by assuming the fit's "front".

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `mallochBuilding_1360_Montgomery` (grep it first; leave
  other builders alone).
- `public/landmarks/san-francisco/notable.json` — ADD:
  `{"osm": ["way/262076706"], "name": "Malloch Building", "procedural": "mallochBuilding_1360_Montgomery", "front": "street", "height": 16, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Malloch Building" --out=docs/shots/models/notable`
  — read every view and compare with `commons-3.jpg`; take an extra `--view` from the east/downhill side.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 6 k triangles.

Report: what you built, triangles, how you found the west edge and handled the slope, where photos overrode numbers,
screenshot paths.


<!-- ======== MODEL-MARKER.md ======== -->

# Model: The Marker hotel (former Hotel Californian), 501 Geary Street at Taylor

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/w71504453/EVIDENCE.md`. Currently a generic box (the
photo pass flagged it model-worthy: "ornate sculpted Beaux-Arts cornice with a pointed corner crown"). A neighbour
(way/71504447) has a brick restyle — not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A ~1910s Beaux-Arts hotel on the south-west corner of Geary and Taylor, a block from Union Square: nine storeys of
**buff/cream brick** with regular windows, a **two-storey rusticated stone base** with **tall round-arched windows**
and an awning-shaded entrance, and a deep **ornamented cornice** with a frieze at the top; the **corner** is
chamfered/rounded and rises a little higher.

## Data (claims)

- OSM way/71504453: `height=28`, "The Marker Union Square"; ~1 750 m²; plan in `EVIDENCE.md`.
- LiDAR 201006.0001428 (the outline): median **28.3 m**, max **32.7 m**.
- Streets, measured: **Geary Street 32 m NORTH (bearing 351°)** — the main front; **Taylor Street 35 m EAST (81°)**.
  The corner in the photos is **Geary/Taylor (north-east)**.

## Photographs — `docs/shots/refs/notable/w71504453/` (open every one)

- `way-71504453-01.jpg` — THE corner: cream block, the stone base with arches, the cornice, the corner.
- `way-71504453-02.jpg` — the base: **tall round-arched windows** in the stone storeys, the cream shaft above.
- `way-71504453-03.jpg` — down Taylor: fire escapes on neighbours (not this building's main front).

Colours: brick ≈ `#d8c79e` (render it a bit greyer — cream turns yellow in the city: about `[0.72, 0.67, 0.55]`);
stone base ≈ `#c2b79e`; cornice ≈ `#d9d0bb`; windows dark; arched windows dark with light frames.

## What the model must show

1. A nine-storey cream-brick block (~28 m) on the outline with regular windows.
2. A **two-storey rusticated stone base** with **tall round-arched windows** on the Geary and Taylor fronts.
3. A deep **cornice + frieze** at the top; the **corner** chamfered and capped a little higher (~31 m).

## Orientation

`"front": 351` (Geary) on local −z; Taylor is the adjacent edge facing ~81°. Render with `--front=351` and explicit
views (the shot tool's auto cameras look from +z): `--view=<name>:-1.5708,1.4,80,0,14,0` and a north-east corner view.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `markerHotel_501_Geary` (grep first; read the builders there,
  e.g. `hotelMetropolis_2_Turk` and `rialtoBuilding_116_NewMontgomery`; do not change them).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/71504453"], "name": "The Marker hotel (501 Geary)", "procedural": "markerHotel_501_Geary", "front": 351, "height": 31, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `way-71504453-01.jpg` and `-02.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 5 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-MARLTON.md ======== -->

# Model: Marlton Manor, Jones Street at Eddy (Tenderloin) — OSM way/35176313

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/marlton/EVIDENCE.md`. A generic box today. Nothing else
modelled within 30 m (checked). Photographs are the ground truth; numbers are claims.

## What it is

A ~1920s eight-storey apartment block on the corner of Jones and Eddy: **sage/olive-grey stucco** walls, **stacked
shallow bay windows** in vertical strips up both street fronts (white window frames), a **deep projecting cornice**
at the top, and a **storefront base** (dark glazing, a few awnings) — see `way-35176313-02.jpg` (THE reference, the
corner from across the street), `-01.jpg` and `-03.jpg`.

## Data (claims)

- OSM way/35176313: "Marlton Manor", `height=25`, ~875 m².
- LiDAR 201006.0003407: median **25.0 m**, max **29.0 m**.
- Streets, measured: **Eddy Street 24 m NORTH (bearing 351°)**, **Jones Street 26 m WEST (261°)**. The corner is
  north-west.

Colours: stucco ≈ `#8f9480` (sage grey-green), trim/bays light ≈ `#d6d6cc`, cornice ≈ `#b8b9ae`, base dark ≈ `#2f3133`.

## What the model must show

An eight-storey block (~25 m) on the outline; on the Eddy and Jones fronts, vertical strips of **projecting bay
windows** (~0.6 m out) between plain wall, regular windows elsewhere; a **deep cornice**; a dark storefront base.

## Orientation

`"front": 351` (Eddy) on local −z; Jones is the adjacent edge facing ~261°. Render with `--front=351` and explicit
views (`--view=<name>:-1.5708,1.4,70,0,13,0`).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `marltonManor_Jones_Eddy` (grep first; read one or two builders there).
- `public/landmarks/san-francisco/notable.json` — ADD:
  `{"osm": ["way/35176313"], "name": "Marlton Manor", "procedural": "marltonManor_Jones_Eddy", "front": 351, "height": 26, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`. No other file; no git, bake, dev server, browser pane.

## Check

Render, side-by-side next to `way-35176313-02.jpg` (Python PIL), READ it; `npx vitest run tests/landmarks.test.ts`,
`node tools/typecheck.js`; ≤ 4 k triangles. Report in 3–5 lines.


<!-- ======== MODEL-METROPOLIS.md ======== -->

# Model: the former Hotel Metropolis (now Found Study), 2–16 Turk Street at Mason

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/metropolis/EVIDENCE.md`. Unmodelled (a generic box);
flagged model-worthy by the photo pass ("distinctive green-tile hipped cap roof on an 11-storey tan block").
Nothing else modelled within 30 m (checked). One block off Market at Powell/Mason — very visible.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A post-1906 ~10-storey hotel on the north-west corner of Turk and Mason: **cream/buff brick-and-stucco walls**,
regular paired sash windows with light trim, **shallow bay windows** stacked up the Turk front, a **black iron fire
escape** zig-zagging down the Mason (east) side, a **dark storefront base** ("FOUND" sign, a hotel canopy at the
entrance), and on top a **deep, dark green-black overhanging cornice/eave** that flares out like a hipped cap all
round the roof — the thing you notice from the street.

## Data (claims)

- OSM way/260127277: `height=34`, ~525 m², address 2–16 Turk; plan in `EVIDENCE.md`.
- LiDAR 201006.0006537 (the outline): median **34.3 m**, max **42.0 m** (a rooftop penthouse / sign).
- Streets, measured: **Turk Street 24 m SOUTH (bearing 171°)** — the front; **Mason Street 27 m EAST (81°)** — the
  side with the fire escape; Market 56 m south-east.

## Photographs — `docs/shots/refs/notable/metropolis/` (open every one)

- `mapillary-2.jpg`, `way-260127277-03.jpg` — THE corner from Turk/Mason: the cream tower, the dark flared cornice,
  the fire escape, the dark base.
- `mapillary-0.jpg` — the dark-painted side wall with the "FOUND" sign and fire escape.
- `way-260127277-01/02.jpg` — the Turk front with its bays and the hotel canopy; the cornice from below.
- `mapillary-1.jpg` — the cream walls close up.

Colours: walls cream ≈ `#e2d2ad`; trim lighter ≈ `#efe6d0`; cornice/eave green-black ≈ `#26302b`; base/storefront
dark ≈ `#2a2b2d`; fire escape black.

## What the model must show

1. A ~10-storey cream block (~34 m) on the outline, regular paired windows, shallow bays on the Turk front.
2. The **deep dark flared cornice** projecting ~1.5 m all round the top (a sloped soffit up to an overhang).
3. A **black fire escape** on the Mason side (stacked landings and diagonal stairs — thin boxes).
4. A dark storefront base with a small canopy.
5. The rear (north) and west party walls plain.

## Orientation

`"front": 171` (Turk) on local −z; Mason is the adjacent edge facing ~81°. The shot tool's auto cameras look from
+z — check with explicit views (`--view=<name>:-1.5708,1.4,70,0,14,0` and a south-east corner view).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `hotelMetropolis_2_Turk` (grep first; read the builders
  there for blocks from the fit frame, surfaces and style).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/260127277"], "name": "Hotel Metropolis (Found Study), 2 Turk", "procedural": "hotelMetropolis_2_Turk", "front": 171, "height": 35, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render; a side-by-side next to `mapillary-2.jpg` and `way-260127277-03.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; ≤ 5 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-MISFIT-TOYS.md ======== -->

# Misfit Toys on the JFK Promenade: the LOVE Blocks and the jacks (2026-10-27)

Owner: "Love blocks at 244 JFK drive. Then giant jacks across the street which are newer", with two photographs and a
satellite view. Builders in `src/render/landmarks/sf/misfit-toys.ts`, entries in `public/landmarks/san-francisco/parks.json`.

## Sources

- **OSM** node/12641813205, "LOVE blocks, by Misfit Toys" — the blocks' lat/lon. The Garfield monument (node/1350891714)
  stands just north-east; the owner's night photograph has it behind the V block, which fixes the row's direction.
- **Rec & Park press release** (March 2026, via the Richmond Review): "Where's the Ball" by Misfit Toys, "10 large-scale
  sculptures made of galvanized steel that replicate jacks", "on the lawn along the Promenade at Nancy Pelosi Drive".
  No sizes given; scaled from the photographs (blocks 1.6–1.8 m, jacks about 1.4 m high).
- The jacks are not in OSM and postdate the satellite picture.

## What is drawn

- **Blocks**: four weathered-wood cubes (planks surface), each face framed and carrying a raised painted glyph from a small
  stroke font — L red, O slate, V green, E red, with A, C, 2, 4, 7, F round the sides. Each tipped (yaw, then about its
  own x and z) and sunk so its lowest corner is 0.5 m under the grass. ~1 800 triangles.
- **Jacks**: six arms on three axes with a ball on every end, lying as a thrown jack lies (the +x/+y/+z diagonal straight
  down, on three balls), yaws spread round. ~7 400 triangles for the ten.

## Placement

The jacks stand on the lawn between the Promenade and the trail south of it, each at least 3.2 m from every OSM way's
line (9.5 m from the Promenade's), 4 m apart. Two earlier spreads put jacks on the roadway and then two on the trail: the
check took only ways with a vertex near the lawn, and the trail's vertices are 30 m off at either end. Check against
every segment.

## Guesses

The blocks' tilts and which letters are on which sides past the four main ones; the jacks' exact spread.


<!-- ======== MODEL-MUSIC-CONCOURSE-FOUNTAINS.md ======== -->

# Model: the Music Concourse fountains, Golden Gate Park

2026-10-27, for `musicConcourse` in `src/render/landmarks/sf/strawberry-hill.ts`, and the moving-water system in
`src/render/water.ts`. Owner: "add a fountain rendering system. we already have waterfalls. the large fountains in
golden gate park look really bad … Probably just a shader that imitates moving water, not a particle system."
`?model=musicConcourse`.

## The system was already there

`render/water.ts` (2026-10-06, #516) IS that system: jets, sheets, pools and splashes as fixed meshes whose shader
runs the water through them — no particles. The Legion of Honor fountain, the Vaillancourt Fountain, Huntington Falls
and the Tea Garden falls all use it (`out.water` on the builder's MeshBuilder). The Concourse's three fountains never
moved onto it: their jets were white `strut`s (28 five-piece hairline parabolas round Rideout, a white stick in each
side basin) and their water a glass-tagged prism. That is what looked bad. (`render/fountains.ts` is the older Paris
manifest system; left alone.)

## What changed

**The Concourse fountains** (all three basins on the axis, centred on the middle one):
- rim: a ring of coping stones round an open basin, a dark floor, a `pool` in it; the basin stands on the HIGHEST
  ground round its rim and the coping runs down to the lowest. In the city the terrain under OSM's basin water is
  lower than the paving, and the promenade's gravel strip — wider than the side basins, narrower than Rideout's —
  drew straight across the Rideout pool. The strip now stops at Rideout's rim; under the side basins the floor covers
  it.
- each bronze bowl holds its own `pool` (just over the bowl's solid top) and overflows all round in `sheet`s, white
  `splash` where the curtain lands.
- Rideout: the 28-jet ring is now real jets from nozzles 1.3 m out from the bowl, each topping out a metre over the
  lip and landing inside it (vy = √(2gh), flight T = √(2h/g) + √(2(h − dy)/g), inward speed = distance / T), a small
  splash at each nozzle. The figure and swan are unchanged (no new sculpture).
- side basins: a single 2 m jet out of the bowl, falling back into it.

**`render/water.ts`:**
- a jet now ends in the pool it actually comes down INTO: the highest pool below its apex whose ring contains its
  landing point, else the lowest pool, else 0; `land` overrides. Every jet used to stop at the highest pool's level,
  so the Legion's ring of rim jets ended in mid-air at the height of its central bowl — fixed by this with no change
  to `legion.ts`.
- the pool shader: ripples tilt the surface normal, and through it the pool shows its own tint looking down and the
  sky (the scene's zenith/horizon) at a glancing angle (Fresnel), with a tight sun glint — the sun direction from
  `DAYLIGHT`. Was a two-tone of the tint with blotchy cyan glints.
- `src/model-showcase.ts` raises a model's `out.water` (parented to the model, as `render/landmarks.ts` does), so
  `?model=` and `tools/model-shots.ts` show fountains with their water.

## Checked

Showcase: Rideout three-quarter, low and top-down; a side basin; Legion (rim jets now reach the pool); Huntington Falls
(unchanged). City (`tools/shoot-landmark.sh`, Concourse at −4882, −2488): top-down at 70 m — three basins of water on
the axis, the promenade stopping at Rideout; a low oblique from the south. Vaillancourt in the city, from the plaza:
its sheets, jets and pool were already on this system and show; not changed beyond the pool shader.

Noted, not changed: in the low city oblique a palm of the park's scatter stands at the Rideout basin's south edge.


<!-- ======== MODEL-OLYMPIC-CLUB.md ======== -->

# Redo: The Olympic Club (city clubhouse), 524 Post Street

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/olympic-club/EVIDENCE.md`.

The current model `b4_club_48995282` (in `batches/b4.ts`, entry in `b4.json`) is a grey kit box. You write a NEW
builder; the old one stays. **Same block as the Bohemian Club (624 Taylor, already modelled — not yours).**

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

The Olympic Club's downtown clubhouse (1912), on Post Street between Mason and Taylor. Six storeys: a **white
rusticated stone/stucco base** (two storeys, with columns at the entrance and a balustrade over it) under four
storeys of **red-brown brick** with **round-arched windows** on the upper floor, iron balconettes, carved cartouches,
and a **white modillioned cornice**; flags over the entrance; ivy on the lower walls at the east end.

## Data (claims)

- OSM way/48995282: `building:levels=6`, `height=27`, ~2 160 m² (a deep plot running back from Post); plan in
  `EVIDENCE.md`.
- LiDAR 201006.0001070 (same outline): median **27.4 m**; max 71.5 m is a neighbouring tower — ignore.
- Assessor: built 1912, reinforced concrete.
- Street, measured against the street graph: **Post Street 38 m SOUTH (bearing 171°)** — the front. The other
  sides abut neighbours (Taylor 72 m W, Sutter 67 m N are beyond other buildings).

## Photographs — `docs/shots/refs/notable/olympic-club/` (open every one)

- `wiki-image.jpg` — THE reference (along Post Street): white two-storey base with an entrance portico of columns
  and balustrade, red brick above with regular windows, the top row round-arched, a deep white cornice, flags.
- `mapillary-0.jpg`, `mapillary-1.jpg` — the base/brick junction, arched windows, cartouches, balconettes.
- `mapillary-1/2.jpg` — ivy covering part of the lower brick (east end). A delivery truck in front — ignore it.

Colours: brick ≈ `#8a4b3a`; white base/trim ≈ `#ecebe6`; ivy ≈ `#4f7a3a`.

## What the model must show

1. A six-storey block on the footprint, ~27 m.
2. On **Post Street**: white rusticated two-storey base with a **columned entrance + balustrade**, red brick upper
   storeys, **arched top-storey windows**, white **cornice**, a couple of flagpoles; some ivy at the east end.
3. Plain brick on the party walls/back.

## Orientation

Choose faces by the fit frame (measured): `"front": 171` (Post Street). Render with `--front=171` (the auto cameras
can be 90° off — add an explicit `--view` facing the front).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `olympicClub_524_Post` (grep first; `bohemianClub_624_Taylor`
  is next door and similar — brick, ivy, flags — read it and the others for helpers and style).
- `public/landmarks/san-francisco/b4.json` — in the ONE entry named "The Olympic Club", change `procedural` to
  `olympicClub_524_Post`, add `"front": 171` and a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="The Olympic Club" --front=171 --out=docs/shots/models/notable`
  plus an explicit front `--view`; a side-by-side next to `wiki-image.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-PACIFIC-EXCHANGE.md ======== -->

# Redo: Pacific Exchange (Pacific Coast Stock Exchange), 301 Pine Street at Sansome

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/pacific-exchange/EVIDENCE.md`, history `wiki.txt`.

The current model `b5_bank_256066230` (in `batches/b5.ts`, entry in `b5.json`) asks the facade kit for a giant
order but **draws no columns at all** — a plain grey window grid (2026-10-15 review shots). You write a NEW
builder; the old one stays (do not edit `batches/b5.ts`).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.
**The 1930 Stock Exchange Tower (155 Sansome / the tower behind) is a DIFFERENT building with its own model** —
model only the low temple on Pine Street.

## What it is

Built 1915 as the U.S. Treasury subtreasury, neoclassical (Milton Dyer); remodelled 1930 as the Pacific Coast
Stock Exchange by Miller & Pflueger, with **monumental Yosemite-granite sculpture groups by Ralph Stackpole**
("Agriculture" / "Industry") on plinths flanking the Pine Street front. Grey granite throughout.

## Data (claims)

- OSM way/256066230: `height=16`, ~1 000 m² rectangle on the Pine/Sansome corner; plan in `EVIDENCE.md`.
- LiDAR 201006.0002868 (same outline): median **15.9 m**; max 48.1 m is the neighbouring tower, ignore.
- Assessor: 1909, office use.

## Photographs — `docs/shots/refs/notable/pacific-exchange/` (open every one)

- `wiki-image.jpg` — THE reference, the Pine Street front: a **recessed colonnade of ~10 giant unfluted columns**
  (Tuscan/Doric, full height of the façade above a few steps) between **two solid granite end pylons**; a plain
  **attic/entablature** across the top; the **Stackpole figure group on a tall plinth** standing out in front of the
  pylon (one at each end); wide **steps** along the front.
- `mapillary-0.jpg` — the colonnade from up Pine Street.
- `mapillary-3.jpg` — a Stackpole group close up: massive stylised standing figures carved in the plinth block.
- `mapillary-1.jpg` — the Sansome side: plain granite wall, punched windows.
- **`mapillary-2.jpg` is 155 Sansome — the tower's entrance, not this building — ignore.**

Colours: grey granite ≈ `#b9b8b2` (one stone, slightly lighter on the sculptures ≈ `#c8c6bf`); the recess behind
the columns darker; windows dark.

## What the model must show

1. The **low granite temple** filling the footprint, ~16 m.
2. On **Pine Street**: the **recessed giant colonnade** between the two **end pylons**, the attic over it, the
   steps — the columns must clearly read (cylinders, `prism`, ~1 m diameter, full height).
3. The two **sculpture groups**: tall blocky plinths in front of the pylons topped/carved with stylised standing
   figures (a few boxes/prisms suggesting two figures each is enough).
4. Plain granite side walls with punched windows.

## How

- Read the builders in `src/render/landmarks/sf/districts/notable.ts` (Ritz-Carlton has columns, Procrustes plan
  alignment, surfaces, comment style). Find the Pine Street (south) edge from the plan mapped onto `fit.ring`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `pacificExchange_301_Pine` (grep first).
- `public/landmarks/san-francisco/b5.json` — in the ONE entry named "San Francisco Pacific Exchange Building",
  change `procedural` to `pacificExchange_301_Pine` and add a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="San Francisco Pacific Exchange Building" --out=docs/shots/models/notable`
  (use `--front=<bearing>` / `--view` so a shot faces the Pine front); a side-by-side next to `wiki-image.jpg`
  (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 8 k triangles.

Report in 4–6 lines: what you built, triangles, how you found the Pine front, side-by-side path.


<!-- ======== MODEL-PAIGE.md ======== -->

# Model: Paige Motor Car Company Building, 1699 Van Ness Avenue at Sacramento

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/paige/EVIDENCE.md`. Unmodelled today; nothing else
within 35 m (checked).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A 1919 auto showroom on Van Ness's old "Auto Row" (Wikidata Q56276015): a cream terra-cotta corner block, a
**giant arcade of round arches** across the ground storey (the old showroom bays), and **two storeys of big
multi-pane steel windows** above between piers, under a deep bracketed cornice.

## Data (claims)

- OSM way/257946618: `height=16`, a simple ~915 m² quadrilateral; plan in `EVIDENCE.md`.
- LiDAR 201006.0003080 (same outline): median **16.0 m**, max 21.1 m.
- Assessor: built 1919, reinforced concrete.
- Streets, measured against the street graph: **Van Ness Avenue 30 m EAST (bearing 81°)** — the main front;
  **Sacramento Street 23 m NORTH (351°)** — the side front. Both are dressed alike (the corner at their meeting).

## Photographs — `docs/shots/refs/notable/paige/` (open every one)

- `wiki-image.jpg` — THE reference (from the corner): cream/buff terra cotta; a **tall ground-storey arcade** —
  round arches with dark shopfronts and signs filling them, medallions between the arches; above, **two storeys of
  large divided-light windows** (many small panes, white frames) in wide bays between slim piers; a **deep cornice**
  with brackets and a dentil band; flat roof.
- `mapillary-0/1/2.jpg` — the arcade close up, today ("COMPASS" signs in the arches).

Colours: terra cotta ≈ `#d9c9a4`; window frames white ≈ `#efefe8`, glass dark; arch infill dark ≈ `#2c2f33`.

## What the model must show

1. A three-storey corner block, ~16 m to the cornice.
2. On **Van Ness** (east) and **Sacramento** (north): the **round-arched ground arcade** (arches ~6–7 m tall,
   dark infill), then **big multi-pane windows** across two storeys between piers, a bracketed **cornice**.
3. Plain party walls on the other two sides.

## Orientation

Choose faces by the fit frame (measured): `"front": 81` (Van Ness); Sacramento is the adjacent edge facing north.
Render with `--front=81`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `paigeMotorCar_1699_VanNess` (grep first; the builders
  there — e.g. `rialtoBuilding_116_NewMontgomery`, `bohemianClub_624_Taylor` — show corner blocks from the fit
  frame, surfaces, comment style).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/257946618"], "name": "Paige Motor Car Co. Building (1699 Van Ness)", "procedural": "paigeMotorCar_1699_VanNess", "front": 81, "height": 16, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Paige Motor Car Co. Building (1699 Van Ness)" --front=81 --out=docs/shots/models/notable`
  (the auto cameras can be 90° off — add an explicit `--view` facing the corner); a side-by-side next to
  `wiki-image.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 5 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-PEACE-PAGODA.md ======== -->

# Model: the Peace Pagoda, Japantown (Yoshiro Taniguchi, 1968)

Evidence pack, 2026-10-27, for `peacePagoda` in `src/render/landmarks/sf/peace-pagoda.ts`. Third attempt: the first
(a five-tier drum-and-cone kit pagoda, `pagoda-kit.ts`, no photograph) and the second (white discs over a 5.6 m drum,
16 thin ribs, 2026-10-16) were quick passes in large batches, and the owner's GLB that replaced them was a coarse scan.
Manifest entry: `public/landmarks/san-francisco/scratch-1.json`, OSM way/1458363734 (`building=pagoda`, its height tag
a meaningless 0.01, so nothing is baked and the plan is not read from a ring).

## Photographs (reference only, never material)

| file | what it shows |
|---|---|
| owner's photograph 1 (2026-10-27, "years ago") | three-quarter from the plaza, low: the stepped plinth, the dark top of the lowest roof, the undersides' brackets, the sorin |
| owner's photograph 2 | the same side, further back: all five roofs and their rim lugs, the sorin's rings and gilt finial |
| owner's photograph 3 | near-elevation, long lens, after the recent restoration: brown roof tops on every tier; used for the heights |
| `docs/shots/refs/notable/peace-pagoda/c0.jpg` (Commons, night) | from below, lit: the radial bracket fans under each roof, the fin columns round the core |

## What it is, bottom up

1. **Plinth.** A dark grey stepped base, octagonal, three or four steps, its edge about under the lowest roof's rim.
2. **The ground storey.** A ring of white radial fins (deeper than they are wide) round a darker core; taller than the
   storeys above.
3. **Five roofs, all of one kind.** A thin white slab with a white fascia and a slightly raised rim, **dished**: its
   underside concave seen from below, like the inside of an umbrella — level where it leaves the core, curving down
   ever more steeply to the rim (owner, 2026-10-27: "the underside of each level is concave, not convex", "as are the
   rafters supporting it"); the top a dark metal surface on the same curve (grey-green before the restoration, bronze-brown after) rising gently to the core — the lowest
   roof's is the steepest and the one seen from the plaza. The **underside** is the signature: deep tapering
   rafters, their tops following the dish, fanning out from the fin columns, three to a column, so a tier reads as a wheel of 24 spokes; a white lug
   stands on the rim at every bracket's end, the "teeth" seen in every photograph.
4. **The storeys between.** A slender core cylinder with eight radial fins round it; each fin's top is a wide capital
   the three brackets of the roof above fork from.
5. **Sorin.** A bowl where it leaves the top roof, then nine rings on a dark mast (verdigris, light-edged), about a
   fifth of the height, and a gilt open crown with a ball on top.

## Measurements used

Total 30 m (the usual figure is 100 ft; the manifest's 30 kept). Heights read off photograph 3 in proportion (ground to
finial 785 px, 0.038 m/px); roof radii from photograph 3, checked against c0 (which, from below, exaggerates the
taper), the lowest set to the OSM way's ~13 m across.

| stage | metres |
|---|---|
| plinth | 0 – 0.75 (three steps, r 7.4 / 6.9 / 6.4) |
| roof 1 (the rim's foot; R 6.6, the underside rising 1.0 m to the core) | 4.3 |
| roof 2 (R 6.2; the upper four dished 0.8 m) | 8.3 |
| roof 3 (R 5.8) | 12.2 |
| roof 4 (R 5.4) | 15.9 |
| roof 5 (R 5.0) | 19.3 |
| sorin bowl | ~20.3 – 21.5 |
| nine rings | 21.5 – 27.4 |
| gilt crown and ball | 27.4 – 30.0 |

Ground fins: twelve at r 2.8 round a core of r 2.0. Upper fins: eight at r 2.1 round a core of r 1.35.

Colours: concrete white `[0.9, 0.89, 0.86]`, the core a shade darker; roof tops bronze-brown `[0.33, 0.27, 0.22]`
(the restored state, photograph 3); plinth `[0.36, 0.36, 0.37]`; sorin verdigris-dark `[0.27, 0.33, 0.3]`; gilt as
City Hall's `[0.82, 0.66, 0.24]`.

## Recognisability test (written before the first screenshot)

1. five thin, wide, white discs, barely tapering, stacked on a slender core — not a stack of drums or cones;
2. from below, every disc a wheel of deep white brackets, with white teeth on the rim;
3. a tall ringed sorin with a gilt crown, on a dark stepped plinth.

## Cost

18,408 triangles (the curved rafters are six segments each), under the 25,000-triangle ceiling of
`tests/landmarks.test.ts`.

## Looked at

In the showcase (`tools/model-shots.ts --model=peacePagoda --views=pagoda`) and in the city from Peace Plaza and
from the air (two views in `views/san-francisco.json`). The undersides' normals are leant outward past the true ones
(see `soffit()`): turned straight down they took only the ground colour and drew near black.


<!-- ======== MODEL-PIER43-ARCH.md ======== -->

# Model: Pier 43 Ferry Arch, Fisherman's Wharf

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/pier43-arch/EVIDENCE.md`.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

The 1914 **headhouse of the Belt Railroad's ferry slip**: a decorated hoisting tower that lifted rail cars on and
off car ferries (Wikipedia, `wiki.txt`). Rehabilitated 2002–03 after a 1998 fire. Today a free-standing white
**triumphal-arch-like pavilion** at the end of a wooden pier, with railway tracks running through the arch.

## Data (claims)

- OSM **way/288472570**: `building=yes`, `height=15`, wikidata Q60775538. A thin footprint ~25 × 8 m (182 m²),
  long axis running SW–NE. Plan in `EVIDENCE.md`. **The long side is the arch's FACE**; the opening passes through
  the SHORT side (the rails run through it, along the pier). Find which way the long axis lies from `fit.ring`
  (`fit.hx`/`fit.hz` are the half-lengths along/across the fit's long axis).
- **LiDAR** footprint 201006.0030019 (181 m², the same outline): median **14.6 m**, max **16.1 m**, ground at sea
  level.
- No Assessor record (Port property).

## Photographs — `docs/shots/refs/notable/pier43-arch/commons-1…5.jpg` (open every one)

- One great **round arch** through the middle, wide and tall — the opening is roughly half the face's width and
  rises to about two-thirds of the height; its depth is the building's full thickness.
- **Piers** either side of the arch, white, with horizontal **channelled rustication** lines.
- A heavy **cornice**, and above it the top **rises to a peak at the centre** in a shallow pediment-like gable over
  the arch (a stepped/curved parapet line, not a triangle on a box).
- A **low box annex** on one side (left in commons-1/5, ~5 m tall), plain white.
- All white/ivory ≈ `#ecebe6`, grey cornice shadow; trim light grey.
- Wooden pier deck and railings around it are the city's/other models' — not yours.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `pier43FerryArch` to `NOTABLE` (grep the name first; leave
  the other builders alone; `templeEmanuEl` shows the comment style and helpers).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/288472570"], "name": "Pier 43 Ferry Arch", "procedural": "pier43FerryArch", "front": "street", "height": 15, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Pier 43 Ferry Arch" --out=docs/shots/models/notable`
  — read all views, compare with the photographs; the arch must go THROUGH the thin dimension.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 3 k triangles.

Report: what you built, triangles, how you oriented the arch, screenshot paths.


<!-- ======== MODEL-RIALTO.md ======== -->

# Model: Rialto Building, 116 New Montgomery Street at Mission

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/rialto/EVIDENCE.md`.

Today it carries only a stop-gap `brick` restyle (`reface-tall-02.json`, way/79377215) — your model replaces it;
leave that file alone. Neighbours way/79377156 and way/79377160 (149 New Montgomery) are not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

1902 (rebuilt after 1906), **Meyer & O'Brien with Walter Danforth Bliss**, **Renaissance Revival** office block
(Wikidata Q130340558). A 9-storey brick "U": a light court cut into it from the back.

## Data (claims)

- OSM way/79377215: `height=34`, flat roof; a 1 534 m² plan of 13 vertices — a block with a deep notch (the light
  court) on one side; plan in `EVIDENCE.md`.
- LiDAR 201006.0001827 (same outline): median **33.9 m**, max 44.3 m (rooftop structures).
- Assessor: built 1901, 9 storeys, steel frame.
- Streets (measured against the street graph): **New Montgomery Street 29 m to the north-east (bearing 46°)**,
  **Mission Street 36 m to the north-west (bearing 315°)** — the building is on the corner, both street fronts
  get the full treatment.

## Photographs — `docs/shots/refs/notable/rialto/` (open every one)

- `wiki-image.jpg` — THE reference: a 9-storey **tan/buff brick** block, a **two-storey rusticated stone base** with
  big shop windows, a **deep projecting cornice** at the top with a frieze below it, regular paired windows
  between brick piers, a fire escape on one front.
- `mapillary-3.jpg` — the **arched entrance** in an ornate stone surround with carved lettering above.
- `mapillary-2.jpg` — the brick shaft and stone base head-on.
- `mapillary-0.jpg` — the corner from Mission. `mapillary-1.jpg` — a close-up of a neighbour's pier; ignore.

Colours: brick ≈ `#b07a54`; stone base and trim ≈ `#c9bba3`; cornice ≈ `#cfc2a8`; windows dark.

## What the model must show

1. A **nine-storey buff-brick block** on the plan (the light-court notch kept), ~34 m.
2. A **two-storey stone base** with large shop openings and the **arched entrance**; brick shaft with regular
   windows between piers; a **frieze + deep projecting cornice** at the top.
3. Both street fronts (New Montgomery and Mission) dressed; the court and party walls plain brick.

## Orientation

Choose faces by the fit frame, measured: `"front": 46` (New Montgomery); Mission is the adjacent edge facing
~315°. Render with `--front=46`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `rialtoBuilding_116_NewMontgomery` (grep first; the
  builders there show helpers, surfaces, comment style — `bohemianClub_624_Taylor` is a corner brick block).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/79377215"], "name": "Rialto Building (116 New Montgomery)", "procedural": "rialtoBuilding_116_NewMontgomery", "front": 46, "height": 34, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Rialto Building (116 New Montgomery)" --front=46 --out=docs/shots/models/notable`;
  a side-by-side next to `wiki-image.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 6 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-RITZ-CARLTON.md ======== -->

# Model: The Ritz-Carlton, 600 Stockton Street (former Metropolitan Life Insurance Building), Nob Hill

Evidence pack, 2026-10-15. Raw data (OSM plan, parts, LiDAR table, Assessor): `docs/shots/refs/notable/ritz-carlton/EVIDENCE.md`.

## Every source can be wrong — the photographs are the ground truth

OSM outlines and tags can be out of date or wrong, building vs part is inconsistent, heights can be feet or
storeys; LiDAR (2010) gives a footprint's median and maximum, not wall and roof; the Assessor's storey count is a
clerk's. Treat each number as a claim and check it against the photographs; where they disagree, follow the
photographs and say so in your report. No single frame shows the whole building — piece it together.

## What it is

Built **1909** as the Pacific Coast headquarters of the **Metropolitan Life Insurance Company**, by **Napoleon
LeBrun & Sons** (New York); expanded in five stages to the 1950s (James Rupert Miller's firm did 1914–19). A hotel
since 1991. **Neoclassical, faced in white glazed terra cotta**: a monumental front of **engaged Ionic columns**
carrying an entablature, a **central pediment with a sculpted tympanum**, end bays, rusticated (channelled)
walls; later wings carry the same white skin with plain punched windows.

## Data (claims)

- OSM **relation/14543549** (package id 29087099 — a relation is packed 2·id+1; **use `relation/14543549`** in the
  manifest): `building=yes`, `building:levels=8`, `height=30`, tourism=hotel. Multipolygon: outer ring (29 vertices,
  6 419 m²) round a **garden courtyard** (hole, 1 496 m², at roughly x −17…33, z −17…25 in the evidence plan).
  Two `building:part`s inside: way/436648688 (the courtyard, `leisure=garden`, 1 level — a garden over a
  one-storey podium) and way/1091965436 (1 level, 96 m²). Leave both to the city (do not claim them).
- Plan (evidence frame: x east, z north, from 37.791860, −122.406830): roughly a block-filling rectangle
  x −46…43, z −43…50 with notches. **Stockton Street is the west side** (x ≈ −47) — the colonnaded front faces it.
  **California Street is the north side** (z ≈ +50), **Pine Street the south** (z ≈ −43); the east side abuts
  neighbours.
- **LiDAR**: footprint 201006.0000336 (4 488 m²): median **29.8 m**, max **38.0 m**; ground under it from ~38.8 m.
  The site slopes (Nob Hill falls to the east and north) — use `fit.grade` / `fit.groundAt` for street-level
  features; the base is the lowest ground under the footprint.
- **Assessor**: built 1908, **9 storeys**, COMH (hotel), construction A.
- **Note**: a 2026-10-15 photo pass restyled this building `classical` as a stop-gap (`reface-tall-01.json`,
  way/29087099); your model replaces it — leave that file alone, the model wins.

## Photographs — `docs/shots/refs/notable/ritz-carlton/` (open every one)

- `commons-Metropolitan_Life_Insurance_Building.jpg.jpg` — the Stockton front: the long white façade, the central
  **pediment portico on giant Ionic columns**, colonnaded bays either side, a balustraded terrace over the drive,
  awnings at street level. THE reference.
- `commons-Pflueger_MetLife_Patigian.jpg.jpg` — close-up of the **pediment with its sculpted tympanum** and the
  Ionic capitals.
- `commons-San_Francisco_from_The_Ritz…` — a view FROM the hotel; ignore except for context.
- `mapillary-0…7.jpg` — 2023–25 street views round the block: white channelled terra cotta, rows of plain
  punched windows on the side wings (eight-ish storeys plus attic), a heavy cornice. **`mapillary-5.jpg` shows a
  neighbouring brown bay-windowed building, not the Ritz — ignore it.**

Colours: walls white/ivory terra cotta ≈ `#ece8de` (shadows go grey-blue — it is white, not grey); glass dark;
awnings dark/black; roof flat, grey.

## What the model must show

1. A **white neoclassical block**, ~8–9 storeys to the cornice, filling the footprint round its courtyard.
2. On **Stockton**: the **colonnade of giant Ionic columns** (engaged, rising through several storeys from a base)
   with the **pediment** at the centre — the thing anyone would name.
3. Channelled/rusticated wall texture, a strong cornice, plain punched windows elsewhere.
4. The courtyard left open (the garden part stays as the city draws it).

## How

- Read `docs/archive/sf-batches/BRIEF.md` (general modelling brief; its "Your files" section is replaced below),
  `src/render/landmarks/tower.ts` (the tower grammar: base, tiers, faces, cornices — it can raise the white block
  from `fit.ring`), `src/render/landmarks/parts.ts` and `src/render/models.ts` (columns: `prism`; boxes), and an
  existing classical model with columns for comparison — e.g. grep `Ionic\|colonnade\|portico` in
  `src/render/landmarks/sf/` and read one.
- `fit.ring` is the OUTER ring only (no courtyard hole), in the model's rotated frame. If you need the courtyard,
  map the evidence plan onto `fit.ring` (same polygon, maybe reversed/rotated start: solve the rigid transform by
  2-D Procrustes over the vertices, fall back to the bounding box if the residual > 2 m). The colonnade goes on the
  Stockton (west) edge — find it the same way, not by guessing which side is "front".

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — add `ritzCarlton_600_Stockton` to `NOTABLE` (grep the name first).
- `public/landmarks/san-francisco/notable.json` — add ONE entry:
  `{"osm": ["relation/14543549"], "name": "The Ritz-Carlton", "procedural": "ritzCarlton_600_Stockton", "front": "street", "height": 33, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file. No git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="The Ritz-Carlton" --out=docs/shots/models/notable`
  — read all four views and compare with the Commons photographs; iterate until the white block and the Stockton
  colonnade + pediment read as this building, on the right side.
- `npx vitest run tests/landmarks.test.ts` (≤ 25 k triangles, aim ≤ 12 k) and `node tools/typecheck.js`.

Report: what you built, triangles, which edge you put the colonnade on and how you found it, where the photographs
overrode a number, screenshot paths.


<!-- ======== MODEL-SF-FOUNTAINS-MOVING-WATER.md ======== -->

# Model: four San Francisco fountains on the moving-water system

2026-10-27. Follows the Music Concourse fix (`MODEL-MUSIC-CONCOURSE-FOUNTAINS.md`, 77b8d4d). That one moved the
Concourse's three fountains onto `render/water.ts`, the shader that runs water through fixed meshes. Four more SF
builders still drew their water as solid geometry: white `FOAM` boxes and `strut`s, glass-tagged caps and discs. Each
now pushes `out.water` instead. The stone stays as it was, and no sculpture was added.

## What changed

**Levi's Plaza Fountain** (`leviPlazaFountain`, `sf/fountains.ts`):
- the glass cap is now a dark floor with a `pool` over it.
- the pyramid's white stick, with its four white struts, is now a 2.7 m vertical jet (vy = √(2gh)) that falls back onto
  the top tier, with a splash there.
- the white boxes on the tiers are now a skin of water on each tread and a `sheet` over every tier edge onto the tier
  below. The three water sides get them; the stair side stays dry. The lowest sheets fall into the pool, with splashes.
- weirs: a skin of water across each top, a sheet down the far face, and splashes at its foot. The white boxes are
  gone.

**Yoda Fountain** (`yodaFountain`, `sf/fountains.ts`):
- the glass disc is now a dark floor with a `pool` inside the stone ring, which stays open.
- the white boxes standing off three faces are now sheets down all six faces of the faceted block. Each leaves the top
  edge at 0.5 m/s, just enough to follow the face out 0.2 m as it falls. A splash ring lands at the foot.
- In the city this builder is only the far stand-in. Within 120–300 m the `yoda-fountain` GLB from
  `san-francisco-statues.json` (`replaces: "Yoda Fountain"`) is shown instead, and that model has no basin and no
  water. See the `statues.ts` fix below.

**United Nations Plaza Fountain** (`unPlazaFountain`, `sf/civic/un-plaza.ts`):
- the flat cap is now a dark floor with a `pool`. The blocks standing in the water go down to the floor, which shows
  through the water.
- the five vertical jets: white struts, each with a ring of four short arcs, become real jets off the block tops,
  falling back onto them with a splash.
- the four arcs: two-strut polylines become jets with apex 1.1 m over the nozzle. Flight time is
  T = √(2h/g) + √(2(h + top − W)/g), and horizontal speed is distance / T. Each lands on its old landing point in the
  pool, with a splash.
- sheets over the front lips. The two cantilevered slabs and the stacked block now pour from the TOP of the slab: the
  old white boxes hung from the slab's underside down to the water. The stacked pair on the cliff gets a sheet onto the
  lower block and a second one from it into the pool.
- **stands on the highest ground round its coping**, with its outer face carried down to the base, as `standOnHighest`
  in `art.ts` does. In the city the plaza falls across the 34 × 25 m box, the pool was under the terrain, and the lawn
  the city draws there showed between the blocks.

**MLK Memorial Waterfall** (`mlkWaterfall`, `sf/yerba-buena.ts`):
- the falls: each gap between the piers had a green glass pane with a white box behind it, which read as a stripe.
  The pane stays, and a `sheet` now falls past it from just under the walk into the water, with a splash.
- the water: the flat cap over the two ponds is now a `pool`. The fountain's own water, OSM `way/25298444` (the falls'
  pool, from the wall's foot out to the near edge of the ponds), was missing. It is now embedded as `MLK_FALLS_WATER`
  with a floor and a pool, so the falls land in water. One continuous body of water runs from the wall to the ponds.

**`render/water.ts`:** a pool is now triangulated with earcut instead of fanned from its centroid. The fan drew water
outside the MLK ponds' outline, which is not convex. The convex basins (Legion, Vaillancourt, the Concourse) come out
the same as before.

**`render/statues.ts`:** when a model is in, the procedural landmark it `replaces` was hidden by mesh name, but its
moving water was not. That water is parented to the landmark under its own names (`water:pool|splash|flow:<name>`),
so the Yoda Fountain's sheets and pool hung in the air round the GLB's pedestal. Those three meshes are now hidden and
shown with their landmark. Only those: signs are parented to the landmark too and keep their own gating.

## Checked

- **Showcase** (`tools/model-shots.ts --entry=… --view=…`): three-quarter and top-down of each, plus close views of
  Levi's pyramid, the UN Plaza blocks and the MLK wall.
- **City** (`tools/shoot-landmark.sh`): three-quarter and top-down of each:
  - Levi's at 868, 1052: the pool, the pyramid's jet and sheets, the weirs.
  - UN Plaza at −126, −1419: water and jets after the lift.
  - MLK at 865, −937: falls on the wall over one body of water.
  - Yoda at −3386, 648: the GLB, clean, with no floating water.
- earcut against the convex pools: showcase shots of `legionFountain` and the Music Concourse (Rideout's round pool
  with its ring of jets) draw as before.
- typecheck clean. `vitest`: 2436 passed and 1 failed. The failure is `tests/audit-builders.test.ts` ("every registered
  builder is named by some city"), which reports `saintAnneOfTheSunset`. That test was already failing before this
  change (the builder came in with 0ab8966) and has nothing to do with it.

## Noted, not changed

- The `yoda-fountain` GLB says "the model is the whole fountain", but it has no basin or water. Up close, the Yoda
  Fountain is a dry pedestal on the lawn. The water drawn here shows only beyond the GLB's LOD range. A fix would mean
  adding the basin and water to that asset, or letting a statue entry carry water.
- MLK: the apron of dark and light triangle tiles lies on the WALK side of the wall, behind it and partly under the
  walk, not in front of the water.
- UN Plaza: the real pool is sunk into the plaza. Here it is raised, like a basin on a slope. On the downhill side its
  coping stands over the paving by the plaza's fall across the box.


<!-- ======== MODEL-SPRECKELS.md ======== -->

# Repair: Spreckels Mansion, 2080 Washington Street (Lafayette Park)

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/spreckels/EVIDENCE.md`.

**This is a REPAIR of an existing model, not a new one.** The builder `spreckelsMansion` in
`src/render/landmarks/sf/batch-1006.ts` (entry: `public/landmarks/san-francisco/h4.json`, osm way/257004417,
height 15) already describes the right building and has most of the right parts. Its defect, seen in the
2026-10-15 review shots (`docs/shots/refs/notable/spreckels/` has no shots; render them yourself first): **the
fluted columns/pilasters on one front stand DETACHED, floating several metres in front of the wall**, and the
model reads as grey rather than white limestone.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

Beaux-Arts palace, 1913, George Applegarth, for Adolph and Alma Spreckels; white limestone; faces Lafayette Park
across Washington Street (south). NOT the Queen Anne "Spreckels Mansion" on Buena Vista West — a different house.

## Data (claims)

- OSM way/257004417: `building:levels=3`, `height=15`, ele 104, wikidata Q100451768. Plan in `EVIDENCE.md`.
- LiDAR and Assessor: see `EVIDENCE.md`.

## Photographs — `docs/shots/refs/notable/spreckels/` (open every one)

- `commons-1.jpg` — **HABS 1960 south elevation**: THE reference. Three storeys: a rusticated base storey, then
  **fluted Ionic/Corinthian pilasters running through the two upper storeys** set INTO the wall plane (they project
  a few tens of centimetres, no more), **tall round-arched French windows** with cartouches between them, a deep
  **modillioned cornice** over a frieze, and a **balustraded parapet**. Symmetric; slightly projecting end bays.
- `commons-2.jpg`, `commons-3.jpg` — the same front in colour: white/ivory limestone ≈ `#efece4`, dark glass,
  wrought-iron balconettes; a tall clipped hedge along the street.
- `mapillary-0…4.jpg` — the street today: mostly the hedge with the cornice and parapet above it.

## Your job

1. Render the CURRENT model first:
   `node --experimental-strip-types tools/model-shots.ts --entry="Spreckels Mansion" --out=docs/shots/models/notable`
   and read the shots, so you see the floating columns for yourself.
2. Read `spreckelsMansion` in `batch-1006.ts` and find why the columns land off the wall (frame/offset/normal
   error). Fix it so every pilaster sits ON its wall, projecting ≤ 0.5 m, between the arched windows, through the
   two upper storeys — as in `commons-1.jpg`.
3. Make the stone read white/ivory in the shots (the material/colour, not a grey).
4. Leave everything else that already matches the photographs alone. No rewrite.

## Your files — touch ONLY these

- `src/render/landmarks/sf/batch-1006.ts` — ONLY the `spreckelsMansion` function (and a small helper it alone uses,
  if needed). Do not touch any other builder in that file.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Re-render, then make a side-by-side of your front shot next to `commons-1.jpg` (Python PIL is available) and READ
  it: pilasters on the wall, arched windows between them, cornice and balustrade, white stone.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`.

Report in 4–5 lines: the cause of the floating columns, what you changed, triangles, screenshot paths.


<!-- ======== MODEL-ST-ANNE.md ======== -->

# Model: St. Anne of the Sunset Catholic Church, 850 Judah Street at Funston Avenue

Evidence pack, 2026-10-26. The owner: "a pink and white Victorian church (highly unusual)" — in fact 1930s
Romanesque/Byzantine revival (the parish's third church, dedicated 1933) in **pink stucco with white cast-stone
trim**, red-tile roofs, twin square campaniles. Was the `church()` kit's one-tower brick guess, built with no
photograph (`saintAnneOfTheSunset` in `sf/churches-3.ts`); now `stAnneOfTheSunset_850_Judah` in `sf/st-anne.ts`.

## Every source can be wrong — the photographs are the ground truth

Each number below is a claim; where it disagrees with the photographs, follow the photographs and say so.

## Data (claims)

- **OSM way/267102407**, `name=Saint Anne of the Sunset Catholic Church`, `addr:housenumber=810` (the parish and the
  owner say 850 — OSM's number is wrong or the rectory's; the footprint is right), `building=church`,
  `building:colour=#d9b2a4`, `roof:colour=#a3331e`, `height=25`, `ele=82`, `wikidata=Q7587034`,
  `wikimedia_commons=Category:Saint Anne of the Sunset Church, San Francisco`. 45 vertices. Centroid
  **37.76230, -122.47084**; the front wall is at about 37.76212 on Judah.
- Local OSM extract: `cache/osm/norcal-latest.osm.pbf` (`osmium getid -r … w267102407`). `osmium tags-filter
  nwr/name=…` found nothing for "St. Anne…" / "Saint Anne of the Sunset" — the tag carries the full "… Catholic
  Church" name.
- Mapillary via `tools/sf-photos.ts`: **0 frames** (the N-Judah corridor is well covered but nothing scored).

## The plan, measured (metres, north up; nave axis x ≈ +0.75 from the centroid)

The footprint is a Latin cross with a wide rear block, **76 m long north–south by 44 m at the transept**, long axis
bearing 176° (the Sunset grid, 4° off true), front on Judah to the SOUTH:

| part | north–south extent | width (east–west) | what the photographs show there |
|---|---|---|---|
| tower stubs | y −24.0 … −20.0 | two 4.9 m stubs, centres x −8.5 and +13.0 | the twin campaniles stand 3.6 m proud of the front wall |
| front wall | y −20 | 39 m (x −18.5 … +20.2) | narthex and portals between the towers; a flat-roofed side chapel outside each tower |
| nave | y −20 … +14 (34 m) | 27 m (x −12.9 … +14.4) | 16–17 m clerestory nave between the towers' inner faces, ~5 m aisles each side |
| transept | y +14 … +35 (21 m) | 41 m (x −22.7 … +18.6) | gabled transept arms; the octagonal crossing drum over the middle |
| rear block | y +35 … +52 (17 m) | 34 m (x −19.9 … +14.6) | the low parish hall / sacristy wing, with the apse rising out of it |

Area 2,420 m². OSM's 25 m is read as the nave ridge; the towers rise to about 42 m (tower cap ≈ 1.4 × the front
gable's apex in the Grandview Park photograph, apex ≈ 29–30 m).

## Photographs (Wikimedia Commons; opened and judged, none of them reaches the game)

Downloaded at 1400 px to the session scratchpad; links are the canonical file pages.

| file | licence / author | view |
|---|---|---|
| [St Anne of the Sunset Church, San Francisco.jpg](https://commons.wikimedia.org/wiki/File:St_Anne_of_the_Sunset_Church,_San_Francisco.jpg) | CC BY 2.0, Marc Smith, 2010 | oblique aerial from Grand View Park: the whole front, both towers, the nave roof, the west side chapel |
| [St. Anne of the Sunset from Grandview Park, October 2018.JPG](https://commons.wikimedia.org/wiki/File:St._Anne_of_the_Sunset_from_Grandview_Park,_October_2018.JPG) | CC BY-SA 3.0, Pi.1415926535 | THE front reference, sharp, late sun: the tower stages, the gallery, the rose, the narthex hood and portals |
| [St. Anne of the Sunset from Grand View Park.jpg](https://commons.wikimedia.org/wiki/File:St._Anne_of_the_Sunset_from_Grand_View_Park.jpg) | CC BY-SA 3.0, Eric in SF, 2009 | the same front, closer, with the flat-roofed side chapels and the nave's west flank |
| [Saint Anne of the Sunset from Strawberry Hill, March 2020.JPG](https://commons.wikimedia.org/wiki/File:Saint_Anne_of_the_Sunset_from_Strawberry_Hill,_March_2020.JPG) | CC BY-SA 3.0, Pi.1415926535 | THE back reference, from the north-west: the round apse with its blind arcade, the octagonal crossing drum and lantern, the west transept gable with its small rose, the low parish wing |
| [Inbound train at Judah and Funston, November 2017.JPG](https://commons.wikimedia.org/wiki/File:Inbound_train_at_Judah_and_Funston,_November_2017.JPG) | CC BY-SA 3.0, Pi.1415926535 | street level, the portals: the carved white archivolts and friezes, engaged columns, the rose and its tiled hood, the steps and railings, the palms |
| [Outbound train at Judah and Funston, November 2017.JPG](https://commons.wikimedia.org/wiki/File:Outbound_train_at_Judah_and_Funston,_November_2017.JPG) | CC BY-SA 3.0, Pi.1415926535 | from the south-east on Judah: the east tower, the nave's east flank with its corbel table, the crossing drum and lantern |
| [Outbound train at Judah and Funston, March 2019.JPG](https://commons.wikimedia.org/wiki/File:Outbound_train_at_Judah_and_Funston,_March_2019.JPG) | CC BY-SA 3.0, Pi.1415926535 | down Judah from the west: the west tower over the street — what a rider sees first |
| [N Judah train at Funston Avenue, March 2001.jpg](https://commons.wikimedia.org/wiki/File:N_Judah_train_at_Funston_Avenue,_March_2001.jpg) | CC BY 2.0, David Wilson | from the west, 2001: the west side chapel's tiled hip and the narthex from the side (rejected as a main reference: hazy, half hidden) |

Rejected from the category: interiors (vestibule, altar, nave), and the Grand View Park panoramas in which the church
is a smudge.

## What it is, part by part

**Colour.** Salmon-pink stucco everywhere (`#d9b2a4` in OSM reads beige; the photographs are a warmer, pinker
`#e8b09c`–`#f0b8a4` in sun, `#d9a090` in shade). All trim — archivolts, colonettes, rims, corbel tables, string
courses — is white/cream cast stone. Roofs are red-brown clay tile (`#a3331e` is right). Finials and the tower
crosses are weathered copper green.

**The towers.** Two square campaniles, about 6 m square, standing 3.6 m proud of the front wall at the front corners
of the nave, their inner faces in line with the nave's clerestory walls. From the ground: a plain shaft with a slim
pair of round-arched slits at about a third of its height; a stage of **three round arches on colonettes** (a
triforium-like open arcade) at about 23–28 m; a row of two **quatrefoil** openings; a tall **belfry stage of three
round arches** on colonettes (36 m); a white corbel cornice; then a **red-tile pyramidal cap** (sides roughly as
long as they are tall) with a copper finial and cross reaching about 43 m. Shallow corner pilaster strips.

**The front between the towers** (16–17 m wide), bottom to top:

1. A broad flight of steps across the whole front, with iron handrails (the street rises east).
2. The **narthex**: a band about 9 m tall standing a little proud of the wall, with **three round-arched portals** —
   the centre one larger — in **white carved archivolts** of several orders, a **sculpted white frieze** of figures
   over each side portal and across the top, and engaged white colonettes with capitals between them.
3. Over the narthex a **red-tile pent roof** (a lean-to against the wall) with white corbels under its eave, rising
   into a **small gabled hood** over the centre.
4. The **rose window**: a white cast-stone wheel of twelve spokes in a wide moulded white rim, about 6 m across,
   centred around 15–16 m up.
5. Above it a **white arcaded gallery**: a blind arcade of slim colonettes under a flat entablature, with a statue
   niche under a little pediment at its centre.
6. The **gable**: the pink wall rises to the apex at about 29–30 m, with a white corbel table along both rakes and a
   cross on the apex.

**The side chapels** outside each tower: a flat-roofed pink block about 11 m tall and 5 m wide, its front one tall
round-arched window, a white corbel band at the top; the west one has a tiled hip in the 2001 photograph.

**The nave.** The clerestory walls run back from the towers at about 20 m to the eaves under a tile gable roof
(ridge ≈ 27 m); each bay has a tall round-arched window pair in white surrounds, and a **white corbel table** runs
under the eaves. The aisles have a round-arched window per bay under their own corbel band at about 11 m, and
**red-tile lean-to roofs** running up from that eave to under the clerestory windows (the Strawberry Hill and the
Judah-east photographs; the first draft said "flat-roofed", and so it was built — in the game the two flat pale
planes either side of the nave were the first wrong thing seen from the air, 2026-10-27).

**The transept and crossing.** Gabled transept arms (same eaves and ridge as the nave), each end a gable with a
small rose window and corbel table, a low porch under the west one. Over the crossing an **octagonal drum** about
15 m across rising some four metres clear of the ridges, a pair of round-arched windows in each face, under a
**shallow octagonal tiled pyramid** (rising about a third of its span) and a small **lantern** (an open colonetted
cupola a few metres across with its own little tile cap and a cross, about 39 m to the cross). Built taller and
steeper at first, the drum hid behind the transept roof and the lantern read as a third tower.

**The apse.** A **round apse** at the north end: an upper storey of nine tall **blind round arches** (pink panels,
white arch rims) under a corbel table and a **conical tile roof**, over a lower, wider ambulatory ring of
round-arched windows under a **tile lean-to ring** rising to the upper apse wall (not flat: a flat ring rendered as
a white disc). It rises out of the low two-storey parish wing (flat roof, rows of
rectangular windows) that fills the rest of the rear block.

## The three things that make it recognisable (check these on the screenshot)

1. Twin pink campaniles with white triple-arched belfries under red-tile pyramid caps.
2. A white wheel rose window in a wide rim, over a tiled hood and three white-archivolted portals.
3. Pink stucco body with white trim and red tile roofs — and at the back, the octagonal drum and round apse.

## Orientation

`"front": 176` (Judah's bearing) → Judah on local −z (a numeric front faces −z at the manifest bearing, as the
Chateau's does); the nave runs along +z behind it. `"front": "street"` was the first draft's choice and it put the
towers on FUNSTON: the baked frontage for this footprint is the avenue, not Judah, and the church stood turned
90° until seen in the game on 2026-10-27. The builder measures the raw ring's width at each depth, so the
transept's and rear block's asymmetry comes from OSM, not from the code.

## Colour in the engine

The engine's sun lifts a colour a long way: the first draft's stucco `[0.96, 0.72, 0.64]` rendered cream, not
pink, on every sunlit face, so the builder starts deeper, `[0.91, 0.60, 0.52]`, which reads as the photographs'
salmon in sun and a dusty rose in shade. Tile is the city's idiom `[0.60, 0.29, 0.20]` (Carmelite, Art Institute);
OSM's `#a3331e` and the draft's `[0.70, 0.32, 0.22]` were a saturated orange beside every neighbour's roof.

## Seen in the game (2026-10-27)

Looked at from the Judah pavement to the east (the Inbound-train photograph's angle), from across Judah at 20 m,
from the air to the south, and from the north at 24 m (the Strawberry Hill photograph's angle). The three things:

1. Twin pink campaniles, white triple-arched belfries, tile pyramids — **there**, the first thing seen down Judah.
2. The white wheel rose in its rim over the tiled hood and the three white portals on the steps — **there**.
3. Pink stucco, white trim, red tile, and from the north the octagonal drum, the lantern and the round arcaded
   apse over its ambulatory — **there**; the back reads as the Strawberry Hill photograph.

Cost: **19,954 triangles** (ceiling 25,000). Views: `views/san-francisco.json` "St. Anne of the Sunset — from
Judah at Funston", "— from the south, air", "— from the north, air".


<!-- ======== MODEL-ST-JOSEPHS.md ======== -->

# Model: St. Joseph's Hospital (now condominiums), 355 Buena Vista Avenue East

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/st-josephs/EVIDENCE.md`, history `wiki.txt`.

Today it carries only a stop-gap `sfapartment` restyle (`reface-tall-03.json`, way/247760730) — your model replaces
it; leave that file alone (a model wins over a restyle).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

1928, **Bakewell & Brown**, **Spanish Renaissance Revival**; a Franciscan Sisters' hospital until 1979, now
condominiums with the exterior preserved; NRHP 1985. On the steep east flank of Buena Vista Park.

## Data (claims — they disagree)

- OSM way/247760730: `building=residential`, `height=27`; a 2 044 m² plan of **49 vertices** — stepped wings round
  a central block (plan in `EVIDENCE.md`).
- LiDAR: only one 2010 footprint (389 m², median 16.2 m, max 23.6 m) covers part of it — the survey's footprints
  were cut differently; don't trust it for the whole.
- Steep site (ground ~116 m under the building, falling away): use `fit.grade` / `fit.groundAt` so the street
  side's base meets Buena Vista Avenue East and the downhill side shows extra height.

## Photographs — `docs/shots/refs/notable/st-josephs/` (open every one)

- `wiki-image.jpg` — THE reference (from the park side): a long **six-to-seven-storey** block of **pale pink-beige
  stucco** with regular punched windows, wings with **red clay-tile hipped roofs** with deep eaves, a slightly
  taller central block, small towers/chimneys at the roof.
- `mapillary-0.jpg`, `mapillary-2.jpg` — the street side today: the same stucco, **tall round-arched windows** at the
  base storey, a cornice, wrought iron.
- **`mapillary-1.jpg` and `mapillary-3.jpg` are neighbouring houses; `mapillary-4.jpg` is trees — ignore.**

Colours: stucco ≈ `#dcc6b4`; trim ≈ `#efe6da`; tile roofs ≈ `#a5523a`; windows dark.

## What the model must show

1. The stepped multi-wing block following the OSM plan, ~6–7 storeys (~24–27 m) — extrude the wings from the plan.
2. **Red tile hipped roofs** with eaves over the wings (where a full hip over a complex outline is hard, hip each
   rectangular wing separately and leave flat links between).
3. Pale pink-beige stucco, punched windows, **arched windows on the base storey**, a cornice under the eaves.

## Orientation

Choose faces by the fit frame, not vertex order (Pacific Exchange lesson). Measured against the street graph: Buena Vista Avenue East is
52 m to the NORTH-WEST (bearing 295°) — `"front": 295`; render with `--front=295`. The detailing is the same all round, so
this mainly matters for the arched base storey and the slope.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `stJosephsHospital_355_BuenaVista` (grep first; read the
  other builders there for helpers incl. hip roofs, surfaces, comment style).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/247760730"], "name": "St. Joseph's Hospital (355 Buena Vista East)", "procedural": "stJosephsHospital_355_BuenaVista", "front": 295, "height": 26, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="St. Joseph's Hospital (355 Buena Vista East)" --front=295 --out=docs/shots/models/notable`;
  a side-by-side next to `wiki-image.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 10 k triangles.

Report in 4–6 lines: what you built, triangles, how you did the roofs, side-by-side path.


<!-- ======== MODEL-STRIPE.md ======== -->

# Model: 510 Townsend Street (Stripe HQ, 2019), SoMa

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/w496374691/EVIDENCE.md`. Unmodelled (a generic box);
flagged model-worthy by the photo pass ("deep brick recesses and a sloped, glass-topped roof"). Nothing else
modelled within 40 m (checked).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim. **The 2010 LiDAR here (5–11 m) measured the OLD buildings demolished for this one —
ignore it.** Height from OSM's 7 levels and the photographs.

## What it is

A 2019 office block: six storeys of **red brick** in a deep grid — big **recessed punched windows** with dark
frames, the brick piers standing proud — and a **set-back seventh storey of dark glass** under a **dark sloping
(hipped/mansard-like) roof edge**; a glazed ground floor with entrances.

## Data (claims)

- OSM way/496374691: `building=office`, `building:levels=7`, "Stripe", 510 Townsend; plan in `EVIDENCE.md`.
- Assessor: built 2019, 7 storeys.
- Streets, measured: **Townsend Street 68 m SOUTH-EAST (bearing 135°)** — the front (the plan is large; the street
  is beyond its far edge); Bluxome 84 m north-north-east (23°).

## Photographs — `docs/shots/refs/notable/w496374691/` (open every one)

- `way-496374691-02.jpg`, `way-496374691-03.jpg` — THE references: the whole block from Townsend/the parking lot:
  red brick, deep window grid, the dark set-back top storey with its sloping dark roof.
- `mapillary-0.jpg` — the brick and deep windows close up. `mapillary-2.jpg` — the glazed ground floor.
- `mapillary-1.jpg` (a freeway pier), `mapillary-3.jpg` (sky), `way-…-01.jpg` — context; ignore.

Colours: brick ≈ `#8b3b2f` (code it ~30 % darker: `[0.36, 0.16, 0.13]` — brick renders orange in the city);
window frames/top storey dark ≈ `#25292d`; glass ≈ `#4c5a64`.

## What the model must show

1. Six brick storeys (~24 m) on the plan with a **deep window grid** (windows recessed ~0.5 m behind proud piers).
2. A **set-back dark glass seventh storey** (~3 m in from the edge) with a **dark sloped roof edge**, to ~30 m.
3. A glazed ground floor.

## Orientation

`"front": 135` (Townsend), the ring edge facing local −z; the detail is the same all round, so this mainly sets the
entrance. The shot tool's auto cameras look from +z — check with an explicit `--view=<name>:-1.5708,1.4,110,0,12,0`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `stripeHQ_510_Townsend` (grep first; read the builders there,
  e.g. `archCrownOffice_King_149167950`, for brick blocks from the fit frame).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/496374691"], "name": "510 Townsend (Stripe)", "procedural": "stripeHQ_510_Townsend", "front": 135, "height": 30, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render, side-by-side next to `way-496374691-03.jpg` (Python PIL), READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 5 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-SWEDISH-HALL.md ======== -->

# Redo: Swedish American Hall (Café du Nord), 2170–2174 Market Street

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/swedish-hall/EVIDENCE.md`.

The current model `b6_hall_121024973` (in `batches/b6.ts`, entry in `b6.json`) is a generic box. You write a NEW
builder; the old one stays.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so. OSM names
it "Cafe du Nord" (a tenant in the basement); the building is the Swedish American Hall.

## What it is

1907 (August Nordin), a Swedish-community hall in an **Arts & Crafts / Scandinavian half-timber** style: a
**dark-brown shingled** body, a **central front of white render with dark half-timbering** under **two tall steep
gables** side by side, each with a deep **scalloped/curved bargeboard**; smaller steep **dormer gables** either side
in a **dark green-grey shingled roof**; a hooded entrance canopy at the left with "SWEDISH AMERICAN HALL"; a tall
arched window bay at the right; iron fire balconies across the centre.

## Data (claims)

- OSM way/121024973: `building:levels=3`, `height=13`, wood; ~470 m² (a narrow deep lot running back from Market);
  plan in `EVIDENCE.md`.
- LiDAR 201006.0007547 (same outline): median **13.1 m**, max **17.2 m** (the gable peaks).
- Street, measured: **Market Street 28 m to the SOUTH-EAST (bearing 137°)** — the front. The sides abut neighbours.

## Photographs — `docs/shots/refs/notable/swedish-hall/` (open every one)

- `commons-1.jpg` — THE reference, the Market Street front head-on (as described above). Use it for everything.
- `mapillary-*.jpg` — street views blocked by trees and mostly showing the green and red neighbours; ignore except
  for the street context.

Colours: shingles dark brown ≈ `#4a3428`; render white ≈ `#ece8de`; timbering/trim dark green-black ≈ `#2a312c`;
roof slate grey-green ≈ `#4c5650`; bargeboards white; storefront glass dark, doors brown.

## What the model must show

1. A ~13 m block on the narrow plan, the front gables peaking ~17 m.
2. On **Market** (south-east): the twin steep white gables with **half-timbering** and scalloped bargeboards, the
   side dormer gables in the steep grey roof, dark shingled walls below, the entrance canopy, the arched window bay,
   shopfront glass at street level.
3. Plain shingled side/back walls; a steep roof running back from the front gables (a simple gable roof over the
   depth is fine).

## Orientation

Choose faces by the fit frame (measured): `"front": 137` (Market). Render with `--front=137` and an explicit
`--view` facing the front.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `swedishAmericanHall_2174_Market` (grep first;
  `whittierMansion_2090_Jackson` shows gables/roofs, the others show fronts from the fit frame, surfaces, style).
- `public/landmarks/san-francisco/b6.json` — in the ONE entry named "Swedish American Hall", change `procedural` to
  `swedishAmericanHall_2174_Market`, add `"front": 137` and a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render, make a side-by-side of your front shot next to `commons-1.jpg` (Python PIL), READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 4 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-TEA-GARDEN-MAIN-GATE.md ======== -->

# Model: the Main Gate, Japanese Tea Garden, Golden Gate Park

Evidence pack, 2026-10-27, for `teaGardenMainGate` in `src/render/landmarks/sf/tea-garden-main-gate.ts` — OSM
way/136888948, which OSM names **"South Gate"**; it is the two-storey MAIN entrance gate on the Music Concourse side
(`public/landmarks/san-francisco/parks.json`, renamed "Japanese Tea Garden Main Gate", `front: "street"`). The
owner: "the main garden gate … has many similar elements [to the Temple Gate] but is brown instead of red"; "note
the walls on each side of the main gate". Was `gate()` in tea-garden.ts (posts under two stacked roofs), then for a
day an AI GLB (`assetkit-models-sf/tea-garden-main-gate`, placement entry now removed). `?model=teaGardenMainGate`.

The garden's real **South Gate** — a single-storey wall gate with double doors under a thatch-brown hip roof with
white bosses, between plaster-and-lattice walls (the owner's fourth photograph, "a lower priority") — is a different
building, not in OSM, and not modelled yet.

## Photographs (the owner's three, 2026-10-27; reference only)

1. Three-quarter from the left with the cherry in bloom: the roof's tile ridges and curling corners, the hip-end
   ornaments, the tablet, the three arched windows, the balcony, the flanking walls' coping and lattice.
2. Straight on, sunlit (wherearethosemorgans.com): the whole proportion — the eave about 1.5 × the balcony, the
   steps, the walls running out each side.
3. Straight on, older and closer, three visitors in the passage (1.7 m for scale: the ridge about 10.5 m, the
   lintel 4.6): the paired secondary posts, the stepped dark bracket clusters, the deck's bracket arms, the kōran
   rail's close balusters, the gable's bargeboard and pendant, the eave's round tile-end caps.

Each number below is a claim read off these; where the model disagrees with the photographs, the photographs win.

## What it is, from the ground up (metres as built; the builder scales the whole to 10.5 m)

| part | built | what the photographs show |
|---|---|---|
| terrace and steps | a 19.2 × 6.6 m granite terrace 1.3 m high under the gate and walls, six steps 9 m wide down to the street at −z | the stair up from the concourse; the ground across the front rises, and without the terrace the drape buried the uphill wall (city check) |
| plinths and posts | two round main posts 0.42 dia at x = ±1.95, four secondary posts 0.33 dia at z = ±1.5, on 0.8 / 0.6 m granite blocks with dark shoes; two ties through each main post; a beam along z over each post line | silver-brown weathered hinoki |
| doors | two leaves 1.65 × 3.4 standing open against the inner secondary posts | the gate stands open |
| lintel and brackets | 0.5 × 0.55 across 6.3 m; stepped three-tier dark bracket clusters on all six posts | |
| bracket band | a plate and eleven arms a side (five on the ends) with slate ends | the dark-tipped rows under the deck |
| balcony | a plank deck 7.4 × 5.5; the kōran rail 0.85 tall: posts at the corners and quarters, a top and a mid rail, balusters every 0.2 m under the mid rail | |
| upper storey | plaster 5.7 × 3.6 × 1.9 in a wood frame, three bays a face; three round-arched barred windows 0.6 wide at the centre front and back; the gilt tablet 0.75 × 1.15 over the middle one, up into the eave | |
| eave | two tiers of dark rafters (15 a long side, 9 a short), fans at the corners, corner beams kicking up, a dark fascia following the curve with a row of round grey tile-end caps | |
| roof | grey tile; eave 10.8 × 7.2, corners lifted 0.5, rise 0.95 to the mid ring; hips to a gable base 0.45 higher, a 6.7 m ridge 1.15 above that; cream gable faces with a dark bargeboard, pendant and struts; a slate ridge with onigawara end blocks; a hip-end ornament at each mid-ring corner | hip-and-gable (irimoya) |
| walls | each side from the posts' line out to x = ±9: a 0.5 m granite plinth, 1.25 m of plaster, a 0.7 m lattice band of close dark slats, posts every 2.2 m, a gabled tile coping | plaster below, lattice above, tile on top |

Colours: wood `[0.48, 0.40, 0.31]`, dark wood `[0.30, 0.25, 0.20]`, plaster `[0.90, 0.87, 0.80]`, tile
`[0.36, 0.40, 0.44]`, slate `[0.26, 0.28, 0.31]`, gilt `[0.85, 0.64, 0.24]`, granite `[0.62, 0.62, 0.60]`.

## Orientation

The footprint is 10.9 m along its long axis by 5.1 m, so the long axis is the gate's FRONT line (eave 10.8 m) and
the passage runs across it: local z, the street at −z (`front: "street"`), the ridge and the walls along x. (The AI
GLB had been placed "passage along the long axis" at bearing 42 after an earlier bearing stood it across the path;
that was the GLB's own axes. If the builder stands across the path in the game, the fix is `front`, not the code.)

## The three things that make it recognisable (check these on the screenshot)

1. A grey-brown timber gate, two storeys, under a broad grey tiled hip-and-gable roof with curling corners.
2. The kōran balcony and, above it, three arched barred windows under a gilt tablet.
3. Plaster-and-lattice walls under tile coping running out from both sides.

## Cost

10,590 triangles (the walls' slats are a third of it).


<!-- ======== MODEL-TEA-GARDEN-PAGODA.md ======== -->

# Model: the Pagoda, Japanese Tea Garden, Golden Gate Park (1915)

Evidence pack, 2026-10-27. The five-storey wooden pagoda built for the Japanese section of the 1915 Panama-Pacific
Exposition, moved to the garden in 1916, restored 2022 (salvaged old-growth redwood). Was the procedural
`teaGardenPagoda` (tea-garden.ts: storeys shrinking 11 % a step, one window band, a kit roof), then from 2026-10-26
an AI (Tripo) GLB in `assetkit-models-sf/tea-garden-pagoda` — the owner, 2026-10-27: "did not work very well", and
"because this is a repetitive, geometric building I think we can do better". A Blender script came next
(`tools/blender/tea_garden_pagoda.py`: bmesh boxes and lofted rings, rendered headless against the photographs — kept
as the reference build and for its renders), and then, since the script used nothing the game's own primitives lack
(owner: "if the model is simple enough, we can just implement a direct custom renderer"), **the same build ported 1:1
to a TS builder**: `src/render/landmarks/sf/tea-garden-pagoda.ts`, `teaGardenPagoda`, in-repo, under the landmark
test's 25,000-triangle ceiling (22,334). The GLB placement was removed from `public/landmarks/san-francisco-statues.json`
and the assetkit index left as it was (the AI file keeps its name in the uncommitted `local/incoming_assets/`, the Blender
export beside it as `…blender-2026-10-27.glb`). `?model=teaGardenPagoda` shows it alone.

## Photographs (the owner's four, 2026-10-27; reference only)

1. Whole pagoda from the path below, late sun: the stone plinth, the five storeys, the sōrin — the master elevation.
2. Half-elevation through the trees with a stone lantern beside it: the storeys' spacing against the eave width.
3. Looking up from the plinth's foot (the older **concrete podium** with a door in it, before the stone facing):
   the eave soffits — two tiers of close-set vermilion rafters, the fan at each corner, the row of white bosses
   along every fascia, the bells; the ground storey's cusped-arch lattice windows and white doors with gilt clouds.
4. Three-quarter from the plaza: the two-tier fence, the body's three bays, the rubble-stone plinth's batter.
5. (later) A close-up of two upper storeys in sun: the roofs are **cedar shingle, warm brown** (they read near-black
   in the shaded photographs), the fence's white stripes, the cream band with its gilt cloud over each face, the
   little square cupola with a diamond vent under the verdigris cap.

Each number below is a claim read off these; where the model disagrees with the photographs, the photographs win.

## What it is — one storey unit, five times (owner: "the tiers are actually all the same size")

The eaves shrink only ~5 % a storey (the top roof ≈ 80 % of the bottom one across). What changes is the body:
the **ground storey is tall** (2.7 m) and cream; the **upper four are short** (1.05 m) and vermilion, mostly hidden
behind their fences. From the ground up:

| part | metres as built (the builder scales the whole to 22 m at the end) | what the photographs show |
|---|---|---|
| plinth | 3.0 tall; 7.1 m square at the foot battered to 5.1 m; pale concrete cap slab | rubble stone in courses of ~0.3 m (the older concrete podium in photo 3) |
| deck | 4.5 m square, vermilion fascia with a white stripe | each storey's deck stands 0.6 m out past its body |
| fence | 0.95 m tall on the ground storey, 0.72 m above; posts with square caps every quarter-side | **two tiers**: a close grid of slats between the bottom and mid rails, only a few balusters between the mid and top rails (owner: "squat, wide fence … fewer supports on the upper level"); white stripe under the top rail |
| ground body | 3.1 m square, 2.7 m tall, cream panels between vermilion posts | three bays a face: a white door with a gilt cloud in the middle, a **cusped-arch lattice window** (white, dark bars, vermilion frame) in each side bay |
| upper body | 3.1 m square shrinking 5 %/storey, 1.05 m tall, vermilion | a cream band over the fence with a barred vent at its centre and a gilt cloud each side |
| eave | bracket plate on the posts; rafters in two tiers reaching to 0.3 m short of the fascia; 3-rafter fans at the corners; a corner beam that kicks up; a fascia board following the curve with white bosses every 0.45 m; a bronze bell at each corner | the densest, most recognisable detail: the red soffit with its dotted white edge |
| roof | 6.6 m across at the ground storey; eave at the fascia's top, rise 1.3 m to a 1 m ridge; corners lifted 0.55 m, the curl in the outer 45 % of each side; 0.14 m thick | cedar shingle, warm brown `[0.40, 0.29, 0.17]`; **the corners curl up** (owner: "slightly curved up at the edges, a key design element") |
| top roof | a pyramid, rise 1.6 m | with a 0.85 m square cupola (diamond vents) under the **verdigris cap** |
| sōrin | 5.8 m: bronze mast, 11 rings, a flame, a gilt jewel | the spire is about two storeys tall |

Colours: vermilion `[0.60, 0.11, 0.06]`, plaster `[0.90, 0.85, 0.74]`, white `[0.92, 0.92, 0.90]`, gilt
`[0.85, 0.60, 0.22]`, bronze `[0.32, 0.27, 0.18]`, verdigris `[0.35, 0.55, 0.48]`, stone `[0.55, 0.52, 0.46]`.
Surface tags: the roofs `tile`, the plinth `rock`, the ground storey's plaster `stucco`, the cap `concrete`.

## Height

No published figure was found (Wikipedia, SF Rec & Park, ARG Conservation's restoration page, 2026-10-27). Read
off the photographs with the plinth's stone courses at 0.3 m the plinth is 3.0 m and the whole comes to 25.5 m to
the jewel; the owner judged the AI model right at 20 m in the game (16 "read short"). The builder scales the whole to
**22 m** (`HEIGHT` in tea-garden-pagoda.ts), between the two; change it if it reads wrong in the garden.

## The three things that make it recognisable (check these on the screenshot)

1. Five nearly-equal dark roofs, each curling up at its corners, over red soffits with a dotted white edge.
2. A squat two-tier vermilion fence round every storey, dense below the mid rail and open above it.
3. The tall cream ground storey with cusped lattice windows on a battered stone plinth, and the ringed spire.

## Cost

22,334 triangles in the builder (the Blender export was 25,686 before trimming) — most of it the rafters, slats and
bosses (boxes). Counts to trim first if it must shrink: the rafters per side `m` (8), the fence's `slats` (12), the
bosses `nb` (12).


<!-- ======== MODEL-TEA-GARDEN-SOUTH-GATE.md ======== -->

# Model: the South Gate, Japanese Tea Garden, Golden Gate Park

Evidence pack, 2026-10-27, for `teaGardenSouthGate` in `src/render/landmarks/sf/tea-garden-south-gate.ts` — the
garden's real South Gate, the single-storey wall gate (one of the three Japanese buildings brought from the 1915
Panama-Pacific fair, with the Temple Gate and the pagoda). NOT the two-storey gate OSM names "South Gate"
(way/136888948), which is the Main Gate (MODEL-TEA-GARDEN-MAIN-GATE.md). The owner's fourth photograph of the Main
Gate batch: "this is the south gate (a lower priority)"; then "Build the real South Gate … as a TS builder, placed by
point since it is not in OSM." `?model=teaGardenSouthGate`.

## Where it stands (an inference — OSM does not map the gate)

OSM has no entrance, gate or building for it, and the garden's own map (`data/teagarden/map-trace.json`) labels the
Main Gate "South Gate" as OSM does, so neither places it. What OSM does have: footway way/959594553, a 5.5 m stub that
leaves the garden's ring at its **south-west corner node** (−5149.6, −2592.9 city metres; 37.7697076, −122.4705395)
heading west-south-west to Hagiwara Tea Garden Drive — the only path through the fence besides the Main Gate's and the
service way at the west corner. The pagoda is 45 m north of it and the Temple Gate 30 m, which is the order a visitor
meets them in. Archive captions put south-gate views at 89–99 Hagiwara Tea Garden Drive against the Main Gate's 75,
i.e. further along the drive. So the gate is placed ON that corner node, its walls along the ring's north-west side
(bearing 323.8°), the street at local −z (`front` 233.8, which is that side's outward normal; the footway's own
bearing is 257°, 23° off, within the 3 m opening). The grounds' fence (`tea-garden.ts` FENCE) now has a gap between
the walls' ends, (−5144.88, −2599.36) and (−5154.32, −2586.44). If a survey puts the gate elsewhere, the manifest
entry's lat/lon/front and the FENCE gap are the two things to move.

## Photograph (the owner's one, 2026-10-27; reference only)

Straight on, slightly from the left, trees behind, a stone slab bridge over a channel in the foreground (the garden's
map shows a small pond just inside this gate): the closed double doors in silver-grey weathered wood, boards above a
lattice panel; the three carved openwork panels over them under the dark lintel; the row of bracket arms; two rows of
white rafter-end caps along the thick thatch eave; the dark hipped thatch roof with its grey ridge cap and a strong
curl at the left corner; the walls each side — a lattice band along the foot, dark rails, cream plaster, a thatched
coping; a lantern bracket on the right post (not modelled).

Each number below is a claim read off it; where the model disagrees with the photograph, the photograph wins.

## What it is, from the ground up (metres as built; the builder scales the whole to 7.0 m)

| part | built | what the photograph shows |
|---|---|---|
| posts | two square main posts 0.32 at x = ±1.75 on the wall line, a 0.24 rear post 1.1 m behind each, all on granite blocks; ties between each pair; a beam along z over each pair carrying the eave | the dark chocolate-brown posts |
| doors | two leaves 1.56 × 3.0, closed: a frame, boards grooved every 0.12 m, a crossed two-square lattice panel 0.78 tall at the foot; a granite sill, a centre stop | silver-grey, the lattice at the bottom |
| transom | three openwork panels 1.1 × 0.85 between the doors' head and the lintel: a dark backing, a silver frame, a scrolled ring | the three carved panels |
| lintel and brackets | a 0.3 × 0.32 lintel across 4.5 m, a plate over it, nine bracket arms a face with tips | the row of corbels under the eave |
| eave | two tiers of rafters (12 a long side, 7 a short), every end capped WHITE, fans at the corners, corner beams kicking up; a thatch fascia 0.43 thick, rounded, following the curl | the two rows of white dots, the thick eave |
| roof | hipped thatch: eave 10.0 × 6.2, corners lifted 0.55, rise 1.35 to the mid ring then 1.0 to a 3.6 m ridge; a grey metal cap along the ridge with end blocks | the big dark roof, the grey ridge, the curling corner |
| walls | each side from the posts to x = ±8: a granite plinth (down to the model's base), a lattice band 0.78 tall of close silver slats along the foot, dark rails at the foot, the middle and the top, cream plaster, a post every 2.3 m, a thatched gabled coping with a grey cap; built in sections that STEP WITH THE GROUND (`Fit.groundAt`), the gate itself raised to the ground at its passage | plaster over lattice under thatch |

Colours: dark wood `[0.30, 0.22, 0.16]`, silver `[0.63, 0.63, 0.59]`, plaster `[0.92, 0.90, 0.84]`, thatch
`[0.27, 0.19, 0.12]` (untextured: the tile pattern read as terracotta), ridge cap `[0.46, 0.48, 0.47]`, white
`[0.93, 0.92, 0.88]`, granite `[0.62, 0.62, 0.60]`.

## The three things that make it recognisable (check these on the screenshot)

1. A low dark gate with closed silver double doors between two posts, under a big dark thatch hip roof.
2. The two rows of white rafter-end caps along the thick eave.
3. Cream plaster walls over a silver lattice band, under thatched copings, running out from both sides.

## Cost

8,404 triangles.


<!-- ======== MODEL-TEA-GARDEN-TEMPLE-GATE.md ======== -->

# Model: the Temple Gate, Japanese Tea Garden, Golden Gate Park

Evidence pack, 2026-10-27, for `teaGardenTempleGate` in `src/render/landmarks/sf/tea-garden-temple-gate.ts` (OSM
way/136888944, `public/landmarks/san-francisco/parks.json`, `front: "street"`). The owner: "a high detail builder in
the same style [as the pagoda's] for the nearby Temple Gate. This structure is smaller but more complex, especially
with the complex roof curves." Was `gate()` in tea-garden.ts (four posts, tie beams, a kit gabled roof), then for a
day an AI GLB (`assetkit-models-sf/tea-garden-temple-gate`, whose placement entry in
`public/landmarks/san-francisco-statues.json` is now removed so the builder shows). `?model=teaGardenTempleGate`.

## Photographs (the owner's four, 2026-10-27; reference only)

1. Straight on from the path below, late sun, a bronze lantern at the left: the master front — the karahafu eave,
   the gilt capitals, the balcony, the window and louvres, the gable's roundels and crest.
2. Three-quarter from the rocks with a visitor under it (1.7 m for scale: the ridge is about 10 m up, the lintel 4.2).
3. Straight on, closer, overcast: the two main posts with their paired secondary posts and ties, the granite plinth
   blocks and dark shoes, the lintel's gilt ends, the bracket band's slate ends.
4. Straight on with a visitor in the passage: the whole proportion — the eave spans about 1.5 × the balcony.

Each number below is a claim read off these; where the model disagrees with the photographs, the photographs win.

## What it is, from the ground up (metres as built; the builder scales the whole to 9.6 m)

| part | built | what the photographs show |
|---|---|---|
| plinths | 0.7 m granite blocks (0.55 under the secondary posts), 0.45 tall; a dark iron shoe 0.33 tall | square grey blocks, black shoes at every post foot |
| main posts | two, round, 0.38 dia, at x = ±2.1 on the passage line, to the lintel at 4.2 | the passage is 4.2 m between them |
| secondary posts | four, 0.29 dia, 1.35 m before and behind each main post; two ties through each main post at 1.05 and 3.25 | the four-legged gate (yotsuashi-mon) |
| lintel | 0.42 deep × 0.5 tall across 5.8 m, gilt end blocks; cross beams along z over each post line | the big red beam with gold ends |
| capitals | gilt-and-cream bracket clusters (kumimono) on all six post tops | gold brackets with cream arms |
| frieze | cream, 0.9 tall, between red beams, red cloud panels with gilt clouds at the centre front and back | |
| bracket band | a red plate with nine arms a side (five on the ends), slate-grey ends | the dark-tipped bracket rows under the deck |
| balcony | deck 6.8 × 4.8 with a white stripe; a rail 0.8 tall of posts at the corners and thirds, a top rail with a white stripe and two slim rails | the light red rail (owner's "fewer supports") |
| upper storey | cream 4.9 × 2.9 × 1.55 in a red frame, gilt capitals on its six posts; a cusped-arch lattice window 0.9 wide at the centre front and back, a teal louvred panel 0.7 wide each side, a gilt cloud over the window | |
| eave | two tiers of rafters (13 a long side, 9 a short), fans at the corners, a corner beam kicking up, the fascia following the curve, white bosses, a bell at each corner | as the pagoda's |
| roof skirt | eave 10.0 × 6.6 at the fascia's top; corners lifted 0.5; the **karahafu** — a cusped wave 0.55 high over the middle 40 % of the front and back eaves; rise 0.85 to the mid ring | weathered copper, slate-blue `[0.33, 0.38, 0.42]` |
| upper roof | hips from the mid ring (6.2 × 4.0) to the gable base (5.0 × 3.4 at +0.4), then to a 5.0 m ridge 1.05 higher; vertical cream gable faces with a slate bargeboard, two gilt roundels and a gilt ornament | the hip-and-gable (irimoya) with its broad gables |
| ridge | slate, gilt end ornaments 0.65 tall, a slate crest | the gilt horns at the ridge ends |

Colours: vermilion `[0.72, 0.16, 0.08]` (this gate is a brighter red than the pagoda's), cream `[0.93, 0.90, 0.80]`,
gilt `[0.85, 0.62, 0.22]`, teal `[0.10, 0.42, 0.38]`, granite `[0.60, 0.60, 0.58]`, slate `[0.30, 0.33, 0.36]`.

## Orientation

The PASSAGE runs along local z, the ridge along local x — the footprint's long axis — as the AI GLB was placed
("its passage across the footprint's long axis"). The gate is symmetric front to back, so `front: "street"` only
has to put its long axis across the path, which the OSM outline does.

## The three things that make it recognisable (check these on the screenshot)

1. A red gate on six posts with gilt capitals, a balcony with a light rail round a cream upper storey.
2. A broad slate-blue hip-and-gable roof whose front eave swells up into the karahafu wave at the middle.
3. The cusped lattice window between two teal louvred panels over the passage.

## Cost

6,854 triangles.


<!-- ======== MODEL-THE-PACIFIC.md ======== -->

# Model: The Pacific, 2121 Webster Street (Pacific Heights), 2016 condominiums

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/the-pacific/EVIDENCE.md`. Unmodelled today: the bake
draws its parts as generic boxes (the 2026-10-15 photo pass flagged parts way/1315380005, way/1154173125 and
way/1316745802 model-worthy: "angled window hoods standing off the wall on every floor"). Next door, across
Sacramento: John F. Kennedy Towers (`jfkTowers`, a different building — not yours).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A 2016 residential conversion/rebuild of the former Pacific Medical Center building: a ~9-storey block clad in
**pale grey-beige panels**, its façades a grid of **projecting angled window boxes** — each window a shallow
bay folded out of the wall plane (like a cut gem), glazed blue-grey, framed in white — with a **set-back top storey**
and a **landscaped stone podium** with planting along the streets.

## Data (claims)

- OSM way/32965108: `building=residential`, `building:levels=7`, "The Pacific", ~2 900 m² outline (plan in
  `EVIDENCE.md`). Its `building:part`s, which the entry must claim:
  - way/1315380005 — the main block, 1 878 m², **height 36**
  - way/1316745802 — 1 046 m², 36 → **39.5** (a set-back storey)
  - way/1154173125 — 1 071 m², 39.5 → **43** (the top set-back)
  - way/1315380001 — 760 m², height 8 (low wing/podium)
  - way/1315380004 — 124 m², height 10; way/1315764833 — 23 m², height 6 (small pieces)
- LiDAR 201006.0000720 (the outline): median **33.5 m**; max 72.9 is a neighbour — ignore.
- Assessor: built 2016, condominiums.
- Streets, measured: **Sacramento Street 25 m SOUTH (bearing 171°)** — the main front; **Webster Street 48 m EAST
  (81°)**; Clay 75 m north.

## Photographs — `docs/shots/refs/notable/the-pacific/` (open every one)

- `mapillary-0/1/2.jpg` — the street corners: the pale block, the **grid of angled projecting window boxes** on every
  floor, blue-grey glass, a stone podium with planting; the top floors set back.
- `way-1154173125-*.jpg`, `way-1315380005-*.jpg` — the photo pass's frames from Sacramento and the slope below
  (trees in front; use for the massing and the stepped top).
- `mapillary-3.jpg` — context.

Colours: panels ≈ `#d6d2c8`; window boxes' glass ≈ `#6d8796`, frames white ≈ `#f1f0ec`; podium stone ≈ `#c8c2b4`.

## What the model must show

1. The stepped massing from the parts: main block to 36 m, a set-back storey to 39.5 m, the top set-back to 43 m,
   the low 8 m wing.
2. On the street faces (Sacramento and Webster at least): a **grid of angled projecting window boxes** — each a
   shallow folded bay (two angled glass facets meeting ~0.5 m out from the wall), white frames — on every floor.
3. Pale panel walls, a stone podium base.

## How

- The entry claims the outline AND the parts (list below), so the bake's boxes go and your builder draws them all.
  `fit.ring` is the outline; read the part plans from `EVIDENCE.md`'s coordinates (they are in the same frame as the
  outline's plan) and map them onto `fit.ring` (Procrustes on the outline, as `templeEmanuEl` does).
- Faces: the main street front faces local −z (`"front": 171`). The shot tool's auto cameras look from +z — check
  with an explicit `--view=<name>:-1.5708,1.4,90,0,15,0`.
- Keep the window boxes cheap (a few triangles each, shared geometry in a loop); budget ≤ 12 k triangles.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `thePacific_2121_Webster` (grep first).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/32965108", "way/1315380005", "way/1316745802", "way/1154173125", "way/1315380001", "way/1315380004", "way/1315764833"], "name": "The Pacific (2121 Webster)", "procedural": "thePacific_2121_Webster", "front": 171, "height": 43, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render with `--front=171` and explicit views; a side-by-side next to `mapillary-1.jpg` and `mapillary-2.jpg`
  (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`.

Report in 4–6 lines: what you built, triangles, how you placed the parts, side-by-side path.


<!-- ======== MODEL-UBER-MISSION-BAY.md ======== -->

# Model: Uber headquarters, 1455 and 1515 3rd Street, Mission Bay (SHoP Architects, 2019)

Evidence pack, 2026-10-16. Two buildings, one builder each, joined by two skybridges. Raw data:
`docs/shots/refs/notable/w1047709621/EVIDENCE.md` (Building 1) and `docs/shots/refs/notable/w1047709622/EVIDENCE.md`
(Building 2) — OSM plans in local metres (x east, z north) about each file's own origin, parts, assessor.
Today: Building 1 is a "skyscraper" restyle (reface-haiku-8.json), Building 2 a generic box. Building 3 (way/1410182008,
1655 3rd, further south) already has a model — not yours.

## Every source can be wrong — the photographs are the ground truth

OSM's heights (53.7 m, 31.9 m), levels (12, 7) and parts are claims; LiDAR (2010) predates the buildings. Work out
from the photographs which building is which and how their masses sit; where a number and the photos disagree,
follow the photos and say so in your report.

## Photographs — `docs/shots/refs/notable/w1047709622/` (open every one)

- `c0.jpg`, `c1.jpg` — Commons "Uber offices, Mission Bay (July 2020)": THE reference. A tall block of dark blue
  reflective glass with one corner **sweeping round in a big curve**, a **copper/wood-toned band of vertical fins**
  running up the curve and over the top as a curved cornice lip, horizontal floor lines, a lower glass block in front
  of/beside it (its own curved corner), a dark recessed ground floor with storefronts; Chase Center (white) behind.
- `m0.jpg`, `m1.jpg`, `m2.jpg` — Mapillary at street level: the glass, the angled/faceted panels, the ground floor.

## Data (claims)

- Building 1, OSM way/1047709621 "Uber Headquarters Building 1", 1455 3rd St: 12 levels, 53.7 m, outline 2 176 m²
  (13 vertices, plan in its EVIDENCE.md); parts: way/1047709623 (12 levels, 53.7 m, 1 758 m²) and way/1047709624
  (1 level, 5.1 m, 418 m² — a low pavilion).
- Building 2, OSM way/1047709622 "Uber Headquarters Building 2", 1515 3rd St: 7 levels, 31.9 m, outline 3 731 m²
  (9 vertices), assessor built 2021, 6 storeys. It lies SOUTH of Building 1 (its origin is 53 m south, 15 m west).
- Skybridges between them (OSM `building=bridge`): way/1047709619 (min 13.8 m, top 18.2 m) and way/1047709620 (min
  22.6 m, top 26.9 m), each ~72 m², at Building 2's north edge / Building 1's south edge. Model them as glass tubes.
- Streets, measured: **3rd Street is WEST of both (bearing ~265°), 46 m from Building 1's centre, 27 m from
  Building 2's** — the main front of both, `"front": 265`.

Colours: glass dark blue `[0.16, 0.22, 0.32]` with a sky sheen (use `surfaceTag('glass')`), mullions/floor lines
`[0.3, 0.33, 0.37]`, the fin band copper-wood `[0.62, 0.4, 0.24]`, ground floor dark `[0.12, 0.13, 0.15]`.

## What the models must show

1. Building 1: the tall dark-glass block to ~54 m with its **big curved corner** and the **copper fin band** up the
   curve and round the top edge; the low pavilion part.
2. Building 2: the lower glass block (~32 m), its own rounded corner if the photographs show one, the same glass and
   floor lines, a dark ground floor.
3. The two skybridges at their heights.

The kit handles boxes; a curved corner needs your own polygons — fillet the plan's corner (the OSM ring may show it
only as a chamfer: build the curve the photographs show) and extrude facets.

## Orientation

Choose faces by the fit frame: `"front": 265` (3rd Street) puts the 3rd Street face on local −z. The shot tool's auto
cameras look from +z (the back): use explicit views, e.g. `--view=front:-1.5708,1.4,120,0,25,0` and a corner view
`--view=corner:-0.9,1.3,130,0,25,0`. One view per run.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `uberHQ1_1455_3rd` and `uberHQ2_1515_3rd` and register them in
  `NOTABLE` (read two or three builders there first — `gapHQ_2_Folsom`, `office_2_Bryant` — for helpers, ring
  handling, surfaces, comment style). The skybridges may be drawn by Building 2's builder.
- `public/landmarks/san-francisco/notable.json` — ADD two entries:
  `{"osm": ["way/1047709621"], "name": "Uber Headquarters Building 1", "procedural": "uberHQ1_1455_3rd", "front": 265, "height": 54, "note": "…"}`
  `{"osm": ["way/1047709622", "way/1047709619", "way/1047709620"], "name": "Uber Headquarters Building 2", "procedural": "uberHQ2_1515_3rd", "front": 265, "height": 32, "note": "…"}`
- `public/landmarks/san-francisco/reface-haiku-8.json` — DELETE the one entry for way/1047709621 (the restyle).
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render, make a side-by-side of your view against `c0.jpg` (Python PIL), READ it, fix, repeat until recognisable.
- `npx vitest run tests/landmarks.test.ts tests/audit-builders.test.ts tests/nonbuildings.test.ts`,
  `node tools/typecheck.js`; ≤ 12 k triangles each.

Report in 4–6 lines: what you built, triangles, which photo told you which building is which, side-by-side path.


<!-- ======== MODEL-VICTORIA.md ======== -->

# Redo: Victoria Theatre, 2961 16th Street at Capp (Mission)

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/victoria/EVIDENCE.md`.

The current model `b6_theatre_260351423` (in `batches/b6.ts`, entry in `b6.json`) is a generic brick box. You write
a NEW builder; the old one stays.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

1908, San Francisco's oldest operating theatre (Wikidata Q7927081). A small Spanish/Mission-Revival front: a
**curved, scalloped parapet** (a shaped gable) over a **deep red** stucco front, a **vertical blade sign**, a
**marquee** across the entrance, a few round/quatrefoil windows and small arched openings; a long plain auditorium
running back along Capp Street, its side wall covered in **murals/graffiti**.

## Data (claims)

- OSM way/260351423: `building=theatre`, `height=13`, ~500 m²; plan in `EVIDENCE.md`.
- LiDAR 201006.0006793 (same outline): median **13.4 m**, max **16.9 m** (the parapet peak/sign).
- Streets, measured: **16th Street 8 m NORTH (bearing 356°)** — the front; **Capp Street 18 m EAST (85°)** — the
  long side.

## Photographs — `docs/shots/refs/notable/victoria/` (open every one)

- `mapillary-0.jpg`, `mapillary-review.jpg` — THE front on 16th: **deep red** stucco (≈ `#9e2a2b`) with **white/cream
  trim**, a shaped parapet rising to a peak at the centre, a **vertical blade sign** at the centre, a white **marquee**
  box over the doors, round medallion windows either side.
- `mapillary-2.jpg` — from the corner: the red front and the long Capp Street side, a big painted mural panel
  (white with a face) and graffiti on the red side wall; "VICTORIA THEATRE" sign at the top.
- `mapillary-1.jpg` — the graffiti-covered side wall at street level.

Colours: red ≈ `#9e2a2b` (darker in shade; keep it a deep red, it renders bright in the city — go darker rather than
lighter); trim ≈ `#ece4d4`; marquee white with dark letters band; mural panel off-white ≈ `#d8d4cc` with grey.

## What the model must show

1. A ~13 m block: the auditorium filling the plan, the front a little taller with its **shaped parapet** to ~16 m.
2. On **16th Street** (north): red front, cream trim, the **blade sign**, the **marquee**, round windows.
3. On **Capp Street** (east): a long red wall with a large off-white mural panel and some colourful graffiti band at
   the base (flat colour panels are enough).

## Orientation

Choose faces by the fit frame (measured): `"front": 356` (16th Street); Capp is the adjacent edge facing east.
Render with `--front=356` and an explicit `--view` facing the front (auto cameras can be 90°/180° off).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `victoriaTheatre_2961_16th` (grep first; `alhambraTheatre_2330_Polk`
  is the closest example — marquee, blade sign, fronts from the fit frame).
- `public/landmarks/san-francisco/b6.json` — in the ONE entry named "Victoria Theatre", change `procedural` to
  `victoriaTheatre_2961_16th`, add `"front": 356` and a short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render, make a side-by-side next to `mapillary-0.jpg` and `mapillary-2.jpg` (Python PIL), READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 4 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-W149167950.md ======== -->

# Model: the arched-crown brick office between King and Townsend (OSM way/149167950), near 2nd & King, SoMa

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/w149167950/EVIDENCE.md`. Unmodelled (a generic 32 m
box); flagged model-worthy by the photo pass ("curved crown with a sculpted arch over the roof, red brick").
Nothing else modelled within 40 m (checked). The neighbour "Arc Light Co." (way/129176905) is not yours.

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A 2002 nine-storey office building of the post-ballpark South Beach kind: **red-brown brick** walls in a regular
grid of large windows, a dark storefront base with shops/restaurants, iron balconettes on some floors, and on top a
**curved steel arch / barrel frame** spanning the roofline with a **round emblem/clock** at its centre — the thing
you see from King Street.

## Data (claims)

- OSM way/149167950: `height=32`; a 2 937 m² L-ish block (plan in `EVIDENCE.md`).
- LiDAR 201006.0000645: median **31.9 m**, max **36.7 m** (the roof arch).
- Assessor: 2002, 9 storeys, office.
- Streets, measured: **King Street 51 m SOUTH-EAST (bearing 134°)** — the front with the arch; **Townsend 54 m
  NORTH-WEST (316°)** — the back.

## Photographs — `docs/shots/refs/notable/w149167950/` (open every one)

- `way-149167950-02.jpg` — THE crown (from King): the **curved arch frame over the top floors** with a **round
  emblem** in the middle; red brick below with rows of windows.
- `way-149167950-01.jpg`, `mapillary-0/1/2.jpg` — the brick walls, window grid, dark storefront base, balconettes.
- `mapillary-3.jpg`, `way-…-03.jpg` — trees/context.

Colours: brick ≈ `#8a3a30` — it renders orange in the city, so code it ~30 % darker, about `[0.36, 0.17, 0.14]`;
window glass blue-grey ≈ `#5f7584`, frames light; storefront dark ≈ `#2a2b2d`; arch frame light grey ≈ `#c9ccd0`;
emblem white with a dark ring.

## What the model must show

1. A nine-storey red-brick block on the plan (~32 m), regular big windows, a dark storefront base.
2. On **King Street** (front, local −z): the **curved arch frame** spanning over the top of that front (a shallow
   arch of light-grey steel members rising to ~36 m, open beneath) with a **round emblem** at its crown.
3. Plain brick on the other sides with the same windows.

## Orientation

`"front": 134` (King), the ring edge facing local −z. The shot tool's auto cameras look from +z — check with an
explicit `--view=<name>:-1.5708,1.45,90,0,14,0`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `archCrownOffice_King_149167950` (grep first; read the
  builders there for brick blocks from the fit frame — e.g. `rialtoBuilding_116_NewMontgomery`).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/149167950"], "name": "Arched-crown office, King Street (way/149167950)", "procedural": "archCrownOffice_King_149167950", "front": 134, "height": 34, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render, side-by-side next to `way-149167950-02.jpg` (Python PIL), READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 5 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-WHITTIER.md ======== -->

# Redo: Whittier Mansion ("California Historical Society"), 2090 Jackson Street, Pacific Heights

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/whittier/EVIDENCE.md`, history `wiki.txt`.

The current model is `H2.californiaHistoricalSociety` = `fromRecipe('edwardian-terracotta', {})` — a grey office
recipe. You write a NEW builder; the old one stays (do not edit `batches/h2.ts`).

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so. The
OSM name is a former occupant (the California Historical Society moved out); the building is the Whittier Mansion.

## What it is

1896, Edward Robinson Swain, for William Franklin Whittier; 30 rooms; steel-reinforced brick faced in **Arizona red
sandstone**; one of few mansions to survive 1906; NRHP, SF Landmark 75. Richardsonian/Classical Revival.

## Data (claims)

- OSM way/262730402: no height or levels. Plan in `EVIDENCE.md` (a near-square footprint, ~595 m²), on the corner
  of Jackson Street (north side of it) and Laguna; the site slopes.
- LiDAR 201006.0005541 (same outline): median **13.8 m** (the walls), max **21.6 m** (roof ridge and chimneys).
- Assessor: built 1896, 3 storeys, masonry (C).

## Photographs — `docs/shots/refs/notable/whittier/` (open every one)

- `mapillary-0.jpg` — **TODAY (2023–25), THE colour reference**: the **round corner turret is red-brown sandstone**
  (≈ `#8a4a3a`, as if stripped back to the stone); **the rest of the walls are painted yellow-ochre** (≈ `#d8bf6e`).
  Red **tile roofs** (≈ `#a2513a`) with a **conical/domed cap on the turret**; a central **gable** with three arched
  windows; a **columned entrance porch** with a balustraded balcony over it; tall chimneys.
- `commons-1.jpg`, `commons-3.jpg` — HABS 1960 (black and white): the whole south-west front — TWO round corner
  turrets (the second, at the far end, smaller), the gabled centre with the porch, three storeys over a raised
  basement, the hipped tile roof with dormers and chimneys. Best for the massing.
- `commons-2.jpg` — an older colour photo with everything painted yellow; massing only.
- `mapillary-1/2.jpg` — the street; partly blocked.

## What the model must show

1. A **three-storey stone mansion** on a raised basement, ~14 m to the eaves, roof ridge/chimneys to ~21 m.
2. **Round corner turret(s)** with tile caps — build the cylinders yourself (prism/your own polygons).
3. The **gabled centre** over the **columned porch** with its balcony; a red **tile hipped roof** with chimneys.
4. Colours as today: turret red-brown sandstone, walls yellow-ochre, roofs terracotta.

## How

- Read `templeEmanuEl`, `ritzCarlton_600_Stockton`, `pier43FerryArch` in
  `src/render/landmarks/sf/districts/notable.ts` (helpers incl. hip roofs, plan alignment, surfaces, style).
- Locate the Jackson Street (south) side and the Laguna corner from the plan mapped onto `fit.ring`.


## Orientation — do NOT infer a face from the ring's vertex order

Lesson from the Pacific Exchange (2026-10-15): the baked city ring can start at a different vertex than the shot
tool's, so a builder that picks its front by vertex index put the colonnade on the back wall in the city. Choose
faces by the fit FRAME: set a numeric `"front"` (the bearing from the building to its main street) in the entry,
and put the main front on the ring edge facing local −z. Render with `--front=<that bearing>` (the shot tool needs
the flag to build the ring in that frame). Procrustes alignment of an irregular plan is fine for interior features.

Here: the main front is Jackson Street (south); use `"front": 180` in the entry.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `whittierMansion_2090_Jackson` (grep first).
- `public/landmarks/san-francisco/h2.json` — in the ONE entry named "California Historical Society", change
  `procedural` to `whittierMansion_2090_Jackson`, `name` to `"Whittier Mansion"`, and add `"height": 21` and a
  short `note`. Touch no other entry.
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="Whittier Mansion" --out=docs/shots/models/notable`;
  a side-by-side of a shot (use `--view` to match `mapillary-0`'s corner viewpoint) next to `mapillary-0.jpg` and
  `commons-1.jpg` (Python PIL), and READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 8 k triangles.

Report in 4–6 lines: what you built, triangles, how you oriented it, side-by-side path.


<!-- ======== MODEL-YWCA.md ======== -->

# Model: YWCA Residence Hall (YWCA Apartments), 940–950 Powell Street — Julia Morgan, 1932

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/ywca/EVIDENCE.md`.

Today it carries only a stop-gap `classical` restyle (`reface-tall-05.json`, way/260523197) — your model replaces
it; leave that file alone. **way/260523200 next door has its own model (`e12_unnamed_260523200`) — not yours.**

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

1932, **Julia Morgan**, the YWCA's residence hall on Powell Street (Nob Hill / Chinatown edge); apartments today.

## Data (claims)

- OSM way/260523197: `building:levels=8`, architect Julia Morgan, ~960 m²; plan in `EVIDENCE.md`.
- LiDAR 201006.0002997 (same outline): median **27.4 m**, max **41.6 m** (a roof feature or the parapet peaks —
  check the photographs).
- Assessor: built 1932, 8 storeys, hotel/residential use. Powell Street is steep here: use `fit.grade` /
  `fit.groundAt` so the base meets the street.

## Photographs — `docs/shots/refs/notable/ywca/` (open every one)

- `mapillary-2.jpg` — THE reference (Powell Street front): **red-brown brick** tower, eight storeys of regular
  punched windows, a **stone-faced ground storey with round arches** and "YWCA" lettered over it, a row of **arched
  windows at the top storey** under a **shaped parapet**.
- `mapillary-0.jpg`, `mapillary-1.jpg` — the same from up and down the hill: the brick tower rising above lower
  neighbours, its top stage and parapet.
- **`mapillary-3.jpg` (a corner shop) and `mapillary-4.jpg` (foliage) are not this building — ignore.**

Colours: brick ≈ `#8c4a37`; stone ground storey/trim ≈ `#c9b79a`; windows dark.

## What the model must show

1. An **eight-storey red-brick block** on the footprint, ~27 m, with the shaped parapet/top stage to its LiDAR peak
   only if the photographs show something tall there.
2. A **stone arched ground storey** with "YWCA" (a light band is enough), regular punched windows above, **arched
   top-storey windows**, a cornice/parapet.

## Orientation

Choose faces by the fit frame (Pacific Exchange lesson). Measured against the street graph: Powell Street is 20 m
WEST of the building (bearing 272°) — `"front": 270`; the Powell front is the ring edge facing local −z. Render with
`--front=270`.

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `ywcaResidence_940_Powell` (grep first; the builders there
  show helpers, surfaces, comment style).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/260523197"], "name": "YWCA Residence Hall (940 Powell)", "procedural": "ywcaResidence_940_Powell", "front": 270, "height": 28, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- `node --experimental-strip-types tools/model-shots.ts --entry="YWCA Residence Hall (940 Powell)" --front=270 --out=docs/shots/models/notable`;
  a side-by-side next to `mapillary-2.jpg` (Python PIL); READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 5 k triangles.

Report in 4–6 lines: what you built, triangles, orientation, side-by-side path.


<!-- ======== MODEL-ZYNGA.md ======== -->

# Model: 650 Townsend Street (the former Zynga headquarters), SoMa

Evidence pack, 2026-10-15. Raw data: `docs/shots/refs/notable/zynga/EVIDENCE.md`. Unmodelled today (a 20 m generic
brutalist box); nothing else modelled within 50 m (checked). A 2026-10-15 photo pass flagged it model-worthy
("curved red front carrying a large dog emblem").

## Every source can be wrong — the photographs are the ground truth

Treat each number as a claim; where it disagrees with the photographs, follow the photographs and say so.

## What it is

A huge 1990 office/design-center block filling most of a SoMa block on Townsend Street, famous as Zynga's HQ
(2012–) with the company's **bulldog** on a giant red panel at its **rounded corner**: red-brown brick piers and
spandrels framing **blue-grey glass** bands, six storeys, rounded corners, an open **parking structure** along one
side.

## Data (claims)

- OSM way/170183648: `height=20`; a 11 675 m² rotated rectangle with **cut/rounded corners** (plan in `EVIDENCE.md`).
- LiDAR 201006.0000027: median **20.3 m**, max **27.1 m** (corner towers/penthouses).
- Assessor: built 1990, 6 storeys, office, steel frame.
- Streets, measured: **Townsend Street 66 m SOUTH-EAST (bearing 135°)** — the long main front; **8th Street 91 m
  SOUTH-WEST (225°)**. So the **Townsend/8th corner is the south corner** of the plan.

## Photographs — `docs/shots/refs/notable/zynga/` (open every one)

- `mapillary-2.jpg`, `mapillary-3.jpg`, `way-170183648-03.jpg` — **THE corner**: a tall **rounded corner** clad in
  red brick, with a huge **dark-red panel carrying a white bulldog silhouette** (≈ 10 m tall) high on the curve; to
  one side an **open parking structure** (stacked grey concrete decks with dark openings).
- `way-170183648-02.jpg` — another rounded corner with a **white geometric logo/arch motif** on red.
- `mapillary-0.jpg`, `mapillary-1.jpg` — the Townsend front: **red brick piers** and spandrels framing **blue glass**
  window bands; an entrance with a teal-glass canopy ("650").
- `mapillary-4.jpg`, `way-…-01.jpg` — context.

Colours: brick ≈ `#8f3d33` (specify ~30 % darker in code — brick renders orange in the city: use about
`[0.38, 0.17, 0.14]`); glass blue-grey ≈ `#5d7488`; emblem panel deep red ≈ `#7d1f22` with the dog white
`#f2f2f2`; parking decks grey ≈ `#9a9a96`.

## What the model must show

1. A six-storey block (~20 m) on the plan, its corners **rounded** (custom polygon arcs — the kit's walls are flat).
2. Red-brick piers/spandrels with **blue glass bands** on all street sides.
3. At the **south (Townsend/8th) corner**: the rounded tower rising a little higher (~24 m) with the **big red
   panel and white bulldog** (a flat silhouette made of a few polygons is fine — a stylised dog in profile: body,
   head, ears, legs, tail).
4. The parking-structure section as open grey decks on the side the photos show it (if unsure, on the 8th Street end).

## Orientation

Faces from the fit frame (measured): `"front": 135` (Townsend), on the ring edge facing local −z. NOTE: the shot
tool's auto cameras look from +z (the back) — check with an explicit `--view=<name>:-1.5708,1.4,160,0,10,0` and a
corner view. Locate the Townsend/8th corner as the −z edge's end towards 8th (south-west).

## Your files — touch ONLY these

- `src/render/landmarks/sf/districts/notable.ts` — ADD `zyngaHQ_650_Townsend` (grep first; read the builders there —
  `fugaziBank_4_Columbus` has a rounded corner, `mallochBuilding_1360_Montgomery` rounded corners and bands).
- `public/landmarks/san-francisco/notable.json` — ADD one entry:
  `{"osm": ["way/170183648"], "name": "650 Townsend (former Zynga HQ)", "procedural": "zyngaHQ_650_Townsend", "front": 135, "height": 22, "note": "…"}`
- Screenshots in `docs/shots/models/notable/`.

No other file; no git, bake, dev server (one runs on localhost:5200), browser pane.

## Check before you report

- Render with `--front=135` and explicit −z / corner views; a side-by-side next to `mapillary-3.jpg` (Python PIL);
  READ it.
- `npx vitest run tests/landmarks.test.ts`, `node tools/typecheck.js`; aim ≤ 8 k triangles.

Report in 4–6 lines: what you built, triangles, where the bulldog corner is and how you found it, side-by-side path.
