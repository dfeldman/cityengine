# San Francisco monuments and sculptures to model one by one

The city has 89 statue entries (public/landmarks/san-francisco-statues.json) against Paris's 800+ (owner, 2026-12-12).
Full machine list: [SF_STATUE_GAPS.md](SF_STATUE_GAPS.md), made by `python3 tools/sf-statue-gaps.py <scratch>` (OSM norcal pbf +
Wikidata, works already drawn and works inside building footprints dropped). This file is the hand-picked, ranked part.

Route (MINOR-MONUMENT-BRIEF.md §1b, statue-route-by-era): **G** = Modly GLB (figure on a plain or procedural pedestal),
**P** = pure procedural (modern straight-line/abstract), **P+G** = procedural architecture with Modly figures.
"verify" = check it still stands (OSM/Wikidata keep removed works).

## 0. Priority (owner, 2026-12-12): bad procedural stand-ins → Modly figures

These are drawn now, but their figures are stacked prisms. Keep (or correct) the procedural architecture and replace
each figure with a Modly GLB attached to it. `figureOnPedestal`/`goetheSchiller`/`pioneerMonument` in
src/render/landmarks/sf/monuments.ts are shared: never change them. Give the entry its own builder in sf/minor/
(pedestal only, the right shape from photos) and point its manifest entry's `procedural` at it.

| # | work | entry / builder | figures to make |
|---|---|---|---|
| S1 | Pioneer Monument (Happersberger 1894), Civic Center | sights.json `pioneerMonument` | Eureka with bear on top; four corner groups |
| S2 | Goethe & Schiller (1901), GGP | sights.json `goetheSchiller` | the pair (one model) |
| S3 | Admission Day Monument (Tilden 1897), Market/Post | sights.json `figureOnPedestal` | the winged figure on the column (miner GLB exists) |
| S4 | California Volunteers Memorial (Tilden 1906), Market/Dolores | sights.json `figureOnPedestal` | winged Victory on horse, soldier |
| S5 | Henry W. Halleck, GGP | sights.json `figureOnPedestal` | the standing figure |
| S6 | Garfield Monument (Happersberger 1885), GGP | garfield.ts | Garfield; the seated mourner |
| S7 | Rideout Fountain, Music Concourse | strawberry-hill.ts musicConcourse | the figure wrestling a swan |

## A. Figures and sculpted monuments (old, hand-sculpted → Modly)

| # | work | route | where (lat, lon) | note |
|---|---|---|---|---|
| A1 | The Thinker (Rodin cast), Legion of Honor court | G | legion.ts plinth | plinth already drawn (legion.ts:52), statue missing |
| A2 | Jeanne d'Arc (A. H. Huntington, equestrian) | G | 37.784714, -122.499826 | Legion of Honor, Q20798629 |
| A3 | El Cid Campeador (A. H. Huntington, equestrian) | G | 37.785209, -122.500431 | Legion of Honor, Q118533847 |
| A4 | Holocaust Memorial (George Segal) | P+G | 37.785666, -122.499972 | white figures behind a wire fence; fence/steps procedural |
| A5 | Simón Bolívar (equestrian) | G | 37.779817, -122.414989 | Civic Center, Q15717078 |
| A6 | Fontana delle Tartarughe (copy), Huntington Park | P+G | 37.792178, -122.412173 | basin procedural, boys + turtles Modly |
| A7 | Dancing Sprites (Gréber), Huntington Park | G | 37.791999, -122.412032 | Q118533702 |
| A8 | Robert Burns, Golden Gate Park | G | 37.77225, -122.465489 | Q96482951 |
| A9 | Robert Emmet (Jerome Connor), GGP | G | 37.770211, -122.467002 | Q118535829 |
| A10 | John McLaren, GGP (Rhododendron Dell) | G | 37.772, -122.464744 | Q96658210 |
| A11 | Chaplain McKinnon, GGP | G | 37.772239, -122.465138 | Q96477749 |
| A12 | Cave Man (Arthur Putnam), GGP | G | 37.772181, -122.467656 | |
| A13 | The Vintage Vase / Poème de la Vigne (Doré), GGP | G | 37.7716, -122.46754 | bronze urn of putti |
| A14 | Baseball Player (Douglas Tilden), GGP | G | 37.771025, -122.458511 | OSM unnamed, artist Tilden |
| A15 | Arthur Putnam work near the Music Concourse | G | 37.771548, -122.467566 | OSM unnamed: identify first |
| A16 | Neptune's Daughter (M. E. Cummings), GGP | G | 37.771825, -122.467898 | |
| A17 | T. G. Masaryk bust, GGP | G | 37.771436, -122.471004 | |
| A18 | Louis Pasteur bust | G | 37.779997, -122.463666 | |
| A19 | Hippocrates (UCSF) | G | 37.763728, -122.45756 | |
| A20 | Frank Marini bust, Washington Sq | G | 37.800399, -122.410576 | |
| A21 | Matthew Hall McAllister (Aitken) | G | 37.780017, -122.419389 | check: may be inside the courthouse |
| A22 | Prayerbook Cross, GGP | P | 37.771739, -122.478348 | tall Celtic cross, carved band procedural |
| A23 | Shaking Man (Terry Allen) | G | 37.784213, -122.402567 | modern; Commons photo may be missing |
| A24 | Tony Bennett (Bruce Wolfe), Fairmont | G | 37.792088, -122.410708 | modern; photos may be non-free |
| A25 | Willie McCovey / Juan Marichal (Oracle Park) | G | 37.776564, -122.388449 / 37.777276, -122.390441 | |
| A26 | Christopher Columbus, Coit Tower | G | 37.802778, -122.406111 | removed 2020, but the owner keeps it (2026-12-12): model it |

