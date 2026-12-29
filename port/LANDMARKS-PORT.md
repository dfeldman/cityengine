# Landmarks port (geometry core) — 2026-12-13
**What is left: LANDMARKS-LEFT.md, computed by `tools/landmarks-left.py` (both games are asked; no list by hand). LANDMARKS-STATUS.md and landmarks-*.csv are of 16 December.**
To run a golden generator here: `../../../node_modules/.bin/vite-node --config port/golden/vite-node.config.mjs port/golden/landmarks.ts out=FILE` with LMONLY=a,b.

## Module graph (TS)
- `public/landmarks/<city>.json` (+ `include`d files: `paris/*.json`, `san-francisco/*.json`): a list of entries
  `{osm:[way/N|relation/N], name, procedural|file, front: bearing|'street', exactFront, rotateDeg, size, height, offset, scale,
  inset, baseY, bare, lat/lon, drape, waterOnly, kit, ...}`. `landmarkManifest()` (render/landmarks.ts:478) loads and expands them.
- `render/landmarks/procedural.ts`: `PROCEDURAL: Record<name, (out: MeshBuilder, fit: Fit, kit?) => void>`, spread from ~60 per-family
  registries (`sf/index.ts`, `paris/batchN/index.ts`, ...). ~1000+ builders, one file each.
- Builders import: `kit.ts` (block, roof, pane, windows, arched/pointedPane, pediment, dome, pinnacle, turret, rotated, fourSides, beam,
  placed, courtFacade, courtWalls, hex, shade; re-exports box/disc/prism from `models.ts`, column/lathe from `column.ts`),
  `parts.ts` (1628 lines: ring helpers edgeAt/offsetRing/roundRing/notch, boxAlong, colonnade, entablature, arcade, stair, railing, vault,
  clockFace, signs ...), `tower.ts`/`church.ts`/`facade.ts`/`stairway.ts` (grammar builders), `fit.ts` (the Fit interface),
  `coplanar.ts` (dropCoincidentFaces, subdivideLong post-passes), `models.ts` (box/prism/disc/lathe/tube/wheel/street furniture).
- Placement: `Landmarks.placeSteps` (render/landmarks.ts ~1500-1850, a generator on `this`): entry + the claimed OSM building ring (or
  the hull of its `building:part`s) -> `fitSnug/fitFront/fitTo/fitMinArea` -> {cx, cz, rotation, Fit with ring in the model frame} ->
  `y` = lowest terrain under the ring - 0.5 + offset.y -> Fit.grade/groundAt/toLocal/bare -> `shrink` (5 cm in) or `inward` (inset) ->
  `build(mb, built, e.kit)` -> passages cut, `dropCoincidentFaces`, optional drape/waterOnly -> `Mesh` at (cx+ox, y, cz+oz),
  rotation.y = rotation, uniform scaling = e.scale. World vertex = (cx+ox + (x cos r + z sin r) s, y + y s, cz+oz + (-x sin r + z cos r) s).

## Primitives the builders use
Everything ends in `MeshBuilder.quad(p[4], n, uv[4], rgb, tag)` (already ported, mesh_builder.hpp): rgb colour + alpha tag
(0 = keep colour, `surfaceTag(name)` = id/64 selects a procedural surface, 0.5 = emissive). Frame: facade faces local -z, y up.

## Ported here (port/geo/landmarks/, all line-by-line with `// file.ts:N` tags)
models.hpp (box, prism, disc, surfaceTag, BODY/FIXED/EMIT), column.hpp (complete: lathe, tierFor, classicalColumn), fit.hpp (Fit),
kit.hpp (complete), parts.hpp (PARTIAL: edgeAt, longestEdge, roundRing, boxAlong, offsetRing, setbackTiers), placement.hpp (fit math +
placeLandmark + worldPosition, see its header), builders: sf_coit_tower, sf_golden_hydrant (kit dome + surface tag), paris_colonne_vendome
(beam), paris_tour_saint_jacques (fourSides, pointedPane, pinnacle), paris_flamel_house (roof, pediment, Fit).
Golden: port/golden/landmarks.ts (reads non-exported landmarks.ts functions from source text, so no src/ edits). Test: port/tests/landmarks_test.cpp.

