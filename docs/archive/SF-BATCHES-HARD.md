# San Francisco batches: the hard buildings, autumn 2026

Was `docs/sf-batches/*-hard.md` and `signs-todo.md`. Each former file stands whole under a line `<!-- ======== NAME.md ======== -->`: search for the name. Code comments and tables may still give the old path.


<!-- ======== civic-1-hard.md ======== -->

# civic-1: bailed out

None. A concurrent pass had bailed four rows here (Transition Structure, Mount Zion Baptist Church, Newcomer
School, CCSF Chinatown Annex) because their street-level photos are misaimed. Cross-checking each way's own OSM
tags (address, building:levels, old_name) against independent web sources resolved all four with reasonable
confidence; they are modelled in civic-1.ts and listed as done in civic-1.md, with the reasoning noted on each
row. Nothing on this list needed hand geometry beyond the shared parts.


<!-- ======== fidi-1-hard.md ======== -->

# fidi-1: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| California Center (345 California Street) | way/588355355 | 212 | 37.792608, -122.400423 | Twin tapered needle spires rising off the flat roof between the two tower halves — a genuine sculptural crown, not the footprint extruded. | https://commons.wikimedia.org/wiki/File:345_California_Street.JPG |
| Providian Financial Building (201 Mission Street) | way/32862919 | 138 | 37.791029, -122.394921 | A jagged sawtooth/crenellated parapet at the very top — a repeated pointed motif the `Crown` grammar has no shape for. | https://commons.wikimedia.org/wiki/File:Providian_Financial_Building.jpg |
| 505 Montgomery Street | way/260925344 | 134 | 37.793977, -122.40336 | The roofline is sliced on a steep diagonal to a single point, with an openwork white lattice cresting along the cut — a genuine sculptural crown, not the footprint extruded. | https://commons.wikimedia.org/wiki/File:505_Montgomery_Street.jpg |
| 101 Montgomery | way/132125159 | 123 | 37.790364, -122.40249 | Continuous wavy/scalloped bay-window facade (curved in plan, not a flat punched wall) that curves smoothly up to a rounded, pointed crown — both the wall and the top are sculpted, not the footprint extruded. | https://commons.wikimedia.org/wiki/File:101_Montgomery_Street.jpg |
| 199 Fremont | way/192883913 | 115 | 37.789948, -122.394785 | A repeating pointed/crenellated sawtooth parapet along the top — the same jagged-crown shape as Providian, no `Crown` kind for it. | https://commons.wikimedia.org/wiki/File:199_Fremont_Street.jpg |
| Hilton San Francisco Financial District | way/260922316 | 111 | 37.795142, -122.404297 | A brutalist podium that flares outward on a steep batter (wider than the tower above, sloped, not vertical), plus a pair of chimney-like notched projections capping the tower — neither is the footprint extruded. | https://commons.wikimedia.org/wiki/File:Hilton_San_Francisco_Financial_District.jpg |
| 655 Montgomery Street (Le Méridien San Francisco) | way/256072715 | 103 | 37.795244, -122.403714 | The whole tower is a sculpted wedge/tent in cross-section — every face battens inward from a wide base to a narrow ridge as it rises, stepped balconies throughout — not a footprint raised vertically at any tier. | https://commons.wikimedia.org/wiki/File:Le_M%C3%A9ridien_San_Francisco.jpg |


<!-- ======== fidi-2-hard.md ======== -->

# fidi-2: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| Crown-Zellerbach Building | way/93817367 | 99 | 37.79091, -122.400091 | 1959 International Style: rounded corner, freestanding round drum lobby, continuous ribbon glass curving around corners — not an extruded polygon footprint | https://en.wikipedia.org/wiki/Crown_Zellerbach_Building |
| Hunter-Dulin Building | way/942664247 | 94 | 37.789669, -122.402487 | 1926 Chateauesque: steep copper mansard roof with dormers and finials over a stepped massing — sculpted crown, not a recipe parapet/cornice | https://en.wikipedia.org/wiki/Hunter-Dulin_Building |
| 555 Montgomery Street | way/260924224 | 93 | 37.794371, -122.403506 | Tower over the 1908 Bank of Canton base, topped with a green tiled pagoda roof — pyramidal/sculpted crown the recipes cannot express | https://en.wikipedia.org/wiki/Bank_of_Canton_of_California_Building |


<!-- ======== fidi-3-hard.md ======== -->

# fidi-3: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| 120 Folsom Street (MIRA) | way/693630796 | 129 | 37.790102, -122.391477 | Its whole facade twists continuously from base to top (a Studio Gang "vertebrae" bay window system) — not a footprint extruded, not expressible as tiers/crown overrides on a recipe. Needs sculpted geometry per floor. | https://commons.wikimedia.org/wiki/File:MiraSFBuilding2021.jpg |