## B. Modern sculpture (straight lines / simple solids → procedural)

| # | work | route | where | note |
|---|---|---|---|---|
| B1 | Ballast (Richard Serra), UCSF Mission Bay | P | 37.768925, -122.390459 | two leaning steel plates |
| B2 | Point of Infinity (Sugimoto), Treasure Island | P | 37.810477, -122.369024 | 21 m stainless spire |
| B3 | Sea Change (Mark di Suvero), Mission Bay | P | 37.780929, -122.388106 | orange I-beams |
| B4 | Pax Jerusalemme (di Suvero), Legion | P | 37.785504, -122.499353 | |
| B5 | Double L Excentric Gyratory (Rickey), Civic Center | P | 37.779354, -122.41652 | |
| B6 | Two Open Rectangles / Annular Eclipse (Rickey) | P | 37.797713, -122.399372 / 37.789, -122.39908 | |
| B7 | Pierced Monolith with Colour (Hepworth), de Young garden | P | 37.771048, -122.469093 | |
| B8 | Seeing Spheres (Eliasson), Chase Center | P | 37.767322, -122.386453 | five mirrored discs |
| B9 | Making the World Many (Kapoor), Salesforce Park | P | 37.786165, -122.397284 | |
| B10 | Fountain of Four Seasons (Stahly), Embarcadero | P | 37.79755, -122.398866 | |
| B11 | Truth is Beauty (Cochrane), Treasure Island | G | 37.820278, -122.374167 | verify still there |
| B12 | R-Evolution (Cochrane), Embarcadero | G | 37.79472, -122.394496 | verify: loan |
| B13 | Drawn Stone / Wood Line (Goldsworthy) | P | 37.771334, -122.468108 / 37.794027, -122.449431 | ground works |
| B14 | de Young garden: Moore (Two Piece Reclining No. 9, Ocean Gate), De Staebler, Pepper, Zhan Wang Artificial Rock | G/P | ≈37.7708, -122.4693 | one agent for the garden |

## C. Memorials and site pieces (procedural)

USS San Francisco Memorial (37.782804, -122.511529), World War II Memorial (Presidio, 37.798608, -122.477965),
Roald Amundsen stele (37.76994, -122.510458), SF Veterans Memorial (37.779025, -122.420786), Korean War Memorial
(Presidio, 37.801146, -122.460989), National AIDS Memorial Grove's Circle of Friends (37.769858, -122.460814),
Vigilante Bell (37.80004, -122.459492), Mexico's Liberty Bell (37.759819, -122.426272), Lyford's Stone Tower (Marin).

## Making an SF one: differences from MINOR-MONUMENT-BRIEF.md