2026-12-13, rows 6-17 of LANDMARKS-50.md (all golden-checked, mesh streams + indices, tolerance 1e-9 like the rest of this test):
- shared deps: parts.hpp += clockFace (clocks hands side channel not modelled), gothic.hpp (NEW, partial: Frame/faceFrame, rect, bar, boxOn,
  archEdge, fillOpening, niche, pedimentFront, statue, classicalDoor), golden_gate.hpp (NEW: gg::beam = strut w x h with caps).
- paris_louvre_pyramid, paris_colonne_de_juillet, paris_institut_dome (kit beam, prism ladders), sf_salesforce_tower, sf_transamerica (gg::beam),
  paris_pompidou, paris_hotel_de_ville (windows/roof/dome/clockFace), paris_temple_front (madeleine only; assembleePortico = same temple() with
  another spec, not wired), sf_ferry_building (signage `sign()` is a MeshBuilder.signs side channel: omitted, frames drawn), paris_eiffel_tower_full,
  sf_sutro_tower (sutroTower + sutroTowerNear, beamChopped), paris_sainte_chapelle (sub-MeshBuilders + placed).
- New code uses jsSin/jsCos (V8 fdlibm) for Math.sin/cos; the older shared prims (prism, disc, lathe, dome, rotated) still call std::sin, so the
  whole file is NOT bit-exact at eps 0 (451 pre-existing prim/place diffs, ulp-level); the cases pass at 1e-9. Math.pow stays std::pow (salesforce).

2026-12-13, parisCivic (2526 entries of paris/civic.json): tower.hpp (whole tower.ts; Face -> TowerFace), facade.hpp (whole facade.ts + bankTemple;
  Frame -> FacadeFrame), church.hpp (whole church.ts incl. lift), signage.hpp (`sign()` a documented no-op: signs side channel), parts.hpp now also
  entablature/colonnade/dentilCourse/arcade/quoins/cupola/slopedRail/stair (stair `decks` side channel omitted), paris_kit_civic.hpp (stream/pickStyle
  bit-exact PRNG, civic), paris_kit_hotel.hpp (hotel + triangle-budget retry), paris_kit_recipes.hpp (KINDS, eglise, narrowed, parisCivic,
  kitArgsFromJson). File-local TS names live in nested namespaces (tower_ts, facade_ts, church_ts, civic_ts, hotel_ts). A `word` changes no geometry.
  Godot: ground_port.h isPortedLandmark += parisCivic and passes `kit` through (Input.kitJson); builds are timed ([parisCivic] line at exit).

2026-12-13/14, rows 18-30 (agent-lm18; golden-checked: 40 new cases, 1e-9): institutWings, grandeArche (defense-famous/grandeArche.ts, not
  monuments/modern.ts), saintSulpice, conciergerie, bourseCommerce, luxembourgPalace, pantheonFull, petitPalais, carrouselArch (+ porteSaintDenis,
  porteSaintMartin, same gates.ts), grandPalais, invalidesDome, museeOrsay, invalides. Shared deps: paris_palaces_common.hpp (whole palaces/common.ts,
  namespace geo::palaces; `fitted` omits the signs/clocks side channels), paris_palaces_wall.hpp (wall.ts; Wall = struct of std::function, no default
  args), paris_monuments_common.hpp (whole monuments/common.ts, geo::monuments; `signText` is a no-op geo::signText defined there until parts.hpp
  takes it), paris_minor_sculpt.hpp (whole minor/sculpt.ts: Relief, Pose, figure, beast, smallFigure; geo::minor_sculpt), gothic.hpp += edgeFrame,
  rib, springOf, screenRound, reveal, Tracery/traceryWindow, pilaster. Inscriptions (pantheonFull, Saint-Denis/Martin) are no-op signText calls.
  Godot: landmarks_port.cpp dispatches all 15; ground_port.h isPortedLandmark lists them (rows 6-17 are dispatched but not listed there).

