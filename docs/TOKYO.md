# Tokyo as a third city (research, 2026-12-23)

**Question:** can Tokyo be the third city, where exactly, and what would it need?

**Answer:** yes. Its open data is as good as Paris's or better.

- **Area:** the eastern centre, Tokyo Tower to Skytree, about 60 km². Shibuya and Shinjuku come later, as an extension.
- **What limits it:** landmark work, as in Paris. Street memory is not close to a limit.
- **Biggest engine change:** driving on the left. Nothing supports it today.
- **First step:** a mini city at Nihonbashi, before any landmark work.

Nothing is built. Figures marked *measured* were counted on 2026-12-23. §9 lists what is still unconfirmed.

---

## 1. The area

**Core box: south 35.652, west 139.730, north 35.722, east 139.815** (7.7 × 7.8 km, 60 km²).

It holds the Imperial Palace, Tokyo Station, Ginza, Nihonbashi, Tsukiji, Tokyo Tower, Zojo-ji, the Diet, Yasukuni, the
Budokan, Ochanomizu, Akihabara, Ueno, Asakusa, Ryogoku and Skytree.

### Landmark supply, by zone (Wikidata, measured)

"Structures" are built things, stations excluded where tagged so. "Languages" is the number of Wikipedia-family pages, a
rough measure of fame. These are candidates, not a work list: some are demolished or minor.

| Zone | km² | Structures | With a photo | 3+ languages | 8+ languages |
|---|---|---|---|---|---|
| A. Palace, Marunouchi, Ginza, Nihonbashi | 14.6 | 711 | 548 | 211 | 97 |
| B. Akihabara, Ueno, Asakusa, Skytree | 13.8 | 632 | 521 | 112 | 47 |
| C. Tokyo Tower, Roppongi, Shiba | 5.6 | 230 | 192 | 58 | 21 |
| D. Kudan, Hongo, Kagurazaka | 6.3 | 182 | 170 | 36 | 16 |
| **Core (A to D)** | **40** | **1,755** | **1,431** | **417** | **181** |
| E. Shibuya, Harajuku | 7.5 | 233 | 214 | 70 | 29 |
| F. Shinjuku | 6.6 | 226 | 188 | 76 | 32 |
| G. Odaiba, Toyosu | 15.8 | 138 | 115 | 69 | 20 |

The four zones cover 40 of the box's 60 km²; the rest is mostly between them and along its edges.

The same query on Paris timed out, so there is no measured ratio to your ~1,000 Paris landmarks.

### Landmark budget

Generic buildings cost almost nothing, so bake the whole core at the start and spend landmark effort in this order:

| Stage | Landmarks | What it buys |
|---|---|---|
| 1 | ~40 | The ones people expect, one on nearly every stretch of the main loop. Playable |
| 2 | to ~180 | About the number with 8+ languages. A good city |
| 3 | to ~420 | About the number with 3+ languages. Paris-like density along the routes |
| 4 | +60 | Shibuya, Harajuku and Shinjuku, if stage 2 went well |

Your own figure is the best guide: Paris's ~1,000 landmarks took months, so stage 2 is about a fifth of that count, and stage 1 about
4%. The repo's per-building token costs (4–14k, BUILDINGS.md) were measured on San Francisco's ordinary tall buildings, so they
don't predict temples, stations and towers.

**Statues and monuments** are extra. Paris has another ~1,000; for Tokyo I only have 571 mapped artworks in the core, of any quality.

**Stage 1 candidates:** Tokyo Tower, Zojo-ji, the Diet, Sakuradamon, Nijubashi and the palace keeps, the Budokan, Yasukuni's
torii, Holy Resurrection Cathedral, Hijiribashi, Kanda Myojin, Radio Kaikan, the Ueno museums, Bentendo, Kaminarimon, Senso-ji and
its pagoda, Asahi Beer Hall, Skytree, the Kokugikan, the Sumida bridges, Nihonbashi, Mitsukoshi, the Bank of Japan, Tokyo Station,
KITTE, the International Forum, Wako, Kabuki-za, Tsukiji Hongan-ji.

### Why not somewhere else

- **Shibuya and Shinjuku first:** they are more famous to visitors, but PLATEAU's roof models cover only their station areas
  (§2). Shinjuku's towers can be far-skyline stand-ins from day one, as La Défense is.
- **All 23 wards:** 628 km², mostly houses. It would be generic buildings only.
- **Odaiba:** few landmarks per km², and cut off by the harbour.