<!-- ======== fidi-4-hard.md ======== -->

# fidi-4: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| MIRA | way/939499092 | 129 | 37.790031, -122.391698 | Twisting, pixelated bay-window facade (Studio Gang) — the tower's plan rotates floor by floor, not a footprint extruded. | https://commons.wikimedia.org/wiki/File:MiraSFBuilding2021.jpg |


<!-- ======== model-1-hard.md ======== -->

# model-1: bailed buildings

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| (unnamed) | way/260523200 | 68 m | 37.79332, -122.40893 | OSM says `building:levels: 20` (consistent with 68 m), but both street photographs show the same plain 4-storey red-brick loft/warehouse with a fire escape — nowhere near 20 storeys. Either the photo pipeline's aim landed on a low neighbour, or the OSM footprint/height is wrong for what's actually standing there. No name or address to search and confirm which. | docs/shots/refs/model1/way-260523200.jpg, way-260523200-2.jpg |
| ~~Saint John Coltrane African Orthodox Church~~ RESOLVED 2026-09-22 — modelled by hand as `stJohnColtraneChurch` (manual-1). The photographs were right and the written sources were describing where the congregation MOVED TO (Fort Mason), not the building at this corner: 1286 Fillmore, a two-tone timber hall church with a corner tower and brown broach spire. Also note the coordinates in this row were copied from another building. | way/262226218 | unknown ("count the floors") | 37.79331707, -122.40892861 | Every written source (Wikipedia, Atlas Obscura, the church's own site) describes this congregation's home as "a simple modernist structure," most recently the third floor of Fort Mason Building D — nowhere near this OSM node's location (Nob Hill/Chinatown, near Joice St). But both street photographs here show a traditional cream stucco nave with a brown gable roof and a green-spired corner bell tower — a completely different building type from "simple modernist." The OSM way's location, the written description, and the photographs don't agree on what this building is, and there's no floor count or address to reconcile them with. | docs/shots/refs/model1/way-262226218.jpg, way-262226218-2.jpg |


<!-- ======== model-2-hard.md ======== -->

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| 601 Van Ness Avenue | way/256477865 | 73 m | (see OSM) | Named building (601 Van Ness = Opera Plaza) is a well-documented 9-storey (~30 m) complex per multiple listing sources — nowhere near the 73 m on the list. Both street photographs also show only low mid-rise buildings (a colonnaded ~6-storey block and a tree-obscured facade), never a ~20-storey tower. Height, name and photos all disagree with each other; not modelled rather than guess which is wrong. | docs/shots/refs/model2/way-256477865.jpg, way-256477865-2.jpg |

## 601 Van Ness Avenue — Opera Plaza (way/256477865), resolved 2026-09-22

Not unresolvable after all, just genuinely strange, which is why no source agreed:

- A large SQUARE block around a raised central courtyard, filling the Van Ness / Turk / Franklin / Golden Gate
  block. The perimeter block is about six storeys of pale precast concrete with punched windows and recessed
  balconies, and a shallow green metal roof band along the top.
- **The whole perimeter block stands on stilts.** The ground level is open: columns, parking under most of the
  footprint, and the cinema (Landmark's Opera Plaza) and shops facing Van Ness. That open undercroft is why
  the street photographs show "low mid-rise walls, never a tower" — the tower is set back and above.
- **Three squarish towers of about eleven storeys** rise out of the block at the corners of the courtyard,
  same pale precast, with rounded-off corners and balconies. These are what the 73 m height refers to.
- The courtyard on top of the podium is a garden deck: paved, planters and small trees, a conservatory, and a
  **swimming pool** at the east end.

Modelling notes: the shape is a podium with a void, so it needs its own geometry rather than a recipe — the
courtyard has to be a real hole and the ground floor has to be open. Worth doing well: it is a 73 m landmark
on Van Ness.

Two things it wants that the game does not have yet, both on the backlog:
- **swimming pools** as a feature (this one, hotel roofs, the Bay Club);
- **riding through the courtyard** — the undercroft and the deck are publicly walkable, so the ride graph
  should be able to cross the block rather than going round it.


<!-- ======== model-3-hard.md ======== -->

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| (unnamed) | way/148428438 | 68 m | n/a (not looked up) | No identifying name or address on the list to lead a web search with, and both street photographs (way-148428438.jpg, -2.jpg) show only an ordinary Nob-Hill-style street of low Victorian/Edwardian rowhouses — no tower anywhere in either frame, front or back. Two viewpoints agree with each other but disagree completely with the 68 m on the list, which is the same "photo aimed at the wrong thing" signal the brief warns about, except here there is nothing tall in shot at all to even be the wrong building. Without a name there is nothing to search for either. | docs/shots/refs/model3/way-148428438.jpg |


<!-- ======== parks-hard.md ======== -->

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| de Young Museum | relation/1652482 | ~13 m (copper box) + observation tower | 37.7702, -122.4686 (Music Concourse) | It is a multipolygon relation, not a plain way, and its shape is the whole point: a long perforated/dimpled copper box with a twisting nine-storey observation tower cantilevered off one end — not a recipe or a simple prism. Overpass returned the relation's id and tags on every query, but every attempt to fetch its member ways' geometry (`rel(id:1652482); out geom;` and `(relation(1652482); way(r);); out geom;`) timed out on both overpass.kumi.systems and overpass.private.coffee (dispatcher-busy errors, ~5 attempts over 20 minutes). Needs a retry with a working Overpass endpoint, or the geometry pulled from the (already-baked, once it re-runs) city package. | https://en.wikipedia.org/wiki/M._H._de_Young_Memorial_Museum |
| Fort Point | relation/5504536 | 15 m (brick fort, 3 tiers of casemates) | 37.8107, -122.4772 (under the Golden Gate Bridge) | Same relation-geometry fetch problem as de Young (Overpass timeouts on every mirror tried). Also genuinely hard geometry even with a footprint: a square brick fort with three tiers of open brick arcades (casemates) on every face, corner turrets, a parade ground inside — `arcade` could do one tier but not the fort's whole distinctive tiered-arcade elevation without a lot of new geometry. | https://en.wikipedia.org/wiki/Fort_Point,_San_Francisco |
| Letterman Digital Arts Center | relation/10219643 | not fetched | 37.7989, -122.4472 (Presidio, off Lombard) | Same relation-geometry fetch problem. Also a multi-block campus (several separate red-brick buildings around a courtyard) rather than one building, so once the geometry is in hand this may want per-block restyle entries rather than one procedural model — worth deciding after the footprints are actually seen. | https://en.wikipedia.org/wiki/Letterman_Digital_Arts_Center |

Retry note: `cache/overpass-parks-manual.json` already holds the successfully-fetched ways (Conservatory,
Academy, Tea Garden x3, both windmills, Beach Chalet, Spreckels Temple, Officers' Club, five Main Post
barracks blocks) so re-fetching only needs the three relations above, e.g.:

    curl -s -H "User-Agent: streetrunner/0.1" --data-urlencode "data@-" https://overpass.kumi.systems/api/interpreter -o out.json <<'Q'
    [out:json][timeout:90];
    rel(id:1652482,5504536,10219643);
    out geom;
    Q

and merge the resulting `elements` into the same cache file (or a new `overpass-*.json` in `cache/`).


<!-- ======== tierA-2-hard.md ======== -->

# tierA-2: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| Children's Creativity Museum | way/288716388 | 10 | 37.783098, -122.401745 | dominant feature is a round glazed carousel pavilion with a flared, propeller-topped sculpted roof — not a footprint extrusion | https://commons.wikimedia.org/wiki/File:Children%27s_Creativity_Museum_(was_%27Zeum%27)_(24969394294).jpg |
| Saint John the Baptist Serbian Orthodox Church | way/274428408 | 6 | 37.779544, -122.441553 | Serbian Orthodox parish church — almost certainly domed/onion-domed; no usable Commons photo found to confirm shape, and a dome isn't a recipe or part | (no photo found — Commons search returned nothing) |


<!-- ======== tierA-3-hard.md ======== -->

# tierA-3: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| Esplanade Main Stage | way/580080200 | 0 | 37.784984, -122.40238 | An open-air stage/pavilion in Yerba Buena Gardens (`building=no`), not a walled building the tower grammar can raise — it needs a roof-on-posts stage set, not a facade. | (none found within budget — no Commons hit, and a WebSearch turned up only Yerba Buena Gardens event listings) |
| 745 Buchanan Street | relation/20512971 | 0 | 37.776904, -122.428299 | An OSM relation tagged `building=civic` in Japantown with no building-specific description found (searches surfaced Buchanan Mall/Osaka Way's public art and the Peace Plaza generally, not this structure's own form) — would be guessed geometry rather than a photo-matched model. | (none found within budget) |


<!-- ======== tierA-4-hard.md ======== -->

# tierA-4: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| CPMC Van Ness Campus | way/288533921 | 0 | 37.786052, -122.422405 | A whole hospital campus, not one building: several connected wings of different heights and setbacks (podium, tower, ambulance bay) over a full block — not a footprint-extruded prism, and OSM's single `way` covers the lot rather than one massing. Needs a multi-block hand layout, not a tower spec. | https://en.wikipedia.org/wiki/California_Pacific_Medical_Center#/media/File:CPMC_Van_Ness_Campus.jpg |
| Intercontinental San Francisco | way/256029743 | 104 | 37.782096, -122.404608 | The signature hotel tower: its whole street face is a diagrid of faceted blue glass panels leaning outward from a canted base, not a vertical extrusion the tower grammar's tiers/insets can express — the facets would need real per-panel geometry. | https://en.wikipedia.org/wiki/InterContinental_San_Francisco#/media/File:Intercontinental_SF.jpg |


<!-- ======== tierA-5-hard.md ======== -->

# tierA-5: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| Union Square/Market Street Station | way/184956226 | 0 | 37.786487, -122.406555 | Not a building: OSM tags a Muni/BART stair entrance under a curved glass canopy, not a footprint-extruded structure. | https://commons.wikimedia.org/wiki/File:Exit_B1_of_Powell_Street_station_20251101.jpg |


<!-- ======== tierA-6-hard.md ======== -->

# tierA-6: bail-outs

| name | osm | height | lat, lon | what makes it hard | reference photo URL |
|---|---|---|---|---|---|
| San Francisco Transition Structure | way/123559872 | 16 | 37.79582, -122.391787 | OSM tags it `roof=quadruple_saltbox`, a compound multi-ridge roof shape the crown grammar (flat/parapet/hip/mansard/pyramid/spire/dome/lantern/stepped/mast/sawtooth/spires/sliced) has nothing close to; likely a Muni/rail transportation structure with an irregular massing, not a simple extruded prism. | https://www.openstreetmap.org/way/123559872 |
| Swedenborgian Church of San Francisco | way/262577281 | 0 | 37.790415, -122.446227 | 1895 Arts & Crafts church (A. Page Brown/Bernard Maybeck/A.C. Schweinfurth): a low, irregular brown-shingle massing with a deep porte-cochère, an asymmetric bell gable and a garden courtyard wrapping the building — not footprint-extruded, and its character is entirely in the shingled roofline rather than a wall grammar the tower kit can express. | https://en.wikipedia.org/wiki/Swedenborgian_Church_of_San_Francisco#/media/File:Swedenborgian_Church,_San_Francisco.JPG |


<!-- ======== signs-todo.md ======== -->

# Large signs that want 3D lettering

Signs whose LETTERING is the landmark — the thing you recognise from a distance is the word itself, standing
proud of a frame with light and shadow on it. Those want real extruded letterforms from `tools/signgen`
(add a line to `tools/signgen/signs.json` and the bake builds it), not the 3×5 block font and not a texture
pasted on a plane.

The test: **would a photograph of it be recognisable with the letters removed?** If no, it belongs here.

Done:

- [x] **Ghirardelli**, Ghirardelli Square roof — mixed-case serif, bulbs along the letters, on an open steel
      lattice. The lattice is half the landmark and stays procedural (`ghirardelliSign`).

To do, roughly in the order a rider meets them:

- [ ] **Fisherman's Wharf** — the crab wheel sign at Jefferson & Taylor. Currently `wharfSign`, block letters.
      The crab and the wheel matter as much as the word; the lettering is a curved arc, which signgen cannot
      do yet (it sets a straight line).
- [ ] **The Warfield**, 982 Market — vertical blade, individually lit channel letters.
- [ ] **Orpheum Theatre**, 1192 Market — big vertical blade plus a marquee.
- [ ] **Golden Gate Theatre**, 1 Taylor — blade sign on the corner.
- [ ] **Castro Theatre**, 429 Castro — the neon blade, the single most photographed sign in the city after
      Ghirardelli. Outside the current box, but it will be in scope when the box reaches the Castro.
- [ ] **Alcazar Theatre**, 650 Geary — already modelled as a building (civic-1); its sign is not.
- [ ] **Great American Music Hall**, 859 O'Farrell — modelled as a building; the sign wants doing.
- [ ] **Hotel roof signs** on Nob Hill and around Union Square — the Mark Hopkins, the Sir Francis Drake's
      old sign, the Huntington. Roof-mounted capitals on a frame, visible along whole streets.
- [ ] **Bay Bridge / Embarcadero** — no lettering, but the same treatment applies to the clock faces on the
      Ferry Building, which are read from as far away and are currently flat.
- [ ] **Pier sheds** — the painted PIER 39 / PIER 45 numbers are flat and that is correct for them. Listed
      here only so nobody "upgrades" them: they are painted ON the shed, not standing off it.

Notes for whoever picks this up:

- `signgen` sets a straight line of text. A curved or arched word (the crab wheel, some marquees) needs an
  arc option — sample the text along a circle rather than a baseline.
- Neon is the bulb path with a smaller spacing, a tube instead of spheres, no letter extrusion, and the
  emission raised; see the README.
- Keep the FRAME in the builder. Signs differ far more in their frames than in their letters, and the frame is
  where the kit (`beam` for a truss, `boxAlong` for a box) already does the work.