## Babylon-only / out of scope (TODO)
- Materials (`cartoonMaterial`, surface shaders, `stone:false` plain material), `Mesh`/`VertexData` upload, shadow hulls (LM_SHADOW_*),
  renderingGroupId, sky/skyline landmarks (camera-relative), `SceneLoader`.
- `file` entries (glTF GLB models: statues, Tripo/Modly/img2glb output) and `public/landmarks/<city>/*.glb`: loaded at runtime, not geometry code.
- MeshBuilder side channels: signs (signage.ts), affiches, clocks, rotors, water, decks/plants/grounds (SKYPARKS), `bare`-aware awnings.
- placeSteps leftovers: partsOutline (raster trace), `front:'street'` (frontage lookup), `court` rings, deckAbove/seaLevel, drape + subdivideLong,
  waterOnly, cutDeckWays (defense3/passages), dropCoincidentFaces (coplanar.ts), coversRaised, restyle/replace claim logic, tile streaming.
- The rest of parts.ts (vault, rake, signs), stairway.ts.
- Float32 narrowing at upload (toVertexData) is not modelled; everything is doubles like the JS.

2026-12-14, rows 31-40 (agent-haiku31; golden-checked at 1e-9): ported and wired (Godot + test + golden): sf_palace_of_fine_arts (row 38,
  moved from the eval dir with `// palace-of-fine-arts.ts:N` tags), sf_city_hall (cityHall), sf_legion_of_honor (legionOfHonor only:
  legionPyramid and legionFountain are still open), sf_conservatory_glasshouse (conservatoryGlasshouse only), paris_sacre_coeur
  (sacreCoeurFull), sf_columbus_tower (columbusTower_916_kearny; `faceOn` added to parts.hpp), sf_de_young (deYoungMuseum; its
  outlines are sf_de_young_rings.hpp, generated mechanically from de-young-rings.ts). Escalated, not wired: moulinRouge (needs
  paris/palaces/showfront.ts) and operaBastille (needs museums/enframe.ts), both over 80 lines of shared helper. goldenGateBridgeNear
  has its code in sf_golden_gate.hpp but is unwired: boxSubdivided and slopedSlab live in port/geo/models.hpp, which defines a
  `hydrant()` that collides with `namespace hydrant` in sf_golden_hydrant.hpp once both are in landmarks_test.cpp. Shared-header
  owner should rename one of them, then wire the row.

2026-12-14, escalations (agent-sonnet-esc; rows 33/36/39, golden-checked at 1e-9: 1882 cases, 0 failed): moulinRouge, operaBastille and goldenGateBridgeNear
  (+ goldenGateBridge) ported, wired in landmarks_test.cpp and in landmarks_port.cpp's table(). Shared deps ported whole: paris_palaces_showfront.hpp
  (showfront.ts: stroke alphabet, lettersOn/Round/Along, bandRound, capRound, litOn, discFront; geo::palaces), paris_museums_enframe.hpp (enframe.ts: registerRing,
  registerRingEN, hull, ccwEN, arc, offsetPath, mix/tone/hash and `tools` as class enframe::Tools; geo::enframe, TS P2 = enframe::EN), sf_bridges.hpp (the Golden
  Gate half of city/sf/bridges.ts: GG_* and goldenGateDeckY), js_tan.hpp (V8's Math.tan = fdlibm kernel_tan; bit-exact against node on a non-fused build, the
  arm64 V8 fuses multiply-adds so the golden machine sees <=1 ulp). models.hpp's boxSubdivided/slopedSlab were already there; they now have golden prim cases.
  Name fixes: roofs.ts insetRing is now geo::roofs::insetRing (tower.ts keeps geo::insetRing), the golden-hydrant.ts file-local names live in
  geo::golden_hydrant_ts (models.ts hydrant() keeps geo::hydrant). New golden: prim boxSubdivided, slopedSlab, lettersOn/Round/Along, bandRound, capRound, litOn,
  discFront, enframeTools (a fixed tools program, mirrored as toolsDemo in the test); data frame, hull, ccwEN, arc, offsetPath, hash, mixTone, lettersWidth, onRound,
  jsTan, goldenGateDeckY; landmark moulinRouge x3, operaBastille x3, goldenGateBridgeNear x1 (11 MB line). Signs/affiches side channel: none of the three uses one.