### Main loop, about 29 km

Tokyo Tower → Diet → round the Palace moat → Budokan and Yasukuni → Jimbocho → Ochanomizu → Kanda Myojin → Akihabara → Ueno →
Kappabashi → Senso-ji → Skytree → down the Sumida → Ryogoku → Nihonbashi → Tokyo Station → Ginza → Tsukiji → Tokyo Tower.

The length is an estimate: 23 km in straight lines, plus a quarter. Its climbs are short (§3).

The KK Line, about 2 km of elevated road round Ginza, closed to cars in April 2025 and is being turned into a walkway. It would make
a fine car-free ride in the game, years before the real one is finished.

### Memory

| | Tokyo core | Current Paris box |
|---|---|---|
| Area | 60 km² | ~350 km² |
| Drivable street ways (measured) | 15,130 | 75,067 |
| Per km² | ~250 | ~215 |

The core has a fifth of Paris's streets, at similar density. You're right that this limit comes later.

---

## 2. The data

| Need | Source | What it holds | Licence |
|---|---|---|---|
| Streets, names, POIs, outlines | OSM, Geofabrik Kanto extract, 532 MB | 130,507 buildings in the core, only 20% with storeys | ODbL |
| Building height, storeys, use, roofs | **PLATEAU 2025**, by ward, 1 km tiles | Every building as a block, roof shape (LOD2) for most of the core | see §9 |
| Bridges | PLATEAU `brid` | 272 in Chuo, 124 in Chiyoda, all LOD2 | see §9 |
| Street furniture | PLATEAU `frn` | ~7,000 modelled items in each of Chiyoda, Chuo, Minato and Taito | see §9 |
| Ground | GSI 1 m elevation tiles (`dem1a_png`) | Works to zoom 17; the 23 wards were added October 2025 | PDL 1.0 |
| Ground, finer | Tokyo point cloud, 16+ points/m², 0.25 and 0.5 m grids | Has a surface model too, like IGN's MNS | CC BY |
| Street trees | Tokyo metropolitan roads CSV | **26,659 in the core**, with position, species, height, crown, girth | CC BY |
| Trains | Toei and Tokyo Metro GTFS | Lines and timetables | Toei CC BY; Metro see §9 |
| Photos | Mapillary, Commons | Mapillary hit the 1,000-image cap at all eight spots tried | per image |

Panoramax is thin in the east (42 pictures for all of Asakusa and Skytree) and better in the centre and west. The Panoramax restyle
tools would need a Mapillary source for the east.

### Roof models: share of buildings with LOD2, by 1 km tile (measured)

Rows run north to south, columns west to east.

| Lat | .688 | .700 | .713 | .725 | .738 | .750 | .762 | .775 | .787 | .800 | .812 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 35.717 | 0 | 2 | 5 | 0 | 0 | 0 | 64 | 99 | 100 | 70 | 4 |
| 35.708 | 0 | 15 | 0 | 0 | 0 | 0 | 65 | 100 | 98 | 32 | 6 |
| 35.700 | 2 | 1 | 0 | 0 | 44 | 21 | 52 | 100 | 60 | 3 | 9 |
| 35.692 | 49 | 37 | 0 | 0 | 29 | 97 | 99 | 100 | 77 | 23 | 70 |
| 35.683 | 61 | 39 | 16 | 31 | 8 | 67 | 100 | 100 | 16 | 0 | 0 |
| 35.675 | 0 | 4 | 9 | 48 | 19 | 62 | 100 | 100 | 23 | 0 | 0 |
| 35.667 | 0 | 0 | 14 | 100 | 100 | 100 | 100 | 99 | 30 | 5 | 0 |
| 35.658 | 33 | 37 | 0 | 77 | 100 | 100 | 99 | 99 | 32 | 0 | 0 |

The solid block from Tokyo Tower through Ginza and Akihabara to Asakusa is why the core box is where it is.

### How to use PLATEAU

The earlier verdict on Paris CityGML (textures unusable, OSM enough) holds for textures. Tokyo differs in two ways:

1. **Generics:** take height, storeys, use and structure from PLATEAU, since OSM has storeys for one building in five.
2. **Landmarks:** use the LOD2 shell as the reference for massing and roofs, before looking at photos. Around Tokyo Station all 1,022
   buildings have one, with a median of 46 polygons; in Asakusa the median is 18. Shells replace measuring, not modelling.

