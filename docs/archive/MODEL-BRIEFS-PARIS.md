# Briefs of the Paris landmarks, October to December 2026

Was `docs/landmarks/MODEL-*.md`. What stayed open is in `todo/LANDMARKS-PARIS.md`. Each former file stands whole under a line `<!-- ======== NAME.md ======== -->`: search for the name. Code comments and tables may still give the old path.


<!-- ======== MODEL-ADVENTISTE-BINEAU.md ======== -->

# Église adventiste, 81 boulevard Bineau, Neuilly (way/81203918, slug adventiste-bineau)

Builder `egliseAdventisteBineau` at the end of `src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json` (front -115); the parisCivic entry was removed from `civic.json`.

- Ref: Commons "81 boulevard Bineau Neuilly-sur-Seine.jpg" (`refs/adventiste-bineau/ref.jpg`). Shots: `s1.png` (front), `top.png` (top view, north up, no flip), `final.png`.
- Plan: OSM ring passed in game metres (identity fit); frame origin (-3950, 2963), axis 25 deg north of east, front looks WSW (-u). Nave 24 x 11.7, front bay with tall pointed window and steep gable, gabled porch with arched door at the south-west foot, buttressed nave with lancets, west bay on the north side, square belfry tower at the east end with a slim spire. All solids checked inside the ring.
- Tunables: `AD_*` constants (heights, spire, plan extents).
- Risk: the front direction is inferred from the ring (porch bump at the west end), not a facing photo; the photo's camera tag is north of the building.


<!-- ======== MODEL-ANNONCIATION.md ======== -->

# Temple de l'Annonciation (Passy), 19 rue Cortambert

- OSM way/81792421 (48.8620, 2.2803; the brief's 48.8590 was about 300 m off). Built 1891; builder `templeAnnonciation` in `src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json` (madeBy claude-sonnet-5-5); the `parisCivic` entry for the same way was removed from `civic.json`.
- Refs: Commons P1040908/P1040909 (`refs/annonciation/`). Visible from the street, so the pre-check passed.
- Model: gabled nave (11.7 m wide, ridge 13.4) with a meulière front framed in cream ashlar (pilasters, two bands, stepped rake, date plaque), rose window, round-arched porch with barrel vault, two free columns, hood gable, steps, fanlit door, belfry with cross on the ridge; lower flat-slate wings from the OSM plan; round-arched windows on the long walls. All sizes are `AN_*` constants.
- Shot: `refs/annonciation/shot-top.png` (CITY=paris-centre, target -3772,157, bearing 304, dist 1.5, HEIGHT=60 PITCH=70, lowres). Shows plan, roofs and belfry only.
- Risks: the street front was NOT seen in-city; the opposite block hides it from every angle tried (bearings 55-345, heights 14-45). Front detail is checked against the photos only by construction. Gable width, porch position (u=5.85 from the south end) come from OSM jogs; heights are estimated from perspective photos. Side and rear walls are guesses (no photos). Nave depth 26 m is inferred from the OSM plan.


<!-- ======== MODEL-ASCENSION.md ======== -->

# Église luthérienne de l'Ascension (way/84320043), 47 rue Dulong

Builder `egliseAscension` (end of `src/render/landmarks/paris/protestant.ts`), entry in `public/landmarks/paris/protestant.json` (front 51, madeBy claude-sonnet-5-5); the generic parisCivic entry was removed from civic.json.

Refs: `refs/ascension/ref1.jpg` (street front), `ref2.jpg` (portal), Commons P1160919/P1160920 (rwk). The geosearch photo from tools/commons.ts was a park, discarded.

Model: the OSM ring extruded to the wing eaves (front edge drawn 0.18 m inside the OSM edge so relief stays in the ring); plinth, cornice, balustraded wings with pointed windows over paired lancets; central steep gable with ogival portal, mosaic arch, pointed window, flank pinnacles, bellcote and cross; slate nave roof 14 m deep. Tunable constants are the `AS_*` block.

Shots: `refs/ascension/front.png`, `top.png` (lowres). Not modelled: the rear of the ring (plain block), no photo.


<!-- ======== MODEL-BAPTISTE-LILLE.md ======== -->

# Église évangélique baptiste, 48 rue de Lille (Paris 7e)

- OSM way 63149138 (temple, 1873). Builder `baptisteLille` in `src/render/landmarks/paris/protestant.ts`; entry appended to `public/landmarks/paris/protestant.json`; the generic parisCivic entry for the same way was removed from `civic.json`.
- Refs (Commons, 2024-11-08 photos and P1250764): `docs/landmarks/refs/baptiste-lille/ref-*.jpg`. Front elevation measured in photo pixels (constants `BL_*`).
- Front faces SSW onto rue de Lille (south end of the OSM strip; the northern bits of the ring are annexes behind). Gothic-revival ashlar front: crocketed pointed portal, trefoil tympanum, 2 lancet triplets + 2 shopfronts, rose window between two traceried windows, cornice with balustrades and pinnacles, central gable with three louvred lancets. Nave is a prism on the OSM plan with a slate ridge.
- Shot: `shot-front.png` (CITY=paris-centre, target -207.6,-196.8, bearing 204, HEIGHT 5, PITCH 12, lowres).
- Not modelled: carved crockets/foliage, rose-window tracery detail, roof/annexe detail behind the front.


<!-- ======== MODEL-BATIGNOLLES.md ======== -->

# Temple des Batignolles (way/75748174)
Builder `templeBatignolles` at the end of src/render/landmarks/paris/protestant.ts; entry in public/landmarks/paris/protestant.json; the civic entry for the way removed. OSM tags: amenity=place_of_worship, denomination=protestant, building=church.
Front = south edge on the boulevard (outward bearing 163). The ring is a 20.8 x 30 m rectangle (u east, v inward) plus a west spur; it is passed in its own metres, so the fit cannot flip (top view checked).
Refs: docs/landmarks/refs/batignolles/ (Commons, "Temple protestant des Batignolles", "Temple Batignolles Paris"). Final shot: refs/batignolles/final.png.
Tunables: BG_* constants (nave/tower/wing sizes, portal, rose group). Heights estimated from photos, no lidar. Nave is gabled; the rest of the plan is a flat slate cap at 8 m.


<!-- ======== MODEL-BELLEVILLE-STJEAN.md ======== -->

# Église Saint-Jean-Baptiste de Belleville (catholic)

- OSM way/63212231 (Lassus, 1859, MH). Builder `saintJeanBaptisteBelleville` in `src/render/landmarks/paris/catholic/saint-jean-baptiste-belleville.ts`; entry in `public/landmarks/paris/catholic.json`; registered in `procedural.ts`.
- Frame: origin at OSM (4.2, -27.9) m from 48.8756,2.3893; nave axis 95.5 deg (front faces bearing 174.5, south). Front is at the SOUTH end; chevet and a presbytery block are north.
- Heights (IGN MNS-MNT): towers 33, spire tips 49.5, nave eave 19.8 / ridge 25.3 (from u 7.6), aisles 8-10, transept ridge 24.3, chevet 9.6, presbytery 9.4.
- Photo: `refs/belleville-stjean/facade.jpg` (Commons, Vue d'ensemble de la facade). Photo heights were mapped to metres by anchoring on lidar (the lower part of the photo is at ~32 px/m, the top ~20 px/m).
- Not modelled: portal sculpture, spire diaper pattern, stained glass, chevet detail (not visible from the street).
- Shot: `CITY=paris-centre SHOTS_LOWRES=1 HEIGHT=14 PITCH=22 sh tools/shoot-landmark.sh 4200.7 1641.8 200 1.4 0 out.png`.


<!-- ======== MODEL-BELLEVILLE.md ======== -->

# Église protestante unie de Paris-Belleville (Temple de Belleville)

- OSM: way/69999948 (outline with wings) + part way/917193350 (nave); 97 rue Julien-Lacroix. The civic entry's ways were already correct (entrance node at x 3674, z 1350).
- Refs (Commons): `refs/belleville/facade.jpg`, `street.jpg`, `porche.jpg`. Visible from the street.
- Builder: `templeBelleville` in `src/render/landmarks/paris/protestant.ts` (constants `BV_*`); manifest entry in `public/landmarks/paris/protestant.json`; the parisCivic entry was removed from `civic.json`.
- Front faces ENE (bearing 69). Nave 10.8 m wide, 23.8 m deep, eaves 10.6, ridge 13.8; wings 7 m flat.
- Facade: buff ashlar, plinth, corner pilasters with dark caps, string course, three round-arched windows, arched porch with red door under a pedimented hood, two small side windows, rake band with tiles, louvre, apex pinnacle. Clerestory windows on the nave sides.
- Shots: look-at.ts puts the camera ON the bearing from the target (not looking along it): `CITY=paris-centre SHOTS_LOWRES=1 HEIGHT=12 PITCH=25 sh tools/shoot-landmark.sh 3671.2 1357 70 0.9 0 final.png`.
- Not modelled: side-window mullions, hood carving, the rear and wing details (not photographed).


<!-- ======== MODEL-BERCY.md ======== -->

# The Ministère de l'Économie et des Finances (Bercy) — how the builder was measured

`src/render/landmarks/paris/palaces/bercy.ts`, entry "Ministère de l'Économie et des Finances (Bercy)" in
public/landmarks/paris/palaces.json (OSM way/217512456, rotateDeg 320.5, size 336 × 31.6). Rebuilt 2026-11-03 (owner:
"the right shape, but it doesn't look much like the real thing. since it's incredibly visible we should improve it").

## Sources, in the order they were trusted

1. **IGN LiDAR HD surface model (MNS) less the ground (MNT)**, both from the geopf WMS-R as float32 GeoTIFF over
   ±260 m of the entry at 0.5 m, resampled into the builder's frame (x along the slab, bearing 50.5; z across it,
   +z bearing 320.5, the gardens). `refs/bercy/lidar-grid.txt` is the 5 × 2.5 m grid of heights over the quai's
   median; `refs/bercy/lidar-span-mask.txt` a 1 m mask of the two spans' roofs (' ' ground, '+' 66–70 m NGF,
   '#' 70–74, '@' over 74); `refs/bercy/ortho-lidar-frame.png` the orthophoto over the lidar relief in that frame.
2. **IGN HR orthophoto** (0.29 m) in the same frame: `ortho-river-span.png`, `ortho-helipad.png`, `ortho-bercy-span.png`.
3. **OSM's parts** (the local Île-de-France extract, osmium): the outline is only 21.5 m wide (z −15.5…+6); the box's
   31.6 m includes the wedge pavilion 1227184965 (z 6…16, x −91…−65, 30 m) on the garden side; the "building"
   1227184966 is the helipad's circle (centre −98.5, −4.7; r 12.5; a part from 40 to 42); the spans 227664483
   (x −173…−120) and 227751355 (x 116…160) from 20 m; the end blocks and pylons as parts at 40 m.
4. **Photographs** on Wikimedia Commons (Fred Romero, CC BY 2.0, 2015), looked at in the browser: "Paris - Ministère
   de l'Économie et des Finances (22923209770).jpg" (the river end from the Pont de Bercy) and "(22824880527).jpg"
   (the river end and the quai span from the Port de Bercy). These fixed what the lidar cannot see: the round piers at
   the water, the spans' underside, the dark glazed slots, the open trusses, the arcade and the attic.

## What the lidar and the ortho said (and the builder does)