2026-12-14, rows 41-50 (agent-haiku41), done: alcatrazCellhouse (row 47), missionDoloresBasilica (46), notreDameFull (42),
  palaisGarnier (44); all golden-checked at 1e-9 (1894 cases, 0 failed), wired in landmarks_test.cpp and landmarks_port.cpp table().
  Not ported yet: 41 bayBridgeNear, 43 saintEustache, 45 galeriesLafayette, 48 palaisChaillot (needs louvre along/cornice/fin), 49 arcDeTriomphe, 50 louvrePalace.
  Ported here: check.sh 60 ok / 0 FAIL; scons template_release ok; ride-smoke louvre-mini PASS.

2026-12-14, agent-haiku-b2 (Haiku brief rows 41, 43, 45): galeriesLafayette ported (paris_galeries_lafayette.hpp; cupola and the store helpers in grands_ts; sign() calls omitted as the signs side channel). Golden 3 cases, landmarks_test 1897 cases 0 failed; check.sh 60 ok; Godot builds; RIDE-SMOKE PASS. Escalated: saintEustache (needs unported gothic.ts roseWindow, gothicBalustrade, pinnacle, flyingButtress, gothicPortal); bayBridgeNear (sf_bay_bridge.hpp partial; sf_bridges.hpp now holds the Bay Bridge frame, bayLowerY/UpperY, HELIX and BAY_BIKEWAY; blocked because geo/models.hpp slopedSlab and landmarks/column.hpp both define an ambiguous lathe in one TU).