**Recommendation:** keep OSM outlines and join PLATEAU to them by position. The bake, supersession and landmark manifests are keyed
to OSM ids. The price is that OSM outlines may be cruder in places; compare the two on the mini.

Traps found in the files:

- Missing values are written as `9999` storeys (21% of one tile) and `-9999` height.
- Few buildings are named, and some names are of a tenant: one 235 m tower is labelled as a primary school. Match by position.
- Files are large. The Tokyo Station tile is 166 MB. Fetch single tiles through the catalogue API
  (`api.plateauview.mlit.go.jp/datacatalog/citygml/<ward code>`), never whole wards. This Mac's disk has 51 GB free.

---

## 3. Terrain

Mostly gentle: roughly 2 to 5 m above sea level in the east, 20 to 33 m on the hills west and north (measured).

| Low city | m | Hills | m |
|---|---|---|---|
| Skytree | 1.9 | Yasukuni | 26.5 |
| Tokyo Station | 3.6 | Roppongi | 30.6 |
| Akihabara | 3.8 | Kanda Myojin | 19.9 |
| Asakusa | 4.0 | Ueno hill | 17.4 |

The climbs are short and steep where the two meet: Kudanzaka, Ochanomizu, Akasaka, Ueno. For a trainer it is closer to Paris than
to San Francisco.

- **Below zero is not water.** Sampled tiles go down to -3.9 m. Use water outlines, never a height threshold.
- **The tiles have gaps**, 0–30% in the tiles sampled, and one fell on the Diet itself. Fill water and moats from their outlines, and
  buildings from the ground around them or from Tokyo's own 0.5 m grid.

---

## 4. Overpasses, bridges, tunnels

This is the hardest part of the city, and the engine's weakest area so far (SEINE-MULTILEVEL.md, twelve rounds).

In the core (measured): 264 expressway bridge pieces, 502 street bridges, 1,150 footbridge and deck pieces, 39 street tunnels. More than
half the surface railway pieces are on viaducts (546 of 1,047).

### Where the heights come from

I compared PLATEAU with the ground model at the same points:

| Layer | Heights | Use it for |
|---|---|---|
| `tran` LOD1 and LOD2 | **None. Everything is at 0** | Real road and pavement outlines, so widths |
| `tran` LOD3 | Real. Expressway No. 4: median 6.5 m above ground, up to 12.2 | Road heights, where it exists |
| `brid` LOD2 | Real. In ten bridges, most sit a median 4–8 m above the ground or water below | Decks and girders |
| Point cloud, surface minus ground | Real, everywhere | Whatever the first two miss |

This compared one road tile and ten bridges, whose types the files don't say. Coverage also varies a lot by ward:

| Ward | Bridges modelled | Road pieces with real heights (LOD3) |
|---|---|---|
| Chiyoda | 124 | 5,231 of 15,375 |
| Chuo | 272 | 7,105 of 14,539 |
| Minato | 313 | 6,747 of 17,535 |
| Taito (Ueno, Asakusa) | 59 | 451 of 22,221 |
| Sumida (Skytree) | 21 | 99 of 27,223 |

So in the centre, use `brid`, then `tran` LOD3, then the point cloud. **In the north-east, and for railway viaducts, which PLATEAU has no
layer for in these wards, plan on the point cloud.** Together these play the part BD TOPO plays in Paris.

**The point cloud is big.** Its surface model comes only as LAS, about 200 MB a sheet; the ready-made grids are bare ground. If a sheet is the
standard 400 × 300 m, the core is about 500 sheets, or 100 GB, and this Mac has 51 GB free. Fetch only the sheets along
viaducts and bridges, and reduce each to a grid before getting the next.

### How to build it

- **Use the solved-profile method proposed in SEINE-MULTILEVEL.md §6.** Do not extend the per-bridge fixes: Tokyo has too many
  crossings to hand-correct.
- **Expressways:** one generator for the Shuto: steel box girders, single or paired piers, sound walls, green signs. Traffic on it is
  scenery; bikes are banned there.
- **Railway viaducts:** a second generator, with brick arches (Yurakucho to Kanda) and concrete, and shops underneath.
- **Bridges worth modelling:** Nihonbashi, Hijiribashi, Kiyosu, Eitai, Kachidoki, Azuma, Kototoi, Nijubashi.
- **Nihonbashi stays under its expressway**, as it is today. The viaduct's removal is planned for about 2040.
- **Underground passages:** drop them at the bake, as they are not rideable. The station areas are full of them.