Everything in that brief holds, except:
- **Files**: builders in `src/render/landmarks/sf/minor/<slug>.ts`, registered in src/render/landmarks/sf/index.ts
  (import + spread next to MONUMENTS); manifest entries in `public/landmarks/san-francisco/monuments-minor.json`; Modly
  pieces as entries in `public/landmarks/san-francisco-statues.json` (append; `attach.to` the manifest name, or lat/lon for a
  GLB-only figure, copying an existing SF entry's shape).
- **Modly ids** start `sf-` (`sf-el-cid`). `guided --publish` records them in assetkit-models-paris (the name is old; the game
  looks models up by id in every city). Confirmed by the sf-thinker pilot (2026-12-12): no code change needed.
- **Ground**: SF hosts are often draped on steep terrain (the Legion's court is 5.8 m above its base; the Thinker came
  out buried). Put plinths on `fit.groundAt(x, z)`, attach with `"draped": true`, and check the attach point's ground
  (`window.__statues` + terrain heightAt in a probe) before trusting a shot.
- **Shots**: `CITY=san-francisco`; x = (lon + 122.412)·87950, z = (lat − 37.793)·111320 (check against src/city/geo.ts).
- **Already there?** grep public/landmarks/san-francisco*.json, public/landmarks/san-francisco/*.json, src/render/landmarks/sf/
  and src/render/sf/; sights.json's `figureOnPedestal` stand-ins are SF monuments without a GLB yet.

## Status
- Ballast (Richard Serra): modelled (sf/minor/serra-ballast.ts serraBallast, san-francisco/monuments-minor.json; Modly pieces: none)
- Sea Change (Mark di Suvero): modelled (sf/minor/di-suvero-sea-change.ts diSuveroSeaChange, san-francisco/monuments-minor.json; Modly pieces: none; beam layout guessed)
- Point of Infinity (Sugimoto): modelled (sf/minor/sugimoto-point-of-infinity.ts sugimotoPointOfInfinity, san-francisco/monuments-minor.json; Modly pieces: none; on Yerba Buena Island, inside the city box; base radius/taper guessed)
- Seeing Spheres (Eliasson): modelled (sf/minor/eliasson-seeing-spheres.ts eliassonSeeingSpheres, san-francisco/monuments-minor.json; Modly pieces: none; five 4.8 m steel spheres on a 22 m ring, ring phase guessed)
- The Thinker (Legion of Honor, A1): modelled (GLB only: san-francisco-statues.json sf-thinker attached `draped` on legion.ts's plinth, now slimmer and on the draped court; Modly pieces: sf-thinker, published). PILOT: SF entries DO load guided models from assetkit-models-paris (probe: slot holder loaded, bronze mesh at the plinth). Lesson: attach `draped: true` where the host's court is draped (the Legion's court is ~5.8 m over its base; plinth and bronze were buried)
- Goethe & Schiller (S2): modelled (sf/minor/goethe-schiller.ts goetheSchillerPedestal, red granite pedestal; sights.json procedural; Modly pieces: sf-goethe-schiller, published; facing 235 guessed)
- Henry W. Halleck statue (S5): modelled (sf/minor/halleck.ts halleckPedestal, grey granite stepped pedestal; sights.json procedural; Modly pieces: sf-halleck, published, shader limestone (cartoon) — the statue is granite; whitestone/concrete PBR read glowing white over the shaded pedestal; facing 10 guessed)
- Pioneer Monument (S1): modelled (sf/minor/pioneer-monument.ts pioneerMonumentPedestal: octagonal base, flared drum, shaft with relief panels and medallions, four axis plinths; sights.json procedural; Modly pieces: sf-pioneer-eureka, sf-pioneer-plenty, sf-pioneer-commerce, sf-pioneer-in49, all published; Early Days removed 2018, its east plinth left empty; dimensions scaled off photos, ~14 m to Eureka's head — the entry still says height 20)
- Double L Excentric Gyratory (Rickey, B5): modelled (sf/minor/rickey.ts rickeyDoubleL, san-francisco/monuments-minor.json; Modly pieces: none)
- Two Open Rectangles (Rickey, B6a): modelled (sf/minor/rickey.ts rickeyTwoOpenRectangles, san-francisco/monuments-minor.json; Modly pieces: none)
- Annular Eclipse (Rickey, B6b): skipped: Wikidata Q133853469 is a planning-project record with a rough point, no OSM artwork there, probably a private lobby piece, form unverified
- Garfield Monument (S6): figures upgraded (sf/garfield.ts garfieldMonument keeps the architecture, procedural Garfield and mourner removed, GARFIELD constants; san-francisco-statues.json; Modly pieces: sf-garfield, sf-garfield-mourner, published; attached `draped`)
- Rideout Fountain (S7, Music Concourse): figure upgraded (sf/strawberry-hill.ts musicConcourse: procedural figure-and-swan replaced by a pale column RIDEOUT_FIGURE_DY; san-francisco-statues.json; Modly piece: sf-rideout-swan, published, hips up: the jets' spray defeated the cut-out of the legs, even with the spray painted out; trellis2 retry rejected; bearing guessed)
- Admission Day Monument (S3): modelled (sf/minor/admission-day.ts admissionDayColumn: stepped base, die, round shaft, flared capital, square head; sights.json procedural; Modly pieces: sf-admission-day-angel, published, bronze, draped. The column stands 2.2 m from OSM's point toward the existing admission-day-miner pool entry so he stands against the die; the figure lacks its lower legs (only an upward photo cut out well; the 2013 photo is EXIF-rotated and guided cropped the wrong region); heights to ~15%)
- California Volunteers Memorial (S4): modelled (sf/minor/california-volunteers.ts volunteersPedestal: curb, moulded base, die with panel and corner scrolls, cornice; sights.json procedural; Modly pieces: sf-volunteers-group (horse, Victory and soldier as one model), published, bronze, draped. Sculptor Tilden (Commons category), not Aitken; bearing 45 and 4.6 m group height guessed)
- FIX Ballast (B1): not a bug: it was drawn all along (probe: placed at y −81.3, which is the ground there: Mission Bay's terrain and all its landmarks sit at ~−81); the four earlier shots were framed inside a building or with the plates just off the frame edges (they stand 43.6 m apart). Shown in a lowres shot from the plaza (scratchpad fix2/b6.png). No change.
- FIX Pioneer Monument: In '49 remade as sf-pioneer-in49b (Commons SF_(4516792493).jpg, a view where the shovel hides behind the group): no slab; published; the entry sf-pioneer-in49 now loads asset sf-pioneer-in49b (the old sf-pioneer-in49 model is still published but unused). Eureka with her bear: 2 attempts from the Highsmith photo (LCCN2013630231, the bear clear at her right foot) failed (1st: the bear came out as an axe-blade lump; 2nd: the cut-out dropped it), rejected; the old Eureka stays.
- FIX bronze shader: the sf-* bronzes used `bronze` ([0.2,0.14,0.09] metallic, reads brown); the only other dark metal in statues.ts SHADERS is `copperoxide` (near-black verdigris, as dewey-monument-pbr's note asks for SF). Switched the four Pioneer figures to copperoxide and judged in a shot (fix2/c1.png: dark green-black, like the real weathered figures), then also sf-goethe-schiller, sf-garfield, sf-garfield-mourner, sf-admission-day-angel, sf-volunteers-group. sf-thinker left `bronze` (the Legion's cast is a dark brown); other agents' sf-el-cid/jeanne-darc/bolivar untouched. No shader code changed.
- FIX Legion of Honor: the WHOLE model was sunk ~5.5 m (the probe: court ground 5.3–5.8 m over the base taken from the footprint's lowest corner), so court colonnades, wings and portico stood buried to mid-height. parks.json entry now has `"offset": [0, 5.5, 0]`; legion.ts: wings and museum reach FOOT = 6 m down (no daylight at the falling back corner), the walk's railings follow fit.groundAt; the court still falls ~1.3 m to its west side, so the court/front/back colonnades are drawn per column (legion.ts `grounded`: each column down to the ground under it, capitals level), the level paving slab is gone (the draped ground paves it) and the portico steps reach 1.5 m down (the west side after this last change is not yet shot). Thinker plinth unchanged (it was already on groundAt). Shot: columns full height (fix2/l3.png, l4.png).
- FIX Rideout Fountain figure: skipped: all nine Commons photos (Category:Rideout Fountain) show the jets running over the legs; no photo of the whole figure exists there (judged from small thumbnails; no Modly attempt made). Column stand-in kept.
- FIX Admission Day angel: one retry from California_Admission_to_Union_Monument_(5082563632).jpg (full side view with feet): the model came out flattened and tilted with pale wing patches, worse; rejected (sf-admission-day-angel2). Old model kept.
- Pax Jerusalemme (di Suvero, B4): modelled (sf/minor/sf-modern-pieces.ts diSuveroPaxJerusalemme, san-francisco/monuments-minor.json; Modly pieces: none; red I-beam tripod with cross beam and hung beam; layout and ~11 m height guessed, no Commons photo found; shot fix2/p1.png)
- USS San Francisco Memorial (C): modelled (sf/minor/sf-memorials.ts ussSanFranciscoMemorial, san-francisco/monuments-minor.json; Modly pieces: none; bridge wings on a granite base, plaques, flagpole; sizes estimated; shot fix2/u1.png)
- World War II Memorial / West Coast Memorial (C): modelled (sf/minor/sf-memorials.ts westCoastMemorial, san-francisco/monuments-minor.json; Modly pieces: none: Columbia is a plain stone lathe stand-in (no usable Commons photo of the figure; a Modly job for later); arc and facing estimated from a NARA photo; shot fix2/r1.png)
- SF Veterans Memorial (C): modelled (sf/minor/sf-memorials.ts veteransMemorial, san-francisco/monuments-minor.json; Modly pieces: none; octagon of low granite walls, two pylons for OSM's inner sculptures (form unknown); shot fix2/c2.png)
- Circle of Friends, AIDS Grove (C): modelled (sf/minor/sf-memorials.ts circleOfFriends, san-francisco/monuments-minor.json; Modly pieces: none; shot fix2/g5.png)
- Truth is Beauty (Cochrane, B11): skipped: moved to San Leandro in 2016, not in SF
- R-Evolution (Cochrane, B12): skipped: loan at Embarcadero Plaza Apr 2025 to Oct 2026, being dismantled from ~12 Oct 2026 (SFist); treat as gone
- Making the World Many (Kapoor, B9): skipped: indoors, the lobby of 235 Second St (a POPOS), not in Salesforce Park; not seen from the street
- Fountain of the Four Seasons (Stahly, B10): modelled (sf/minor/sf-modern-pieces.ts stahlyFourSeasons, san-francisco/monuments-minor.json; Modly pieces: none; Sydney Walton Square, not Embarcadero; four stacked bronze columns ~5.5 m in a square pool with granite blocks and jets; pool/blocks guessed; shot fix2/e1.png)
- Korean War Memorial, Presidio (C): modelled (sf/minor/sf-memorials.ts koreanWarMemorial, san-francisco/monuments-minor.json; Modly pieces: none; curved dark wall on a round plaza; radius/facing guessed; shot fix2/k1.png)
- Vigilante Bell (C): modelled (sf/minor/sf-memorials.ts vigilanteBell, san-francisco/monuments-minor.json; Modly pieces: none; timber frame and bell guessed, no photo read; OSM's node is against a brick building, so the shot (fix2/k2.png) is mostly wall: the bell may really hang on that building)
- Mexico's Liberty Bell, Dolores Park (C): modelled (sf/minor/sf-memorials.ts mexicoLibertyBell, san-francisco/monuments-minor.json; Modly pieces: none; stone arch on a pedestal, bell hung in it; form guessed, no photo read; shot fix2/m1.png)
- Lyford's Stone Tower (C, Marin): not done (outside the SF city box; not attempted)
- Roald Amundsen stele (C): modelled (sf/minor/sf-memorials.ts amundsenStele, san-francisco/monuments-minor.json; Modly pieces: none; rough granite block with bronze plaque; size/facing estimated; shot fix2/a1.png)
- Wood Line (Goldsworthy, B13b): modelled (sf/minor/sf-modern-pieces.ts goldsworthyWoodLine, san-francisco/monuments-minor.json; Modly pieces: none; 120 m wave of logs at OSM's point; the real line is ~365 m through a eucalyptus grove: course, direction guessed, and the game shows open lawn there; shot fix2/w1.png)
- de Young garden (B7, B13a, B14): built; seen in shots: Moore on its plinth (fix2/z2.png), Pepper's columns behind trees (z3), Zhan Wang's rock on the lawn under the museum's overhang (z1: still reads layered, like stacked shells; a Modly/Tripo rock would do better). NOT confirmed: Hepworth (in a courtyard) and Drawn Stone (estimated position, under the museum outline). Hepworth Pierced Monolith (hepworthPiercedMonolith), Pepper's iron columns (pepperIronColumns), Zhan Wang Artificial Rock (zhanWangArtificialRock, reshaped once: the first stack read as a pile of discs), Drawn Stone (goldsworthyDrawnStone), all sf/minor/sf-modern-pieces.ts + san-francisco/monuments-minor.json, at OSM's nodes; Moore Two Piece Reclining Figure No. 9 GLB-only (san-francisco-statues.json sf-moore-two-piece-9; Modly piece sf-moore-two-piece-9, published, from the Canberra cast's photo). Problem: against de-young-rings.ts, Hepworth's node falls in a courtyard (COURTS[4]), and Drawn Stone's (fixme=position_estimated) falls inside the museum's outer ring (Zhan Wang's is under an overhang, visible). Next: check Hepworth from above the court, move Drawn Stone to where it really runs (aerial), reshoot. Not done: De Staebler's Winged Woman Walking (figure, no Commons photo found), the second Moore.
- El Cid Campeador (A3): modelled (sf/minor/legion-equestrians.ts elCidPedestal, san-francisco/monuments-minor.json; Modly pieces: sf-el-cid, published, draped, shader switched bronze → copperoxide; probe: 2.9 m over the ground = the pedestal top; bearing 230 guessed; shot secA2/l1.png)
- Jeanne d'Arc (A2): modelled (sf/minor/legion-equestrians.ts jeanneDarcPedestal, san-francisco/monuments-minor.json; Modly pieces: sf-jeanne-darc (from the Riverside Drive cast: the SF photos are backlit), published, draped, copperoxide; bearing 319 guessed; shot secA2/l2.png)
- Neptune's Daughter (A16): skipped: no photograph on Commons (searched the title, Category:Melvin Earl Cummings); OSM n-point only
- Louis Pasteur bust (A18): skipped: no Commons photograph (OSM's only photo is a Flickr link of unknown licence); it stands in the Kaiser French Campus grounds
- Hippocrates (A19, UCSF): skipped: no Commons photograph found
- Shaking Man (A23): skipped: OSM's Commons file (Shaking Man - 2082692440.jpg) is deleted; no other photograph on Commons
- Tony Bennett (A24): skipped: the only Commons photograph (the 2016 unveiling) shows the figure behind a crowd, no usable view
- Willie McCovey (A25a): skipped: no Commons photograph
- Robert Burns (A8): modelled (sf/minor/ggp-pedestals.ts burnsPedestal, san-francisco/monuments-minor.json; Modly pieces: sf-burns, published, draped, copperoxide; probe: feet 4.1 m over the ground = GGP_PEDESTALS.burns.top; bearing guessed; shot secA2/g1.png, distant)
- Robert Emmet (A9): modelled (ggp-pedestals.ts emmetPedestal; Modly pieces: sf-emmet, published, draped, copperoxide; probe: 1.65 m over the ground = the block's top; bearing guessed)
- John McLaren (A10): modelled (GLB only: san-francisco-statues.json sf-mclaren on the ground, no pedestal as in life; Modly pieces: sf-mclaren, published, copperoxide; his dog lost in the cut-out; probe: feet on the ground; shot secA2/g1.png)
- Chaplain McKinnon (A11): modelled (ggp-pedestals.ts mckinnonPedestal; Modly pieces: sf-mckinnon, published, draped, copperoxide; probe: 2.95 m = the cap; bearing guessed; shot secA2/g1.png)
- Cave Man (A12): modelled (GLB only: sf-cave-man on a 0.9 m black block (entry plinth); Modly pieces: sf-cave-man, published, copperoxide; probe: on the plinth top)
- The Vintage Vase (A13): modelled (GLB only: sf-vintage-vase on a 1.3 m pinkish block, square where the real foot is round; Modly pieces: sf-vintage-vase, published, copperoxide; the crop lost the vase's foot; probe: on the plinth top; shot secA2/g2.png)
- Baseball Player (A14): modelled (GLB only: sf-ball-player on a 1.9 m granite block standing in for the stepped pedestal; Modly pieces: sf-ball-player, published, copperoxide; a stray upright from the photo's background survives; probe: on the plinth top)
- Putnam work near the Music Concourse (A15): identified as Arthur Putnam's two concrete sphinxes (OSM n6485085845/846); modelled (GLB only: sf-putnam-sphinx-n/-s, one model twice, whitestone, on pinkish blocks; Modly pieces: sf-putnam-sphinx, published; bearings guessed)
- T. G. Masaryk bust (A17): modelled (GLB only: sf-masaryk on a 2 m dark granite shaft (entry plinth); Modly pieces: sf-masaryk, published, copperoxide; probe: 2.0 m over the ground = the shaft top; bearing guessed)
- Holocaust Memorial (A4): modelled (sf/minor/holocaust-memorial.ts holocaustMemorial: sunken paving, L of walls, wire fence; Modly pieces: sf-holocaust-figure (nearly flat: reads from the front only), sf-holocaust-heap, published, whitestone). FIX: both figures were 2 m under the paving (probe: y 25.5 against ground 27.5; the host's base is its lowest corner); now `draped` at 0.1/0.0 over the ground under them (the paving is at the centre's ground + 0.1). Shot secA2/l3.png is from before the fix
- Fontana delle Tartarughe (A6): modelled (sf/minor/huntington-park.ts tartarugheFountain: drum, core, marble bowl; Modly pieces: sf-tartarughe-youth (one model, four entries at the diagonals), published, copperoxide; turtles not modelled). FIX: the youths stood 0.5 m low, knees in the drum (probe: 0.09 over the ground; drumTop is 0.6 over the centre's ground, the host base lower); now `draped`. Shot secA2/h1.png is from before the fix
- Dancing Sprites (A7): modelled (huntington-park.ts dancingSpritesFountain; Modly pieces: sf-dancing-sprites, published, copperoxide); FIX: made `draped` like the youths (same host base offset); not re-shot
- Hall McAllister (A21): outdoors (Commons photos show it in the open by City Hall); modelled (sf/minor/sf-figure-pedestals.ts mcallisterPedestal: round disc, flared base, lettered round shaft, cap; san-francisco/monuments-minor.json; Modly pieces: sf-mcallister, published, draped, copperoxide; faces north, City Hall's dome behind him in the photo)
- Frank Marini bust (A20): modelled (sf-figure-pedestals.ts mariniPedestal: grey granite block, bronze plaque, slab; Modly pieces: sf-marini, published, draped, copperoxide; bearing guessed)
- Prayerbook Cross (A22): modelled (sf/minor/prayerbook-cross.ts prayerbookCross, procedural only: 17 m sandstone Celtic cross, stepped base, tapering shaft with carved panels, flared arms, ring (a round tube, thinner than the arms), top arm and cap; Modly pieces: none; facing guessed)
- Christopher Columbus, Coit Tower (A26): modelled (sf-figure-pedestals.ts columbusPedestal: round drum with anchor panel in a round planter wall; Modly pieces: sf-columbus, published, draped, copperoxide, 3.8 m; faces 327, away from the tower, from the photos)
- The Doughboy (SF_STATUE_GAPS, Q96658227): modelled (sf-figure-pedestals.ts doughboyRock: lumpy lathed boulder with plaque, two white flagpoles (no flags); Modly pieces: sf-doughboy, published, draped, copperoxide; faces east with the plaque)
- Phoebe Hearst Fountain (SF_STATUE_GAPS, Q76888120): modelled (sf/minor/sf-gap-pieces.ts hearstFountain, procedural only: lathed tiers in an octagonal pool, no jets; sizes estimated; not shot)
- Pink Triangle Park and Memorial (SF_STATUE_GAPS, Q1893618): modelled (sf-gap-pieces.ts pinkTriangleMemorial, procedural only: 15 granite pylons with pink triangles, two rows, pink stone triangle; layout estimated; not shot)
- Juan Marichal (A25b): skipped: Commons has only the Santo Domingo statue (same high-kick pose, different work); one guided try from it (sf-marichal) lost the figure in the tree background, rejected
- Doughboy / Prayerbook Cross check: shot secA2/w1.png, w2.png (cross reads well; the soldier stands on the boulder, probe 2.7 m over the ground). FIX: the builder's own flagpoles turned off (DOUGHBOY.poles.draw): OSM maps both poles and the game already draws them with flags
- Simón Bolívar (A5): modelled (sf/minor/bolivar.ts bolivarPedestal; Modly pieces: sf-bolivar, published, draped, copperoxide; the rider's head weak). Probe: 3.25 m over the ground = the cap; in shot secA2/c2.png the pedestal stands but the GLB was not yet loaded (slot not held at the probe): worth one look in a later session
- Placement check, Civic Center and North Beach: shots secA2/c1.png (McAllister on his round pedestal, good) and n1.png (Columbus in his planter ring, good); Marini's block in n2.png, its bust not yet loaded at the probe (probe: 1.3 m over the ground = the block top)