2026-12-15, agent-sonnet-esc2 (golden-checked at 1e-9: 1941 cases, 0 failed): shared-header clash fixed. geo/models.hpp's `lathe` (models.ts:204, LatheOpts) and
  landmarks/column.hpp's (column.ts:71, `flute`) are two different TS functions, so column.hpp's now lives in `geo::column_ts` and the landmark callers
  (sf_city_hall, paris_palais_garnier, paris_musee_orsay, paris_invalides_dome, paris_monuments_common, column.hpp, test dispatch) call `column_ts::lathe`.
  Every port/geo/landmarks/*.hpp plus geo/models.hpp now compile in ONE TU: also `civic_ts::Style/StylePatch` (paris_kit_civic.hpp; geo::Style is facade.ts's)
  and `palaces::Storey` qualified in invalides/luxembourg/orsay/garnier (geo::Storey is facade.ts's). bayBridge + bayBridgeNear (row 41) wired.
  Row 43 saintEustache: gothic.hpp += roseWindow, gothicBalustrade, pinnacle (gothic::pinnacle, kit's differs), flyingButtress, gothicPortal; new
  paris_monuments_churches.hpp (pal, cappedTurret); paris_saint_eustache.hpp. Golden prim cases for each new helper, data case for `pal`.

2026-12-15, agent-haiku-b4 (row 49): arcDeTriomphe ported (paris_arc_de_triomphe.hpp, namespace geo::arc_ts, line-by-line tags). Golden 2 cases, landmarks_test 1945 cases 0 failed; check.sh 60 ok / 0 FAIL; scons template_release ok; ride-smoke louvre-mini PASS. The four Modly group functions are ported but skipped via inModlyGroups, as the TS MODLY_GROUPS set does.
- 2026-12-15 (agent-haiku-b3): louvrePalace (paris_louvre_palace.hpp, helpers in geo::louvre: into/along/fin/cornice/win/archBars/fig/balus) and palaisChaillot (paris_palais_chaillot.hpp; the Valéry frieze sign() is a no-op).

2026-12-16, lmC (defense-famous/bugs batch): areva (paris_areva.hpp), terrePlein (paris_terre_plein.hpp), austerlitzCap (paris_austerlitz_cap.hpp),
  tourD2 (paris_tour_d2.hpp). Each wired into golden, landmarks_test and the Godot table. Golden writer now streams its lines: the 530 MB
  landmarks.jsonl had hit V8's max string length in lines.join().

2026-12-16, agent lmB (batch-ready rows, part 1): paris_batch3_towers.hpp (14 rows) and paris_batch8_highrises.hpp (12 rows; highriseFins escalated, see claims). Golden now streams its lines (the joined string passed V8 max length). landmarks_test 2012 cases 0 failed; check.sh 125 ok 0 FAIL; scons template_release ok; RIDE-SMOKE louvre-mini PASS.

2026-12-16, agent lmB2 (batch-ready rows, part 2): paris_batch9_towers.hpp (7), paris_batch9_photo_towers.hpp (4), paris_batch10_towers.hpp (5), paris_fetes.hpp (9), paris_batch11_buildings.hpp (10), paris_batch12_buildings.hpp (3): 38 rows, all wired into golden, landmarks_test and the Godot table. Shared-helper fix: kit.hpp hex() now takes parseInt(slice,16) semantics, so short colours ("#444") give NaN for the missing channel as kit.ts does (it used to throw on them). Well-formed colours unchanged.

## Ported here (lmB7, 2026-12-16)
- defense.ts: defenseGreen, tourTriangle, tourCoupoleFar (paris_batch7_defense.hpp); unesco-enclosure.ts: unescoEnclosure (paris_batch2_unesco_enclosure.hpp); audit/towers.ts: tourHorizons, hotelMeridienEtoile (paris_audit_towers.hpp); audit/refuge.ts: citeRefugeArmeeDuSalut (paris_audit_refuge.hpp).
- tests/landmarks_test.cpp build() now uses frameFit for every landmark fit, so fits with rot/cx/cz get toLocal.

## Ported here (lmB8, 2026-12-16)
- paris/audit/iron-halls.ts: hallSecretan, hallSaintQuentin, hallSaintMartin (paris_audit_iron_halls.hpp).
- paris/audit/champs-pavilions.ts: pavillonGabriel, theatreConcorde, pavillonLedoyen, pavillonLaurent, pavillonLenotre (paris_audit_champs_pavilions.hpp).
- paris/audit/landscape.ts: squareVertGalant, bnfEsplanadeDeck (paris_audit_landscape.hpp).

## Ported here (lmC9, 2026-12-16)
- paris/versailles/road.ts: cloudReservoir, cloudRond, breteuil, cloudFronton, cloudGate, avrayFontaine, and the civic buildings sevresMusee, sevresMairie, chavilleMairie, avrayMairie in port/geo/landmarks/paris_versailles_road.hpp. cloudStatues is escalated: tp::topiaryCone (garden_plant.hpp) cannot be included alongside landmarks/parts.hpp, since geo::ClockOpts is defined in both street_extras.hpp and parts.hpp.
- paris/versailles/trianon.ts: versaillesPetitTrianon and the ten hameau cottages added to port/geo/landmarks/paris_trianon.hpp.

## Ported here (sfP1, 2026-12-16)
- sf/piers.ts: geo/landmarks/sf_piers.hpp — pier() bulkhead+shed, 21 presets and pier15 (sf_piers_ts::has/build). sign/signText are documented no-ops. Wired in golden (SF_BUILDERS loop), landmarks_test.cpp and godot/src/landmarks_port.cpp.

## Ported here (sfF1, 2026-12-16)
- sf/painted-ladies.ts: geo/landmarks/sf_painted_ladies.hpp — lady() shared builder, 7 paintedLady presets (sf_painted_ladies_ts::has/build).
- sf/experiments/kit-demo.ts church rows: geo/landmarks/sf_church.hpp — 9 presets over the already-ported church.hpp church()/churchTower() (sf_church_ts::has/build); rows ignore the fit and use the fixed CHURCH footprint, as the TS does.
- Wired in golden (new blocks after the SF piers loop), landmarks_test.cpp and landmarks_port.cpp (isPorted + build chain). landmarks_test: 3735 cases, 0 failed.

## Ported here (lmA14, 2026-12-16)
- paris/palaces: odeon (paris_odeon.hpp), marcheSaintGermain (paris_marche_saint_germain.hpp), iena (paris_iena.hpp), hotelBeauvau (paris_hotel_beauvau.hpp). Each wired into golden, landmarks_test and the Godot table; golden 3800 cases, 0 failed.
- check.sh 126 ok / 0 FAIL; scons template_release ok; ride-smoke louvre-mini PASS.

## Ported here (sfP21, 2026-12-17)
- sf/pier39-style.ts: the 19 style buildings (pier39A..Q, AtmBooth, FogHarbor) and pier39Galleries South/Middle/North in sf_pier39_style_parts.hpp, wired through sf_pier39_style.hpp has/build; tables generated by port/tools/gen-pier39-style-data.ts into sf_pier39_style_data.hpp. Golden fits include a cyclic ring per building whose edge lengths match its P39_EDGES row. Scratch golden 104 cases, 0 failed.

## Side channels: rotors, grounds, decks (lmSC, 2026-12-17)
- geo::MeshBuilder now carries `rotors` (geo::Rotor: x y z, nx ny nz, rpm, its own sub-builder through a shared_ptr so MeshBuilder stays
  copyable), `grounds` (rings) and `decks` (geo::DeckReq, the optional TS fields as has* flags). `clocks` was already there.
- Golden `mesh()` writes R / GR / DK only when non-empty; landmarks_test `cmpSide` compares them (the rotor sub-mesh through cmpMesh).
- Former no-ops now real: carousels (parisManege, acclimCarrousel, with car/plane/elephant), sfCarousel39, windArrows vanes,
  parts stair/arcStair planted decks, ms-edges/ms-west decks, oneHundredFirstPodium roof garden, canopee/legion/seward grounds.
  New: dutchWindmill, murphyWindmill (sf_lmsc_windmills.hpp).
- Godot: lmk::Output::rotors -> ground_port.h makes one Part per rotor (same landmark material) -> makeNode builds a RotorSpin
  (rotors_port.h/.cpp), posed each frame from the monotonic clock (angle wrapped in double, never accumulated). quality.h `rotors`, GP_NOROTORS,
  GP_ROTORLOG.
- grounds/decks in Godot (lmGD, 2026-12-17): lmk::Output carries world `grounds` (x,z rings) and `decks` (landmarks.ts:1813/1828 transform; spacing * scale,
  keepOff unscaled, bed = keepOff given). ground_port.h tile(): decks -> TileGround::decks -> VegShared::tile plants them in the same job (trees: new
  geo/veg/park_planting.hpp deckPlantings/deckRow, golden port/golden/deck-plantings.ts + tests/deck_plantings_test.cpp, 7 cases exact; shrubs:
  plantTile / bedPlanting at the deck's y, key deck:N, never cleared). Grounds, once per landmark (LM::grounded): City::pavedGrounds (city_ground.hpp
  drapes them), VegShared::clear (trees + plants), and every tile the ring's box reaches is rebuilt (GroundShared::groundRe, drained by ride_port).
  CityPort (--shot) clears but does not rebuild. Not done: deck trees' leaf shade (vegetation.ts castShadows at y). GP_NODECKS, GP_NOGROUNDS, GP_GROUNDLOG.