---

## 5. Generic buildings

Thirteen recipes should cover the core. PLATEAU's use, storeys and structure choose between them, so the classifier will guess
less than San Francisco's did.

| Recipe | Where | New work |
|---|---|---|
| **Zakkyo**: narrow, 4–10 floors, a sign for every tenant, outside stair | Everywhere, above all Akihabara, Ueno, Shimbashi | Yes, the most important |
| **Manshon**: slab flats, long balconies, open corridors behind | Everywhere | Yes |
| Pencil flats: one flat per floor, 8–14 floors | Kanda, Asakusa, Nihonbashi | Variant of manshon |
| Tower flats, 30+ floors | Riverside, Tsukishima | From `towerblock` |
| 1960s–90s office: tile, ribbon windows | Kanda, Nihonbashi, Toranomon | From `bauhaus` and `parismodern` |
| Glass office tower | Marunouchi, Shiodome | `skyscraper` as it is |
| Pre-war stone or brick commercial | Ginza, Nihonbashi | From `classical` and `brick` |
| Department store and boutique | Ginza | Partly |
| Small house, 2–3 floors: siding, tiny car space | Yanaka, Hongo, Sumida | Yes |
| Wooden or copper-fronted old shop | Kanda, Yanaka, Tsukiji | Yes |
| Small temple or shrine: tiled roof, gate, wall | Everywhere: 454 mapped worship points | Yes, as a kit |
| Convenience store and other low shops | Everywhere: 1,121 in the core | From `storefront` |
| Workshop and warehouse | Kuramae, Sumida | From existing industrial |

- **Do the temple kit first.** Curved tiled roofs, bracketed eaves, torii, lanterns and stone fences serve the generics and
  perhaps a quarter of the stage 1 landmarks.
- **Buildings do not touch.** Leave a gap of about half a metre and blank side walls, where Paris has party walls. That exposes more wall,
  so watch the triangle count.
- **Roofs are flat and busy:** water tanks, air conditioning, stair heads, billboards.

---

## 6. Streets

