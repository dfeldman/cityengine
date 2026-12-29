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