| part | measured | built |
| --- | --- | --- |
| ground | boulevard and quai 34 m NGF; the ministry's courts 35.4; a sunken strip 30 m NGF 13 m wide along the slab's boulevard foot with a 27 m water channel against the slab; sunken gardens 31 m on the garden side. In the game the lawn and the boulevard are level with the slab's base | y = 0 is the quai; the body goes down to −1 |
| roof | 71.5 m NGF everywhere (38 m over the quai); the flanks step in 1.5 m for the top two storeys (61/65/70 at z −16/−15/−14) | `TOP` 38, the attic from `ATTIC` 30 inset 1.5 m, dark glass under a 0.8 m white fascia |
| roof plant | 74–76 NGF along z −8…−2 | plant boxes 2.6 m high every 24 m |
| helipad | 77 NGF, centre (−98.5, −4.7), r 12.5–13, overhanging the boulevard flank by 2 m | the saucer's deck at `TOP` + 5, R 13, on its core and raking struts; the owner's H, circle and rail kept |
| river tower | '#' 70–74 from x −196 to −181; the photographs: a near-solid block on round piers, its underside ~5 m over the water, a boat dock between the piers, square windows in two rows, a glass box at the top of the river face | `END` −194.4…−178, from y 2.5 to 39.5 (the game's Seine is only 2 m under the quai, so the underside is lifted to keep 5 m of pier showing), four piers r 2.3 from −10; the glass box 24…41 |
| quai span | deck '+' 66–70 NGF (33.5 m) from x −181 to −123, the lattice chords '#' at z +3.5 and −12.5; the body narrower than the slab (z −13…+4); the photographs: underside ~13 m over the road, a dark storey, two pale storeys, a dark double storey, then the white open truss | `SPAN1` −178…−121, `UNDER` 13, `DECK` 33.5, body z −13…+4; 5 panels of X-braced girders, X-braced across the top |
| Bercy span | deck '+' from x 107 to 166, the far block '#' to 179 beyond OSM's outline; the street under x 133…156 | `SPAN2` 112…166, `PYLON2` 107…112, `PYLON3` 166…179 |
| pylons | OSM −121…−104 (40 m); the photographs: pale towers a little over the roof, a tall dark glazed slot up each flank | `pylon()`: to `TOP` + 1.5, a 5 m slot from 4 m with mullions every storey |
| flanks | 9 levels (OSM) in 38 m; the photographs: a square grid of pale piers and floor bands over dark glass, an open arcade along the boulevard's foot | `BAY` = `STOREY` = 3.9 over `BASE` 6.5; square 1.2 m piers every bay on the −z foot, open at the service road (x −57…−50) |
| wedge pavilion | 60–63 NGF (26–29 m) over OSM's polygon | the polygon extruded 27 m in glass with a white frame |
| roads | Quai de la Rapée x −170…−122 (OSM highways at z 0), Rue de Bercy 133…156, a service road through the middle at −53.6, the Allée de Bercy at 181.5 | all under the spans or through the arcade; the far pylon stops at 179 |

The spans' underside is the one height not measured: the lidar sees no soffits, OSM says 20 m, the two photographs
say about 13 m over the quai road (the roof at 44 m over the water, the underside at 19–20). 13 is built.

## Checks

- `tools/model-shots.ts --entry="Ministère de l'Économie et des Finances (Bercy)" --city=paris-centre`: the showcase's
  frame is the design frame here (alpha π looks from the river end). `refs/bercy/model-river.png`, `model-quai.png`,
  `model-flank.png`, `model-bercy-end.png`, `model-top.png`.
- In the city: `CITY=paris-centre HEIGHT=14 PITCH=6 sh tools/shoot-landmark.sh 3141 -2406 230 1 0 …` (the river end
  from the water: `refs/bercy/city-river.png`, the tower on its piers), `HEIGHT=16 PITCH=7 … 3141 -2406 165` (over the
  Pont de Bercy, the photographs' station: `city-pont-de-bercy.png`), `HEIGHT=10 PITCH=10 … 3175 -2378 205` (the quai
  span: `city-quai.png`), `HEIGHT=20 PITCH=14 … 3291 -2283 140.5` (the flank over the boulevard's trees:
  `city-boulevard.png`), `HEIGHT=140 PITCH=45 … 3291 -2283 140.5` (the air: `city-air.png`; `city-air-before.png` is
  the old model from the same camera). The Rue de Bercy end: `HEIGHT=35 PITCH=14 … 3424 -2174 140` and
  `HEIGHT=90 PITCH=55 … 3424 -2174 140` (`city-bercy-end.png`, `city-bercy-end-air.png`): the far pylon on the pavement past
  the street, the street clear under the span. Lower cameras there see only the street trees.
- 5,088 triangles (2,716 before); `tests/landmarks.test.ts` passes.

## Known gaps

- The sunken strip and the water channel along the boulevard foot, and the sunken gardens on the other side, are
  terrain: the bake's ground is level there, so the arcade stands on the lawn instead of 4 m down in its moat.
- The garden-side bridges (OSM, min_height 13) and the Vauban comb are the kit's; they were not looked at.
- The Rue de Bercy end was modelled from the lidar and ortho only: no photograph of it was checked.
- Beside it on the garden side, OSM's untagged building (u 182…216, z 28…84 in this frame) is drawn nine storeys high by
  the height guess; the lidar has it a few metres high. It is not this builder's, but it crowds the far pylon in the city.
- The concrete is one pale tone; the real cladding's joints and the piers' chamfers would need a texture.


<!-- ======== MODEL-BERNARDINS.md ======== -->

# Collège des Bernardins (5e), audit/bernardins.ts

- OSM way/26584053 (unclaimed before; "Résidence des Bernardins" in civic.json is way/55894038, a different building, left alone).
- Builder `collegeDesBernardins`, manifest entry in public/landmarks/paris/audit.json.
- Frame: E/N of the OSM box centre (48.848829, 2.352035); nave axis 32.7° east of north, +v WNW toward the Piscine Pontoise court (rue de Poissy is on the −v side).
- Lidar (tools/ign-mns.ts, radius 50, read in the nave frame): nave walls ~12 m, ridge 21.5 m at v≈+1, nave u −43.8…28.3,
  width 17.2 m; north block u 28.3…45, ridge ~19 m, eaves ~13 m; stair tower u −13.7…−0.5 on the west court side ~15–18 m.
- IGN ortho: reddish-brown tile roof with a row of small dormers each side (refs/bernardins/lidar-bands-ortho.jpg).
- Photos: Commons category (mostly the vaulted interior), the 19th-c. survey plate (gable with rose), Panoramax on rue de
  Poissy (pale limestone, buttresses, railing) — refs/bernardins/photos-panoramax.jpg.
- Guessed: window/dormer counts (one pointed window and two small rectangular windows per bay, a dormer every 2 bays),
  the north block's and stair tower's openings, the south-gable composition.
- Note for other agents: the session scratchpad is shared; ign-mns caches by file name, so use a per-landmark --out dir.


<!-- ======== MODEL-BETHANIE.md ======== -->

# Église réformée de Béthanie (Temple de Béthanie)

- OSM: way/70151576 (protestant, 185 rue des Pyrénées), flush on the street, visible. Front faces bearing 63.
- Refs (Commons, geotagged within 4 m): `refs/bethanie/way-70151576-0[1-4].jpg`.
- Builder: `egliseBethanie` in `src/render/landmarks/paris/protestant.ts` (constants `BT_*`); manifest entry in `public/landmarks/paris/protestant.json`; the parisCivic entry was removed from `civic.json`.
- Modelled: cream gabled nave bay (oculus, two tiers of paired round-arched windows, ochre arched door, cross), two striped brick/cream wings with tile lean-to roofs, doors and windows. Nave 7.2 m wide at u 4.5-11.7 from the viewer's right; apex 13.3 m.
- Not modelled: the rear and sides (not photographed); nave depth (17 m) is a guess; wing widths read off one photo.
- Shot: `CITY=paris-centre SHOTS_LOWRES=1 HEIGHT=7 PITCH=14 sh tools/shoot-landmark.sh 4995.8 66.1 63 0.7 0 final.png` (buses sometimes block the street).


<!-- ======== MODEL-BILLETTES.md ======== -->

# Église luthérienne des Billettes (way/55942658, slug billettes)

24 rue des Archives, 4e. Builder `egliseBillettes` at the end of `src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json`; the generic parisCivic entry for the same way was removed from `civic.json`.

- Church only. The cloister (way/466690493) is not modelled; it sits behind, in the courtyard.
- Front (WNW, bearing 297) from Commons `facade-2016.jpg` and the door close-up: limestone, round-arched red door, string cornice, pilastered pavilion, clock over a tall arched window, low pediment, lower wings, domed lantern belfry with cross.
- Nave, slate roof and rounded apse from the OSM ring. Reliefs are at most 0.04 m proud of the ring edge.
- Not modelled: side-wall windows, wing mansard detail, the scroll ramps are crude triangles.
- Constants `BIL_*` at the top of the block. Final shot: `refs/billettes/shot4.png` (medres, CITY=paris-centre, 1683.8 -272, bearing 305).


<!-- ======== MODEL-BON-SECOURS.md ======== -->

# Église luthérienne du Bon-Secours (20 rue Titon, 11e)

- OSM way/118650031 (denomination=lutheran, MH 1995) + part way/1317112589. Builder `egliseBonSecours` in `src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json` (madeBy claude-sonnet-5-5); the parisCivic entry was removed from civic.json.
- Refs: Commons "Paris - Église du Bon-Secours 01", "Église Bon Secours ... 2021-06-20 1/2" in `refs/bon-secours/` (a, b, c). Front faces west (270), railing at the street.
- Modelled: gable front, rose window over five lancets, two recessed lancets with colonnettes, projecting gabled porch, three-window north wing (set 2.4 m forward per OSM), slate bellcote and spire, railing, 29 m nave.
- Tunables: `BS_*` constants (heights from photo scale `BS_M`, `BS_GY`).
- Shots: `refs/bon-secours/shot1.png` (low), `shot2.png` (med, final).
- Risks: heights calibrated from one frontal photo; wing forward offset taken from OSM; raking cornice reads slightly detached; trees obscure the front in game.


<!-- ======== MODEL-BOULOGNE-BB.md ======== -->

# Boulogne-Billancourt: basilique, hôtel de ville, immeuble Molitor (2026-12-07, claude-sonnet-5-5)

Builders in src/render/landmarks/paris/audit/boulogne.ts; entries in public/landmarks/paris/audit.json. The generic
parisCivic:eglise entry for way/64304966 was removed from civic.json.

- **Basilique Notre-Dame de Boulogne** (way/64304966): a Gothic church, not an Art Deco dome (Commons "Église Notre Dame Boulogne Billancourt 1-9": cream
  limestone, slate roof, slender spire). Lidar (refs/boulogne-bb/church-grid.txt): cross plan, nave ridge 20.4 m, transept 20.8 m. The spire is not
  in the lidar; 44 m is a guess. Portal positions guessed.
- **Hôtel de ville** (way/63996758): outline extruded to 21 m, NE bar 25.5 m (lidar), window rows, canopy + glazed bay (photos). No belfry in the lidar.
- **Immeuble Molitor** (way/67503044): 25.5 m body, studio ~28.5 m; curtain wall front over pilotis (en.wikipedia photo "Immeuble molitor 00").
Constants at the top of each builder section. Refs: docs/landmarks/refs/boulogne-bb/.


<!-- ======== MODEL-BOULOGNE.md ======== -->

# Temple protestant de Boulogne-Billancourt (way/68723367)

117 rue du Château. Builder `templeBoulogne` at the end of `src/render/landmarks/paris/protestant.ts`; manifest entry in `public/landmarks/paris/protestant.json` (front -15, NNW onto rue du Château). The generic parisCivic entry for the same way was removed from `civic.json`.

Refs (Commons, 2026-11-04): `docs/landmarks/refs/boulogne/ref-1..4.jpg`.

Read off the photos: cream limestone gable (10 m) with red brick pilaster strips, a polychrome brick arch over three stepped arched windows, a gabled stone hood over the oak door, a brick-arched slit and a stone bellcote with a cross; a low ochre pavilion with slate mansard and dormer to the west.

Plan caveat: the OSM ring covers the gable bay (10 x 5 m) and a big block to the west; the nave behind the gable is not in the ring (a courtyard in the cadastre), so the nave volume (`BO_NAVE_D` = 12 m) slightly overhangs the ring to the SE, against neighbour way/68723296.
All dimensions are `BO_*` constants. The rear block is a flat slate-topped box (not photographed).


<!-- ======== MODEL-CANAL-SAINT-MARTIN.md ======== -->

# Canal Saint-Martin (audit, 2026-12-07, claude-opus-5-5)

**Builder:** src/render/landmarks/paris/audit/canal-saint-martin.ts. The outline data is in canal-saint-martin-reaches.ts. The entries are in public/landmarks/paris/audit.json.

- **Footbridges:** `canalPasserelleBirkin/Schneider/Riva/Arletty/Morgan/Villette`. Each is placed between the feet of its OSM flights, given as world x,z through `fit.toLocal`. Each has two curved plate girders, a humped plank deck, stair flights (stone on the quay, iron on the girders), candelabra at the feet, and crossed-diagonal railings. They use `coversRaised`. The crown height (4.4 m over the quay) and the flight run (6.5 m) are read off the photos, not measured. The names are OSM's current ones. The old names (Alibert, Richerand…) are not mapped.
- **Road and swing bridges:** these are `PARIS_BRIDGES` girder styles in src/render/bridge-structures.ts: Pont Bernadette Lafont (rue Dieu swing bridge), Pont Hélène Duc (Grange-aux-Belles swing bridge), and Pont Maria Casarès and Pont Maria Pacôme. The pivot machinery is not drawn.
- **Water:** the bake's canal levels are fixed per tile area: Marais −1.69, Récollets 3.13, Combat 9.55, Louis-Blanc 12.65, Villette 16.75. The lidar bed stood above them, so the canal showed as grass. regions.json `terrainTweaks` (paris) sink the Marais, Temple, Récollets and Combat outlines' beds 1 m under their water. `canalQuays*` stand stone walls on the outline edges and mitre gates at the lock heads. The water still lies about 3 m under the quays (really about 0.8 m); fixing that needs a rebake.
- **Not done:** the Double Écluse des Morts and the Écluse de Jaurès outlines are missing from the bake, so they have no water. Also not done: the lock-keepers' houses and the Pont levant de Crimée.
- **Refs:** docs/landmarks/refs/canal-saint-martin/ (Commons thumbs).


<!-- ======== MODEL-CHAMPS-FOUNTAINS.md ======== -->

# Champs-Élysées fountains and Carré Marigny (audit gap, 2026-12-07)

Already modelled before this job (monuments/minor/, monuments.json): Fontaine du Cirque, des Ambassadeurs, de Diane, de la Grille du Coq (Hittorff). There is no separate "Fontaine de Vénus" in OSM or Wikidata; the Grille du Coq fountain is the fourth sister.

Built: src/render/landmarks/paris/audit/champs-fountains.ts, entries in public/landmarks/paris/audit.json.
- `rondPointFountain`: the six round basins of the Rond-Point (OSM ways 67027580/581/582/584/586/587; ring radius 4.4-4.9 m, wall 0.4 m, both measured). Stone wall and coping, water, central jet plus ring jets (guessed pattern; static geometry). No sculpture on them.
- `carreMarignyTimbres`: the stamp market as 2 rows x 9 trestle tables with parasols on gravel. Position, orientation and layout guessed; the OSM garden "Carré Marigny" is the whole 260 m block.
Tunables sit at the top of the builder.


<!-- ======== MODEL-CHAMPS-PAVILIONS.md ======== -->

# The pavilions of the Jardins des Champs-Élysées

Builder: `src/render/landmarks/paris/audit/champs-pavilions.ts`. Entries: `public/landmarks/paris/audit.json`. Made by claude-opus-5-5, 2026-12-07.

| Entry | OSM | Builder | Lidar (MNS − MNT) | Front |
|---|---|---|---|---|
| Pavillon Gabriel | way/67028579 | `pavillonGabriel` | 8–9 m body, 10–11 m at the east part | 206 (avenue) |
| Théâtre de la Concorde (ex Espace Cardin) | way/67028565 | `theatreConcorde` | 10 m hall, 6–7 m on the garden side | 206; portico on +z (Av. Gabriel) |
| Pavillon Ledoyen | way/108191689 | `pavillonLedoyen` | 10 m core, 4 m verandas in a U | 26 (avenue, from the south) |
| Pavillon Laurent | way/67028566 | `pavillonLaurent` | 9–11 m core, 4 m round ends | 206; LAURENT on +z (Av. Gabriel) |
| Pavillon Élysée Lenôtre | way/67028576 | `pavillonLenotre` | 11 m core, 4 m round west end | 206 |

Théâtre Marigny (way/67028573) is already modelled: `marigny` in batch6/fronts.ts.

How they are built: the ground storey is drawn on OSM's outline (`fit.ring`), with windows or a glass veranda on each edge. A rectangular core sits inside it and rises to the lidar eaves. It has first-floor windows, pilasters, a cornice, and either a flat roof with a balustrade or a low slate hip roof. Each pavilion then gets its own signature element:

- Gabriel: the pedimented centre over a four-column porch.
- Concorde: the square-pier portico.
- Laurent: a pediment on each side.
- Lenôtre: urns and the domed turret.

Sources:
- The IGN LiDAR HD MNS from tools/ign-mns.ts, at radius 40 around each centroid.
- The IGN HR ortho.
- Commons photos: "Pavillon Ledoyen, Paris 29 April 2017 01", "Pavillon Gabriel, Paris July 2014", "Pavillon Lenôtre", "Pavillon Élysée", "Restaurant Laurent, Paris 25 October 2014", "Espace Cardin - Avenue Gabriel à Paris".

Guessed:
- Window rhythm everywhere.
- The core rectangles' exact positions, read from world-oriented lidar grids on rotated buildings, so a few metres either way.
- Which edges are glazed.
- Lenôtre's turret position. The 17–19 m lidar patch north of it is tree canopy in the ortho.
- Concorde's pier count.


<!-- ======== MODEL-CHAPELLE-DE-CONFLANS.md ======== -->

# Chapelle de Conflans (Charenton-le-Pont, OSM way/149268044, Q2957177)

Builder: src/render/landmarks/paris/catholic/chapelle-de-conflans.ts (registered in procedural.ts; entry in public/landmarks/paris/catholic.json).
Neo-Gothic chapel of buff limestone in the Conflans seminary park. Cross plan: nave NW-SE (axis -43 deg), transept with gabled portal front to the SW, half-decagon apse to the SE, low chapels flanking it.

Measured (IGN MNS, refs/chapelle-de-conflans/grid.txt, bands.png): nave eave ~15 m, ridge ~18.4 m, transept ridge ~17.4 m, apse peak ~18.5 m, low chapels ~11 m; NW end of the nave abuts a 23 m seminary block (not modelled).
Photos (Commons, "Chapelle Conflans - Charenton-le-Pont (FR94) - 2021-01-03" 1, 3, 5, 6, 7): photo1 nave lancets, photo3 portal, photo5 apse, photo7 SW front.
Shot: refs/.../low-front.png (CITY=paris-centre, 5377 -4347, inside the detail box; renders).

Weaknesses: transept eave (11.8 m) is a guess from photo 7, as the lidar only gives the ridge; the nave roof reads shallow because the lidar gives only 3 m of rise over 17 m; low-chapel and apse-flank outlines are rough; no pinnacles/gablets on buttresses, no tracery, no wing at the SW flank; the transept's NE arm is plain.


<!-- ======== MODEL-CHAPELLE-SAINT-SAUVEUR.md ======== -->

# Chapelle Saint-Sauveur / église maronite Saints-Sauveur-et-Maroun (Issy-les-Moulineaux, OSM way/42268952)

Builder: src/render/landmarks/paris/catholic/chapelle-saint-sauveur.ts (entry in public/landmarks/paris/catholic.json). Cruciform chapel in the Corentin-Celton hospital garden.
Footprint from the local pbf (90 nodes; the way and its duplicate relation are one church); roof heights from IGN LiDAR MNS (nave ridge ~18.5 m, aisle walls ~8.5 m, transept ~18 m).
Photos (Commons "Chapelle St Sauveur Issy Moulineaux 1-4", refs/chapelle-saint-sauveur/): tower and front gable down the garden avenue; nave flank with arcade.
Weaknesses: the tower and spire are photo-estimated (MNS shows nothing above 19 m there; which end is the front is inferred from the flank photo); the low cloister arcade
beside the nave lies outside the OSM outline and is not modelled; window and portal detail generic; scaffolding in the photos ignored.


<!-- ======== MODEL-CHAPELLE-SAINTE-JEANNE-D-ARC.md ======== -->

# Chapelle Sainte-Jeanne-d'Arc (14e, OSM way/118528607, Q2957104)

Builder: src/render/landmarks/paris/catholic/chapelle-sainte-jeanne-d-arc.ts (registered in procedural.ts; entry in public/landmarks/paris/catholic.json).
Neo-Gothic chapel of buff stone, nave axis north-south, front (tower) to the south.

Measured (IGN MNS, refs/chapelle-sainte-jeanne-d-arc/grid.txt, bands.png): nave walls and parapet 13 m, steep slate gable ridge ~19 m, tower 4.3 m wide
with belfry to 24 m and spire tip ~35 m (lidar sees only 32 at the needle), half-hexagonal apse 13 m with cone to ~18 m, low chapel ring 4.6 m.
Photos (Commons, Paris 14e - Chapelle Sainte-Jeanne-d'Arc): f.jpg front, a.jpg apse, v.jpg general view.

Weaknesses: no transept (none seen); the low wing left of the front (sacristy) is omitted; parapet is a plain band, not pierced; spire has no lucarnes;
stone colour is a guess from the photos (weathered buff-grey, tuned darker after the first in-city shot); neighbours abut the nave sides.
Shot: refs/.../lowres-front.png (CITY=paris-centre, 533.9 -3894.4, north is +z).


<!-- ======== MODEL-CHRISTUSKIRCHE.md ======== -->

# Christuskirche (25 rue Blanche, Paris 9e) — way/69257726

Builder `christuskirche` in `src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json` (madeBy claude-sonnet-5-5); registered in `procedural.ts`. The generic parisCivic entry for the same way was removed from `civic.json`.

Refs (Commons, 2026-11-04): `Christuskirche_Paris_2014.jpg` (whole front), `CF7845_Paris_9e_rue_Blanche_n25_rwk.jpg` (door and ground floor), plus two others.

Modelled: limestone front facing east (ENE) on rue Blanche, tunable constants `CK_*`: arched oak door with iron gates and eagle frieze, four small arched ground windows, triple-light round window with two flanking windows, 8-arch arcade, carved cornice, stone attic with slate roof; nave from the OSM plan with a low slate ridge. Not modelled: the carved ornament detail, diagonal banding over the windows, the real attic bays.

Risks: the front is wedged between apartment blocks and the OSM outline is only ~12 m wide at the street; the storeys above the cornice (attic) are a guess and the nave interior/roof is invisible from the street. Shot: `refs/christuskirche/final.png` (lowres, bearing 30, HEIGHT 5).


<!-- ======== MODEL-CHURCHES-B.md ======== -->

# Four Paris churches off the generic parisCivic:eglise kit (2026-12-07, claude-sonnet-5-5)
Builders in src/render/landmarks/paris/audit/, entries in public/landmarks/paris/audit.json; the generic civic.json entries (way/54661742, way/50371917, way/55178129) and the bugs.json entry (way/79276832) are removed.
- notre-dame-des-victoires.ts (`notreDameDesVictoires`): outline + IGN MNS (nave ridge 28, transept 26, chapels 14.5, flèche 33); two-order facade, scrolled buttresses, pinnacles from Commons ("Basilique Notre Dame des Victoires.jpg", "Paris 2 Notre Dame des Victoires S 85").
- saint-eugene-sainte-cecile.ts (`saintEugeneSainteCecile`): outline + MNS (ridge 25.5, aisle gables 15.6); gabled front with rose window and pinnacles, a transverse gable per aisle bay, from Commons ("P1030987 ... rwk.JPG", "Außenansicht.jpg").
- notre-dame-de-bonne-nouvelle.ts (`notreDameDeBonneNouvelle`): outline + MNS (ridge 19.6, aisles 11, belfry ~27 at the SW corner); Doric portico, rusticated base, arched windows from Commons (2024-12-07 - 1, vue générale).
- saint-pierre-de-chaillot.ts (`saintPierreDeChaillot`): only the church placed inside OSM's 62 x 52 m outline, from the MNS (Greek cross, drum and dome 44 m, tower 46-51 m: not the 65 m of the brief). Photos: Commons Seine view, Panoramax tower views. Arms' windows guessed.
Guessed everywhere: window bay counts, portal details, ornament. Raw lidar kept only in the scratchpad.


<!-- ======== MODEL-CHURCHES-C.md ======== -->

# Saint-Nicolas-du-Chardonnet, Saint-Médard, Saint-Pierre-du-Gros-Caillou (2026-12-07, claude-sonnet-5-5)

Builders `saintNicolasDuChardonnet`, `saintMedard`, `saintPierreDuGrosCaillou` in src/render/landmarks/paris/audit/churches-c.ts;
entries in public/landmarks/paris/audit.json; the three generic parisCivic:eglise entries (ways 43877261, 24406636, 69072238)
were removed from civic.json. Photos: Commons thumbs (docs/landmarks/refs/churches-c/sheet_*.jpg).

Measured (IGN MNS, 2 m grid resampled into each nave's frame): see the constants at the top of each section.
- Nicolas: axis 24 deg off north, front SSW; nave ridge 25.5, transept 25.5, choir 22, aisles 9.5, belfry 25 (+pyramid).
- Médard: axis 5 deg off west, front west; nave ridge 21, choir 16.5, aisles ~9-11, belfry ~20 + spire to ~30.
- Pierre: axis 14 deg off north, front south; nave 22 m wide, eave 12.8, ridge 19.5, portico, belfry 23.5, chevet 10.5.
Guessed: window counts, buttresses, facade ornament, belfry details, apse shapes. Not drawn: Nicolas's neighbouring wings.


<!-- ======== MODEL-CHURCHES-D.md ======== -->

# Churches D (coverage audit): Sainte-Jeanne-d'Arc, Notre-Dame d'Auteuil, Sainte-Odile, Notre-Dame-de-Compassion

Builders in src/render/landmarks/paris/audit/churches-d.ts; entries in public/landmarks/paris/audit.json (the generic
parisCivic:eglise objects for ways 112358505, 85615121, 84324632, 48433146 were removed from civic.json). madeBy claude-sonnet-5-5.

| church | builder | measured (lidar MNS, 2 m grid in the church's frame) | guessed |
|---|---|---|---|
| Basilique Sainte-Jeanne-d'Arc | basiliqueSainteJeanneDArc | nave 15.8 m flat; crossing mass 21.8 m with an octagonal crown to 28.6 m; front 16.8 m flanks / 19.6 m centre; plan from OSM | stone colour, lancet and slit-window counts, portal size |
| Notre-Dame d'Auteuil | notreDameDAuteuil | nave ridge ~25 m, eaves ~20, aisles 12.6-15.8, transept in the middle, tower ~8.5 m square at the front | spire outline (thin: invisible to lidar; 56 m from the brief), belfry details |
| Sainte-Odile | saintOdile | walls ~16.5 m, three domes (drum 20.6, crown ~26) at u 2/17.5/33, low choir, tower base (43.6, -6) r~4.9, top >45 m | tower taper, slit positions, relief tympanum, window blades |
| Chapelle Notre-Dame-de-Compassion | chapelleNotreDameDeCompassion | OSM Greek-cross plan, heights 7.5-10.5 m | front arm direction (civic.json front -139), arm lengths |

Refs: docs/landmarks/refs/churches-d/ (photo contact sheets from Commons categories, lidar band maps). Method: tools/ign-mns.ts,
a rotated-grid reader to find each church's own (u, v) frame, churchKit from catholic/common.ts, as audit/churches-c.ts.
All four stand inside the paris-centre detail box.


<!-- ======== MODEL-CHURCHES-E.md ======== -->

# Churches E (coverage audit): Saint-Pierre de Montrouge, Saint-Germain-de-Charonne, Sainte-Anne de la Butte-aux-Cailles, Sainte-Marguerite

Builders in src/render/landmarks/paris/audit/churches-e.ts; entries in public/landmarks/paris/audit.json (the generic
parisCivic:eglise objects for ways 16929093, 70147142 + 868237761, 78470232, 115804138 were removed from civic.json). madeBy claude-sonnet-5-5.

| church | builder | measured (lidar MNS, 2 m grid read in the church's own frame) | guessed |
|---|---|---|---|
| Saint-Pierre de Montrouge | saintPierreDeMontrouge (axis -95.7) | nave ridge 23.6, eave 20, aisles ~11-14, crossing block 31-32, transept arms 23, tower 9.5 m square, spire apex ~56-58 | spire profile, belfry arches, window counts, apse |
| Saint-Germain-de-Charonne | saintGermainDeCharonne (axis -90) | OSM plan; roof heights relative to a sloping terrace; tower position from the orthophoto | all heights (+/- 2 m), tower plan, the east end |
| Sainte-Anne de la Butte-aux-Cailles | saintAnneButteAuxCailles (axis -62) | nave 29, aisles 16.5, chapels 11, transept 25-28, dome ~45, towers ~50 at +/-9 m, front plane | ornament, dome rib count, apse |
| Sainte-Marguerite | saintMarguerite (axis 202.4) | OSM plan incl. the presbytery; presbytery 19-22, clock tower ~30-33, church block 8-13 | nave/aisle split, window rhythm, wings' heights |

Refs: docs/landmarks/refs/churches-e/ (Commons contact sheets, orthophotos). Charonne lies at the east edge of paris-centre
(x 5283, inside the 8400 m radius). Photos: Commons geosearch (Montrouge exteriors are scarce; interiors were skipped).


<!-- ======== MODEL-CINEMATHEQUE.md ======== -->

# The Cinémathèque française — how the builder was measured

`src/render/landmarks/paris/rivegauche/cinematheque.ts`, entry "Cinémathèque française" in public/landmarks/paris/rivegauche.json
(OSM way/78271385). Frank Gehry's American Center of 1994, 51 rue de Bercy, on the north corner of the Parc de Bercy. Second
pass, 2026-11-03: the owner's photograph from the park ("most of the boxy protrusions are curved, not square", "we don't have
the glass lobby") replaced the first pass's square tumbled blocks and its dark glazed plinth.

## Sources, in the order they were trusted

1. **IGN LiDAR HD surface model (MNS)** on the geopf WMS-R, over 48.8363–48.8377 N, 2.3814–2.3840 E at 600 px (0.32 m), less
   the bare-earth MNT's median (32.9 m NGF): every height below is metres above the park. `refs/cinematheque/lidar-grid.txt`
   is the 2 m grid; `lidar-bands.png` the height classes with the builder's plan ring in cyan (the picture the massing was
   traced from); `lidar-relief.png` the hillshade with 2 m contours. `tools/ign-mns.ts` now makes all three for any landmark.
2. **IGN HR orthophoto** (0.2 m) with the ring and a 10 m grid: `refs/cinematheque/ign-ortho-ring.png`.
3. The photographs: the owner's from the park (the west front, 2026-11-03); Commons "Gehrys American Center 2011" (the same
   front through the trees), "Cinémathèque française de nuit en janvier 2020" (the lobby close up: the panes, the glass
   canopy at door height, the lettering), "Rue Jean Renoir Paris 12" (the lane on the south-east: a plain stone wall, the
   set-back block over it, the trellised apartment block across the lane), "Rue Paul Belmondo Paris XII" (the promenade on
   the south-west: stone with tall glazed slots). These fixed what the lidar cannot see: which forms are curved, the lean,
   the lobby, the skirt's sweep.

The builder's frame is OSM's box: x east, z north, metres from the box's centre (48.837002 N, 2.382646 E), which is also the
lidar grid's origin, so a number read off the grid goes straight into the code. The camera in the owner's photograph is in
the park WEST of the building looking east: left is north (the curved tower), right is south (the wing, then the trellised
block beyond the lane's end).

## What the lidar said (and the builder does)

| part | measured | built |
| --- | --- | --- |
| the block on the Rue de Bercy | 28–29 m along the whole north-east edge, wrapping south to the park corner at (−19, −26); a court in its west side, 11–13 m, at e −10…−2, n −4…16, with a 22 m piece at e −6…0, n 4…8 | `MAIN` prism 28.5 m; the court's roof the `FOYER` cap at 10 m; a 22 m prism in it |
| the lane strip | 18 m, ~6 m wide along the whole south-east edge, wrapping the south corner (16–18 m over e −16…−4 at n −30); a 24–25 m step at e −6…−2, n −24…−20 | `STRIP`, 18 m, drawn as outer walls and a lid so it does not fight the block's wall |
| the tower | 32 m over an 8×6 m patch at e −20…−12, n −6…−12, 29–31 round it: a ~10×12 m tower with a sloping top, highest at the west; its foot 5–7 m inside the ring's west edge | base (−21…−11, −14…−2), top leaning 1.3 m west, corners 32.4 / 28.6 / 29.6 / 33.4 |
| the curved tower | 22–27 m over e −27…−8, n 7…24, 25–27 on its south part, 22–23 north; its west face on the ring edge (−26.5 at n 14) | a D in plan, bow r 11.5 about (−15, 14) from 143° to 217°, back at x −12; leaning 1.2 m out; top 25.5 at n 14 sloping 0.21 per metre, 27 at the south end, 24 at the north |
| the entrance petal | 12–16 m at e −26…−18, n −8…1, in front (west) of the tower | a lens in plan: 11 m wide at its foot in the skirt (7 m), 14.5 m at the crest (16–17.6 m), the bow 1 m out past the glass by mid-height |
| the shoulder block | 19–23 m in a 3–4 m band at e −22…−18, n −27…−15, in front of the 28 m wing | a bow r 13 about (−9, −20.5), back at x −18.3, leaning 1 m out, top 23 by the tower sloping to 19.5 at the south |
| the eave | 5–9 m in a band outside the ring's west edge from n −21 to n +10; the skirt climbs from 5 at e −28 to 12 at e −18 on the north half (n 4), gentler at the south | `E` (eave, 7.2 m) 1.6 m outside the glass `G`; the zinc sweeps to `I` at 10–14 m, highest at the north |
| the lobby | nothing above 1.5 m outside the eave: the glass is at the ring line | `G`: panes every 1.6 m in dark mullions 0.15–6.5 m, a transom at 3.3, three pairs of doors, the canopy at 3.6 m 2.2 m out, LA CINÉMATHÈQUE FRANÇAISE on the glass at 5.1 m |

What the photographs decided: the curved tower's five rows of three square windows on the bow and one column of slots on its
south face; the tower's tall glazed slit by its south-west corner; the strict 3.3 m grid of seven rows on the street face and
six on the north-west end; the lane's few square windows and the set-back block's two rows; the promenade's tall glazed slots;
the wing's slot south of the tower.

## Checks

- `tools/model-shots.ts --entry="Cinémathèque française" --city=paris-centre --view=…`: the showcase's frame puts WEST at
  alpha π: `refs/cinematheque/model-front.png` (3.14), `model-sw.png` (−2.6, the owner's station), `model-street.png`
  (2.0, the Rue de Bercy corner), `model-top.png` (beta 0.2: compare with ign-ortho-ring.png).
- In the city: `CITY=paris-centre HEIGHT=5 PITCH=6 sh tools/shoot-landmark.sh 3709 -2616 275 1 0 …` → `model-city-west.png`
  (the lobby from the park); `HEIGHT=40 PITCH=28 … 255 1 0` → `model-city-air.png`. In the city a low flat-roofed pavilion
  (not this builder's) stands in front of the lobby and hides its lower half from the park; it is not in the photographs.
- 898 triangles; `tests/landmarks.test.ts`.


<!-- ======== MODEL-CITE-U.md ======== -->

# Cité Internationale Universitaire — bespoke builders

Owner, 2026-11-04: custom renderers for the campus houses, one Opus subagent per building, one at a time; the
campus gardens after. The campus is already a detail region (`tools/regions/paris-extra.ts`); widen its ring/margin
there if a building or garden falls outside.

## Brief for each building agent
- Read CLAUDE.md and the memories it points to (landmark-model-routes, osm-parts-from-local-pbf, photos-via-chrome,
  headless-model-checks, shoot-landmark-dist, pale-faces-go-stone, model-choice, vitest-dir-tests).
- Follow the existing pattern: `src/render/landmarks/paris/batch2/` (see `fondationSuisse`, `maisonBresil`) and the
  entries in `public/landmarks/paris/batch2.json`. Put new builders in `src/render/landmarks/paris/citeu/<slug>.ts`,
  registered with the others; entries go in `public/landmarks/paris/citeu.json` (create it, wire it like batch2.json).
- Footprint from OSM (way id, outline, levels, parts) via osmium on the local pbf; refs from Commons/Wikidata.
- Photos are required (owner): research the web for several views (Commons, Wikidata, the house's own site,
  CIUP pages). Styles vary wildly — modern organic, Bauhaus, neo-medieval/collegiate, national vernacular — so model
  from the photos, not the name. If no usable photo turns up, STOP and say so in the report; the owner will find one.
- Commons is often mislabelled here; ciup.fr house pages have good exterior photos.
- In-city shot: compute world x,z with src/city/geo.ts `Projection` (never by hand), e.g.
  `CITY=paris-centre sh tools/shoot-landmark.sh <x> <z> <bearing> <dist> <h>`; confirm the target is in frame.
- Entries with an `osm` id must NOT carry `lat`/`lon`/`size`: together they place the model at a point and skip the
  OSM outline and `front` (src/render/landmarks.ts `atPoint`). Insert the entry in the file's 2-space JSON format.
- Direct TS builder, tunable constants at the top, madeBy: "opus".
- Verify with tools/shoot-landmark.sh (CITY=paris-centre, tinyres to frame, lowres to judge). Run only the
  relevant vitest files with `--dir tests`, filtered to your builder (`-t <name>`); known failures in palaisAlma,
  bourbonCourts, operaBastille, louvrePalace, maisonLoo are not ours. Keep within the triangle cap (~25k).
- Don't commit. Report in under 150 words: files touched, what's modelled, what's left.

## Roster (order; ✓ when done)
Maison Internationale ✓ · Fondation des États-Unis ✓ · Collège Franco-Britannique ✓ · Fondation Deutsch de la Meurthe
(+ Émile et Louise) ✓ · Maison du Japon ✓ · Fondation Biermans-Lapôtre ✓ · Maison des Provinces de France ✓ · Collège
d'Espagne ✓ · Maison de l'Italie ✓ · Fondation Avicenne ✓ · Maison du Mexique ✓ · Fondation Danoise ✓ · Maison des Étudiants
Suédois ✓ · Maison de Norvège ✓ · Fondation Hellénique ✓ · Maison des étudiants canadiens ✓ · Maison de l'Inde (+ annexe) ✓ ·
Maison du Maroc ✓ · Maison du Portugal ✓ · Maison du Cambodge ✓ · Maison de la Corée ✓ · Maison de l'Île-de-France ✓ · Maison
d'Égypte ✓ · Fondation argentine ✓ · Maison Heinrich Heine ✓ · Maison du Liban ✓ · Maison des Arts et Métiers ✓ · Maison des
Industries Agricoles ✓ · Maison Internationale AgroParisTech ✓ · Fondation Victor Lyon ✓ · Pavillon Administratif ✓ · Pavillons
Pasteur ✓, Liard ✓, Appell ✓, Gréard ✓, Pierre et Marie Curie ✓ · Maison des étudiants arméniens ✓ · Maison de Tunisie (both) ✓ ·
Fondation de Monaco ✓ · Fondation suisse / Maison du Brésil (review existing builders only) ✓.

Then: the gardens (the Parc of the Cité, the Maison Internationale parterre and roundabout, sports fields) ✓ — tools/gardens/paris-batch2.ts `miForecourt`; soccer/rugby/handball markings via the Paris region's `courtSports` (src/render/sports.ts `field`).


<!-- ======== MODEL-DANISH.md ======== -->

# Église danoise / Frederikskirken (way/70187665, 17 rue Lord Byron)

- Lutheran (Danish church, 1955); OSM `denomination=protestant`. Flush on the street, front visible.
- Refs: Commons Frederikskirken (Paris) 02/03 in `refs/danish/` (01 is a plaque). Final shot: `refs/danish/final.png`.
- Builder `egliseDanoise` (protestant.ts), tunable `DK_*` constants. Cream render in pilaster grid, granite plinth, door bay at west end (oak door, laurel cross, small window), five tall leaded windows over sunk panels, low dark tile roof falling to the street. Front azimuth 27 (NNE).
- civic.json parisCivic entry for the same way removed.
- Risks: only the street wall is evidenced; roof pitch/ridge and rear are guessed; window count/pitch estimated from one oblique photo; tiny shot only shows the front from across the street (crowded by parked cars).


<!-- ======== MODEL-EGLISE-AMERICAINE.md ======== -->

# Église Américaine / American Church in Paris (2026-11-04, claude-sonnet-5-5)

OSM way/69049385 (building=chapel, the building itself, not a plot; ~1170 m2). Builder `egliseAmericaine` in
src/render/landmarks/paris/protestant.ts, entry in public/landmarks/paris/protestant.json; the generic parisCivic entry
was removed from civic.json. The footprint is registered through museums/enframe.ts (`registerRing`) from OSM nodes in
metres east/north of (2.3069 E, 48.8621 N), so rotation of the box does not matter. North is the quai d'Orsay.

Refs (Commons, geosearch 5 m): ext-01 (crocketed pointed portal), ext-02 (brick walls, pointed window, pierced parapet),
ext-03 (brick hall wing), tower-a / tower-b (stone belfry, corner pinnacles, green copper spire). Shots: model-quai-ne,
model-quai-nw (in-city, paris-centre, lowres). The courtyard site is hemmed in by flats, so only the quai side shows.

Modelled: brick-below/stone-above nave with buttresses, pinnacles and pointed windows; hipped slate roof; quai gable with
great window, portal and cross; chamfered apse end; tower at the west corner with belfry openings, corner buttresses and
pinnacles, octagonal green spire with cross. Not modelled: tracery, crockets, the pierced parapet, the brick hall wing
(not in this OSM way), dormers. Constants are AC_* at the top of the block; `ogive` and `gothicWindow` are exported helpers
for the next Protestant Gothic church.
Unverified: the tower's place (west corner of the quai front) is inferred from the ring's NW block and the shots, not from
a plan; the brick/stone split on the nave is from ext-02/03, which may show the hall wing.


<!-- ======== MODEL-ETOILE.md ======== -->

# Temple protestant de l'Étoile (way/84322974, wikidata Q15958175)

54 avenue de la Grande-Armée, Vaudremer 1874. Builder `templeEtoile` in src/render/landmarks/paris/protestant.ts; manifest entry in
public/landmarks/paris/protestant.json (the parisCivic entry in civic.json was removed). madeBy claude-sonnet-5-5.

- Refs: docs/landmarks/refs/etoile/a.jpg (portal), b.jpg (whole front), Commons "Temple Réformé Étoile - Paris XVII (FR75) - 2021-08-31 - 2/3". Geosearch found both at 25 m; the front is on the street, visible.
- The front is Gothic-revival, not Romanesque: pointed portal under a gablet, side doors under hoods, two roundels, stepped blind-arcade aisles, nave gable with tall pointed window, rose and cross.
- Frame: u along the avenue edge of the OSM ring (vertices 13 to 14, 19.6 m), v into the lot; registered with museums/enframe.ts. Everything on the front is photo pixels of b.jpg times ET_SX / ET_SY (constants at the top of the builder).
- Not modelled: the rear halls are one flat 9 m prism on the OSM plan; no side-wall windows (party walls); the nave roof is plain slate; carved foliage and the portal's angel brackets are omitted. Height scale is a guess (b.jpg is stretched upward): apex about 26 m.
- Shots: refs/etoile/shot-final.png, shot-street.png (CITY=paris-centre, in-city; bearing 205 puts the camera south-south-west of the front).


<!-- ======== MODEL-EVOLUTION.md ======== -->

# Grande Galerie de l'Évolution and the Manufacture des Gobelins

Made by claude-sonnet-5-5, 2026-12-07. Entries in `public/landmarks/paris/audit.json`.

| Entry | OSM | Builder | Lidar (MNS - MNT) | Front |
|---|---|---|---|---|
| Grande Galerie de l'Évolution | way/83913793 | `grandeGalerieEvolution` (audit/evolution.ts) | eaves ~21 m, mansard top 27-28, glass ridge ~31, domes ~29 | 70 (garden allée, ENE) |
| Galerie des Gobelins (Formigé front, 1914) | way/78407170 | `galerieGobelins` (audit/gobelins.ts) | eaves ~15, ridge 17-19, dome ~24 | 65 (avenue des Gobelins) |
| Manufacture des Gobelins ateliers | relation/2154052 | generic `restyle: classical` | 9-13 m ranges, 6-8 m infill | - |

The generic `restyle: classical` entry for the Grande Galerie was removed from museums.json (audit.json wins the way anyway).

Evolution: the OSM outline is a tapered 91 m x 56-75 m quadrilateral, used as is. Cream stone, rusticated ground storey, tall
arched first-floor windows between pilasters, cornice, grey mansard (two bands), domed end pavilions with great arched windows
and steps, a pedimented centre with a medallion, a glass-and-iron nave roof. Photos: Commons "Grande galerie de l'évolution
Façade" and "... and Jardin des Plantes de Paris, 16 June 2015".

Gobelins: Commons "Manufactura de Gobelins, París, Francia, 2026-04-05, DD 95" (front view). Stone ground storey with arched
windows, red-brick first floor between stone pilasters with medallions, central avant-corps with a great arched window, attic and
a shallow blue-grey dome. The OSM outline of the way is a staggered parallelogram, so the builder draws a rectangle in its box.
The workshop ranges round the courts (unnamed multipolygon, 117 x 117 m) are generic: not photographed building by building.

Guessed: bay pitch, pavilion widths, window shapes, the garden-side decoration, the glass roof's extent. Not drawn: the
sculpture (the medallions are discs), the courtyards' interior fronts, the Bièvre-side workshops.


<!-- ======== MODEL-FOYER-DE-LAME.md ======== -->

# Temple protestant du Foyer de l'Âme (way/63648393)

7bis rue du Pasteur-Wagner, Paris 11e. OSM: denomination=protestant, amenity=place_of_worship, heritage MH 2022.
Builder `templeFoyerAme` at the end of `src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json`;
the generic parisCivic entry removed from `civic.json`.

Refs (docs/landmarks/refs/foyer-de-lame/): ext1.jpg (portal and archivolt, Commons P1150057 rwk), verriere.jpg (interior, glass roof),
st2.jpg / st3.jpg (street), front5.png (model shot), top1.png (top view: front on the street, flip checked).

Modelled: buff brick front flush on the street, stone ground storey, pilasters, oak-door portal with bracketed hood, half-round archivolt
over three windows, flank windows, cornice, ridged glass roof. Plan passed in its own metres (front edge A-B, 17.9 x 27 m).
Uncertain: the portal's position along the front (placed at u=4.4 from the entrance node), upper-floor window layout, true height (12.2 m).


<!-- ======== MODEL-GRAND-HOTEL.md ======== -->

# Le Grand Hôtel and the Café de la Paix (audit, 2026-12-07)

Builder `grandHotel` in src/render/landmarks/paris/audit/grand-hotel.ts; entry in public/landmarks/paris/audit.json (OSM relation/1085372).

- Plan: the OSM outer ring and its four courts, metres east/north of 48.8708 N 2.33071 E (plan frame, rotateDeg 0, as hotelSoubise).
- Heights: IGN lidar MNS (tools/ign-mns.ts, radius 75; grid in refs/grand-hotel/lidar-grid.txt): cornice 23-24 m, mansard deck 27-28 m all
  round, courts open, no corner pavilion higher than the rest (so none is drawn taller).
- Photos (Commons): "Grand Hôtel & Café de la Paix 1", "Paris 75009 Place de l'Opéra no 005 Café de la Paix".
- Drawn: glazed ground floor, arched entresol, balconies at 8.9 and 20 m with gold name panels on the café/Place fronts, three storeys of
  windows between pilasters, attic, zinc mansard (roofs.ts buildRoofAroundCourts), the glass dome over the court (claims way/607300506, a D at 9-15 m, lidar 8-20) with a dormer per bay and chimneys, green café awnings and
  a glass terrace screen on faces east of x 38 that do not face north.
- Guessed: bay width (4.1 m), dormer form, the café's reach along the boulevard, plain court walls.


<!-- ======== MODEL-HOTEL-BEHAGUE.md ======== -->

# Hôtel de Béhague (Hôtel de Béarn, Romanian embassy; 123 rue Saint-Dominique, 7e)

Builder `src/render/landmarks/paris/hotel-behague.ts` (`hotelBehague`), test `tests/hotel-behague.test.ts`, entry "Hôtel de Béhague" in
`public/landmarks/paris.json` (`madeBy` claude-sonnet-5-5), registered in `procedural.ts`. Claims `way/69859760` (a single way, no parts); the generic
`hotel` entry in `paris/civic.json` was removed by hand. About 5.5k triangles.

## Sources
- OSM way/69859760 (86 nodes; 60 x 100 m, an irregular quad whose long south tip is party wall with neighbours). Rue Saint-Dominique runs 25 deg
  north of east about 6 m from its north tip; the builder draws in the street's frame (u along, v toward the street) and turns it by `into`.
- IGN MNS (tools/ign-mns.ts at 48.85818 N, 2.30308 E, radius 65): garden-side logis ridge 23-24 m (mansard eaves ~19), street pavilion 21-24 m,
  east wing ridge 19 m, links 13 m, west arms 17-18 m.
- Commons: "Paris - Hôtel de Béarn - 123 rue Saint-Dominique - 001" and "Hôtel de Béarn.jpg": from the street only a low curved rusticated stone screen
  with two arched carriage gates (wood leaves), a heavy cornice, urns, and above it the pavilion's attic, pediment and slate mansard.

## Model
Screen (SCREEN_*, GATE_*, URNS), seven masses (MASSES: eaves, mansard break and top, window storeys), pavilion pediment (PED_RISE). All constants are exported.
Street-level check: `CITY=paris-centre SHOTS_LOWRES=1 sh tools/shoot-landmark.sh -2129.8 -216.8 335 1.4 2.4 out.png` reads like the street photograph.

## Remaining flaws
- The garden side and the court's interior were not photographed: window rhythms, the logis' roof form (the lidar shows a round-ish 24 m crown) and the
  east wing are lidar-massing guesses; no Destailleur garden-front ornament.
- Screen length and curvature are inferred from one photograph; the footprint's south sliver and west arms are approximate.
- Dormers are plain boxes; no sculpture on the pediment or gates.


<!-- ======== MODEL-HOTEL-BRIENNE.md ======== -->

# Hôtel de Brienne (14-16 rue Saint-Dominique, OSM way/65090118)

Builder `src/render/landmarks/paris/hotel-brienne.ts` (`hotelBrienne`), test `tests/hotel-brienne.test.ts`, entry in `public/landmarks/paris.json`
(madeBy claude-sonnet-5-5). The parisCivic entry for way/65090118 was removed from `public/landmarks/paris/civic.json` by hand.

Sources: Commons "Hôtel Brienne - Paris VII - 2024-08-07 - 1/2" (street front, gate at no. 16), "Brienne facade 1", "Jielbeaumadier ... 2008" (court front),
IGN LiDAR HD MNS (tools/ign-mns.ts at 48.8598 N, 2.3192 E, radius 75). The OSM way is the whole Ministry complex (about 116 x 87 m, jagged cadastre
outline); only the stone hôtel is modelled, in the street's frame (x along rue Saint-Dominique, bearing -28.2 deg, z inward NNE).

Lidar read: Duret block 13-14 m (u -58..-36), low street wing 8-10 m, west court wing 10 m, east wing 14 m, main block 15-18 m, open court about 41 x 18 m.
Drawn: Duret front with the great relieving-arch gate and dormers; street wing with the court carriage gate; court front of the main block (nine bays,
arched ground openings, balconied first floor, three-bay pedimented avant-corps); garden front; plain wing faces. Tunables are the exported constants.

Shots: refs/hotel-brienne/street-lowres.png (street front from rue Saint-Dominique, CITY=paris-centre), top-lowres.png.
Flaws: street-wing east end and the Ministry wings east of u=34 are not drawn (they vanish with the generic building); window sashes are flat;
no sculpture; garden front is a copy of the court front; the east Mailly/Duret pavilion gable in the photo is not modelled.

## Ministry massing (added)
The claim on the whole way would otherwise leave a hole, so the rest of the outline (mostly west and north-west of the hôtel in the street frame) is filled
with `FILL`: 43 limestone boxes at lidar heights, a zinc roof slab and plain window rows on faces that look onto open ground (about +1.8k triangles,
9.6k total). Hand-written boxes, not the facade() kit. top-lowres.png shows no gap. Flaw: heights are 3 m-cell medians, so tree-covered cells are rough.


<!-- ======== MODEL-HOTEL-CASTRIES.md ======== -->

# Hôtel de Castries, 72 rue de Varenne, 7e

Builder `src/render/landmarks/paris/hotel-castries.ts` (`hotelCastries`), test `tests/hotel-castries.test.ts`, entry "Hôtel de Castries" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.85525 N 2.31925 E = city x -933.5, z -584.2), registered in `procedural.ts`. Claims `relation/1076763` (name Hôtel de Castries, MH PA00088703,
wikidata Q3145789; outer way/68556439, inner way/68556428 = the cour). Its generic `hotel` entry was removed by hand from `paris/civic.json`; no other entry claimed it. About 6.4k triangles.

## Sources
- OSM (osmium on the Île-de-France pbf): a 36-node outer ring (x -32..38, z -22..29) with the cour as inner ring; entrance node (-16.3,-2.7) on the street edge (SW).
- Commons: "72 rue de Varenne hôtel de Castries", "P1170502 / P1170467 ... rue de Varenne n72" (street wall, balustrades, banded pavilion, plum door, plaque, small oculus pediment),
  "Hôtel de Castries, Façade" / "01" (cour front: arched ground windows, balconied tall windows, three-bay pedimented avant-corps, mansard dormers), the garden front (nine bays, pediment, pond).
- IGN MNS (tools/ign-mns.ts, radius 55): mansards 17-19 m, annexes 17 m and 12-13 m; the 21-23 m peak N of the garden front is a tree.

## Model
Six parts tile the ring minus the cour: street wing (two halves round a 4.8 m carriage passage behind the gate), west wing, east wing, main corps de logis, two flat annexes.
Constants exported (`*_EAVE/*_TOP`, plan polygons, `GATE_*`, `PAV_*`, `WALL_*`). Shots (`CITY=paris-centre`, add `weather=overcast` as extra): `refs/hotel-castries/street-lowres.png`
(`-949.8 -586.9 188 1.1 4.0`), `top-low.png` (`HEIGHT=70 PITCH=89 ... -933 -580 0 1 0`).

## Remaining flaws
- Cour front is only 3 bays (10 m cour); the photographed front looks wider. Plan parts are partition guesses from one outline.
- Roadworks barriers and a black tarp in the street obscure the wall in frontal shots.
- Window rows are generic; no scrolled keystones; annexes plain; garden pond/lawn not modelled.


<!-- ======== MODEL-HOTEL-COLBERT-TORCY.md ======== -->

# Hôtel Colbert de Torcy (Hôtel Tubeuf), 16 rue Vivienne, 2e

Builder `src/render/landmarks/paris/hotel-colbert-torcy.ts` (`hotelColbertTorcy`), test `tests/hotel-colbert-torcy.test.ts`, entry "Hôtel Colbert de Torcy" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.867846 N 2.33994 E), registered in `procedural.ts`. Claims `relation/546795` (MH PA00086038, wikidata Q3145457); its generic `hotel` entry was
removed by hand from `paris/civic.json`. About 2.8k triangles. Pierre Le Muet, 1640, for Jacques Tubeuf; classed 1984.

## Sources
- OSM relation/546795: outer way 36.6 m along rue Vivienne x 52.3 m back, turned 19.9 deg east of north, two inner rings (court and garden). Frame in the builder: x along the street from its
  north end, z inward; `TURN` -109.9 deg, `ORIGIN` the north end of the front.
- IGN MNS (tools/ign-mns.ts, radius 40, resampled to the lot's frame): street wing 14 m; pavilions and court wings 15-16 m; the main block on the garden 19-20 m (7.5 m deep); a 15 x 20 m open court;
  the old garden under a 6-10 m glazed hall flanked by 18 m wings.
- Commons: "Hôtel Colbert de Torcy 16 rue Vivienne - Northern/Southern Part of the Western facade" (street front: rusticated quoins, smooth panels, rusticated arched gate with blue leaves, string
  course, slate mansard, arched windows in the pavilions); Jean Marot's elevations of the entrance, the court and the garden (bay rhythm: five upper windows with the gate on the axis,
  arcaded ground storey and colossal pilasters on the court, ten garden bays with a central fronton). Copies in `refs/hotel-colbert-torcy/`.

## Model
Constants exported (FRONT_*, PAV_*, EAVE, STRING, GATE_*, LOGIS_*, HALL_*). Shots: `refs/hotel-colbert-torcy/street-lowres.png` (CITY=paris-centre, `sh tools/shoot-landmark.sh 558 829 290 0.78 3.0`),
`top-low.png` (`HEIGHT=55 PITCH=89 ... 581 818 180 1 0`: no generic building shows under it), showcase front `model-shots --model=hotelColbertTorcy --view=front:2.8,1.45,34,-23.6,6,11.5`.

## Remaining flaws
- Street camera is limited to the gate bay: rue Vivienne is under 9 m wide, so the whole 36 m front cannot be framed from the kerb.
- Court and garden elevations follow Marot's 17th-century engraving; no modern photograph of the court was found; the stairs and the pediment of the court are not modelled.
- Heights of storeys read from perspective photographs (string course 6.1 m, eave 9.8 m); lidar gives only roofs. The hall's glass is a flat colour; chimneys are schematic.
- The glazed hall and the neighbours' party walls are plain; no window rows on the side walls.


<!-- ======== MODEL-HOTEL-GAILLARD.md ======== -->

# Hôtel Gaillard (Citéco, Place du Général-Catroux, 17e)

Builder `src/render/landmarks/paris/hotel-gaillard.ts` (`hotelGaillard`), test `tests/hotel-gaillard.test.ts`, entry "Hôtel Gaillard" in
`public/landmarks/paris.json` (`madeBy` claude-sonnet-5-5), registered in `procedural.ts`. Claims `relation/1261334` (one multipolygon, no parts);
the generic `hotel` entry in `paris/civic.json` was removed by hand. About 9.8k triangles.

## Sources
- OSM relation/1261334 via osmium on the local pbf: a 70 m diamond, four extreme corners used as the plan (CORNERS, counter-clockwise).
- IGN MNS (tools/ign-mns.ts at 48.8818 N, 2.3105 E, radius 50): wing ridges 17-20 m, pavilion peaks 24 / 21 / 23 / 23 / 21 m, the court roofed ~13 m.
  (A first run came back with a different place's tiles; re-run with a fresh --out and check the ortho shows the pyramid-roofed pavilion.)
- Commons photographs (P1060415 and "Place du Général Catroux 2016"): red and dark-brick diaper panels, stone dressings, mullioned windows,
  openwork balustrade at the eaves, stone-gabled dormers with pinnacles, steep slate roofs with iron cresting, pyramid-roofed pavilions.

## Model
Ring of four wings (WING 13.5 m) round a glazed court; ridge ring at half depth; EAVES 12.4, RIDGE 18.8; six pavilions in TOWERS.
All numbers are exported constants at the head of the file.

## Remaining flaws
- Footprint is a four-corner quad: the OSM outline's small jogs and the real plan's wings (not a regular ring) are not followed.
- Pavilion positions and wing ridge heights are lidar-approximate; real ridges vary wing to wing, and the stair tower's form is guessed.
- Diaper lozenges are coarse, one dormer pattern everywhere, no sculpture, no real door/portal; court is a flat glass roof.
- Checked only at tinyres/lowres from above and oblique; no street-level comparison at lowres against the photograph.


<!-- ======== MODEL-HOTEL-GUNSBURG.md ======== -->

# Hôtel de Günzburg / Günsburg (7 rue de Tilsitt, 17e; Hittorff plans 1853, Rohault de Fleury 1868; Second Empire)

Builder `src/render/landmarks/paris/hotel-gunsburg.ts` (`hotelGunsburg`), test `tests/hotel-gunsburg.test.ts`, entry "Hôtel de Günsburg" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.87505 N 2.2955 E), registered in `procedural.ts`. Claims `way/84323015` (MH PA00086723, wikidata Q3145857); its generic `hotel`
entry was removed by hand from `paris/civic.json`. About 4.6k triangles.

## Sources
- OSM way/84323015: a 139-node cadastre ring (x -34..19, y -13..19 m about the origin) that does not cover the roofs the lidar and the orthophoto show; the notch in it is not real. The plan is
  therefore a rectilinear reading in the street's frame (rue de Tilsitt runs 21 deg south of east: `TURN` -21, `ANCHOR` [8, 12.5]), not the ring.
- IGN MNS (tools/ign-mns.ts, radius 50): main roofs 17-20 m, pavilion tops 20-23 m, an octagonal glazed lantern ~21 m near (-6, -3) m.
- Commons: "Paris 17 - Hôtel de Gunsburg 7 rue de Tilsitt -373" (street front), "-372" (the entry in detail: arched entry with a glazed rotunda, trophies, reclining figures, balcony with
  caryatids, pediment, teal-bronze lamp-bearers), "Hôtel de Gunsburg, 14 February 2012" (garden front from the Arc: 13 bays, conservatory, zinc mansard).

## Model
Street frame: u along the street, v out. Constants exported: U0/U1, FRONT_V, PAV_*, GROUND_TOP, FIRST_TOP, EAVE, MANSARD_*, PAV_TOP, ENTRY_*, GATE_W, COURT_ROOF, LANTERN*, RAIL_*.
Street check (CITY=paris-centre lowres): `sh tools/shoot-landmark.sh -2666.5 1637 21 1.9 1.5 <out>`; saved as `docs/landmarks/refs/hotel-gunsburg/street-lowres.png`.
Neighbours crowd the camera: bearing 21 gives a clear oblique, bearing 8 or 355 puts the camera against a neighbouring block.

## Remaining flaws
- Position/rotation on the lot is from lidar and the rue de Tilsitt line, not a registered fit; the front wall v (`FRONT_V`) may be several metres off, and the true pavilion depth is unknown.
- Pavilion oriels, carved reliefs, caryatids and the rotunda are flat blocks and colour; no wide street shot clear of neighbours was obtained, so proportions are judged only from an oblique lowres.
- The wing, court and garden-front plan behind the street front is inferred; the court is filled flat.


<!-- ======== MODEL-HOTEL-LANDOLFO-CARCANO.md ======== -->

# Hôtel Landolfo-Carcano, 1 rue de Tilsitt, 8e

Builder `src/render/landmarks/paris/hotel-landolfo-carcano.ts` (`hotelLandolfoCarcano`), test `tests/hotel-landolfo-carcano.test.ts`, entry "Hôtel Landolfo-Carcano" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.8736 N 2.29706 E = city x -2558.9, z 1458.3), registered in `procedural.ts`. Claims `way/108200345` (MH PA00088826, wikidata Q108866707, Hittorff's
"hôtels des Maréchaux", built 1867 by Rohault de Fleury, now the Qatari embassy). Its generic `hotel` entry was removed by hand from `paris/civic.json`; no other entry claimed it. About 5k triangles.

## Sources
- OSM (osmium on the Île-de-France pbf): a 36-node outline (x -14..12, z -16..17): the oriel on the cour front, the open cour between two wings, the chamfered west corner.
- Commons (`refs/hotel-landolfo-carcano/ref-*.jpg`): "Hôtel Landolfo-Carcano - 1 rue de Tilsitt à Paris" (cour front), "Paris rue de tilsitt no1.2" (Tilsitt pavilion), "from the Arc de Triomphe" (west and south faces).
- IGN MNS (tools/ign-mns.ts, radius 40): main mansard 23-24 m, wings 19-20 m; the flat 13 m patches in the cour and trees round it are noise, ignored.

## Model
One counter-clockwise outline carries the walls (arched ground storey with joints, string courses at 5.2/9.6/13.4 m, cornice with modillions at 16.8 m, windows with balconies, pedimented dormers);
three overlapping mansard blocks carry the roofs (main block with a shallow deck to 22.8 m, the wings carried into it and ending at 20.2 m). The rounded oriel (corbelled base, glazed, balustraded top),
the black railing and gate on rue de Tilsitt with the paved cour behind, quoins on the Tilsitt pavilion, a stone balcony on the west face, five brick chimneys. Tunables are the exported constants.
Shots (`CITY=paris-centre`): `refs/hotel-landolfo-carcano/street-lowres.png` (`-2556.9 1462 85 2.8 2.9`), `top-med.png` (`HEIGHT=42 PITCH=89 ... -2553 1460 0 1 0`, no gap, no double-draw).

## Remaining flaws
- The oriel is polygonal and boxier than the photographed round bay; no swags or scrolled keystones.
- The photographed Tilsitt pavilion's blank panels and niches are only quoins and windows; the ground floor under the oriel has no porch.
- Roofs from three overlapping blocks: dormer heights are approximate where wing and main slopes meet; the west balcony and flag are guesses from one photo.
- Street-side lawn beyond the railing is the city ground, not modelled.


<!-- ======== MODEL-HOTEL-MERCY-ARGENTEAU.md ======== -->

# Hôtel de Mercy-Argenteau (16 bis bd Montmartre, 9e)

Builder: src/render/landmarks/paris/hotel-mercy-argenteau.ts (`hotelMercyArgenteau`), test tests/hotel-mercy-argenteau.test.ts, entry in public/landmarks/paris.json (madeBy claude-sonnet-5-5). Claims **way/69220658** only (460 triangles).

## Findings
- way/69220486 (the old generic `hotel` entry, now deleted from civic.json) is the **Passage Jouffroy strip** (addr:street=Passage Jouffroy, layer 1, 65 x 135 m), not the hôtel; it is left to the ordinary city.
- The hôtel's front (Commons "Hotel de Mercy-Argenteau.jpg"; fr.wikipedia: eleven bays, three-bay avant-corps, raised three storeys 1827-29) lies at x -27..+8 east of that strip: lidar shows 22-26 m right at the pavement there, versus a 13 m shoulder on the passage's own front.
- OSM way/69220658 holds only the west 15 m of the front (five bays); the east bays sit in way/69220286 (7 levels, x -12..26, not claimed). The model ends at 69220658's edge.
- The photograph shows no giant Ionic pilaster order: a rusticated shop floor, tall first floor behind an iron balcony, railed upper floors, modillion cornice, zinc mansard with dormers. Modelled as photographed.
- Lidar (IGN MNS, heights over the grid's median ground): front 22-24 m, rear of lot 7-20 m. Rear walls are held at BACK_EAVE 19 / BACK_TOP 23, a simplification.

## Tunables
RING (footprint), BAYS, GROUND, STOREYS, SLOPE_IN, BACK_EAVE/TOP, WIN_W, BALCONY, colours.

## Checks
refs/hotel-mercy-argenteau/street-lowres.png (boulevard front, CITY=paris-centre, bearing 194), top-lowres.png (no gap against neighbours; the cap reads white from above).

## Flaws
Only five of eleven bays (no avant-corps); court and salle des fêtes not modelled; the east bays are generic apartments; zinc looks very pale from above.


<!-- ======== MODEL-HOTEL-MIRAMION.md ======== -->

# Hôtel de Miramion (47 quai de la Tournelle, 5e) — relation/568776

Builder: src/render/landmarks/paris/hotel-miramion.ts (`hotelMiramion`), entry in public/landmarks/paris.json, test tests/hotel-miramion.test.ts. Its generic `hotel` entry was removed from public/landmarks/paris/civic.json by hand.

## Evidence
- Commons: "Musée de l'Assistance Publique" (quai front: cream stone, 2 storeys, hipped slate roof, 2 pedimented dormers, portal with pilasters/entablature/lettered plaque, arched blue leaf, small window over it, barred ground windows); "Hôtel de Miramion - Cour intérieure" (main house: rusticated ground storey with mask keystones, tall windows, cornice, steep slate roof alternating pedimented dormers and oeils-de-boeuf); "- Jardin des plantes médicinales".
- OSM: outer way 55892737 (~57 m quai edge, quai runs 23.4 deg south of east), inner 55892736 (court). The ring sits several metres off the IGN ortho, so the builder is placed on the lidar.
- IGN MNS (tools/ign-mns.ts at 48.850576, 2.35190, r55): quai range roof 16-17 m, east pavilion ~19, main house 20-24, west wing 17-21, east wing flat ~13 (relative to median ground, which overstates; ridges were cut to 12.8 / 15.8 / 22 after the street shot).

## Frame
x along the quai, +z out to the quai, quai front at z=0; `into` turns it -23.4 deg, origin (E,N) = (-18.3, 28.9) m from the entry lat/lon.

## Tunables
Top of the file: EAVE/RIDGE, BAY, GATE_U/GATE_W/GATE_H, PORTAL_H, EAST_*, WEST_W/WING_*, MAIN_*, EASTWING_*, colours.

## Street check
docs/landmarks/refs/hotel-miramion/street-lowres.png (CITY=paris-centre, `shoot-landmark.sh 1458.5 -1076.2 23.4 1.5 0.8`).

## Flaws
Court depth and the main house's position are lidar-read, not surveyed; the east pavilion and wings are guesses from roof heights; no garden front detail, no trees; windows lack depth; the 13 m plateaus in the court may be trees, not roofs.


<!-- ======== MODEL-HOTEL-POTOCKI.md ======== -->

# Hôtel Potocki (27 avenue de Friedland, 8e; Paris Île-de-France Chamber of Commerce)

Builder `src/render/landmarks/paris/hotel-potocki.ts` (`hotelPotocki`), test `tests/hotel-potocki.test.ts`, entry "Hôtel Potocki" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.87397 N 2.30155 E), registered in `procedural.ts`. Claims `relation/1104615`; its generic `hotel` entry was removed by hand from
`paris/civic.json`. About 6k triangles. Jules Reboul, 1878-84, Louis XIV revival.

## Sources
- OSM relation/1104615: one irregular multipolygon about 100 x 60 m (building=apartments, levels 4, MH inscribed 1991). Its north edge runs parallel to the avenue (11 deg north of east)
  about 21 m south of the avenue's carriageway line; the lidar shows the pavilion standing forward of that edge, so the builder puts the wings' front wall at v = 27 and the pavilion 3.6 m proud.
- IGN MNS (tools/ign-mns.ts, radius 70; a rotated grid print in the session scratchpad): wing roofs 16-19 m, pavilion crown ~23 m, a flat 13 m roof over the inner court, a glazed
  octagonal lantern ~23 m behind it, side wings running ~50 m back. Trees along the avenue and neighbours crowd the grid, so the plan behind the front is approximate.
- Commons (read at 900 px): "Hôtel Potocki - Paris VIII (FR75) - 2024-11-16 - 1..5", "CCI Paris", "CCI Paris Île-de-France - avenue Friedland", "Paris - Avenue de Friedland Handelskammer":
  iron railing with gilt flames and scroll piers; rusticated podium; tall arched door with the Paris ship arms; groups of three Corinthian columns either side; second order of paired
  columns round a great grilled window with balcony; broken entablature, pediment, dome roof; wings with arched ground windows, balconied upper windows, balustrade, low mansard.

## Model
Frame: u along the avenue, v toward it, `TURN` 11 deg, `AXIS_U` -3 (pavilion axis). Constants exported: FRONT_V, BLOCK_HALF, EAVE, MANSARD_*, PAV_*, DOOR_*, COL_R, DOME_TOP, LANTERN*, RAIL_*.
Street check (CITY=paris-centre lowres): `sh tools/shoot-landmark.sh -2238.7 1528.9 349 1.9 1.7 <out>`; saved as `docs/landmarks/refs/hotel-potocki/street-lowres.png`.

## Remaining flaws
- Plan behind the front (side-wing depth, court roof, lantern position) is read from a tree-cluttered lidar grid; the OSM ring's odd stem east of the front is not modelled.
- Medallions, carved tympanum, door ironwork and capitals are flat colour blocks; the dome roof is a stepped zinc box, not the curved dome of the photographs.
- The side walls have plain window rows; no rear/garden façade was photographed.


<!-- ======== MODEL-HOTEL-ROHAN.md ======== -->

# Hôtel de Rohan (Rohan-Strasbourg), 87 rue Vieille-du-Temple, 3e

Builder `src/render/landmarks/paris/hotel-rohan.ts` (`hotelRohan`), test `tests/hotel-rohan.test.ts`, entry "Hôtel de Rohan" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.8596 N 2.3598 E = city x 2036, z -100), registered in `procedural.ts`. Claims `way/251136638` (MH PA00086155, wikidata Q1125932,
Delamair 1705-08); its generic `hotel` entry was removed by hand from `paris/civic.json`. About 5.8k triangles. No other manifest entry claims the way
(Soubise's court is on relation/3371164, a different building).

## Sources
- OSM way/251136638 (osmium on the Île-de-France pbf): one 172-node ring, 1 685 m2, a horseshoe round the open Cour de Rohan with a 6 m passage to the stable court on its NE;
  entrance node (-7.65, -28.1) on the street front; the Ruelle de la Roche runs as a slit between the corps de logis and a lower wing. The ring is the whole hôtel, so the five parts
  (BLOCK, SWING, STREET, STRIP, NEWING) cover it (test: <8 % of 1 684 outline cells uncovered; top-down `refs/hotel-rohan/top-low.png`, no generic building shows, no gap).
- Commons: "Hôtel Rohan - Paris III (FR75) - 2024-06-05 - 1 / 2" (the gate: round-headed leaves in a stone ring with keystone console, entablature at 7.3 m, pediment with oculus
  to 8.8 m, a barred ground window and an upper window each side); "Hôtel de Rohan 2017" (garden front: 13 bays, three storeys, 3-bay avant-corps of four columns and a pediment,
  arched French windows below, oval dormers); "Hôtel de Rohan Paris 3e 001"; Le Lorrain's relief (a rectangular panel over a round-headed stable door).
- IGN MNS (tools/ign-mns.ts, radius 70): corps de logis ridge 17-18 m, wings 13-16 m. The court reads 13-24 m in the lidar (a hall since removed; the 2024 orthophoto shows a building
  site): ignored.

## Model
Constants exported (heights `*_EAVE/*_TOP`, plan polygons, `GATE_*`, `GARDEN_*`, `RELIEF_*`). Shots: `refs/hotel-rohan/street-lowres.png`
(`CITY=paris-centre SHOTS_LOWRES=1 sh tools/shoot-landmark.sh 2028.3 -128.3 135 1.0 3.2`), `top-low.png` (`HEIGHT=75 PITCH=89 ... 2026 -95 0 1 0`).

## Remaining flaws
- The relief and stable door sit on the stable wing's court face (NEWING edge 1) on Wikipedia's word that the stable court is north; the true door may be on the neighbouring OSM building.
- Parts are convex-ish polygons from a simplified ring (curls at the passage and the slit's jagged wall are dropped); the court's curved SE end is straight.
- Gate leaves read orange under the game's lighting (photo: weathered brown-pink); stone is flat-coloured with only courses on the street front.
- Court and wing elevations are generic window rows (no Marot-style survey); the avant-corps columns are plain, no sculpture on the garden pediment.


<!-- ======== MODEL-HOTEL-ROQUELAURE.md ======== -->

# Hôtel de Roquelaure (246 boulevard Saint-Germain, 7e; Ministry of Ecology)

Builder `src/render/landmarks/paris/hotel-roquelaure.ts` (`hotelRoquelaure`), test `tests/hotel-roquelaure.test.ts`, entry "Hôtel de Roquelaure" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.857378 N 2.324835 E = the OSM outline's centre), registered in `procedural.ts`. Claims `way/63564122`; its generic `hotel` entry was removed by hand from
`paris/civic.json`. About 1.6k triangles. Lassurance (Jean Cailleteau) 1722-24, later Leroux.

## Sources
- OSM way/63564122 (osmium on the Île-de-France pbf): one 79-node outline for the whole parcel, garden included, ~87 x 79 m; its south-west edge (the boulevard front) runs along the
  boulevard, which here runs north-west to south-east (bearing about 133 deg). No building:part children.
- IGN MNS (tools/ign-mns.ts, 70 m radius): the neighbours and plane trees crowd the grid and it did not separate the hôtel cleanly from them (the printed `--ring` and the rotated grid
  disagreed on the frame), so heights come from the photographs: screen ~5.4 m, porch ~9.6 m, wings ~8 m, corps de logis eave ~10.6 m, hip top ~14 m. The plan is the outline's.
- Commons, Atget plates "Hôtel de Roquelaure": the court front (nine bays, pedimented three-bay centre, rusticated ground floor, tall balconied first floor, balustrade over the cornice, round-ended
  court, wings of tall arched openings) and the porch (quoined, arched carriage passage with a half-moon window and mask keystone over it, pediment, arched windows each side).

## Frame
Drawn in the boulevard's frame (u along, v toward it), `TURN` 132.7 deg because north is +z in the plan (u runs north-west). The screen is at v = 23.5, the court between the wings, the corps
de logis across its end, the lawn behind. Tunables at the top of the file.

## Checks
`refs/hotel-roquelaure/street-lowres.png` (CITY=paris-centre, tools/look-at.ts --from, 350x200, life off) and `oblique-lowres.png` (trees off). Both read as the Atget porch: screen with blind
arches, pedimented porch over a dark arched passage, wings and the hip of the corps de logis behind.

## Remaining flaws
- Plan and heights unmeasured (lidar unusable here); the court's rounded end and the wings' exact lengths are guesses; the neighbouring Haussmann block overlaps the east end in the street view.
- No garden trees or parterre; the lawn is a flat quad. Ironwork is flat strips; the porch pediment's roof is a simple ridge.


<!-- ======== MODEL-HOTEL-SAINT-FLORENTIN.md ======== -->

# Hôtel de Saint-Florentin (Talleyrand; US consulate; 2 rue Saint-Florentin, 1er)

Builder `src/render/landmarks/paris/hotel-saint-florentin.ts` (`hotelSaintFlorentin`), test `tests/hotel-saint-florentin.test.ts`, entry in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5), registered in `procedural.ts`. Claims `way/54177935` (a 36-node area, no parts); the generic `hotel` entry was removed by hand from
`paris/civic.json`. About 4.2k triangles.

## Sources
- OSM (local pbf): a C-shape in an orthogonal frame (south front 38.8 m on Rivoli/Concorde, wings 16.6 m deep, court 24 x 17.5 m open west to Rue Saint-Florentin,
  east block to Rue de Mondovi, north side z = 56). Builder frame: x east along the south front, z north along the rue, origin the SW corner
  (48.8665724 N, 2.3236766 E), turned -26.08 deg by `into`. Paris-centre plan position of the origin about (-609.6, 671.4).
- IGN MNS (tools/ign-mns.ts, centre 48.86669 N 2.32401 E): cornice 18-19 m, zinc roof 20-22 m behind the balustrade, lower annex on the east (8-14 m), chimneys to ~23 m.
- Commons: "Hôtel de Saint-Florentin (34890590695)" (south front: ten bays, basement lights, railing windows, console frieze, balustraded balcony band, pedimented
  nobile in the middle three bays, attic, cornice, balustrade, brick chimneys) and "P1030437 ... rue Saint-Florentin n°2" (Doric free-column screen, arched green gate).
- Fits Gabriel's palaces (gabriel-palaces.ts): ground storey/balcony band at 7.0-8.0 m vs their 7.1 m, cornice 18.0 vs their 18.4 m, same stone family (#cbbb98 vs #c7b9a0).
  No Rivoli arcades on this side (the photograph shows none).

## Model
`MASSES`, `H` (storey lines), `BAY_PITCH`, `PED_RISE`, `SCREEN_*`, `GATE`, colours: all exported. `elevation()` draws one face from a `Style`.
Street shots (CITY=paris-centre lowres): Concorde front `-588.7 670.1 206 3.6 1.0`; screen from the street `-598.9 694.5 262 1.0 1.2`.

## Remaining flaws
- Flank, court and north faces share the front's storey rows with guessed bay counts; no photograph of the court's far wall or the east face. The court is cream, not the pink brick of an old photograph.
- Screen column spacing and the gate's width are read from one photograph; the wide piers are simplified.
- Roof is a flat zinc frustum; dormer-less; chimney positions are guesses. Pediments are shallow (1 m rise).


<!-- ======== MODEL-HOTEL-VENDOME.md ======== -->

# Hôtel de Vendôme (École des Mines), 60 boulevard Saint-Michel, 6e

Builder `src/render/landmarks/paris/hotel-vendome.ts` (`hotelVendome`), test `tests/hotel-vendome.test.ts`, entry "Hôtel de Vendôme (École des Mines)" in `public/landmarks/paris.json`
(`madeBy` claude-sonnet-5-5, origin 48.8453 N 2.3392 E), registered in `procedural.ts`. Claims `relation/975976` (building=college, MH PA00088508, wikidata Q772886). No generic
entry existed (no civic.json entry carries 975976, way/62874973 or way/62874958), so nothing was removed. About 4.0k triangles. Hôtel built 1707 for the Vendôme; the school's since 1815.

## Sources
- OSM relation/975976: outer way/62874973 is a 142 m front on the boulevard (19.9 deg east of north, 25 m deep in the south, a 48 x 70 m quad in the north) with the entry court notched in at x 16-32;
  OSM entrances: 60 bis at u -15 (the great gate), 60 main at u 46.7 (the carriage door), plaques at u -67 and u 40. Frame in the builder: x along the boulevard from the south end, z inward, `TURN` 70.1 deg.
- IGN MNS (tools/ign-mns.ts, radius 100): south corner block 25-28 m; the street wings 19-21 m; the hôtel 20-24 m; the north pavilion 22-24 m. The 13-14 m "flat" along the
  street and over the boulevard is plane-tree canopy (it continues past the street line) and was ignored: the glazed hall's height comes from the photographs.
- Commons (copies in `refs/hotel-vendome/`): ref5/ref2 the arched gate (sculpted tympanum, blue plaque, balustrades, green iron gate); ref7/ref10 the rusticated street front with the
  carriage door, arched first-floor windows, a mansard with dormers; ref1 the street wings and glazed hall; ref3 the hôtel's garden front (three storeys, arched piano nobile, pediment); ref6 the court.

## Model
Constants exported (CORNER, WING_S, WING_N, FRONT_60, GATE_*, HALL_*, HOTEL, TRANSVERSE, NORTH_BLOCK, PLINTH, FH, BAY). Shots (the camera's bearing is where it stands, so 110 = across the boulevard looking WNW):
`refs/hotel-vendome/street-lowres.png` (`CITY=paris-centre SHOTS_LOWRES=1 sh tools/shoot-landmark.sh 541.4 -1713 110 3.2 3.5`), `top-low.png` (`HEIGHT=200 PITCH=89 ... 541.4 -1713 290 1 0`: no generic building shows under it).

## Remaining flaws
- The north third of OSM's ring is open court and garden in the lidar; only a garden wall, the transverse wing and the north pavilion are drawn there. OSM's inner ring does not match the lidar.
- The hôtel proper sits mostly west of OSM's outline (v 1-22), so its garden front stands on bare ground outside the claimed footprint; its position is from the lidar only.
- Street-wing positions along the front are read from entrance nodes and lidar; which wing is ref1's left pavilion is unverified. Window rhythms and storey heights are from photographs, not measured.
- Dormers are flat fronts, the hall's roof is a flat colour, no side walls' windows, corner block plain.


<!-- ======== MODEL-HOTELS-2.md ======== -->

# Hôtel de la Païva and Hôtel Lambert (audit/hotels-2.ts)

Builders `hotelPaiva` (relation/1086118) and `hotelLambert` (relation/554060), entries in public/landmarks/paris/audit.json;
the generic `parisCivic` entries for both were removed from civic.json. Plan frames: metres east/north of each ring's centroid.

## Sources
- IGN lidar MNS (tools/ign-mns.ts), grids in refs/hotels-2/*-mns-grid.txt (2 m, metres above ground).
- Païva: the avenue lies on the ring's NNE edge (OSM axis ~36 m off; the deleted generic entry's front was 26 deg). Measured
  back from the ring's SSW corner: dependencies round a court at 9-12 m (0-20 m), the house at 19-21 m (20-48 m), the forecourt
  at 3 m (48-57 m). Photos: Commons "Paris - Hôtel de la Païva - 20 June 2015" (front), "25 avenue des Champs-Elysées Paris"
  (gate and piers). relation/1099685, also named Hôtel de la Païva, is the place Saint-Georges house (9e): left generic.
- Lambert: house round the court 17-22 m to the ridges, gallery 18-21 m, its bow 13-15 m, the terrace garden 3 m.
  Photos: Commons "Hôtel Lambert-2018" (gallery over the terrace wall), "Quai Anjou - Paris IV 2026-06-28 - 1".

## Guessed
Bay widths, the Païva storey heights inside the lidar envelope, its side/back windows and dormer detail; Lambert's statue count, bow radius (half the
wing's width), the garden's south edge, the portal's position (the recess in the street front).


<!-- ======== MODEL-IMMACULEE-BOULOGNE.md ======== -->

# Église de l'Immaculée-Conception, Boulogne-Billancourt (OSM relation/3926538)

Builder: src/render/landmarks/paris/catholic/immaculee-conception-boulogne.ts (`immaculeeConceptionBoulogne`), entry in public/landmarks/paris/catholic.json.
Source: frwiki (Grandjean, 1965-68, trapezoidal hall, "voûte inversée" roof on pillars, 63 rue du Dôme); Commons/frwiki infobox photo (not saved); IGN MNS grid in refs/immaculee-boulogne/.
Lidar: front rim 15.7 m, trough 11 m, rear crest 13 m, rear annex 7 m, east wing 5 m; the 16-20 m blob in the forecourt is trees, not the cross (cross height 19 m is a photo guess).
Geometry fix after the first shot: front overhang changed from a 2.6 m straight strip to a 5.5 m half-ellipse soffit rising 0.3 per m with radial white ribs (the photo's pink ribbed underside).
Weaknesses: roof top is grey but renders cream; no sanctuary detail; courtyard hole of the OSM relation shows as grass; `front` bearing 340 is a guess.


<!-- ======== MODEL-IRON-HALLS.md ======== -->

# Iron-and-glass market halls (audit, 2026-12-07, claude-sonnet-5-5)

Builder: src/render/landmarks/paris/audit/iron-halls.ts, `ironHall(out, fit, kit, ring)` plus `hallSecretan`, `hallSaintQuentin`,
`hallSaintMartin`; entries in public/landmarks/paris/audit.json. Tunable kits in `HALLS`.

- Adidas Arena (OSM way z 4303-4417 m north of origin): SKIPPED, outside paris-centre's detail box (north edge z 4175, lat ~48.898).
- Halle Secrétan (way 63212738, 49 x 37 m): MNS eaves 9, clerestory 14.5, ridge 17.5. Photo: Commons "Paris 19e Halle Secrétan 290".
- Marché Saint-Quentin (way 63201016): MNS eaves 9-10, ridge ~12. Photo: "Paris 10e Marché Saint-Quentin 396".
- Marché Saint-Martin (way 63202939; generic parisCivic entry removed from civic.json): MNS roof ~8 m in a courtyard; portal from a photo.
Guessed: bay width, plinth heights, colours, which Saint-Quentin walls carry the gables, Saint-Martin portal position.


<!-- ======== MODEL-LANDSCAPE-VG-BNF.md ======== -->

# Square du Vert-Galant, Place Dauphine, BnF esplanade (audit 2026-12-07, claude-sonnet-5-5)

- Check first: only `terrePlein` (bugs/terre-plein.ts, the Henri IV platform) existed at the Vert-Galant; the park itself (OSM way/53570787, 560..643 E, -373..-316 N in the city frame) had nothing. `bnfEsplanade` (extras.ts) was in the 13e (lat 48.83362; the audit's 48.883 was a misreading), but axis-guessed (glass opening 0.72 x 0.42 of the deck, OSM garden is 178 x 50 m) and had no trees.
- `squareVertGalant`, `bnfEsplanadeDeck` in src/render/landmarks/paris/audit/landscape.ts, entries at the end of public/landmarks/paris/audit.json. The old extras.json bnfEsplanade entry was removed (extras.ts function left in place, unused).
- Both place fixed details by world coordinates through fit.toLocal. Tunable constants at the top of the file.
- Refs: docs/landmarks/refs/landscape-vg-bnf/.
- Guessed: tree count/heights, bench count, the BnF opening margin, deck level (taken from the lidar ground).


<!-- ======== MODEL-LUXEMBOURG.md ======== -->

# Temple protestant du Luxembourg (way/63681841, 58 rue Madame, 6e)

Builder `templeLuxembourg` at the end of `src/render/landmarks/paris/protestant.ts`, entry in `public/landmarks/paris/protestant.json` (slug luxembourg). The old `parisCivic` entry is removed from `civic.json`.

Refs (Commons, `refs/luxembourg/`): three photos of the front. Gothic-revival limestone front on the street line facing east: rusticated ground floor with pointed doorway and ogee hood, three tall pointed leaded windows over a corbel cornice, attic with small windows and pinnacles. Plan from the OSM ring (17 x 15 m); the notched west part is the plain body.

Notes:
- The moment fit puts this near-square ring's front on the wrong side, so the builder flips itself by 180 degrees about the ring centre when the front maps to the wrong side (`flipped`). Checked in a top shot (`top2.png`: coping at the street, notches west).
- The body's front edge is pulled in by `LX_BODY_IN`, or the body walls bury the front's detail.
- All decor stays inside the ring (front plane 0.35 m behind the ring edge).
- Tunables: `LX_*` constants (heights, window centres and sizes, door, quoins).
- Not modelled: lozenge leading on the windows (only horizontal leading), crockets, ground-floor window grilles, tracery heads.

Final shot: `refs/luxembourg/final.png`.


<!-- ======== MODEL-MAISON-EPHREM.md ======== -->

# Maison d'accueil Ephrem (Montmartre, OSM way/67699838)

Builder: src/render/landmarks/paris/catholic/maison-ephrem.ts (entry in public/landmarks/paris/catholic.json). Pilgrims' house of the Sacré-Cœur, east of the basilica.
Footprint from the local pbf (centroid 48.88684, 2.34366); heights from IGN LiDAR MNS minus MNT (main block ridge ~25 m, east wing 19-22 m, north block 25 m).
Photos (Commons, refs/maison-ephrem/): Maison_d_acc.jpg (gable + steep slate roof from the street), H__tellerie_.jpg (passage to the basilica). Shots: s.png (south), a.png (aerial).
Weaknesses: the arched passage/bridge to the basilica is not modelled; roofs are plain gables (the photo shows a hipped pyramid on the main block); dormers and windows are a regular grid; the ring was simplified by hand from 66 nodes.
Skipped rows: 143 Salésiens de Don Bosco and 179 Chapelle Ozanam (no Commons photo, geosearch and name search).


<!-- ======== MODEL-MATIGNON.md ======== -->

# Hôtel de Matignon

Builder `hotelMatignon` (src/render/landmarks/paris/audit/matignon.ts); entry in audit.json replaces OSM relation/1076880 (outer ring and
three holes simplified to 0.9 m, plan frame at 48.85446 N 2.32068 E). The old `restyle: classical` object in palaces.json is removed.

Parts: wings round the cour d'honneur (eave 10.8 m); porte-cochère in the rue de Varenne front (rusticated piers, round arch, pediment); corps de
logis (outline traced off the ring's garden side; cornice 13.2, mansard 18.2) with a three-bay pedimented avant-corps, balcony, perron and
balustraded attic on both the court and garden fronts.
Photos: Commons "Hôtel de Matignon 2017", "20140920 - Hôtel de Matignon 19". Lidar is garden trees (25-30 m): unusable, heights from photos.
Guessed: bay widths, wing height, rustication, which ring edge is the street (STREET_EDGE = 17).


<!-- ======== MODEL-METRO-VIADUCTS.md ======== -->

# Métro viaducts: Lines 2 and 6 (generic, render/bridges.ts `metroViaduct`)

madeBy: claude-opus-5-5 (2026-12-07)

## What was there
`railDeck` → `parisViaduct` drew every elevated rail in Paris the same way: a 4.6 m single-track iron trough with an
arched lower edge, a pair of thin columns every 20 m, a stone pier every 4th bent, and a glass barrel at the
`viaductStations`. OSM maps the métro's two tracks as **two ways about 3.4 m apart** (Line 6 w680571161/162, Line 2
w117884564, w860778571/3…). So each track drew its own trough, columns and canopy, side by side and out of step.

## What it is now (subway only; main-line bridges keep `parisViaduct` unchanged)
- **One deck ~8 m wide.** Each track draws the half on its outer side, out to the middle between itself and its twin.
  The twin is the nearest parallel subway viaduct in the tile, 2–6 m off. A lone track draws both sides.
- **Plate girder each side.** It is 1.05 m deep, with an iron lattice railing (handrail plus an X per 1.25 m panel)
  standing 1.15 m above the rail. This matches the Garibaldi photo.
- **Bents every 20 m.** Each bent has one fluted cast-iron Doric column under each girder: plinth, 16-sided shaft,
  flared capital and abacus. A cross girder joins each pair. The bents follow the twin with the lower OSM id, so the
  columns pair across the deck.
- **Masonry piers.** Every 6th bent, and the bents at each end of a station, get a dressed-stone pier with a plinth
  course and a cornice.
- **Stations.** The platform is outside each track. The side wall has an iron dado and glazing up to 3.4 m, with a
  shallow glass roof meeting over the middle.
- **Line keying is by z.** `METRO.line2Z = 1500` (Line 2 runs near z ≈ +2600). Line 6 has light grey girders and pale
  columns, as in the Vincent-Auriol photos. Line 2 is grey-green throughout, as at Barbès.
- **Tunables.** `METRO` and `METRO_LOOK` at the end of render/bridges.ts.

## Sources
Commons thumbs, 2022: Viaduc Métro Ligne 6 Bd Vincent-Auriol 1 and "Viaduc métro ligne 6 bd Vincent-Auriol.JPG"
(columns and soffit); Ligne 6 Bd Garibaldi 1 (lattice railings, two tracks); Ligne 2 Bd Chapelle 2022-01-29 1 and
"Boulevard Chapelle Paris 2" (crossing truss); Ligne-2-Barbès-Rochechouart (Doric columns, stone piers).
Track spacing measured from the local pbf.

## Guessed / not done
- **Pier placement.** The real masonry piers stand at street crossings and stations. Here they are every 6th bent.
- **Line 2 crossing spans.** The long curved-top Pratt trusses over the cross streets (Chapelle photo) are not drawn,
  because there is no crossing data on the rail. Every span is a plate girder.
- **Pont de Bercy.** It carries Line 6 on a stone arcade on top of the bridge. Bridge outlines suppress the bents, so
  over the bridge the deck rides without the arcade. It needs a `metroArcade` style in bridge-structures.ts.
- **Bir-Hakeim.** Its own colonnade and arch (bridge-structures `metroDeck`) still carry the deck on the bridge.
  The bd de Grenelle side uses this generic.
- **Station halls.** These are generic. Barbès's and La Chapelle's stone end pavilions are not modelled.


<!-- ======== MODEL-MONTMARTRE-SITES.md ======== -->

# Montmartre sites (audit 2026-12-07, claude-sonnet-5-5)

Builder: src/render/landmarks/paris/audit/montmartre-sites.ts (closMontmartre, museeDeMontmartre, bateauLavoir); entries in public/landmarks/paris/audit.json.

- Clos Montmartre: OSM way 77784652 outline; vine rows laid on the contours from fit.groundAt; terrace walls, mesh fence, hut (hut position guessed).
- Musée de Montmartre: OSM way 77725895 as the house (heights guessed, no lidar pulled); Jardins Renoir (way 1410394316) drawn from the same model with fit.toLocal.
- Bateau-Lavoir: OSM way 77916062 plain block; shopfront on the square edge (414,2834)-(419,2842); Wallace fountain and lamps guessed.
- Au Lapin Agile already existed (palaces.json, lapinAgile).
- Photos (Commons, 400 px, looked at, not stored in repo): Vignoble de Montmartre; Montmartre vineyard 2012-10-09 n1; Musée de Montmartre September 2012 01; Paris 18e Musée de Montmartre Jardins Renoir 805; Bateau-Lavoir, Paris 21 May 2015.


<!-- ======== MODEL-ND-CROIX.md ======== -->

# Église Notre-Dame-de-la-Croix de Ménilmontant (2026-11-04, claude-sonnet-5-5)

OSM way/70001850 (building=church, height 78, 97 x 40 m box on the hill above rue de Ménilmontant). Builder
`notreDameDeLaCroix` in src/render/landmarks/paris/catholic/notre-dame-de-la-croix.ts, entry in
public/landmarks/paris/catholic.json (included from paris.json after protestant.json). No other entry claimed the way
(AUDIT-CATHOLIC.md #26). Front 249.5 = outward normal of the west end, which faces the Ménilmontant steps.

Gate: Commons (tools/commons.ts, geosearch 5-11 m) gave four photos; refs/nd-croix/facade-steps.jpg (the front from the
steps: portal, rose, tower, balustraded aisles), facade-rose.jpg (upward view of the front: triple window, arcade
gallery, rose, gable), apse.jpg (the east end: half-drum with round lights, aisle ends with balustrades and pylons).

Measured (IGN LiDAR MNS via tools/ign-mns.ts, refs/nd-croix/lidar-bands.png; axis 20.5 deg from east, west front at u=-46):
aisle terraces 14.5 m (v +-18), nave and transept ridges 30 m (nave 14.4 m wide, transept 12 m wide, arms to v +-19.7), choir
and apse 19 m (to u=50), tower 50 m to the spire's foot (spire foot 9 m square, OSM height 78 m). Builder is drawn in the
church's (u, v) frame and registered onto the loader's footprint by museums/enframe.ts `registerRing` with the outline's hull.

Modelled: buff limestone mottled walls; west front gable with stepped archivolt portal, red doors, triple window, gallery
of arches, rose; side-aisle doors; belfry tower with paired louvres, corner turrets, octagonal stage and spire with lucarnes;
nave with clerestory windows; transept with end roses; choir box, half-cone apse with windows and oculi; aisle windows,
buttress piers, balustrades and corner pylons. All sizes are constants at the top of the builder.
Not modelled: the rose's tracery and the relief ornament (zigzag bands, corbel tables), the real roof pitch of the aisle
chapels, the choir's chapels and the front stair's true rise (a stand-in four steps; the site slopes away down the steps).


<!-- ======== MODEL-ND-DES-CHAMPS.md ======== -->

# Église Notre-Dame-des-Champs (2026-11-04, claude-sonnet-5-5)

OSM way/64121803 (building=church, wikidata Q3492201, 126-node outline). Builder `notreDameDesChamps` in
src/render/landmarks/paris/catholic/notre-dame-des-champs.ts, entry in public/landmarks/paris/catholic.json. Nothing else
claimed the way (AUDIT-CATHOLIC.md #52 "nothing"); the neighbouring convent chapel (way/64302310, civic.json) is untouched.
Photos from tools/commons.ts (refs/nd-des-champs/): interiors and the belfry from the street; no usable facade photo.

Measured (IGN LiDAR MNS via tools/ign-mns.ts, refs/.../bands.png; axis 64.5 deg from east, west front at the SW end on
boulevard du Montparnasse): front 22 m wide, aisles ~11 m (lean-to), nave 12.6 m wide, ridge 24 m, eave 20.5 m, transept
~9 m deep and 32 m across, aisle block ends u=25, apse to u~36, belfry tower 8 m square beside the choir on the east
side (cornice ~34.5 m, hipped roof ~42 m, cross ~46 m).

Modelled: buff stone, round-arched windows, slate nave/transept gables over lean-to aisles, buttress piers, triple portal
and rose on the front gable, transept end windows, half-octagon apse, tower with blind clock arches, twin louvred arches,
frieze, hipped slate roof, lantern and cross.
Not modelled (no facade photo): the real front's detailing and any porch, the east annexes and sacristy, the transept
and aisle gablets, interior-visible details; the front gable proportions are inferred from the nave section.


<!-- ======== MODEL-NEUILLY.md ======== -->

# Temple protestant de Neuilly-sur-Seine (way/81248340, 60 rue Perronet)

- Protestant (OSM denomination=protestant). Builder `templeNeuilly` in `src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json`; the generic parisCivic "Temple" entry for the same way was removed from `civic.json`.
- Refs: `docs/landmarks/refs/neuilly/` (Commons snow photo of the front; ND postcard showing the wall and railing).
- Front faces west onto a garden (inferred from the open garden in the photo and the road to the west; not verified against a plan). Tunables are the `NE_*` constants.
- Fidelity: front gable, projecting bay, rose, pointed porch with red door, side windows, buttress strips, bellcote and cross read from the photo. The side and rear walls, the south hall and the north annex are plan-derived guesses.
- Final shot: `docs/landmarks/refs/neuilly/front.png` (lowres, from the west).


<!-- ======== MODEL-NOTRE-DAME-ARCHE-ALLIANCE.md ======== -->

# Notre-Dame de l'Arche d'Alliance (rue d'Alleray, 15e) - OSM way/24303512

Builder: src/render/landmarks/paris/catholic/notre-dame-arche-alliance.ts (`notreDameArcheAlliance`), entry in
public/landmarks/paris/catholic.json. Refs: docs/landmarks/refs/notre-dame-arche-alliance/ (Commons photos p2, p3;
IGN MNS grid/bands in lidar/; model shots in shots/).

- Footprint: OSM is an 18.5 m square turned -31.6 deg from east; the builder's frame has u along that axis, v across.
- Copper-brown cube (16.2 m, 19.5 m high) with small square windows; 2x2 glazing on the SW (street) face.
- Free-standing steel lattice frame on the OSM square, 4 bays a side, three ring beams, roof grid, 24 m.
- Grey stair block at the SE corner (15 m) with a curved lattice fin (27 m) and a round lattice bell tower
  (five bell discs, cross tip ~35 m). Tower tip from the LiDAR spike; trees blur the other heights.
- Tunables are at the top of the builder. Weaknesses: heights of cube vs frame are photo estimates; no fence, no
  neighbouring parish buildings, fin simplified to ribs; placement in the city not confirmed (a street shot was
  blocked by the Alleray block).


<!-- ======== MODEL-NOTRE-DAME-DE-L-ASSOMPTION.md ======== -->

# Notre-Dame-de-l'Assomption (rue Saint-Honoré, 1er) - OSM way/54168792

Builder: src/render/landmarks/paris/catholic/notre-dame-de-l-assomption.ts (entry in public/landmarks/paris/catholic.json). Frame origin = dome centre, portico toward -u, AXIS_DEG 153 (portico faces ESE, front 117).
Measured from IGN LiDAR MNS (refs/notre-dame-de-l-assomption/grid.txt, bands.png, ortho.png): wings 13-15 m, pediment ridge ~14.5 m, drum cornice ~30 m, dome crown ~40 m, lantern ~46 m; dome radius ~11.3 m.
Photos (Commons, exterior): refs/notre-dame-de-l-assomption/ext-1.jpg, ext-4.jpg (Errard's chapel, 1670-76, MH).
Drawn: square block with hipped slate roof, hexastyle Corinthian portico with pediment and steps, lower drum with garland band, upper drum with 5 windows and 5 niches, 24-gore slate dome, lucarnes, lantern and cross.
Weaknesses: garland swags and capitals are plain bands/cylinders; wing roofs simplified to one hip; the rear block/chapel corners follow the OSM ring only roughly; no pediment relief; dome silhouette faceted (24 gores).


<!-- ======== MODEL-NOTRE-DAME-DE-LA-GARE.md ======== -->

# Église Notre-Dame-de-la-Gare (place Jeanne-d'Arc, 13e)

OSM way/79084116; Claude Naissant, 1847-59, neo-Romanesque. Builder: src/render/landmarks/paris/catholic/notre-dame-de-la-gare.ts (`notreDameDeLaGare`); entry appended to public/landmarks/paris/catholic.json (front 318).

- Photo: Commons "NDG Biais.JPG" (facade and south flank) and the interior P1260723; refs in docs/landmarks/refs/notre-dame-de-la-gare/.
- Lidar (IGN MNS, grid.txt, 2026-11-04): nave ridge 22 m, aisle roofs 10-12 m, side chapels ~8 m, tower and spire 35 m. Nave axis runs -48 deg from east (facade at the north-west, apse south-east); footprint 23 m wide, 54 m long.
- Shape: nave 12 m wide, aisles 5.5 m each, 8 bays; half-octagon apse (r 6) inside a half-annulus ambulatory (r 11.2, 10.4 m); two stepped chapels each side between u -5 and 9; facade with round portal, rose, clock roundel, corner pilasters, steps; tower 6.5 m square with twin louvred arches and a slate pyramid spire with four dormers.
- Geometry fixes after comparing shots to the photo: the facade gable was drawn with the wrong axis name (floating triangle); the apse polygon had duplicate chord points and vanished; the tower was shortened and widened and the spire narrowed to match the photo's belfry-to-spire ratio.
- Weaknesses: spire is squatter than the photo's (no stone octagon transition, no lucarne gables); no coursing or the facade's pilaster strips; interior ignored; chapel roofs flat guesses; ambulatory ring is 0.8 m past the OSM apse.


<!-- ======== MODEL-NOTRE-DAME-DU-TRAVAIL.md ======== -->

# Église Notre-Dame-du-Travail (2026-11-04, claude-sonnet-5-5)

OSM way/79687825 (building=church, MH 1976, wikidata Q123149). Builder `notreDameDuTravail` in
src/render/landmarks/paris/catholic/notre-dame-du-travail.ts; entry in public/landmarks/paris/catholic.json (front 324.8 =
outward normal of the west front, NW). No other entry claimed the way (AUDIT-CATHOLIC.md #66: "nothing").

Gate: free-standing on the square (Square du Cardinal-Wyszynski), visible; four Commons photos from tools/commons.ts
(refs/nd-travail/way-79687825-01..04.jpg: flank + turret, west front, interior, stained glass).

Measured (IGN LiDAR MNS, tools/ign-mns.ts, refs/nd-travail/lidar-bands.png): axis 305.2 deg from east (front NW); nave
~10.6 m wide, eaves 18 m, ridge 21 m; aisles ~8 m each, lean-to 9-12 m; whole block 26.4 m wide, front at u=-31.6, nave ends
u~17.5; low choir; across the east end a block 19-21 m tall (parish building, inside the OSM outline).
Modelled: ten bays of arched windows, buttress piers, shallow zinc gable, west front with wide round portal, side portals,
gable with big blind arch, pinnacle pilasters, corner stair turrets, steps; east block as a plain prism with a ridge.
Not modelled: iron frame (interior), the rose/tracery, bell frame, the SW 4 m annex detail, the east block's real facade,
tower-like piece at the SW of the choir; front cornice profiles are simplified.


<!-- ======== MODEL-OPERA-BASTILLE.md ======== -->

# The Opéra Bastille — how the builder was measured

`src/render/landmarks/paris/museums/opera-bastille.ts`, entry "Opéra Bastille" in public/landmarks/paris.json (OSM way/78149064,
front 300). Replaces the restyle of OSM's parts ("opera"/"operaGlass") and the standalone arch of opera-arch.ts (PARIS_BUGS.md #20;
owner, 2026-11-03, with a photograph from the Place: "our version doesn't look much like the real thing").

## Sources, in the order they were trusted

1. **IGN LiDAR HD surface model (MNS)** on the geopf WMS-R, two 600 px tiles over 48.8494–48.8542 N, 2.3680–2.3728 E (0.56 m),
   less the bare-earth MNT's median (36.5 m NGF; the Place stands ~1 m above it, so the builder's heights are the lidar's less 1).
   `refs/opera-bastille/lidar-grid.txt` is the 4 m grid over the front; `lidar-relief.png` the hillshade with 2 m contours (red every
   10 m) and a 10 m grid east/north of the OSM centroid, the outline in yellow.
2. **IGN HR orthophoto** with the ring and grid drawn on it: `refs/opera-bastille/ign-ortho-ring.png`.
3. **OSM's outline** (217 nodes, fetched from Overpass; the local caches have no nodes for it) for the plan: the front is a circular arc
   of radius 41.1 m centred at (−16.2 E, 62.1 N), from 269° round to 37° (residual 0.1 m over its 16 west-arc vertices), carried on
   south as the straight Rue de Lyon edge (bearing 164°, 109 m). The parts' heights agree with the lidar to a few metres.
4. The owner's photograph from the Place (2026-11-03): the colonnade's square pillars and recessed glazing, the panel grid, the glass
   band's mullions, the entrance lobby's two tall pillars right of the arch, the arch's dark frame and screen, the glass boxes above.

All geometry is in metres east/north of the outline's centroid (48.851812 N, 2.370529 E) and metres above the Place.
`registerRing` (museums/enframe.ts) puts that onto `fit.ring` by the area moments of the two convex hulls — the bake superseded the
outline by its 87 parts, so the loader hands the builder their hull (25 vertices), never the outline itself.

## What the lidar said (and the builder does)

| part | measured | built |
| --- | --- | --- |
| drum rim | 32 m band 7–8 m wide along the arc and 20 m down the Rue de Lyon tail (E −52, N 40–96) | `OUTER`/`INNER` band 9–31 m; colonnade 0–9 m with pillars every 6.5 m and the glazing 2.5 m back; panels 9–19 m, glass 19–31 m at 1.6 m |
| crown | 38–39 m plateau inside the rim (E −44…0, N 20…92), the roof garden on it | `CROWN_RING` 30.5–37.5 m, set back 8.5 m from the arc |
| glass boxes | 35 m over E −44…−26, N 84…99 | three boxes 31–34.5 m, mullioned |
| fly tower | 48–49 m over E −24…+20, N 20…62; 45/41/40 m steps down its west side; 41–45 m north of its foot | tower to 47 m (an L, E +8 at N 50–62); steps 44.5/41.5/39.5 m; the 41 m block |
| north-east terraces | 28/25/21/17–18 m in bands ~4.5 m wide along the edge from 356° on the arc to (30.8, 63.6) | four `band`s at 29/25/21/17 m, offsets 0–18 m |
| west terraces | 25/29/33/37 m stepping in from the Rue de Lyon edge, N 36…−28 | four bands at offsets 0–7–10–14–21 m |
| arch | 19 m at E −44…−34, N 102…112, standing 7 m proud of the arc at bearing 331°; the MNT rises 1 → 4 m over the stair | frame 20 × 19 m, 2.2 m deep, on a 3.4 m platform; 17 risers over 13.6 m; dark glazed hall back to the drum |
| halls behind | 37–39 m (E +12…+48, N −8…+36), 42 m (E 0…+28, N −32…−68), 36 m (E −19…+20, N −29…−91), 27–33 m round them, 22/19 m along the Rue de Charenton, the 29 m annex to N −178 | eleven plain prisms from OSM's part rings |

## Checks

- `tools/model-shots.ts --entry="Opéra Bastille" --city=paris-centre --view=nw:-2.5,1.2,300,0,20,0` → `refs/opera-bastille/model-nw.png`
  (the showcase frame: north at −x, east at +z; alpha π looks at the arch).
- In the city: `CITY=paris-centre HEIGHT=30 PITCH=10 sh tools/shoot-landmark.sh 2819 -890 300 1 0 …` → `model-city-place.png` (the owner's
  photograph's station, more or less; `before-place.png` is the restyle it replaced); `HEIGHT=140 PITCH=50` → `model-city-air.png`;
  `HEIGHT=18 PITCH=8 … 2760 -880 290` → `model-city-west.png`.
- 8,231 triangles; tools/paris-claims.ts --dry finds nothing unclaimed inside the outline.

## Colours (owner, 2026-11-03: "colors seem off")

The city's sun more than doubles a sunlit face's colour, so the first pass's pale cladding (0.86) and sky-blue glass came out as a
pure white wall under a bright cyan band. Read off `model-city-place.png` at the photograph's station: the front panels are now 0.40
(they read ~205, the photograph's light grey), the rest of the cladding 0.60 (the faces turned from the sun), the glass a grey-blue
0.25/0.29/0.34 (~140–180), the granite 0.36/0.38/0.41 (~55–70). Check the pixels again after any lighting change.

## Known gaps

- The crown and the fly tower, in shade from the Place, read darker than the photograph's sunlit white.

- The cladding is flat colour with a 1.6 m cell mottle; the real panel joints and the glass band's mullions are thinner than the
  city's sun shows.
- The rear halls are boxes from the lidar's plateaus, without their own terraces and plant.
- The Place in front is the city's paving; the stair's side walls are the only landscape drawn.

## The facade fix and the stairstep (owner, 2026-11-04: "the stairstep pattern on the main glass facade is key")

- The drum's run (`OUTER`) goes CLOCKWISE (bearings 269° → 356°), but the loop took outward as right of travel: every face of
  the front was lit as facing inward, the colonnade glazing stood 2.5 m outside the pillars, and `bearingOf` returned −91…−4,
  so the lobby bay never appeared. Fixed (outward is left of travel; bearings normalised to 0–360°); the panels went back to a
  pale 0.66 with dark 9 cm joints on a 1.8 m grid (`PANEL_CELL`, `JOINT`), the glass to a paler 0.38/0.44/0.50.
- `PANEL_STEPS` (bearing → panel top): the panel wall runs to the rim by the arch and steps down bay by bay (31/27/23/19/15.5 m)
  to 12.5 m toward the Rue de Lyon, standing `PROUD` 0.6 m of the glass, with top, soffit and end faces so each step reads.
  Check: `model-shots.ts --entry="Opéra Bastille" --city=paris-centre --view=a:-2.05,1.48,140,-62,18,-16` → `refs/opera-bastille/model-stairstep.png`.
- Not yet re-checked in the city's sun (the old colour notes above were tuned against the inverted normals).

## The Rue de Lyon side (owner, 2026-11-04, Street View from 30 rue Biscornet)

`side(a, b, top)` skins a straight face (outward right of travel): an 8.5 m arcade of square pillars over dark glazing with a
canopy, a 1.6 m glass grid with pale floor bands every 3.3 m, a panelled parapet. Applied to the west wing (W0→W1, 25 m), the
halls at N −50…−69 and the annex; the stepped blocks above get the panel joints; a roof pergola of cantilevered beams on the
wing; the tall white tower (42 m) and its glazed slot where the wing meets the drum. Constants `SIDE_*`, `PERGOLA_*`, `TOWER_*`.
Check: `--view=a:-1.75,1.4,130,-10,18,-30` → `refs/opera-bastille/model-side.png`.

## The round south-west corner (owner, 2026-11-04)

OSM's ring at N −50…−87 and its eight `building=column` ways fit a circle of 30.7 m about (7.5, −56.5) to 0.1 m, bearings
188°–283°. Drawn as a true drum in 3° segments (one 1.6 m mullion each): a dark recessed ground floor to 6 m behind free
columns, glass with pale floor bands every 3.3 m, a panelled top band 24–27.5 m. Constants `ROUND_*`. Replaces the two flat
`side()` skins on those chords. Check: `--view=a:-1.3,1.42,110,20,15,-30` → `refs/opera-bastille/model-round.png`.


<!-- ======== MODEL-ORATOIRE.md ======== -->

# Temple de l'Oratoire du Louvre (2026-11-04, claude-sonnet-5-5)

OSM way/30622528 (building=yes, place_of_worship; ~57 x 25 m box, long axis NE-SW). Builder `oratoireDuLouvre`
in src/render/landmarks/paris/protestant.ts, entry in public/landmarks/paris/protestant.json (included after worship.json).
Front 37 = outward normal of the 12.5 m NE edge on rue Saint-Honoré; the apse and Coligny arcade are at +z (rue de Rivoli).

Refs (Wikimedia Commons, geosearch 120 m): refs/oratoire/facade-saint-honore.jpg (P1190922 rwk: two-tier columned portal,
pediment, round window, stepped wings, buttressed nave) and rivoli-apse-arcade.jpg (Temple Protestant ... 32510570432: arcade
of round arches with balustrade, polygonal apse, slate roofs, turrets). Model shots: model-front/apse/side.png.

Modelled: Tuscan lower tier + Corinthian upper tier + pediment + cross; buttressed nave with pinnacles, tall windows, slate
gable roof; hexagonal apse with slate cone; corner turrets; Rivoli arcade with balustrade and a stand-in Coligny statue.
Not modelled: the 1745 portal's relief ornament, the gallery arcade's real length along Rivoli, the scrolls' volutes
(plain stepped blocks), transept details. All sizes are OR_* constants at the top of the builder.


<!-- ======== MODEL-PAGODE-VINCENNES.md ======== -->

# Pagode de Vincennes (way/62819091)

Builder `pagodeVincennes` in src/render/landmarks/paris/vincennes/pagode.ts (entry "Pagode de Vincennes",
public/landmarks/paris/vincennes.json). Kagyu-Dzong next door keeps its own builder `kagyuDzong` (way/180597886).
madeBy claude-opus-5-5 (2026-12-07 rework of the earlier box-and-hip stand-in).

## Sources
- Plan: OSM w62819091 rotated into the building's axes (front bearing 283.5): a cross plan, main body 16.4 m wide,
  28.4 m deep with a bowed front, side arms out to ±13.1 m between F −7.5 and +5.6.
- Heights: IGN LiDAR HD MNS − MNT, refs/vincennes/pagode/lidar-grid-FL.txt (1 m grid in F forward / L across, metres
  above ground; trees east and north-west pollute the edges). Apex 22 m at F ≈ −6 (behind the centre); the front slope
  falls almost straight to ~5 m at the bow; the flanks bulge (19 m at 4.5 m off axis); back eave ~9–10 m; side-arm
  roofs ~14 m at L ≈ ±8.5.
- Photos: Commons category "Pagode de Vincennes" (refs/vincennes/pagode/photos-sheet.jpg, pagode.jpg): bullet-shaped
  grey thatch/shingle roof, rounded apse front, pale woven-reed walls, slim timber posts out on the bow with a ring
  beam and mid rail, tall glazed bay with gilt dharma wheel, red gate and red-framed white panels at the door.

## Measured vs guessed
Measured: plan, apex position and height, slopes per side (profile exponents fitted to the lidar), arm roof height.
Guessed: eave heights at the bow (6.4 m), post count and spacing, bay/wheel/gate sizes, colours.
Not modelled: the low lean-to verandas beside the bow, the carved detail on the posts, interior.
The unnamed buildings north-west of the site (w62819166, w62819353, one tagged place_of_worship) were not examined and are left generic.


<!-- ======== MODEL-PENTEMONT.md ======== -->

# Temple de Pentemont (way/67353449)

Former abbey church of Panthemont (Contant d'Ivry, 1756), 106 rue de Grenelle. Builder `templePentemont` in
`src/render/landmarks/paris/protestant.ts`; entry in `public/landmarks/paris/protestant.json`; the generic `parisCivic`
entry for the same way was removed from `civic.json`.

- Refs: `docs/landmarks/refs/pentemont/ref-a..d.jpg` (Commons: Abbaye de Penthemont 104-106 rue de Grenelle 002; Temple de Pentemont; Paris 7e Temple de Pentemont 571; Facade PH80555).
- Plan: OSM ring, origin (-742,-450) in the local frame; front = edge (3.8,-20)->(-17.4,-7.7), faces 210 deg (rue de Grenelle).
- Built: limestone main block, pediment, portal (two columns, hood, door), side doors with hoods and oculi, curved attic with glazed half-round window, slate dome on a 16-sided drum with oculi, lantern, vane, hooded barred windows on the long walls.
- Tunables: `PM_*` constants (heights, dome, portal, window pitch).
- Shot: `refs/pentemont/shot-a.png` (CITY=paris-centre, target -746,-458, bearing 200, dist 1.3, HEIGHT=30 PITCH=38).
- Risks: the front sits between ministry wings and is hard to photograph at street level; portal and pediment detail were not verified in a close shot. Attic and dome heights are estimated from photos.


<!-- ======== MODEL-PETITE-ETOILE.md ======== -->

# Temple de la Petite Étoile (way/64623212)

81 rue Anatole-France, Levallois-Perret (Letrosne, 1912). Builder `templePetiteEtoile` in src/render/landmarks/paris/protestant.ts; entry in public/landmarks/paris/protestant.json (the parisCivic entry was removed from civic.json). madeBy claude-sonnet-5-5.

- Refs: docs/landmarks/refs/petite-etoile/way-64623212-01..04.jpg (Commons geosearch, 6-18 m). 03/04 show the front and the oculus flank; 02 the portal.
- Front is the long (22.7 m) ENE edge on the street, seen across the cars from a gap between two blocks; the building is otherwise walled in by neighbours.
- Modelled: cream stucco, meulière plinth and brick bands, swept slate roof (profile constants PE_PROF), cross-gable with oculus on the left flank, pointed brick portal with scrolled gate, pointed nave window with awning and grilled windows, belfry and slate spire, pavement railing.
- Gotcha: the plan is a near-rectangle, so registerRing's moment fit can flip it 180 deg. The ring carries the 0.3 m notch at the first vertex to break the tie; if the details ever face the wrong way, check that first.
- Not modelled: curved eaves (two-segment profile), rafter brackets, roof lights, carved detail, rear and right walls (party walls). Proportions (apex 13.5 m, spire tip 22 m) estimated from photos 03/04, not lidar.
- Shot: refs/petite-etoile/shot-final.png (CITY=paris-centre, target -3498,3599, bearing 59, HEIGHT=8 PITCH=16).


<!-- ======== MODEL-PHILHARMONIE.md ======== -->

# The Philharmonie de Paris — how the builder was measured

`src/render/landmarks/paris/museums/philharmonie.ts`, entry "Philharmonie de Paris" in public/landmarks/paris/museums.json
(OSM way/21502894, front 260). Replaces the Blender GLB of tools/blender/philharmonie.py (PARIS_BUGS.md #16–17).

## Sources, in the order they were trusted

1. **IGN LiDAR HD surface model (MNS)**, `IGNF_LIDAR-HD_MNS_ELEVATION.ELEVATIONGRIDCOVERAGE.LAMB93` on the geopf WMS-R,
   fetched as float32 GeoTIFF over 48.8905–48.8932 N, 2.3925–2.3958 E at 600 px (0.5 m), less the bare-earth MNT's
   median (52.5 m NGF) — so every height below is metres above the park. The relief with 2 m contours is
   `refs/philharmonie/lidar-relief.png` (red contours every 10 m, green grid every 10 m east/north of the OSM centroid)
   and `lidar-relief-south.png` (the slab and the eye, 6× scale).
2. **IGN HR orthophoto** (0.2 m) with the OSM ring drawn on it: `refs/philharmonie/ign-ortho-ring.png`.
3. The owner's annotated photographs (2026-11-02): the slab with its two bends, the eye, the ramps, the spiral, the rear;
   the physical model; Google Earth obliques from the north-east, east, north, south-west, south-east and straight down.
   These fixed what the lidar cannot see: the opening's lens shape, the waves, the X, the visor's pale edge, the ramps' walls.

All geometry in the builder is in metres east/north of the outline's centroid (48.891768 N, 2.394414 E) and metres above
the park; `frame()` registers that onto `fit.ring` by an affine fit over the best vertex correspondence (or the longest
edge when the bake has simplified the ring).

## What the lidar said (and the builder does)

| part | measured | built |
| --- | --- | --- |
| roof summit | 36.5–37 m flat polygon over E −30…+16, N −30…+16 | `SUMMIT` at 36.4–37, lofted to the eaves |
| eaves | 31–34 m; west wall at E −58, east wall at E +22; roof tilts north: 30 m at N+40, 24 at N+52, 17 at N+70 | `EAVE` ring with per-vertex heights |
| slab top | a band 9 m wide in the lidar (a leaning face resampled; built 5.5 m, see the second pass), bearing 70°, centre line through (−22, −50.5); 47 m at the west end, 52 at the east; the east end at (40, −30) past the ring; the west end widens into a 14 m lobe and comes down to the plaza | `U`, `C0`, `HALF`, `topH(s)`, the lobe `lobeNW`, `panelFoot` |
| slab faces | the south face stands within ~7° of vertical above the visor (the lidar steps from 35 to 48 m in under 2 m); the back is vertical to the roof; the west end's north-west face slopes at ~74° to the ground at (−60, −50) | `LEAN` 0.1; the west panel 5.5 m further out; the NW quad |
| visor (upper lip) | a 33–35 m plateau 8–11 m deep south of the slab's foot, from E −42 to +4, its lobe's south-most point (−18, −67.5) | `VISOR` prism 31.4–34.6 m, top falling 0.17 per metre south |
| eye floor | 12.5 m terrace under the opening and the deck south of it to N −86 | `LIP`, `DECK` |
| east wedge | 35 m under the slab falling to 27 m toward the street corner; podium at 10 under it; its outer face on OSM's edge from (−5.5, −57.8) through (28.6, −45) to the corner (40.3, −40.6) | `WEDGE` prism with `wedgeTop`, glazed; the X on its east end — the owner (2026-11-02): "the X is on the right side of the building, not the front" — with the lower beam along the edge and the strut under the cantilever |
| west terrace | 10 m, E −70…−60, N −30…+40 | the first west prism |
| north-west terrace | 21 m band 8 m wide from (−64, 36) to (−36, 56) | the 20–21.2 m prism and its glazed storey |
| east terrace | 18–19 m band, E +23…+29, N −36…+40, over glazed storeys; the service road beyond at −1.7 | the 19.4 m prism |
| sawtooth | six fins on the north slope N 40–60, tips over the terrace to the north-west | the fin loop |
| north end | a 15–16 m block E −6…+16, N 66–82; a 6 m single storey to the tip | two prisms |
| ground | park 0; plaza south 0; the Périphérique +5 on its viaduct | `BASE` −3 under everything |

Things the lidar could not settle and the photographs decided: the waves (three chrome ridges, fullest past the middle
toward the top right), the lens of the opening (upper lip climbing from the left to its peak, lower lip rising to the
right, meeting at the X), the lower ramp (walls at E −41 and −30, the dark mouth at N −70.5), the entrance at the hole's
lower left, the ramp's straight leg from the plaza (its length is a guess: 54 m at 19%).

## Checks

- `tools/model-shots.ts --entry="Philharmonie de Paris" --city=paris-centre --view=…`: `refs/philharmonie/model-front.png`
  (alpha −0.35, the owner's photograph's station), `model-ne.png`, `model-top.png`. South is at +x in that frame.
- In the city: `CITY=paris-centre HEIGHT=28 PITCH=10 sh tools/shoot-landmark.sh 4570 3481 180 1 0 …` →
  `model-city-south.png` (the plaza, the red folie at the left as in the photographs); `HEIGHT=130 PITCH=48 … 225 1 0` →
  `model-city-air.png` (the Périphérique to the north-east, the park west, the blade on the south edge); `HEIGHT=60 PITCH=22 … 135 1 0`
  → `model-city-se.png`. The X on the chamfer: `model-corner.png` (showcase, alpha 1.0; from the road the viaduct hides it).
- 4,912 triangles; `tests/landmarks.test.ts` passes.

## Second pass (owner's review, 2026-11-02)

The owner's corrections and what changed:

- "it still doesn't look right" — the roof: the 21-vertex loft with per-facet jitter read as a crumpled dome; now 17 eave
  vertices, no jitter, so the roof is a handful of big crisp planes; the pleated north tongue is six 26 m ridges 2.6 m
  proud, bearing 330°, on the slope down to 12 m at N+85.
- "the X is on the right side of the building, not the front … around the corner from the end of the slab" — the X is on
  the chamfered street corner, the face from (40.3, −40.6) to (31.6, −30) under the slab's cantilevered end.
- "the sky gap is critical" — the hollow has no back or side wall below 22 m left of s = −11, the roof's south-west
  corner wall starts at 22 m (the roof "almost touches the ground"), the slab's north-west face ends 11 m up: the eye's
  lower left looks through to the park and the sky.
- "the main ramp is very long, and narrows to a point" — a 90 m wedge from a point at (−12, −176) to the 19 m wide deck,
  1 in 8.5, with low walls on both edges.
- "the spiral waves are at an angle" — the ridges climb 1 in 8 to the right and start right of the gap.
- the close-up from the street corner — the slab is a thin blade: top 5.5 m wide (the lidar's 9 m band was its
  resampling of a leaning face), the front leaning back 0.18, the solar strip 3.2 m on a pale top.

Third pass (owner, 2026-11-02: "much closer"):

- "the spiral tilt is the other direction" — the ridges now fall to the right, 1 in 8.
- "the slab's distinctive dog-eared corner is missing" — the west panel is planar on the front line up to a fold from the
  top edge at s = −20 down to the tip's edge at 24 m; the corner beyond folds back so the tip's top sits at (−60, −61),
  8 m north of the front line, which is also where the lidar's west lobe was.
- "another pointed ramp into the plaza from the left" (the architectural model) — a thin wedge from a point 67 m west of
  the deck, rising on three posts to the deck's west edge, walled on both sides.
- "the plaza needs work" — the forecourt is paved at street level (`out.grounds`, from 110 m west to 185 m south), with
  low concrete edges along the deck's free sides; `model-city-plaza.png` looks across it from the Cité de la Musique.

Fourth pass (owner, 2026-11-03):

- "the slab does not touch the ground on the right" — the glazed wedge under the slab's east part is recessed 5 m behind
  OSM's edge and topped 5–8 m below the slab's bottom edge (29.5 m at the eye falling to 19.9 at the corner), the 19 m
  terrace band runs round its outer edge, and the slab's soffit is drawn from the visor's end to the cantilevered tip:
  the blade hangs clear, as in the photographs. The X and the corner strut moved in with the chamfer.
- "the plaza isn't round" — the paving is a parallelogram on the slab's own line (s −70…72, 95 m out from the foot), and
  the main ramp's point is at (−20, −154) so it ends inside it. `model-city-sse.png` looks along the forecourt.

Fifth pass (owner, 2026-11-03, with a Google Earth detail view from the south-south-east):

- "the lips at the top and bottom of the eye, that the right side of the slab rests on … the LEFT side of the eye has
  no lips … the large grey chunk does exist, but it is much smaller" — the eye is now framed by two tile-clad beams
  (3 m tall, 4.5 m deep, half a metre proud of the slab's leaning face). The upper lip is the lidar's plateau south of
  the slab's foot (34 m at the foot, 29–31 at its outer edge, 12–16 m deep): pale and 2.4 m thin at the left, where
  there is no lip, tiled from the eye's middle to s = 46, hugging the slab's falling bottom edge; from there it drops
  to the street corner (22 m at s = 61). The lower lip rises from the deck at the eye's middle (s = 5, 14.5 m) to the
  slab's bottom edge at s = 50 (29.7 m) and runs on under the slab to its end, so the slab's right side rests on it.
  The lens closes where the lower lip meets the upper lip's underside (s = 44), the beams cross just past it, and
  only a glazed triangle 8 m tall over the terrace band is left between them at the corner; the old wedge is gone.
  The waves fill the lens, so the lowest ridge follows the lower lip up to the right and the top one the canopy.
  `model-eye.png` is the forecourt view enlarged; the ortho's brightness across the slab's line was checked against the
  lidar frame (the solar strip at q ≈ 0, the pale plateau from q 2 to 20) before the lips were placed.

Sixth pass (owner, 2026-11-03: "the shape is right now … better shading? the building is made of small mirror-like
tiles. because of the angles, for any viewer, some are bright and some are dark"):

- a new surface in the landmark material's library, `mirror` (cartoon-material.ts, id 18): tiles of 0.45 m in world
  metres along the face, each with its own tilt of the normal, a third of them polished (they reflect the sky, the town
  band or the sun's glint, so which ones flash depends on where the eye is) and the rest matt in their own tone; past
  70–180 m the same at 1.4 m, and past 260–700 m a plain sheen. The builder tags the hill, the blade, the whole canopy
  (its west half in paler tiles — the owner: its edge "is not shaded") and the lips with it (`tag = MIRROR`); the deck,
  the glazing and the waves keep their flat colours.
  The vertex-colour mottling is still there underneath but no longer carries the look.
- "we should also add some shading to the ramp. it is NOT metal, it's a unique multishade tessellation of tiles" — a
  second surface, `tessera` (id 20): irregular stone tiles of 0.55 m by nearest-seed cells, most of them the pale colour
  given, one in four mid grey, one in ten dark, thin joints, fading past 40–110 m. The deck, the terrace under the eye,
  the three ramps and their walls carry it. (The forecourt paving is the city's ground pass and stays plain.) The
  vertex shader's cut-off for a surface id rose from 0.3 to 0.36 (ids to 23) to make room.
- "did we lose the notch that allows sky visibility through a small piece of the left side of the eye?" — it had been
  closed by the hill's south wall, which ran straight across the eye at the slab's back line; that segment is no longer
  drawn (the hollow's own walls stand behind it), the lifted corner is lifted to 26 m, and the entrance box that sat in
  the gap is gone, so the eye's lower left looks through under the roof to the sky.

## Known gaps

- The annex roof at 9 m south-east of the deck (E +4…+32, N −70…−116) is outside the ring and not drawn.
- The lower ramp has its walls and the dark mouth but cannot descend: the terrain is drawn over its trench.


<!-- ======== MODEL-PLACE-VENDOME.md ======== -->

# Place Vendôme: how the builder was measured

`src/render/landmarks/paris/place-vendome.ts` (outlines in `place-vendome-plan.ts`), entry "Place Vendôme" in public/landmarks/paris.json,
`madeBy` claude-sonnet-5-5. One builder dresses the square-facing wall of every hôtel round the square with Hardouin-Mansart's uniform
front and raises each building's OSM outline behind it. Drawn in plan metres east/north of the Colonne (the entry stands on it, like
gabriel-palaces.ts).

## Sources

1. **OSM**, read off cache/osm/ile-de-france-latest.osm.pbf with osmium (a `-s smart` extract, so relations whose members stray out
   of the box, like the Hôtel d'Évreux, keep their rings). Rays from the column found the square to be an octagon turned 57° to the grid:
   in (u, v) (u along the Rue de la Paix) it is 139.3 × 124.5 m, corners cut by 21 m legs. `OCT` holds its eight corners; every edge within
   1.7 m of a side and facing the square is a front (`SNAP`). Streets (Rue de la Paix v −14…+8, Rue de Castiglione v −13…+9) fall out of the
   gaps in the fronts. Nineteen buildings, listed in the entry's `osm`.
2. **IGN LiDAR HD MNS** (tools/ign-mns.ts, radius 100 m at the column), profiles taken square to each side: wall head 18–20 m at the line,
   21–22 m 2 m back, 24–25 m from 4–6 m back, ridge plateau 24–26 m. So `EAVES` 18.5, brisis 3.6 m high over 1.85 m, terrasson to `TOP` 25 at
   `INSET` 5.6 m. The same profile runs round every building (thin wings take a shallower inset, per building).
3. **Commons photographs** (read at 960 px): "Exterior facade of the Hôtel de Bourvallais 004" (the pediment, oeil-de-boeuf dormers with
   scrolled surrounds, brick-capped stacks, slate colour) and "Paris (FR), Place Vendôme -- 2019 -- 2498" (the whole elevation: arcaded
   ground storey, giant pilasters through two floors, capitals under the entablature, window sizes, the range ending in a pavilion).

## What is drawn

| element | rule |
| --- | --- |
| bays | pitch `BAY` 3.7 m, whole bays per run; runs are the gaps-joined fronts of a side, one grid for the run whichever building owns it |
| ground storey | rusticated arcade (arches `ARCH_W` of the bay, `ARCH_H` 4.5 m, soffits and dark back panel), courses, string course at `G` 5.8 m |
| upper wall | pilasters through both floors with capital to `ENT0` 16.2 m; first-floor tall windows with iron balcony, second-floor shorter ones |
| entablature | architrave, frieze, modillion-less cornice 0.85 m deep to `EAVES` |
| avant-corps | 3 bays standing out 0.8 m, four engaged columns, projecting entablature, pediment (rise 2.1 m, arms medallion): middle of the two long sides and of each cut corner |
| roof | two-slope mansard, oeil-de-boeuf dormer in every bay, a stack every third bay on the ridge |
| backs | each OSM outline (courtyards kept) with plain windowed walls, party walls (edges lying back to back with another hôtel's) left open |

Fronts are snapped onto the octagon's lines (OSM wobbles up to 1.5 m), corners solved from the two lines, so the facade is continuous.

## Claims

The nineteen ids are claimed by the entry; tools/paris-civic.ts skips any way another manifest claims (verified: a run reproduces none of them).
The seven civic.json entries for Moufle, Delpech de Chaunot, Nocé, Ségur, Fontpertuis, Boullongne and Évreux were removed.
relation/571726 "Hôtel Arnaud" is at 48.8545 N 2.3660 E (the Marais), not on the square: left alone.

## What it replaces

The earlier overlay "Place Vendôme — the fronts" (`vendomeFronts`, bugs/vendome.ts, in bugs.json) is removed from bugs.json: it drew the same fronts over the
restyled OSM walls and would double this. Its builder file stays. The restyle region "Place Vendôme — facades" (paris.json) is untouched; the claimed ids
are replaced at runtime. `shadow: false`, as the overlay had, or a 150 m shadow blob falls on the square. `BIG.placeVendome` 30k in tests/landmarks.test.ts is new.

## Checks

- `tests/place-vendome.test.ts`: builds finite geometry (26k triangles, ceiling `BIG.placeVendome` 30k in landmarks.test.ts), claims exactly
  `VENDOME_REFS`, and no civic entry shadows them.
- Shots (`CITY=paris-centre sh tools/shoot-landmark.sh`, bearing = camera side): NW front -239.4 810.7 / 123; NE-SE cut corner -107.8 798.4 / 258;
  NE end -173 849.6 / 213; overview HEIGHT=110 PITCH=55 at the column. Compared against the 2019 panorama: same range-and-pavilion rhythm.

## Known flaws

- The entry is `stone: false` (smooth walls, like gabriel-palaces): the rustication is only drawn grooves; windows have no glazing bars.
- One roof height for everything (25 m): the taller back wings (Delpech 28.9 m in OSM) are cut to it.
- No modillions, no relief in the pediments beyond a disc, no shop signs, no flag on the Chancellerie.
- The back walls are generic (plain, 4 rows of windows).


<!-- ======== MODEL-PLACE-VOSGES.md ======== -->

# Place des Vosges: how the builder was measured

`src/render/landmarks/paris/place-vosges.ts` (outlines and fronts in `place-vosges-plan.ts`), entry "Place des Vosges — the 36 pavilions" in
public/landmarks/paris.json (`procedural: placeVosges`, `madeBy` claude-sonnet-5-5), test `tests/place-vosges.test.ts`. One builder draws the
36 houses of Henri IV's square (nine a side) as one design and raises each claimed OSM outline behind them as plain walls. Plan metres east/north
of the garden's centre (48.8556179 N, 2.3655421 E), like the Vendôme entry.

## Sources

1. **OSM**, read off cache/osm/ile-de-france-latest.osm.pbf with osmium (`extract -s smart`). The square is 140 m between its garden-facing
   fronts, turned 13.8° to the grid. OSM maps each arcade as a `building:part` strip (min_level 1) 5 m deep over an open gallery, while the
   building outlines start at the garden-side edge of the strip: the fronts are the strips' inner edges, fitted per side and crossed for the corners
   (141.1 / 140.2 / 140.0 / 141.9 m). Strip widths show nine houses to a side (south 15.7 m, west 14.5 m, east 14.7 m, north 15.6 m); the Roi and the
   Reine are the middle house (passages at 70.9 m and 70.1 m along, from the Rue de Birague and Rue de Béarn ways). The two north corners are
   streets (the west and east fronts stop 9.7 m short of them): the model leaves them open.
2. **IGN LiDAR HD MNS** (tools/ign-mns.ts, radius 100 m): ridges stand 24–25 m over the pavement, the Pavillon du Roi 25–26 m. The eaves, 14.6 m,
   are not from the lidar (I could not register its grid to the square in time): they follow the restyle region's old figure (14 m) and the photographs'
   ratio of wall to roof, so the roof is 10 m high on a 13.2 m depth: the "very steep" slope (about 54°).
3. **Commons photographs** ("Place des Vosges 2013": the Pavillon du Roi from the garden, houses either side; "Immeuble sur la Place des Vosges":
   one elevation): arches a window bay wide, tall first-floor windows over a balustrade with alternating triangular and flat hoods, shorter second-floor
   windows with a keystone, stone string courses and quoins at the house ends, a stone cornice, slate roofs with a row of pedimented dormers over the
   cornice and a smaller row above, tall stacks at the party walls; the Roi: five bays (the houses four), a great arch between two small doors, taller,
   hipped.

## What is drawn

| element | rule |
| --- | --- |
| arcade | `ARC_D` 4.8 m deep gallery, arches `ARCH_FRAC` of the bay to `ARCH_H` 4.35 m, soffits, dark back panel, courses on the piers, string course at `G` 5.3 m |
| upper wall | brick (per-house tone), first floor 6.4–9.4 m with balustrade and hood, second 10.9–13.3 m, string between at 10.2 m, quoins `QUOIN` up both ends, frieze and cornice to `EAVES` 14.6 m |
| roof | gabled per house, ridge `RIDGE` 24.6 m, overhang `OVER`; coping beams on each party wall; a stack on the ridge at each party wall |
| dormers | a pedimented one per bay, a round-headed smaller row above on alternate bays |
| Pavillon du Roi / de la Reine | `PAV_EAVES` 16.3, `PAV_RIDGE` 26.4, five bays, hipped roof, great arch (3.8 m) + two doors, three stacks |
| backs | every claimed outline (courtyards kept) to `BACK_H`, plain brick with four rows of windows, slate cap; its edges on a front are the facade's |

## Claims

59 refs (26 building outlines and 33 `building:part`s): the 22 hôtels named on the square (Montbrun, Montmorin, Regnouart, Coulanges, Pierrard, Chaulnes,
de la Salle, Dyel des Hameaux, Chabannes, Marchand, d'Asfeldt, Châtillon, Lafont, Clermont-Tonnerre, d'Angennes de Rambouillet, Laffemas, Richelieu,
l'Escalopier, Vitry, Tresmes, Fourcy, Ribault) plus the Pavillon du Roi, the Hôtel d'Espinoy et Pavillon de la Reine, Genou de Guiberville and
two unnamed outlines, and every arcade strip. The 22 civic.json `parisCivic` hotel entries for the named ones were removed by hand. Left alone: the Hôtel de
Sully (own court model, touches the square at one corner). Claimed afterwards: no. 6, Hôtel Arnaud ou de Rohan-Guéménée (relation/571726, the Maison de Victor Hugo, between Regnouart and Fourcy; first mis-filed as "on the Rue de Birague, not the square"): a plain back at the lidar wall head `h` 13.6 m; its civic.json entry removed by hand.

## What it replaces

The old look was the "Place des Vosges" restyle region (generic OSM buildings re-dressed in the `vosges` style by `restyles`): its buildings are replaced at
runtime by this entry's claims. The region stays for whatever it still catches (unclaimed back buildings within 16 m). No overlay in bugs.json drew these fronts.
`shadow: false`, as for Vendôme. `BIG.placeVosges` 34k in tests/landmarks.test.ts (31k triangles).

## Checks

Shots (`CITY=paris-centre sh tools/shoot-landmark.sh`, bearing = camera side, `HEIGHT=14`): south front/Roi `2438.7 -611.6 13.8 3 1`
(refs/place-vosges/south-roi-medres.png), east front `2524.5 -560.3 283.8 1.6 1` (east-medres.png), NE street gap `2541.4 -491.6 238.5 2.2 1`,
top-down `HEIGHT=150 PITCH=88` at `2456.2 -543.5`. Compared with the 2013 Commons view: same rhythm of arcade, brick storeys, steep roofs and a taller
hipped Roi.

## Known flaws

- Flat colours, no brick texture; the arcade piers read dark grey in shadow.
- The Roi and Reine are not projecting avant-corps and have no sculpted medallion; the pediments are plain triangles.
- Eaves heights are photo-derived, not lidar-measured; one height for all 34 ordinary houses.
- The generic passage vault (`passages.ts`) draws its own portal inside the great arch, a little smaller.
- The hôtels' courtyards and rear wings are plain walls with a flat slate cap.
- Corner houses meet at a point; their wrap-around is not modelled.


<!-- ======== MODEL-PLAISANCE.md ======== -->

# Temple protestant de Plaisance (95 rue de l'Ouest, Paris 14e)
- OSM way/79688125 (Paroisse de Plaisance); builder `templePlaisance` in `src/render/landmarks/paris/protestant.ts`, registered in `procedural.ts`, entry in `public/landmarks/paris/protestant.json`. The generic parisCivic entry for the same way was removed from `civic.json`.
- Front: the NW end (OSM edges 3-4, 10.7 m), outward 320 deg, on the narrow rue de l'Ouest, a free-standing-looking gable between a brick block and the lycee.
- Refs: `refs/plaisance/front.jpg`, `doors.jpg`, `doors-a.jpg` (Commons: "Temple de Plaisance @ Paris 14", "CF4529 Paris 14e rue Ouest n95 rwk", "Entree du temple de Plaisance au 95 rue de l'Ouest").
- Modelled: buff ashlar gable, three arched doors (black, black, blue) with hoods and inscription bands, pilaster strips, 3 square + 3 round-headed windows, oculus, raking cornice, cross; nave prism with slate ridge from the OSM plan. Constants `PL_*` (photo px measured on front.jpg, 0.024 m/px).
- Shot: `refs/plaisance/shot-front.png` (CITY=paris-centre, target -1134,-2892.7, bearing 320, HEIGHT 5, PITCH 12, lowres).
- Not modelled: side-wall windows (hidden by neighbours), stained glass, door panelling detail.


<!-- ======== MODEL-QUINZE-VINGTS.md ======== -->

# Saint-Antoine-des-Quinze-Vingts (way/94236417)
Builder: src/render/landmarks/paris/catholic/saint-antoine-quinze-vingts.ts. Photos and shots: docs/landmarks/refs/quinze-vingts/.
Street front (cream brick, stone plinth/portal, mansard with 5 dormers) from Commons photos; nave an axis -28.5 deg box (19.4 m wide), ridge steps 16.3/19.5/17 m from the IGN MNS. The 27 m mass at the west corner of the outline is a neighbour's wall, not drawn as a tower.
Fix after first shot: one 18.5 m ridge exposed a tall gable over the mansard; replaced by stepped ridges.


<!-- ======== MODEL-REDEMPTION.md ======== -->

# Temple de la Rédemption (2026-11-04, claude-sonnet-5-5)

OSM way/69220900 (Lutheran, 16 rue Chauchat, Paris 9e, MH 1958; OSM ring 29 pts, ~37 x 28 m). Builder `templeRedemption` in
src/render/landmarks/paris/protestant.ts (RD_* constants), registered in procedural.ts, entry in public/landmarks/paris/protestant.json
(front 272 = west, the rue Chauchat side). The `parisCivic` entry for the same way was removed from civic.json.

Refs (Commons): refs/redemption/P1030037_Paris.jpg (front from the south-west, behind an iron railing: visible from the street),
Plan_du_Temple.jpg (plan, E-W nave about 2:1, apse at the east), Paris_9___Temp.jpg, P1220820_Paris.jpg. Shot: refs/redemption/shot-final.png
(in-city, lowres, bearing 268, HEIGHT 12; street-level cameras are walled by the flats).

Modelled: stone front block and OSM rear plan, cornice, slate gable roof, pediment with raking cornice, colossal voussoir arch, recessed
tympanum, two-column portico with inscribed entablature and segmental cap, round-headed red door, flank rustication courses, plinth and
iron railing, ridge lantern with pyramid cap and cross, round-headed windows on the long OSM walls.
Not verified / risks: all heights and widths are photo-scaled guesses (arch radius, eave 9 m, pediment 3.6 m; tune RD_*); the OSM front
is notched (recessed 3 m mid-span) and the model squares it off at the west extreme; side windows and the rear roof are guesses
(no photos of them); the lowres shot is too small to judge arch voussoir detail.


<!-- ======== MODEL-REFUGE-MAIRIE15.md ======== -->

# Cité-refuge de l'Armée du Salut and Mairie du 15e (audit builds, 2026-12-07)

- `audit/refuge.ts` `citeRefugeArmeeDuSalut` (way/79084623, front 160 exactFront): corners are world metres mapped by `fit.toLocal`; tunables in `T`. Photos: Commons "Paris Rue du Chevaleret Armée du salut 001", the 3-D print of the model. Heights guessed (8 storeys).
- `audit/mairie-15e.ts` `mairie15e` (way/14334969, front 66 exactFront): front run read from the ring's min-z points; hipped slate roof over the whole ring. Photo: Commons "Mairie du 15e 140201 1".
- Superseded parisCivic entries removed from civic.json.


<!-- ======== MODEL-RENCONTRE.md ======== -->

# Temple protestant de La Rencontre (way/63203792), slug `rencontre`
Rue des Petits-Hôtels, Paris 10e. Builder `templeRencontre` at the end of src/render/landmarks/paris/protestant.ts; entry in public/landmarks/paris/protestant.json; the generic parisCivic entry was removed from civic.json.
- Refs: docs/landmarks/refs/rencontre/ref1-3.jpg, ref6.jpg (Commons, EPUDF photos and a street view). 1960s street front: travertine spandrels, deep rough-cast concrete fins over the upper storeys, black marble ground floor, barred gate, glazed door, shuttered window.
- Plan from the OSM ring (12 x 27 m); front = the 12 m north edge. Storey count (4 over a ground floor, 17.2 m) is a guess from the neighbours; the left/right order of gate and door is unverified.
- Tunables: RE_* constants (fins count/depth, storeys, door/gate u ranges).
- Final shot: docs/landmarks/refs/rencontre/shot4.png (front faces the street; no flip).


<!-- ======== MODEL-SAINT-ESPRIT.md ======== -->

# Église du Saint-Esprit (avenue Daumesnil, 12e)

Builder `saintEspritDaumesnil` in src/render/landmarks/paris/audit/saint-esprit.ts; entry in public/landmarks/paris/audit.json
(claims way/130906379 and the dome part way/228429036); the generic `parisCivic` eglise entry was removed from civic.json.

- **Measured** (IGN lidar MNS, refs/saint-esprit-daumesnil/lidar-uv-axis36.txt, the grid resampled in the nave frame,
  axis 36 deg from east): dome crown 37 m at u -5.5 v 1.5 (the OSM dome part sits ~4 m SW of the lidar's crown),
  27 m crossing plateau, narthex 20-25 m, aisles/choir 14-17 m, tower body ~42 m, spire point ~60 m at e,n (27, 28).
- **From photos** (refs/.../photos.jpg, Commons category): red-pink brick, verdigris dome on a low drum with small
  windows, square brick tower with tall slots, two setbacks and a concrete spire with a cross; arched glazed portal.
- **Guessed**: window counts and sizes, the link block between narthex and tower, the tower's turn (55 deg, from the
  OSM lobe), cross height, where the main entrance sits relative to the tower.


<!-- ======== MODEL-SAINT-JACQUES-NEUILLY.md ======== -->

# Église Saint-Jacques, Neuilly-sur-Seine (2026-11-05, claude-sonnet-5-5)

OSM relation/1221234 (building=church, wikidata Q20962772, 167 bd Bineau; AUDIT-CATHOLIC #227, nothing else claims it).
Builder `saintJacquesNeuilly` in src/render/landmarks/paris/catholic/saint-jacques-neuilly.ts; entry in catholic.json
(front 56 = outward normal of the NE front). Photos (Commons, Wikidata P18 and search): refs/saint-jacques-neuilly/.

Gate: hemmed in by tall blocks (SE 28 m, N 16 m) but the brick front shows from the street; passed. The footprint is
~29 x 23 m with a small slot hole (ignored). Nave axis 213.9 deg, front at u=-9.2. IGN MNS (tools/ign-mns.ts): nave ridge
12 m on the centre line, side wings/annex ~7 m, nothing above 13 m (front gable apex taken as 13 from the photo).

Modelled: dark-brick walls, slate nave, flat tar roof over the whole footprint (cap), pointed portal with stepped surround,
two tall lancets, belfry with two louvres, stepped gable with four small arches, IHS and cross, corner turrets with
gable caps, round window and doors in the wings, flank lancets and round windows, steps.
Not modelled: brick banding (colour only), the real interior courts of the annex, rear/side detail (hidden by neighbours),
exact turret caps. Final lowres shot: refs/saint-jacques-neuilly/final-front-lowres.png.


<!-- ======== MODEL-SAINT-MARCEL.md ======== -->

# Église luthérienne Saint-Marcel (way/60209197), slug saint-marcel

24 rue Pierre-Nicole, 5e. Builder `egliseSaintMarcel` at the end of `src/render/landmarks/paris/protestant.ts`; entry appended to `public/landmarks/paris/protestant.json` (front 117, madeBy claude-sonnet-5-5); the parisCivic entry for the way removed from `civic.json`.

- Refs: `docs/landmarks/refs/saint-marcel/` (Commons: "Paris, Église luthérienne Saint-Marcel (1)", "Église Évangélique Saint Marcel ... 2025-04-27 - 1/4", "Église évangélique Saint-Marcel, Paris 24 January 2016"). Commons geosearch not used; found by name.
- Plan: OSM ring, front = the 10.4 m ESE edge (pulled 0.18 m inside). Model stays inside the ring.
- Modelled: ashlar front, plinth, string course, cornice, inscribed round portal, two shuttered window pairs, big arched window + pairs above, slate mansard with two dormers, central gable with blind arcature, bellcote with cross. Rear is a plain slate-topped block (no photo).
- Tunables: SM_* constants (heights, window offsets, gable half-width).
- Final shot: `refs/saint-marcel/shot-front2.png` (medres, HEIGHT=4 PITCH=8, dist 0.5, bearing 117).


<!-- ======== MODEL-SAINT-PAUL-MONTMARTRE.md ======== -->

# Église luthérienne Saint-Paul de Montmartre (way/148524233)

90 boulevard Barbès, Paris 18e, Aug. Rey, 1896. Builder `templeSaintPaulMontmartre` in `src/render/landmarks/paris/protestant.ts`;
entry in `public/landmarks/paris/protestant.json` (front 270, west onto the boulevard). The generic parisCivic entry for the same way was removed from `civic.json`.

- Refs: `refs/saint-paul-montmartre/p1.jpg` (front), `p3.jpg` (gable detail, inscription), Commons "Église Saint-Paul de Montmartre (Paris) 1-3".
- Modelled: gabled portal hood with round arch, wooden door and the ÉGLISE S^T PAUL frieze, tall window between twin colonnettes under a stepped gable, red-cross window and twin arched windows in the side bays, iron railing, slim octagonal stone spire, slate gable roof over the OSM body.
- Front plane x=1305.4 (the most forward wall of the ring); the rest of the front is up to 0.9 m behind it.
- Tunables: `SPM_*` constants (heights, tower width, door, hood, window, spire, railing, photo scale `SPM_MX`).
- Not modelled: plane trees (the street trees come from the city), side/rear walls detail, the south strip's gate, stained glass.
- Shot: `refs/saint-paul-montmartre/shot-front.png` (`CITY=paris-centre SHOTS_LOWRES=1 HEIGHT=3 PITCH=10 sh tools/shoot-landmark.sh 1305.4 3381 270 0.3 4 ...`).


<!-- ======== MODEL-SAINT-PIERRE.md ======== -->

# Église luthérienne Saint-Pierre (55 rue Manin, 19e)

- OSM: way/63224657 is the church (named, wikidata Q60384798); way/63234762 is the neighbouring apartment block (not used). Flush on the street, between apartment blocks, visible.
- Refs (Commons): `refs/saint-pierre/ref1-6.jpg` (ref2 and ref1 read; ref4 geotagged 48.88098,2.38017).
- Builder: `egliseSaintPierre` in `src/render/landmarks/paris/protestant.ts` (constants `SP_*`); manifest entry in `public/landmarks/paris/protestant.json`; registered in `procedural.ts`; the parisCivic entry for way/63224657 was removed from `civic.json`.
- Modelled: brick facade over a stone ground storey, twin windows either side of an arched portal with gold tympanum and lettering band, grey timber hood, brick gable (4.4 m) with stone rake bands, oculus and cross, slate side roofs with dormers. Front faces bearing -15 (NNW); checked in a shot and top view: no flip.
- Not modelled: sides and rear (not photographed; plan taken from the OSM ring, flat-topped slate box behind the gable bay); hood is flat on the face, not projecting, to stay inside the ring (decor stands at most 0.16 m proud).
- Risk: in the game the ground in front of the church shows as lawn rather than street.
- Shot: `CITY=paris-centre SHOTS_MEDRES=1 HEIGHT=4 PITCH=8 sh tools/shoot-landmark.sh 3499.5 2296 -15 0.55 0 shot2.png`


<!-- ======== MODEL-SAINTE-CECILE-BOULOGNE.md ======== -->

# Église Sainte-Cécile, Boulogne-Billancourt (relation/1074310)

Builder: src/render/landmarks/paris/catholic/sainte-cecile-boulogne.ts; entry in public/landmarks/paris/catholic.json.
Frame: u from the north front (outward normal bearing ~340) toward the south apse, AXIS_DEG -70; ring from the local pbf.
Heights from the IGN MNS (refs/sainte-cecile-boulogne/grid.txt, bands.png): nave eave ~14.6, ridge 16.5; wings 7-9 m.
Photos (Commons, "Boulogne-Billancourt - Église Sainte-Cécile - 1/2", Façade de l'église Sainte-Cécile): ph1.jpg, ph3.jpg.
Final shot: refs/sainte-cecile-boulogne/final-front-lowres.png.
Weaknesses: the real front is ~20 m tall above the courtyard by photo (scaled to the lidar 16.5 m); west wing is narrower than
the east in the lidar and modelled so; the south-half widening and apse are simplified from the height bands; no side-door
mouldings, no interior of the crypt arch; only the front was compared to a photo.


<!-- ======== MODEL-SAINTE-MARIE-BATIGNOLLES.md ======== -->

# Église Sainte-Marie-des-Batignolles (OSM way/75750389, MH 1975)

Builder: src/render/landmarks/paris/catholic/sainte-marie-batignolles.ts (`saintMarieBatignolles`), entry in public/landmarks/paris/catholic.json. Made 2026-11-05 by claude-sonnet-5-5.

- Photos (Commons, geosearch 13-28 m): refs/sainte-marie-batignolles/way-75750389-0{1..4}.jpg (03/04 are the portico front).
- Lidar: refs/sainte-marie-batignolles/mns/ (grid.txt, bands.png, relief.png; the raw tifs were deleted). Church frame: origin 0.7 E, -3.9 N of 48.8868, 2.3179; u from the front (south-east) toward the apse, AXIS_DEG 138.6.
- Measured: portico ridge ~9.5 m, aisle wings 9-10 m, nave eave 15 / ridge 17.3 m (shallow zinc), full-width choir block u 12..22 at 15-17 m, chevet 6.5 m with a 13 m apse. Footprint 48 x 25 m, portico 8 m wide, 3 m deep.
- Shots: refs/sainte-marie-batignolles/shots/ (front.png 350x200, top.png).
- Weaknesses: the aisle and choir windows are guessed (no photo of the flanks); the apse is a half-octagon, the real chevet is not photographed; no railing along the street; the 180-degree ring fit relies on the portico notch in the OSM outline (checked in the top shot).


<!-- ======== MODEL-SAINTE-ROSALIE.md ======== -->

# Église Sainte-Rosalie (13e, OSM way/78407279)

Builder: src/render/landmarks/paris/catholic/sainte-rosalie.ts (entry in public/landmarks/paris/catholic.json). Footprint from the local OSM way (43 nodes);
heights from IGN LiDAR MNS minus MNT (nave ridge ~16.5 m, eaves ~11 m, side annex ~9 m; a 26 m apartment block stands on the north side).
Photos (Commons, refs/sainte-rosalie/): Bd_Blanq.jpg (front block + crenellated stone gable), __glise_.jpg (flank with round windows).

Built: two-storey cream-rendered street block with arched doors and shuttered windows; stone gable over it with crenellated raking edge, pinnacles, rose and lozenge;
slate nave with round flank windows; lower side annex; plain east end.
Weaknesses: tightly walled by apartment blocks so hard to see from the street; apse and stepped side walls simplified; shutters and rear details not modelled; AXIS_DEG -55 is estimated from the footprint edges.


<!-- ======== MODEL-SCIENCES-PO.md ======== -->

# Sciences Po campus (7e)

Builders `src/render/landmarks/paris/schools/sciences-po.ts` (`sciencesPoGuillaume`, `sciencesPoSaintThomas`), shared
pieces in `sciences-po-kit.ts`, test `tests/sciences-po.test.ts`, entries in `public/landmarks/paris.json` (madeBy
claude-opus-5-5). way/64658247 was taken out of the "Sciences Po: Saint-Guillaume" restyle in `paris/batch2.json` (the
restyle keeps way/64658211 and relation/1492296). Triangles: 13.7k and 23.2k (the landmark ceiling is 25k).

Each site is built in its own frame (x along the main axis, z 90 deg anticlockwise) and turned by a pure rotation
(`seat`). The entry puts the model's base at the lowest ground under its footprint less 0.5 m; `seat` lifts the whole
model so the show door stands on the ground (`fit.groundAt`), and each court floor sits just over the highest ground
under it, covering the city's own lawns and paths there. Walls run 3 m below the door's ground.

Drawn:
- No. 27: the 48 m street front, 14 bays: a rusticated ground floor with barred segmental windows; three round-arched
  portals with archivolts, keystones, chasse-roues, black scroll grilles, radial fanlights, and "SciencesPo" with the
  badge on the centre transom; "27" and a brass plate; étage-noble casements on iron balconies under little cornices;
  a continuous third-floor balcony; a modillion cornice; a slate mansard with alternating dormers and chimneys; the
  EU flag, the tricolour and a red banner over the door. Behind it: the middle block, its garden front (arched ground
  floor, dormers on the slope); two light courts with pitched glass roofs at 5-6 m; the flat-roofed west wing with roof
  lights; the arcaded garden gallery with its balustrade; the garden wing.
- 1 Saint-Thomas: the pavilion on the place: a rusticated ground floor; the arched door with its fanlight, shell
  keystone, panelled grey-green leaves, four steps and iron rails; a blind arched door; a barred window; "SciencesPo /
  1 SAINT-THOMAS"; the blue "1" and street plaques; a balconied arched window with the tricolour; quoins; a modillion
  cornice; the curved pediment with a relief and an oculus; œil-de-bœuf dormers; the pier and iron gate across the
  passage. The mansard wings have pedimented dormers every second bay. The Cour Sébastopol has its cloister arcade, two
  rows of windows and a parterre of four box-edged lawns round a clipped conifer. The big court has pale paving; the
  dug-out garden's two skylight bands, five planted strips with stone steps between, and parapets; the Pavillon de
  l'Innovation, with bevelled slabs, a set-back glass skin with the columns behind it, open pivot panes and a planted
  roof rim; a glazed stair canopy. The three hipped wings, the low corner pieces, and the gateway from the passage are
  also drawn.

Trees: the garden at no. 27 (planes to the north, oaks to the south) and the novitiate's north-east court are
`Grove`s, pushed as MeshBuilder decks after the rotation (into() does not carry decks), so the city's park planting
grows them (A_GROVES, B_GROVES).

Shots (refs/sciences-po/): guillaume-street.png, guillaume-portals.png (taken before the ground seating),
guillaume-oblique.png, guillaume-garden.png, saint-thomas-place.png, saint-thomas-pavilion.png, saint-thomas-court.png.

Flaws and guesses:
- No. 27's upper storeys, the roof, the bay count and the garden façades were never photographed: they are drawn from
  the lidar and OSM, plus Paris convention (the continuous balcony, the dormer rhythm).
- The 1 Saint-Thomas wings off the place and the courts' upper elevations follow the 2018 cloister photo and the
  aerial. No glass court roof is drawn, because none was verified.
- The north-east court of the novitiate (no OSM parts) is only planted; the narrow building the orthophoto shows in it
  is not drawn. The church is its own entry (catholic.json).
- The place wing's long side on the 4 m passage has not been shot close up.
- The flags hang edge-on to the wall, so they read from down the street and are slivers head-on.
- The court floor is flat, so it can stand up to the ground's fall above the lowest corner.

## Measurements

Photo evidence: refs/sciences-po/PHOTO-NOTES.md (Commons, 10 images; no photos of the 2022 renovation, no glass court roof verified).
Lidar: tools/ign-mns.ts (IGN LiDAR HD MNS), heights in metres above ground. OSM from the local pbf (osmium).
Local paris-centre coordinates: x east, z north, origin 48.8605 N 2.332 E.

## Site A: 27 rue Saint-Guillaume (way/64658247, 4 levels + roof level)
Lidar centre 48.85401 N, 2.328586 E (local x -250.0, z -717.6). Frame: u along rue Saint-Guillaume toward the NE
(48.7 deg ccw from east); v = 90 deg ccw from u (points NW, toward the street). A builder with z pointing into the
block needs TURN = 48.7 + 180 deg, a pure rotation, so the plan is not mirrored.
- Street centreline v ~ 25; street front at v = 20.5, u -20..28 (48 m frontage).
- Front block v 9..21, roof 20-23 m (eaves about 18 m).
- Two light courts behind the front with low roofs at 5-6 m (halls): u -10..-4, v 0..6; and u 11..17, v 0..12.
- Middle block v -9..0, u -1..32: 17-19 m.
- West back wing (along Maison de Verre) u -13..-4, v -42..-6: 22-23 m.
- Garden ("Jardin de Sciences Po", way 1535883184 area) u 0..41, v -72..-8: lawn and trees.
- way/64658259 (university) u 24..52, v -26..-10, 11-15 m: wing along the garden's north side.
- Neighbours left on the generic/restyle: rel/1492296 (south of the garden, 19-22 m), 54 rue des Saints-Pères, Maison de Verre.
- Street front (photos): three round-arched portals with black scroll grilles, "SciencesPo" on a black transom bar in the
  centre arch, "27" left of the left arch; stringcourse at first-floor sill; single black iron balconies, tall casements,
  bay pitch about 3.3 m; flags at the entrance. Stone #d8cdb0. Upper storeys and roof not photographed.

## Site B: 1 Saint-Thomas (rel/1002118, Noviciat des Dominicains)
Lidar centre 48.856141 N, 2.32845 E (local x -260, z -482). Frame: u along the main wing (56.5 deg ccw from east, bearing
33.5 = NNE), v 90 deg ccw from u (WNW, toward the church).
- Wing 338610244 (4 lvl, mansard, 17-19 m): u -44..42, v 4.4..12.9 (to v 17.8 west of u -3): the spine.
- Wing 338610249 (4 lvl, mansard, 18 m): u -44..-32, v 17..52: the place front (pavilion at the church end).
- Wing 338610250 (4 lvl, mansard, 18 m): u -3.7..9.2 (13.4 at the north end), v 8.7..61, to the church's east end.
- Cour Sébastopol (the cloister): u -32..-3.4, v 17.5..46.8; arcaded ground floor, 2 rows of windows, slate mansard with
  pedimented dormers. Planted.
- 338610246 (2 lvl, flat, 10 m): u -32..-3.6, v 46.7..51.7, against the church's south side.
- Large court (Gribeauval): u -36..35, v -42..4.4; excavated, stone bleachers below grade (Architectural Record).
- Le Pavillon / Pavillon de l'Innovation, way/148485099: u 12..27, v -30..-8; lidar 10 m flat.
- Wing 338613289 (3 lvl, hipped, 12-15 m): u -36..35, v -53..-41.
- Wing 338613290 (3 lvl, hipped, 14 m): u -44..-36, v -42..-6.
- Wing 338613293 (3 lvl, hipped, 10-11 m): u 34.5..43, v -47..-6.
- Flat corner pieces 338610248 (u 35..42, v -6..4, 6-10 m), 338613291 (u -44..-36, v -53..-42, 10 m),
  338613292 (u 35..43, v -53..-46, 9 m).
- The church (way/63536576, catholic.json) interlocks with the north ends: u -36..23, v 51..80.
- Place front (photos): pavilion about 12 m wide, 3 storeys + slate mansard; round-arched door with a fanlight, doors #3c4040,
  steps with iron rails, quoins, a curved segmental pediment with an oculus, "SciencesPo / 1 SAINT-THOMAS" lettering. The
  return toward rue de Gribeauval has 6-7 pedimented dormers and tall arched ground-floor windows.

## Not modelled
13 rue de l'Université (Site René Rémond) and 56 rue des Saints-Pères: no photographs; they stay on the generic/restyle.


<!-- ======== MODEL-SOUBISE.md ======== -->

# Hôtel de Soubise (Archives nationales), main mass

Builder `hotelSoubise` (src/render/landmarks/paris/audit/soubise.ts, helpers in hotel-kit.ts); entry in public/landmarks/paris/audit.json
replaces OSM relation/3371164 (outer ring + the court as its hole, simplified to 0.9 m, plan frame at 48.86036 N 2.35759 E).
The court (soubiseCourt, an `on` entry in paris.json) is untouched and stays. Hôtel de Rohan is hotel-rohan.ts (not duplicated).

Measured: OSM outline; IGN lidar MNS (head block ridge 20-23 m, side wings 13-17 m, colonnades 5-9 m).
From photos (Commons "Hotel de Soubise cour d'honneur 1", "Courtyard, Hôtel de Soubise, Paris 9 June 2017"): stone, two tall storeys, slate roof.
Guessed: bay width, head-block depth (14.5 m), no dormers, plain street fronts (no Clisson gate).
Tunables at the top of soubise.ts.


<!-- ======== MODEL-ST-HONORE-EYLAU-NOUVELLE.md ======== -->

# Église nouvelle Saint-Honoré-d'Eylau (2026-11-04, claude-sonnet-5-5)

Builder `saintHonoreEylauNouvelle` in src/render/landmarks/paris/catholic/saint-honore-eylau-nouvelle.ts; entry in
public/landmarks/paris/catholic.json (OSM way/112237139, front 260.7 = west). Photos: docs/landmarks/refs/st-honore-eylau-nouvelle/
(Commons "Église Saint-Honoré-d'Eylau (église nouvelle) - 1 / - 3"). AXIS_DEG 9.3; u runs west front to east end.

- Plan from the OSM outline: 60 x 27 m, straight west wall (the front), lobed east end; building:part 13 m nave strip
  (10.7 m wide) and 7 m aisles. IGN lidar was NOT fetched; ridge 15.4, facade apex 16.4, bell gable 22.6 are read off the
  photo (door ~4.6 m for scale) and are the least certain numbers.
- Modelled: ochre brick with pale bands and piers, raking gable front with five round-arched doors, a frieze of ten gold
  mosaic-saint arches, three tall dark-blue windows, a three-bell gable and cross; nave clerestory under slate, lean-to
  aisles with round-arched windows and buttress piers, lower east block.
- Geometry fixes after comparing with the photo: the gable triangle was missing (wrong `gable` axis argument), the two
  inner piers now rise to the coping with caps.
- Not modelled: sawtooth wall nodes (OSM noise), the real aisle roof pitch, mosaic figures, brick polychromy, the east lobe's
  true shape (a plain box).


<!-- ======== MODEL-ST-JACQUES-HAUT-PAS.md ======== -->

# Église Saint-Jacques-du-Haut-Pas (2026-11-04, claude-sonnet-5-5)

OSM way/60279510 (church, wikidata Q65326) and way/1457837352 (building=yes, a street block beside the front, drawn as a
plain 19 m block). Builder `saintJacquesHautPas` in src/render/landmarks/paris/catholic/saint-jacques-haut-pas.ts, entry in
public/landmarks/paris/catholic.json. Nothing else claimed either way (AUDIT-CATHOLIC.md #68).

Photo: Commons category "Église Saint-Jacques-du-Haut-Pas (Paris)" infobox facade (refs/st-jacques-haut-pas/facade-commons.png).
Measured (IGN MNS, bands.png/grid.txt; axis -22 deg from east, front to the ESE on rue Saint-Jacques): nave ridge 22 m, eave
17.5, aisles ~10 m, choir/ambulatory block ~11 m, tower at the south corner 33-36 m.

Modelled: nave + lean-to aisles with round windows, front with pedimented tetrastyle portico, round window over it, aisle bays
with door and oculus, four-stage tower (clock, louvred belfry) with low pyramid roof and cross, choir block, north annexes.
Geometry change after comparing a shot to the photo: tower raised to a flat-topped 32.5 m stone shaft (photo shows no tall
spire) with an extra string course; portico pediment pushed forward in a darker tone so it reads.
Not modelled: portico detailing, the true choir/apse shape, north-side chapels, the ambulatory roofs, tower quoins.


<!-- ======== MODEL-ST-JEAN-DEUX-MOULINS.md ======== -->

# Église Saint-Jean-des-Deux-Moulins (2026-11-04, claude-sonnet-5-5)

185-187 rue du Château-des-Rentiers, 13e. OSM way/962298895 (building:part, the church; wikidata Q3582061) and way/79083142
(building=apartments, 11 levels, whose cadastre outline wraps the church). No other entry claimed either id. Builder
`saintJeanDeuxMoulins` in src/render/landmarks/paris/catholic/saint-jean-deux-moulins.ts; entry in catholic.json (front 63 =
the hall's NE end wall). Shared helpers now in catholic/common.ts (`churchKit`), used by all three Catholic builders.

Gate: passes, but it is a small church: visible from the street behind a hedge and green railings (refs p1-p4.jpg from
Commons: "Paris 13e - Église Saint-Jean-des-Deux-Moulins 2", "Église Saint-Jean-des-Deux-Moulins 1/3", Flickr 31861993572).
A low white flat-roofed hall with a white bell tower and cross, built into the foot of a housing slab.

Measured (IGN MNS, refs/lidar/grid.txt, bands.png): hall roof 7 m, slab 33 m, a one-cell 22 m spike at the tower (cross).
Parts and roads from the local pbf. The lidar and the cadastre outlines disagree by ~5-20 m along the slab axis, so the
builder follows OSM (the footprint the game draws), not lidar positions; heights are lidar's.

Modelled: hall on the part's outline (7 m, parapet), 12 window boxes on the long side, tower (15 m) with bell bays, wall
crosses and a gold cross, a Marian mosaic figure on the end wall, the slab on its own outline (33 m) with a window grid.
Not modelled: the hedge and railings, the gate, the tower's real height (photo estimate 15 m; lidar 22 m is probably the
cross), the hall's true footprint (smaller than OSM's part per lidar), slab balconies, trees. The slab detail is a plain grid.


<!-- ======== MODEL-ST-JOSEPH-NATIONS.md ======== -->

# Église Saint-Joseph-des-Nations (2026-11-04, claude-sonnet-5-5)

OSM relation/1589962 (building=church, wikidata Q3582132; 176-node outline, ~85 x 65 m bounding box, a long church on a
diagonal). Builder `saintJosephDesNations` in src/render/landmarks/paris/catholic/saint-joseph-des-nations.ts, entry in
public/landmarks/paris/catholic.json. No other entry claimed relation/1589962 (AUDIT-CATHOLIC.md #42: "nothing"). Front 55.5
= outward normal of the west front (the tower end, NE).

Gate: free-standing, visible from the street (tools/commons.ts geosearch gave four photos: tower from the street corner
refs/st-joseph-nations/relation-1589962-02.jpg and -04.jpg, two interiors). Outline from the local pbf (osmium getid -r).

Measured (IGN LiDAR MNS via tools/ign-mns.ts, refs/.../bands.png; axis 34.5 deg from east, tower at the NE end, u=-45):
aisles 9-11 m (v +-13.3), nave 5.5 m half-width with ridge 21 m, transept to v +-16.5 (u -9.5..0.5) ridge 21 m, nave ends
u=31 in a polygonal apse, aisle block ends u=43, tower 7 m square (u -45..-38) with its belfry cornice at ~33 m and the
spire tip at ~50-53 m. Drawn in the church's (u, v) frame, registered by museums/enframe.ts with the outline's hull.

Modelled: buff stone walls, slate nave and transept gables, lean-to aisle roofs, buttress piers, lancet windows, transept
end triples with an oculus, half-octagon apse with slate cone, three portals at the tower's foot, aisle-end portals, string
courses, clocks on three faces, twin louvred belfry openings, four corner pinnacles, octagonal spire with lucarnes.
Not modelled: the front gable's tracery, aisle gablets and oculi, buttress weathering, the real pitch of the lean-tos, the
rear annexes (sacristy) and trees; the spire tip height is from a 2 m grid cell and may be a metre or two low.


<!-- ======== MODEL-ST-PHILIPPE.md ======== -->

# Église Saint-Philippe-du-Roule (8e)
Builder: src/render/landmarks/paris/audit/saint-philippe-du-roule.ts (`saintPhilippeDuRoule`), entry in public/landmarks/paris/audit.json (OSM way/68831257). Replaces the generic parisCivic:eglise entry removed from civic.json.
Measured: OSM outline (nave axis 65 deg from east, ~27 m wide, ~66 m long) in the ring RING; 22 m height from the old entry.
Guessed: portico (four Doric columns, 8.6 m), aisle 11 m, clerestory 19 m, window bays, apse radius; no photo or lidar checked.
Chapelle Baltard (way/68831265) is untouched and remains generic.


<!-- ======== MODEL-ST-THOMAS-AQUIN.md ======== -->

# Église Saint-Thomas-d'Aquin (2026-11-04, claude-sonnet-5-5)

Place Saint-Thomas-d'Aquin, 7e. OSM way/63536576 (wikidata Q3584573). Builder `saintThomasAquin` in
src/render/landmarks/paris/catholic/saint-thomas-d-aquin.ts; entry in catholic.json (front 208.3 = outward normal, SSW).
Refs: docs/landmarks/refs/st-thomas-aquin/ (Commons photos way-63536576-0N.jpg, lidar/grid.txt + bands.png, ms/ model shots).

Measured (IGN MNS, church frame axis 61.7 deg): nave ridge ~28 m, aisles ~13 m, transept ~24 m (first pass), choir ~17 m,
front pediment apex ~28 m (photo scale 27 px/m). Front 28 m wide: six engaged columns below (entablature 12.9 m), four
paired above to 24.8 m, clock window, pediment, concave scroll wings with obelisks, cross to 31.5 m.
Geometry fix after comparing shot to photo: transept lowered to eave 18 / ridge 22.5 and trimmed so it does not tower over
the aisles (lidar's 24 m was the crossing, not the arms); scroll wings made stepped solids instead of flat decals.
Not modelled: relief panels, rusticated base, choir details, the neighbouring ministry buildings (lidar 25 m east of the choir).
In-city street shots are blocked by the narrow street; the facade was judged from model-shots --entry views.


<!-- ======== MODEL-STE-JEANNE-CHANTAL.md ======== -->

# Église Sainte-Jeanne-de-Chantal (porte de Saint-Cloud, 16e)

OSM way/87959071 (church) + way/87959097 (independent belfry, tagged height 60, lidar says ~40 m incl. cross).
Builder: src/render/landmarks/paris/catholic/sainte-jeanne-de-chantal.ts (`sainteJeanneDeChantal`), entry in public/landmarks/paris/catholic.json.
Romano-byzantine, 1933-38 Julien Barbier (restored Nicod). Photo: refs/ste-jeanne-chantal/front.jpg (Commons/frwiki, 2009).
Measured: OSM building:parts (front block gable 15 m, nave 15 m, transept 15 m, dome 25 m, chevet 8 m, chapels 8-10 m, baptistery pyramidal 8 m), IGN MNS grid (refs/.../grid.txt, 2.5 m cells, trees inflate flanks to 12-18 m).
Frame: AXIS_DEG 123.5 (u front->apse NW, v left of u: tower at +v, baptistery at -v); front bearing 146.
Weaknesses: no ribs on the dome (stacked zinc frusta alternating tone), louvres/windows are decals, side chapel and presbytery wing are plain hipped boxes, doors and recess guessed from one photo.
Shots: refs/.../shot-front2.png (lowres, from the plaza side), shot-aerial1.png.


<!-- ======== MODEL-SWEDISH.md ======== -->

# Église suédoise / Svenska kyrkan (way/137884622), slug `swedish`
9 rue Médéric, Paris 17e (Tengbom, 1911-13). Builder `egliseSuedoise` at the end of src/render/landmarks/paris/protestant.ts; entry in public/landmarks/paris/protestant.json; the generic parisCivic entry was removed from civic.json.
- Refs: docs/landmarks/refs/swedish/r01.jpg (street gable), r02.jpg (tower, nave roof, arched gate wall), r03-r06 (plaques, porch). Commons "Paris - Svenska kyrkan".
- Plan from the OSM ring: nave 10.7 x 24.8 m with a 3.8 m strip on the south-west flank (tower at its front end, low annex behind). Front = the gable edge facing rue Médéric.
- Tunables: SW_* constants (eave/ridge heights, tower stages, window bays).
- Unverified: gable ground floor and door (hidden by a site hut), heights, tower position along the flank.
- Final shot: docs/landmarks/refs/swedish/shot1.png (front faces the street; no flip).


<!-- ======== MODEL-TOWERS-AUDIT.md ======== -->

# Tour Horizons and Hôtel Méridien Étoile (audit gap, 2026-12-07, claude-sonnet-5-5)

Builders `tourHorizons`, `hotelMeridienEtoile` in src/render/landmarks/paris/audit/towers.ts; entries in public/landmarks/paris/audit.json.
Neither existed (grep of names and OSM ids). Both lie inside paris-centre's detail box (Horizons x -7195, z -3640; Méridien x -3404, z 2117).
The Hyatt Régence Étoile is the separate `hyattEtoile`; the Méridien is OSM relation 1260941 (way/relation ids from the local pbf).

- Horizons (OSM way/83653081, 88.35 m): lidar MNS (tools/ign-mns.ts) shows a ~36x55 m rotated rectangle to 88 m inside a ~27 m U-shaped base. Plan traced in HORIZONS.TOWER. Colours (red/orange stacked bands) are from the brief, no photo checked.
- Méridien: OSM outline plus courtyard ring; MNS gives a 26 m curved wing and a ~125x14 m west slab to 33 m (11 levels). Skin (pale precast, dark ribbon windows) is a guess.
Tunables: HORIZONS / MERIDIEN constants at the top of each block.


<!-- ======== MODEL-TRINITE.md ======== -->

# Église luthérienne de la Trinité (way/78534147), slug `trinite`

172 bis boulevard Vincent-Auriol, 13e. Builder `egliseTrinite` at the end of `src/render/landmarks/paris/protestant.ts`; manifest entry in `public/landmarks/paris/protestant.json`; the generic parisCivic object removed from `civic.json`.

Refs (docs/landmarks/refs/trinite/, Commons, sources.txt): p1 front, p2/p5 rue Godefroy rear.
Modelled: flint gable front (SSE, front bearing 165) with cream quoins and rake coping, traceried pointed window, Tudor-arched porch and brown door, two lancets, fleuron, cross; slate nave roof; rendered rear gable with a pointed window; plaster wings with barred windows; plan from the OSM ring minus the forecourt spur (nodes 3-4-5). Railing and forecourt are outside the ring and omitted.
Tunables: the TR_* constants. Shots: front.png (final), top.png (rear from above), t195.png.
Guesses: heights (eave 8.0, apex 11.2) scaled from the door in p1; rear gable width taken as the nave width (photo shows it narrower).


<!-- ======== MODEL-VERSAILLES.md ======== -->

# Modelling Versailles: the château, the gardens, the park

The box grows to reach Versailles (docs/archive/VERSAILLES.md: detail regions "Parc de Versailles" and "Versailles, the old
town"). This file is the modelling plan and the measurements; builders live in `src/render/landmarks/paris/versailles/`.

## Frame (measured 2026-11-04)

- OSM **relation 1149002** "Château de Versailles" (`building=palace`, 7 inner rings = the courts). Local extract:
  `osmium extract -b 2.08,48.79,2.14,48.83 -s complete_ways` then `tags-filter historic=castle,palace`.
- Minimum-area box: garden front along bearing **22.75**. Builder frame: `rotateDeg 292.75`, +x along the garden front
  (north-north-east), **−z faces bearing 112.75, the Place d'Armes**, +z the gardens. Box centre 48.804578, 2.121154;
  half-sizes 211.5 × 74.7 m. `plan.ts` holds the outline and courts, simplified to 1.2 m (script: closed-ring DP).
- Trial render (model-shots, top) matches the lidar's shape: the corps central projecting west, the long wings, the
  ministers' wings east. Not yet shot from the city (Versailles isn't baked yet).

## Lidar (IGN MNS, `docs/landmarks/refs/versailles/mns`, radius 220 m round 48.80442, 2.12157)

Heights above the MNT's median ground, sampled in the builder frame:

| part | local box | roof |
|---|---|---|
| corps central (Le Vau envelope, Galerie des Glaces) | x −51…20, z −10…74 | median 23, max 26 |
| south wing garden range | x −210…−70, z −40…−13 | 25–26 |
| north wing garden range | x 70…211, z −40…−10 | 24 |
| south wing's east courts | x −209…−80, z −73…−40 | 21, to 28 |
| Chapelle royale | x 28…57, z −74…2 | ridge 30–31 |
| Opéra royal | x 186…199, z −69…−21 | 31–33 |

## Slices

1. **Done**: `versaillesChateau` (palaces.json, `procedural`) — the plan to one cornice (20 m) with three storeys,
   the trophies on the parapet, the chapel and the Opéra as roofed blocks. Tunables at the top of `chateau.ts`.
2. **Done**: the Cour de Marbre (OSM's notch x −12.9…9.9, z 18…47.6) — brick piers, mansards with gilt crests, the
   King's balcony and pediment, the black-and-white marble; seven garden-front avant-corps (`AVANTS`) with columns and
   statues; the chapel's apse at its town end. Still open: the Cour royale paving, the Grille royale, the arched
   rez-de-jardin windows, the Opéra's detail.
3. The terrain: the Fit base is the lowest ground; the château stands on a terrace, the Orangerie ~15 m below.
   Use `fit.groundAt` or split along the terrace edge before baking.
4. **Done (planting)**: `tools/gardens/versailles.ts`, a GardenPlan per parterre and bosquet on OSM's outlines
   (`versailles-outlines.ts`), drawn by the plant library: the Parterres d'Eau, du Nord, du Midi, de l'Orangerie (box
   edging, diamonds, flower borders, cones, orange tubs), Latone, the Tapis Vert with its rows, 13 bosquets as charmille
   walls round massed trees with a gravel room for the fountain. Checked in versailles-mini (shot from above).
   **No fountains or sculpture**: GLBs of all the major ones are coming (owner, 2026-11-04). Added: the Grand Canal's double allées (`CANAL`) and the Suisses' rows (`SUISSES`). Still open: the Cent
   Marches, the Parterre du Midi's real outline (OSM has none). Canal allées checked in versailles-mini (shot over the crossing).
5. The Grand and Petit Trianon, the Hameau, the Grandes and Petites Écuries on the Place d'Armes.

## The roads there (2026-11-04)

`versailles/road.ts`, entries in `paris/versailles-road.json` (included ahead of civic.json). Two new detail regions
(tools/regions/versailles.ts): the old N10 corridor and Ville-d'Avray's centre — **not baked yet** (owner: other changes in
progress), so the N10 buildings and Ville-d'Avray's are only checked with model-shots, not in the city.

- Parc de Saint-Cloud: the Allée des Statues (setts, the new shader surface 22, and yew cones; statues' places empty for
  the GLBs), the Grand Réservoir's coping and railing, the Rond de la Balustrade (kerbed round, balustrade arc toward
  Paris), the Île Monsieur gate (place from the owner's Google map; OSM has only barrier nodes).
- Sèvres: the Musée national de céramique, the Hôtel de ville (supersedes its civic.json entry). Chaville: the mairie
  with a clock belfry. Ville-d'Avray: the mairie, Saint-Nicolas (church kit), the Fontaine du Roi.
- Unverified from photographs (the Commons/Mérimée lookup found dates and styles, no façades): wall materials, the
  reservoir's edge, the gate's look, the Sèvres mairie entirely. Tunables at the top of each builder.
- Measured (2026-11-04, IGN lidar + 0.2 m orthophoto in `refs/versailles/{breteuil,lanterne,fronton}`, photographs from
  en.wikipedia): the **Pavillon de Breteuil** (OSM way/170038102; ranges 10-11 m, the middle 13-14 m; render, two storeys,
  slate hip), the **Lanterne's foundations** (a gravel band round a 24 x 21 m lawn west of the Rond's node, the stones a
  12 x 9.5 m rectangle with a cross; their height not measured), the **Fronton du Palais de l'Industrie**'s pedestal
  (2.8 x 11.4 x 7 m, scaled off the photograph by the 6.5 m group; front to the south assumed). The guessed kerbed round
  and balustrade arc at the Rond were taken out: the orthophoto shows neither.
- Open: the Fronton's figures and Diebolt's putti (GLB), the Étangs de Corot's banks.

## Claims (2026-11-04)

tools/paris-claims.ts's OSM box stopped at lon 2.20, so nothing at Versailles was ever claimed: widened to 2.05–2.47,
48.77–48.92. The château now also claims its outline way/2298005, the wings way/18175173 and /18175177 and the chapel
way/18175171 (generic blocks drawn through the model). Still generic, part of the complex: the Ailes des Ministres
(way/18175161, way/74623864), the Grand Commun (way/2297691), the Réservoirs de l'Opéra (way/12720463), the Orangerie
(way/13395421).
Modelled the same day in `versailles/communs.ts` (one tunable `Dep` each, OSM footprints extruded): the Ailes des
Ministres, the Grand Commun (brick, stone dressings; its inner court not cut yet), the Hôtel des Réservoirs, the
Orangerie (arched bays, flat terrace roof). Heights from the literature, not the lidar. Checked in two lowres shots.
Then the palace-style town round it, on their OSM plans WITH their courts (`versailles/dependances-plan.ts`, east/north
metres registered by enframe.ts; dressing per ref in `communs.ts` `BY_REF`): the Grande and Petite Écuries, the Écuries
de la Reine, the Récollets, the Grand Commun (now its relation, with its court), the Chancellerie, the Hôtels de la Guerre
et Marine and des Affaires étrangères, the Chefferie du Génie, the Jeu de Paume, the Hôtel de ville. Not done: the
cathedral Saint-Louis, Notre-Dame, the Théâtre Montansier (church/theatre kits), the hôtels particuliers in the town.
Checked in one lowres shot of the Place d'Armes; the rest unchecked.
Churches and theatre (same file, church kit): the Cathédrale Saint-Louis (twin lantern towers, the crossing dome still
missing: the kit has one tower slot), Notre-Dame (twin domed towers), the Théâtre Montansier (a stone hôtel, its front
not drawn as a theatre). Shot in lowres: both churches stand; Saint-Louis's towers were too tall and grey, now 2 stages and
`CHURCH_STONE`.
Saint-Louis's crossing dome added (2026-11-04): a new optional `crossingDome` on the church kit (`church.ts`: drum with
four windows, lead dome, lantern), tuned by `CROSSING` in communs.ts. Checked in a lowres shot; kit tests pass.
Saint-Louis's front (owner's photograph, 2026-11-04): it faces the Place Saint-Louis on the outline's long axis, bearing
29.4. The loader's snug fit had turned the near-square cross plan 30° off; the new manifest flag `exactFront` keeps a
numeric front exact. The two orders of columns, entablatures and pediment are drawn by `saintLouisFront`, tuned by
`FRONT`, with shaded wall behind the shafts. Still unlike the photograph: the towers (tall plain blocks; they should be
lower, set back, with ribbed domed lanterns), the kit's gable behind the frontispiece.
Saint-Louis's towers redrawn (kit tower off; `saintLouisTowers`, tuned by `TOWERS`): square, set back beside the
frontispiece, one arched stage, ribbed lead dome, lantern, ball and rod. The crossing dome cut to `{ drum: 3, r: 0.55 }`,
as small behind the pediment as the photograph shows. Still open: the kit's nave gable over the frontispiece.


<!-- ======== MODEL-VINCENNES.md ======== -->

# Bois & Château de Vincennes — bespoke builders

Owner, 2026-11-04: custom renderers for the Bois de Vincennes: the château, the Buddhist temple, and all the park
buildings; one Opus subagent per building group, one at a time; the gardens after. The park and château are detail
regions (`tools/regions/paris-extra.ts`, box east 10300); widen a ring there if anything falls outside.
Already modelled (leave alone unless broken): Temple de l'Amour + grotto on Lac Daumesnil, Grand Rocher
(`src/render/landmarks/paris/batch4/bois.ts`).

## Brief for each agent
- Read CLAUDE.md and the memories it points to (landmark-model-routes, osm-parts-from-local-pbf, photos-via-chrome,
  headless-model-checks, shoot-landmark-dist, pale-faces-go-stone, ign-lidar-surface-model, model-choice,
  vitest-dir-tests).
- Follow the Cité U pattern (`src/render/landmarks/paris/citeu/`, `public/landmarks/paris/citeu.json`, wired via
  `procedural.ts` and `public/landmarks/paris.json` include). Builders go in
  `src/render/landmarks/paris/vincennes/<slug>.ts`, registered in `vincennes/index.ts`; entries in
  `public/landmarks/paris/vincennes.json` (the first agent creates and wires both).
- Footprint/levels/parts from OSM via osmium on the local pbf; lidar MNS for complex roofs; photos are required
  (Commons/Wikidata/official sites). No usable photo → stop and say so.
- Direct TS builder, tunable constants at the top, `madeBy: "opus"`.
- Verify with tools/shoot-landmark.sh (CITY=paris-centre, tinyres to frame, lowres to judge). Only the relevant
  vitest files, with `--dir tests`.
- Don't commit. Report in under 150 words: files touched, what's modelled, what's left. Tick the roster here.

## Roster (order; ✓ when done)
Owner, mid-task: "not every building needs a custom renderer! Just the prominent ones or unusual ones." Everything
else stays generic massing.
1. ✓ Château: the Donjon with its chemise and Châtelet (vincennes/donjon.ts)
2. ✓ Château: the enceinte — curtain walls, 7 cut towers, Tour du Village full height, Tour du Bois (vincennes/enceinte.ts); no moat
3. ✓ Château: Sainte-Chapelle de Vincennes (vincennes/chapelle.ts)
4. ✓ Château: Pavillons du Roi and de la Reine, Portique Le Vau (vincennes/pavillons.ts)
5. ✓ Pagode de Vincennes + Kagyu-Dzong temple and stupa (vincennes/pagode.ts)
6. ✓ Jardin d'agronomie tropicale: Porte Chinoise, Temple du souvenir indochinois, Pavillon de l'Indochine (vincennes/agronomie.ts); Pagode front fixed 193.5→283.5 (west: OSM entrance + bowed post screen)
7. ✓ Parc Floral: Espace Delta tensile canopy + the six pyramid-roofed pavilions, one parametric builder (vincennes/floral.ts); Hall de la Pinède, Bonsaïs, Le Bosquet plain → generic
8. ✓ Zoo: Grande serre, lofted glass vault on steel ribs (vincennes/zoo.ts); Grande volière is OSM man_made=rock → generic; no animals
9. ✓ Hippodrome de Vincennes grandstand: in the Bois ring; terraced steps, glazed body, cantilevered roof with blue fascia boxes (vincennes/hippodrome.ts)
10. ✓ Gardens: Parc Floral beds, Jardin tropical, Arboretum/École Du Breuil (pattern: tools/gardens/versailles.ts) — tools/gardens/vincennes.ts (+ vincennes-outlines.ts); not yet seen baked