- **Drive on the left.** `laneOf` puts traffic right of centre in `src/sim/traffic.ts`, `src/sim/traffic-head.ts` and
  `runtime/geo/sim/traffic.hpp`. Turning priority, overtaking, the rider's own offset, bus stops, parking, signal and sign placement, and
  car models (driver's seat) all need checking. Make it one region setting, and test it by mirroring an existing mini.
- **Back streets have no pavements.** They are 3–6 m wide, shared, with a painted white line and a green edge strip. OSM gives almost no
  widths (175 streets in a larger box), so take them from PLATEAU road outlines.
- **Poles and wires:** the look of the back streets. OSM maps only a fraction, so generate them on narrow streets and leave
  main streets clear. `overhead.ts` is the start.
- **Markings:** zebra crossings, white or orange centre lines, 止まれ painted at stops, blue bike arrows on the left.
- **Furniture:** vending machines (3,608 mapped in the larger box), white guard rails, tactile yellow paving, green phone boxes, bike
  parking, small police boxes. PLATEAU's furniture models show what stands where on main streets.
- **Trees:** ginkgo leads by far (3,543), then plane (1,910). Use the CSV directly, as `streetTrees: 'datasf'` does. It covers
  metropolitan roads only, so ward streets and parks need OSM or generated trees.

---

## 7. Signs

| Sign | What to do |
|---|---|
| **Projecting vertical signs** | New geometry: stacked boxes up the building edge, a board per floor, lit at night. This makes the street read as Tokyo |
| Shop names | Add `ja` to `ShopLanguage` with its own trades and names. Real POI names first: 29,114 named in the core, and 10,093 shops and amenities have an English name |
| Type | `signs.ts` uses the system's fonts, so kanji will look different on each machine. Ship an open font such as Noto Sans/Serif JP, cut down to the characters used |
| C++ version | Draws from a prebaked glyph page, so bake the kanji the city actually uses |
| Road signs | A `jp` signkit catalogue: red triangle 止まれ, blue guide signs in two languages, no-entry with bicycles excepted |
| Traffic lights | Horizontal, on an arm, at the far side of the junction |
| Street names | Most small streets have none, since addresses go by block (general knowledge; the OSM count failed, so check it on the mini). Turn prompts should use junction names, main roads and landmarks. Show Japanese and English together |
| Adverts | A Japanese set for the `affiches` atlas, with invented brands, as elsewhere |

---

## 8. POIs and transit

**POIs:** the existing OSM route works. Large buildings hold dozens of tenants, so place POIs by floor (`level`) where tagged, and
put only ground-floor ones on the shopfront; the rest feed the vertical signs.

**Transit**, in order of what a rider sees:

1. **JR viaduct trains** through Shimbashi, Tokyo, Kanda, Akihabara and Ueno: Yamanote green, Keihin-Tohoku blue, Chuo orange, and the
   Shinkansen. The strongest moving thing in the city.
2. **Subway entrances:** 809 mapped. One Tokyo Metro and one Toei entrance model.
3. **Toei buses**, and the taxis, which matter as much.
4. **Tokyo Monorail and Yurikamome** at the southern edge; water buses on the Sumida.

Trains need only track geometry and a believable interval, not timetables. That avoids the Tokyo Metro licence question
altogether. I did not look for a JR East timetable.

---

## 9. Not confirmed

- **PLATEAU's licence for the 2025 ward files.** The older 23-ward package says anyone may use it free, commercially included. The site
  policy says each municipality owns its data. Read the notes in one ward's package before shipping anything.
- **GSI survey rules.** The 1 m ground data needs a credit. Whether a shipped game needs more was not checked.
- **Tokyo Metro data** is under ODPT's own licence, which I have not read.
- **Buildings and artworks in a game.** Japan's copyright law (Article 46) is generous about buildings and outdoor art, but I found
  nothing specific to games. Tokyo Tower, Skytree and shop brands may also have trademark rules. Worth asking before a commercial release.
- **Sections 5 to 7 are mostly general knowledge** of Tokyo's buildings, streets and signs. I examined no street photos.
- **PLATEAU furniture kinds** are numeric codes that I did not decode, and I looked at no textures.
- **Mapillary's angles.** There are plenty of pictures, but nobody has checked that they show the landmarks well.

---

## 10. Order of work

1. **`nihonbashi-mini`**: 35.670–35.688, 139.760–139.778, about 3 km². It has the expressway over the river, brick railway arches, the KK
   Line, Tokyo Station and Ginza, and LOD2 on every building. If the levels work here they will work anywhere in the core.
2. **Left-hand traffic**, as a region setting, on that mini.
3. **Terrain and PLATEAU readers**: ground, heights and storeys, bridge decks.
4. **Zakkyo, manshon and vertical signs.** Judge the look here, before any landmark.
5. **Temple kit and `asakusa-mini`.**
6. **Bake the core** with generics and stage 1 landmarks.

Stop after step 4 if it doesn't feel like Tokyo. Little landmark effort will have been spent by then.

### Decisions for the owner

1. TypeScript or C++? The port is meant to become primary. The bake and data readers serve both, but sim, sign and generator work would be
   done twice.
2. Is the eastern core right, with Shibuya left for stage 4? It is the one famous omission.
3. Is ~180 landmarks the right target for a first public version?

---

## Sources

- PLATEAU: [23-ward dataset](https://www.geospatial.jp/ckan/dataset/plateau-tokyo23ku), [site policy](https://www.mlit.go.jp/plateau/site-policy/)
- GSI: [1 m elevation for the 23 wards](https://www.gsi.go.jp/gazochosa/gazochosa61009.html), [terms](https://www.gsi.go.jp/kikakuchousei/kikakuchousei40182.html)
- Tokyo: [point cloud announcement](https://www.metro.tokyo.lg.jp/information/press/2024/10/2024103126), [point cloud catalogue](https://catalog.data.metro.tokyo.lg.jp/dataset/t000029d0000000024), [street trees](https://spec.api.metro.tokyo.lg.jp/spec/t000014d2000000029-d9778d0a279f60640ad6ce0f800855b4-0?lang=en)
- Transit: [ODPT, Toei](https://ckan.odpt.org/dataset/?organization=toei), [ODPT, Tokyo Metro](https://ckan.odpt.org/dataset/?organization=tokyometro)
- Expressways: [Nihonbashi undergrounding](https://www.shutoko.jp/ss/nihonbashi-tikaka/future/), [KK Line](https://www.toshiseibi.metro.tokyo.lg.jp/machizukuri/machi_project/toshi_saisei/kk_arikata) (dates from search summaries, pages not read)
- [Copyright Act of Japan](https://www.japaneselawtranslation.go.jp/en/laws/view/4207/en)
- [Geofabrik Kanto extract](https://download.geofabrik.de/asia/japan/kanto.html)
