# Tile format V4: the design (first draft, 29 December 2026)
The contract between the bake (`bakery/`) and the game (`runtime/`). Written as JSON for now; a binary form comes later and changes nothing said here. Nothing is built until both sides are refactored.

Marks: **[C]** read in the code. **[M]** measured for this document: every 16th tile of both cities, times 16 (it gives 90.0 MB for Paris where the study over more tiles gave 92). **[S]** from the study `todo/TILES-LATER.md`. **[G]** a guess. Without a mark it is a proposal. Paths are from `runtime/` unless they begin with `src/`, `public/`, `plans/`. "zip" is what a player downloads.

## 1. Goals, and what V4 is not
1. **One tile, alone, draws its square completely.** No neighbour, no whole-city list, no place file needed. Only a neighbour's overhanging things may be missing until it comes.
2. **One place to look.** A fact about a place is in the tile of that place, whether it came from OSM, a city register, a photo or a hand-written list.
3. **Facts, not rules.** The bake says where a door is. It never has to run the game's code to find out, and the game never has to guess it.
4. **Nothing of city size is read at the start**, or Tokyo will not fit.
5. The game may still change how everything looks without a new bake.

V4 is not: a list of triangles; a place for pictures, models or words that many places share; a save file; a solution to the heights problem (`plans/bake-refactor/PLAN.md` "Later: how heights could be solved"). It only has room for that solution's result.
### Who decides: one minute for a new kind of thing
Ask in this order and stop at the first yes.

| # | Question | Then |
|---|---|---|
| 1 | Does it depend on the device, the hour, the weather, the season or a setting? | **run time** |
| 2 | Does it move? | the movement is **run time**; its home, route or paddock is a fact: go on with that |
| 3 | Is it the same in every city, or in every place of a region or language? | **app, region or language file**. The tile holds only its key |
| 4 | Is it one thing that must be known far from where it stands (routing, skyline, a line's stops)? | **city file**, and the thing itself is still in its tile |
| 5 | Can it be worked out from this tile alone, always with the same result, and does nothing else need to know the result? | **run time**, seeded by its place |
| 6 | Anything else | **in the tile**, as a fact: what, where, which way, how big |

Question 5 is the heart. A window's curtain passes it. A door fails it: pots, signs, the kerb and deliveries all need to know the door. "There are very many" is then a check, not a reason of its own: if a "yes" at 6 costs more than about 1 % of the tiles, look for a smaller fact that gives the same result (section 3, bays).

How the owner's reasons map: 1 (very many, or equal to the ground) is 5; 2 (moves) is 2; 3 (tuned often) is no reason in a release, see section 6; 4 (crosses edges) goes away with the halo below, except routing; 5 (seen from everywhere) is 4.

Two rules follow:
- **Never store what equals a default.** No height means "on the ground". No `on` means the open ground.
- **Never store the same truth twice.** A street's height is kept three times today [C, `SURFACES.md`]. In V4 it belongs to the surface (ground or structure); street, rail and ride graph only name that surface (section 3.0).

## 2. Independence
### The square, the halo and the seam rule
A tile is 200 m, as now. It covers its south and west edge but not its north and east edge, so a point belongs to exactly one tile. Around it lies the **halo**, 24 m wide.

- **Own**: what stands in the square. The tile draws it.
- **Halo**: what lies outside but shapes the inside. Marked or cut so that it is never drawn twice.
- **Seam rule**: *what is drawn at the edge may depend only on what lies within the halo.* Both tiles hold the same facts there, so both work out the same edge.

Why 24 m: a street changes the ground up to its half width and pavement plus .3 m, and a park's grass 8 m further [C, `geo/grade.hpp:120,132`]. The widest street with its pavement is 13.5 m from the middle [M], so 21.8 m. A smaller halo saves little: Paris holds 1.92 M street points with none, 2.25 M with 24 m, against 2.68 M today [M].

**Test**: build a tile alone, then with its eight neighbours. The meshes must be equal, byte for byte. This replaces trust in the seam rule, and it is the acceptance test for each layer.
### What happens today (why this is work)
Tiles are not independent now: "near" means the 3 x 3 tiles [C, `geo/layers.hpp:26-46`], and the game keeps a ring of 3 tiles, so 7 x 7, in memory because each built tile reads its neighbours [C, `godot/src/ride_port.cpp:399`]. Neighbours are read for: arcades (`arcades.hpp:425`), café terraces, the low wall on banks (`bank_edge.hpp:79`), rings of the houses around (`city_buildings.hpp:493`), houses on stilts (`:254`), bridges (`city_bridges.hpp:1001`), signs, mosaics, entertainers, ground backing, animals.
With independent tiles the data ring can shrink by one, which matters on the phone.
### Layer by layer at the edge
| Layer | In the tile | Drawn by | At the edge |
|---|---|---|---|
| Ground grid | square plus a strip: at least one post, and at least 8 m | each its square | both have the same posts on the edge, as today (`src/city/tiles.ts:307`). The strip gives slope and light at the edge |
| Streets, paths, rails | every line that passes square or halo, **cut at the first of its own corners past the halo** | each its square | no new corner is made, so both tiles have exactly the same line. `from` says how far along the whole line the piece begins, so that dashes and sleepers run on |
| Junctions, pavements | every junction in square or halo, with all its arms; pavements are two widths on the street | each its square | arms are complete, because the junction itself lies in the halo |
| Areas (lawn, square, lot, water) | cut at the square's edge | each its piece | `cut` names the sides that are only the tile's edge: no kerb, hedge or railing there. Facts about the whole (its size, water level) are on every piece |
| Buildings | whole, in the tile of their centre, as today (`src/city/tiles.ts:231`) | the owner, whole | hangs over: 19 % in Paris, 16 % in San Francisco; half of them less than 6 m, 1 in 100 more than 56 and 36 m, at most 306 and 85 m [M] |
| Neighbours' buildings | `foreign`: ring, base and top of those that reach into the square | nobody | keeps grass and small things out of them, and they are solid before they are seen |
| Structures (bridge, deck, tunnel) | the piece in square and halo, cut like a street, with `from` and the whole length | each its square | piers, lamps and ribs are placed by distance along the whole, so they meet |
| A bridge that is one model | the place, in the tile of its anchor | the owner | also in the skyline file if it is seen from afar |
| Walls, railings, hedges | cut like streets | each its square | `from`, as above |
| Holes | whole ring in every tile it touches | each its square | rare, so copies cost nothing |
| Trees, furniture, statues, all points | by their point | the owner | a crown or a mast arm may be missing until the neighbour comes |

Trees and furniture in the halo are not given. What a tile places near its edge is baked, and the bake sees both sides.

**May be missing until the neighbour comes**: buildings, crowns, boats and long models that belong to it; shadows and lamp light that fall over from it; people and cars. **May never be missing or differ**: ground, street, pavement, water, structure.

**What the bake must resolve, because it needs more than the halo**: a water's level (done today, `src/city/tiles.ts:258`) and whether it is wide; a lawn's full size; a building's base (done today: `z` is set on every building [M]); which walls touch another house; which arcade or terrace runs on over the edge; names dealt so that no two near ones are alike; what an ad may not repeat.
### Levels of detail and far tiles
The same format at three sizes. A far tile is also complete alone.

| Level | Size | Holds | Replaces |
|---|---|---|---|
| 0 | 200 m | everything | today's tiles, and the "far" kind inside them (26 % of Paris's buildings [M]) |
| 1 | 1.6 km (8 x 8) | ground at 20 m, water, woods, large roads, buildings as blocks with a colour | `terrain.bin`, `farmass.bin`, the waters in the index |
| 2 | 12.8 km | ground at 80 m, coast, woods, the tallest masses | the outer part of the same files |

Between two levels the finer one hangs a skirt; the edges need not meet exactly. A level 0 tile whose detail is low (suburb, open country) says `"detail": "plain"`: fewer layers, same format. No level is needed to draw another one: the game may show level 1 until level 0 is there.

## 3. The contents
### 3.00 Very large buildings, and things with several roles (owner, 29 December 2026)
**Every building is stored once, whole, in the tile of its centre, up to 400 m long. Longer ones are special cases, made by hand** (split, a structure, or a landmark builder); the bake lists them and stops if one has no entry. No copies in other tiles.
- Why it holds: the game keeps rings of 200 m tiles round the rider. The furthest a building stands out past its own tile is 306 m in Paris and 85 m in San Francisco [M]; three rings cover 600 m, two 400 m. With one ring this would no longer be true.
- Counted by longest distance between corners, all tiles, without parts [M]: Paris 219,108 buildings, 181 over 200 m, 41 over 300, **15 over 400**; San Francisco 111,399, 44, 7, **1**. Tokyo not known.
- Level of detail goes by the distance to the nearest wall, not to the centre. "Large" means the footprint: a tall tower on a small plot needs the skyline role instead.

**Roles instead of types.** The Golden Gate Bridge is a skyline object, a deck and a large building at once. So a thing has one identity and any of these roles: **skyline** (a simple form in the city's file, for far away), **surface** (what one stands on: ground or structure, in the tiles), **solid** (what one cannot pass), **model** (a landmark builder, named in the tile, drawn once). An overpass has surface and solid; a stadium solid, model, perhaps skyline.
- **The data owns the surface, the builder draws round it.** A builder reads the deck's line and heights and never makes its own, or wheels and road part.
- Skyline and model must hand over at one distance: never both, never neither.
### 3.0 Surfaces come first, routes lie on them (owner, 29 December 2026)
**Every route lies on the ground or on a structure, by definition. A route has no height of its own, and no shape is ever made out of a route.** Routes are streets, paths, stairs and rails, for riders, people, cars and trains alike.
- **The bake makes surfaces**: the ground, already shaped by the streets on it, and structures with outline and heights. Where OpenStreetMap has only a line for a bridge, the bake turns it into a structure, once. The game never does.
- **A route says which**: `on` names a structure, no `on` means the ground. A route that goes over a bridge is cut where the surface changes; the two surfaces meet there at the same height, and the bake tests it.
- **A tunnel is a structure too**: a floor with a roof. A flight of steps is a structure with a pitch, or ground.
- **A route without a surface is a fault of the bake**: it gets one, or it is left out. V3 has many: of 4,067 tunnel edges in Paris only 82 have a surface [S].
- **Not routes in this sense**: what hangs, floats or flies (gondolas, boats, planes). Their path is a line in space or on the water.

This overrules every "heights" on streets, paths and rails further down (tables 3.1 and 3.2, the example), which were written before it. To be reworked: how the ground holds a street's bed. A 20 m grid is too coarse for a smooth ride. Proposal: the ground layer is the grid **plus street beds** (a line with heights and a half width, as the ground's own part), so the truth stands once, in the ground, and costs about what the streets' heights cost today [G]. A finer grid near streets is the other way, simpler to read and much bigger.
Units: metres with two decimals, from the tile's south-west corner, x east, z north. Heights `y` in metres above the city's zero. Directions in degrees, clockwise from north. Along a line, "left" and "right" follow the line. A ring runs anticlockwise; wall *i* runs from corner *i* to the next. Every thing that can be corrected has a stable `id`.
### 3.1 Every kind of thing
"-" means nothing there. "Key" means the tile names it and the app or region holds what it looks like.

| Thing | In the tile | At run time | City file | App, region, language |
|---|---|---|---|---|
| Ground | posts, step, strip, material | the street's bed pressed in, grass blades, ground litter | - (far: level 1, 2) | materials |
| Streets, paths, pavements, stairs | line, heights where not on the ground, kind (also `steps` with pitch, `ramp`), width, pavement left and right, lanes, paint, surface | mesh, kerb, tactile strips, dashes, steps, wear | ride graph | paint, kerbs, driving side |
| Junctions, crossings, lights, road signs | node, arms, control, crossing places; each post with x, z, yaw, sign keys | corner shape, signal phase | - | crossings, signs by region |
| Parking bays | on the street: side, from, to, kind | which cars stand there | - | - |
| Plazas; holes | ring, plane, paving; ring, floor, wheels yes or no, cover | mesh, blend at the rim, walls | - | paving |
| Bridges, decks, lids | structure (3.4) | mesh, or the named model | skyline if seen from afar | styles |
| Tunnels, cuts, underpasses | structure with mouths, clear height, lamps yes or no | mesh, light | - | styles |
| Walls, quays, railings, fences, hedges, cliffs | line, foot, top, kind | mesh | - | kinds |
| Rails, tram track; stations, stops | line, heights, kind, the street it lies in; place, kind, name, entrance yaw | sleepers, wires, masts, waiting people | transit lines | stock, entrances |
| Water, beach, surf, rocks | area with level, wide, kind; line of the surf; `rock` zone | waves, foam, single stones | - | colours, rock kinds |
| Generic buildings | ring, base, levels, roof, style, look, walls with bays and doors (3.3) | walls, windows, balconies, ornament, ivy, chimneys | - | styles |
| Building "looks" | `look`: colour, material, windows, balconies... only what is known | what is not known, by the building's seed | - | vocabulary, palettes |
| Modelling language (planned) | `bml`: the text itself if used once, else a key | mesh | - | shared texts |
| Landmarks | `model`: builder, place, yaw, parameters; the outlines it claims | mesh | skyline; landmark places for the map | the C++ builder |
| Shops, one or many bays, and above each other; upright signs | on the wall: floor, bays, name, trade, brand; `column` with the shops it names | sign shape, layout of letters, awning, goods, room behind | - | words, letters, rooms, writing direction |
| Doors, garages, passages; use of the building | on the wall: bay, kind, sill height, number; `use` | leaf, open or shut; lit windows, rooms | - | door styles |
| Arcades, terraces, awnings over streets | wall fact, or line with depth | tables, chairs, guests | - | - |
| Street trees | x, z, species key, height, age, pruning | shape, leaves by month | - | species files |
| Woods, flower beds, planned gardens, hedges, topiary, courts, playgrounds, golf | area or court with its parts, mix, density; only plants a map or a person knows | every single plant, mesh | - | mixes, kits |
| Furniture: lamps, benches, bins, posts, kiosks, columns, hydrants, bike racks, shelters | kind, x, z, yaw, seed | model, light, quality thins it | - | model by region |
| Pots, stoops, cabinets, things at the kerb, gullies, leaves, litter, graffiti | - at first (question 5, from doors and bays); baked if one is ever corrected by hand | all | - | density, pictures |
| Street ads, posters, murals | place, size, `turn` (3.5), quarter; a mural's own picture key | which picture | - | pictures, by language |
| Street name plates, house numbers | on the wall: place, text | letters | - | plate style |
| Statues, fountains, vases, flags, mosaics; Ferris wheel, carousel, gondola; cemeteries, containers | model key, x, z, yaw, scale; graves as area and rows | water, waving, turning, single graves | skyline if tall | models, builders |
| Road works, delivery vans | places where one is possible | which are there today | - | - |
| Buskers, entertainers, dogs, cats, zoo herds | home spot or paddock, kind | presence, act, walk | - | density |
| Walkers, cars, cyclists, birds, small mammals | density of the tile, exceptions by street; special kinds | all | - | mix, clothes, kinds |
| Trains, trams, cable cars | track | all | lines, stops, headway | stock |
| Boats that lie still, houseboats; boats, planes, balloons that go | ring or place, kind, name; nothing for those that go | rocking; position | routes, heliports, fixed balloons | models |
| Lamps' light, festoons; sound | on the thing: `lit`, `festoon`; sound follows from water, park, street | on or off, glow; all sound | - | colour, banks |
| Skyline from afar | the thing itself in its tile | which are shown | skyline | builder |
| Names on the map, tours; deliveries; credits | street and place names; doors and shops are the targets; source keys | the jobs | labels, sights, tours; full credits | food and kitchens |
### 3.2 The tile's head and its layers
| Field | Type | Note |
|---|---|---|
| `format` | text "4.0" | section 7 |
| `city`, `level`, `x`, `z` | text, number, two whole numbers | place in the grid |
| `needs` | list of words | what the game must know to draw this right |
| `detail` | `full`, `plain` | |
| `sources` | list of keys | for credits |
| `density` | walkers, cars, bikes: number, 1 = the region's normal | replaces zones, and the San Francisco table compiled into the game (`geo/town_heat.hpp`) |
| `quarter` | key | which ads, murals, clothes, shop trades |
| `ground` `streets` `junctions` `rails` `structures` `areas` `walls` `buildings` `models` `foreign` `courts` `trees` `things` `boats` | lists | below |

There is no table of names or kinds outside the tile. Today a tile cannot be read without the index, whose dictionary holds 50,184 names of Paris (1 MB) [M]. A name written in each tile that uses it is already counted in section 8.

**Street**: `id`, `line` (x, z pairs), `from`, `whole` (m along, m total), `y` (heights; left out if it lies on the ground), `kind`, `name`, `lang` if not the city's, `width`, `walk` [left, right], `surface`, `a`, `b` (junction ids, for the whole line), `oneway`, `lanes`, `paint`, `bays`, `on` (structure id), `under` (lamps burn), `step`, `rail` (track ids in it), `bike` and `cars` if not the kind's normal.
Heights are a list beside the line, not a third number in it, so that leaving them out costs nothing. Today 100 % of the tile's points have a height, and for outlines and areas the reader throws it away [C, `geo/tile.hpp:124`: `flat` takes x and y only; `zsOf`, `:129`, is called for streets and rails alone]. That is 57 % of all points in Paris, 64 % in San Francisco, and 4.4 and 2.2 MB zip [M].

**Area**: `id`, `ring`, `holes`, `cut` (which sides), `kind`, `surface`, `plane` [y, slope x, slope z] for a plaza, `level` for water, `wide`, `full` (m2 of the whole), `mix` for plants, `on`.

**Thing** (furniture, statue, lamp, sign, home spot): `id`, `kind`, `x`, `z`, `yaw`, `on`, `seed` if not from the id, `model` if one certain one, `turn`, `text`. No height: with `on` it takes that structure's, else the ground's. `lift` for one that hangs or stands on something. All furniture and trees carry a height in V3 today (`geo/tile.hpp:278,286`).
### 3.3 Buildings: the bay is the shared fact
The bake must not run the facade code, and the game must not find doors where the bake has none. Both hold if they agree on one small number per wall: **how many bays it has**. Then "door in bay 3" is the same place for both by plain division, and no metre has to be stored. Today the bay count follows from the wall's length and the style inside the facade code, and the door from that [C, `geo/facade.hpp:1360,1413`]; so a stored door in metres would drift from the drawn one whenever a style changes.

| Field | Meaning |
|---|---|
| `id`, `ring`, `holes` | 2D |
| `base` | y where the walls begin. One number: lowest ground along the ring. The game cannot work it out, since the ring may reach out of the tile |
| `height`, `levels`, `from` | m; storeys; lifted parts begin at `from` |
| `roof` | shape, height, direction, colour |
| `style`, `look`, `use`, `seed` | |
| `walls` | only walls that say something: `i`, `faces` (street, yard, party), `street` (id), `bays`, `doors` [{bay, kind, sill, number}], `shops`, `plates`, `ads` |
| `shops` on a wall | `floor` (0 = ground), `bays` [first, last], `name`, `trade`, `lang`, `brand`, `source` |
| `parts` | same fields, without walls of their own unless they face a street |
| `model` or `bml` | drawn by a builder or by the modelling language. Ring and base stay |
| `by` | id of the landmark that claims it: not drawn, but kept (section 6) |

`faces` also ends the search in neighbour tiles for a blind wall. Shop facts from Overture or a register are laid on bays by the bake, with the leftover rules of today (`geo/poi_bays.hpp`) staying in the game for bays without a fact.
### 3.4 Structures
One record for bridge, deck, lid, viaduct, tunnel, bore and cut, as the study proposes [S], **but in the tiles, cut like a street, not in one file a city**. Reasons: the owner's brief; a tile alone must know its deck; and the copies that made outlines cost 2.0 MB zip in San Francisco [S] vanish by cutting (298 k points become 7 k [M]).

`id`, `kind`, `name`, `style`, `over`, `line`, `y`, `half` [left, right], `from`, `whole`, `ring` (outline, only if it is not the ribbon), `thick`, `clear`, `piers` (m along the whole), `mouths` ([m along, open or closed]), `carries` (street and rail ids), `model`, `solid`, `mask`.
The surface to stand on is `line`, `y`, `half`. A street with `on` has its own heights left out if they are the ribbon's. `surfaces.bin` already holds such ribbons for every bridge edge [S], so the bake has the material. Joining edges to whole structures is unsolved for long viaducts and ramps [S]; until then one edge may be one structure.
### 3.5 Ads without running the game
Today a tool compiles the game's code and builds every tile to plan which poster hangs where [C, `geo/ad_plan.hpp:2-6`]. Instead the bake lists the ad places it has made itself and gives each a `turn`: a small number that no other place within 300 m has. The game shows picture (`turn` modulo the number of fitting pictures). New pictures then need no bake. Not quite as good as today's plan: with few pictures of a family two may be alike within 300 m, and "neighbours about different things" is only approximate. Bills on walls need the wall facts above.
### 3.6 Example
A made-up tile, short but with every layer (the ground's numbers are left out).

```json
{"format": "4.0", "city": "tokyo", "level": 0, "x": 12, "z": -7,
 "needs": ["structures", "upright-signs"], "detail": "full", "sources": ["osm", "overture-cdla", "plateau"], "density": {"walkers": 2.5, "cars": 0.6, "bikes": 1.2}, "quarter": "shopping",
 "ground": {"step": 20, "strip": 1, "side": 13, "material": "city", "y": "13 x 13 numbers, row by row from the south-west, first post at -20, -20"},
 "streets": [{"id": "w501.2", "line": [-61.4, 40, 88.2, 41.5, 231, 44.1], "from": 310.5, "whole": 742.0, "y": [12.1, 12.35, 12.9], "kind": "secondary", "name": "明治通り", "width": 9.5, "walk": [3.2, 2.8], "surface": "asphalt", "a": "n88", "b": "n91", "lanes": {"with": 1, "against": 1}, "bays": [{"side": "left", "from": 322, "to": 340, "kind": "delivery"}]},
  {"id": "w733.1", "line": [90, 41.5, 92.5, 138], "from": 0, "whole": 96.5, "kind": "footway", "width": 3, "surface": "tiles", "a": "n90", "b": "n97"},
  {"id": "w800.1", "line": [150, -40, 150, 240], "from": 120, "whole": 900, "on": "s7", "kind": "motorway", "width": 11, "walk": [0, 0], "surface": "asphalt", "a": "n12", "b": "n13", "oneway": true}],
 "junctions": [{"id": "n90", "x": 90, "z": 41.5, "y": 12.36, "arms": ["w501.2", "w733.1"], "control": "signals", "crossings": [{"street": "w501.2", "at": 462, "kind": "zebra"}]}],
 "rails": [{"id": "r9", "line": [-70, 180, 260, 186], "from": 1500, "whole": 5200, "y": [18.2, 18.4], "kind": "rail", "on": "s8", "line_of": ["yamanote"]}],
 "structures": [{"id": "s7", "kind": "deck", "style": "concrete-box", "over": "street", "line": [150, -40, 150, 240], "y": [21.5, 21.9], "half": [6.2, 6.2], "from": 120, "whole": 900, "thick": 1.8, "piers": [140, 175, 210, 245], "carries": ["w800.1"], "solid": true},
  {"id": "s8", "kind": "viaduct", "style": "brick-arch", "line": [-70, 180, 260, 186], "y": [17.6, 17.8], "half": [5, 5], "from": 1500, "whole": 5200, "thick": 1, "carries": ["r9"]},
  {"id": "s9", "kind": "hole", "ring": [20, 100, 32, 100, 32, 110, 20, 110], "floor": 6.2, "wheels": false, "cover": "glass"}],
 "areas": [{"id": "a4", "kind": "plaza", "ring": [10, 90, 60, 90, 60, 130, 10, 130], "plane": [12.6, 0.004, 0], "surface": "granite", "full": 2000},
  {"id": "a5", "kind": "water", "ring": [170, 0, 200, 0, 200, 60, 170, 60], "cut": [0, 1], "level": 3.1, "wide": false, "full": 41000}],
 "walls": [{"id": "q2", "kind": "quay", "line": [170, -38, 170, 60, 225, 60], "from": 60, "whole": 400, "foot": 2.0, "top": [12.0, 12.2, 12.2], "rail": "steel"}],
 "buildings": [{"id": "b1002", "ring": [96, 49, 112, 49.2, 112, 63, 96, 63], "base": 12.3, "height": 24, "levels": 7, "roof": {"shape": "flat", "colour": "#8b8b88"}, "style": "tokyo-pencil", "use": "shops", "seed": 1002, "look": {"wall": "#d8d4cb", "material": "tile", "windows": "ribbon"}, 
   "walls": [{"i": 0, "faces": "street", "street": "w501.2", "bays": 4, "doors": [{"bay": 3, "kind": "lobby", "sill": 12.45, "number": "3-14"}], 
    "shops": [{"floor": 0, "bays": [0, 2], "name": "丸亀", "trade": "restaurant", "source": "overture-cdla"}, {"floor": 1, "bays": [0, 3], "name": "Cafe Lumen", "lang": "en", "trade": "cafe"}], "column": {"at": "right", "floors": [0, 1]}}, {"i": 1, "faces": "party"}]},
  {"id": "b1003", "ring": [20, 60, 50, 60, 50, 85, 20, 85], "base": 12.4, "height": 9, "by": "temple-gate"}],
 "models": [{"id": "temple-gate", "builder": "tokyo/temple-gate", "x": 35, "z": 72, "yaw": 180, "claims": ["b1003"], "params": {"bays": 5}}],
 "foreign": [{"id": "b0988", "owner": [11, -7], "ring": [-9, 120, 4.5, 120, 4.5, 140, -9, 140], "base": 12.1, "top": 31}],
 "courts": [{"id": "c1", "sport": "basketball", "x": 60, "z": 160, "yaw": 90, "length": 28, "width": 15}],
 "trees": [{"id": "t5", "x": 101, "z": 46.6, "species": "ginkgo", "height": 11}],
 "things": [{"id": "f1", "kind": "lamp", "x": 84, "z": 47.4, "yaw": 180}, {"id": "f2", "kind": "vending", "x": 113, "z": 48.6, "yaw": 180}, {"id": "f3", "kind": "ad.column", "x": 70, "z": 48, "yaw": 0, "turn": 5},
  {"id": "f4", "kind": "sign", "x": 86, "z": 47.2, "yaw": 90, "signs": ["give-way"]}, {"id": "f5", "kind": "home.busker", "x": 40, "z": 101, "yaw": 200}, {"id": "f6", "kind": "bench", "x": 150, "z": 12, "yaw": 0, "on": "s7"}],
 "boats": [{"id": "h3", "kind": "barge", "ring": [180, 20, 184, 20, 184, 44, 180, 44]}]}
```

Hand-placed landmarks that stand on no outline are in `models` too.

## 4. Every extra file of today
"Tile" means a bake step reads the hand-written list, and the game no longer does. The lists themselves stay in `data/cities/<city>/`: they are what people edit.
### Lists of places (`places/*.json`, both cities)
| Today | Becomes |
|---|---|
| `building-labels` (2.0 MB), `hand-looks`, `hill-houses`, `front-quarters` | tile: `look` of the building |
| `ad-quarters`, `mural-quarters`, `locked-bikes`, `markets` | tile: `quarter`, or the thing itself |
| `street-lamps`, `night-lights` | tile: kind and `festoon` on the lamp or tree |
| `kiosks`, `square-benches`, `metro-entrances`, `street-mosaics`, `ferris-wheels`, `known-trees` | tile: things, trees, models |
| `entertainers`, `zoo-herds`, `wildlife` | tile: home spots and paddocks. The share that shows up stays in the region's file |
| `courts`, `golf-courses`, `flower-gardens`, `shore-gardens`, `park-grounds`, `setts`, `old-setts`, `cemeteries`, `calm-beaches`, `dry-hills`, `rock-ground`, `rocks`, `cliffs` | tile: area kinds, surfaces, `mix`, walls of kind rock |
| `bridges`, `foot-low`, `tunnels`, `tunnel-styles`, `holes`, `rail-gaps`, `bridge-walks` | tile: structures and their heights |
| `stairs`; `roundabouts` | tile: streets of kind `steps`; junctions |
| `hand-boats`, `moored-ships`; `rowing-lakes` | tile: boats; a home spot for rowing boats on the water |
| `stations`; `boat-routes`, `sky`; `map-names`, `tours`, `viewpoints`; `delivery-crossings` | city files: transit; routes; labels and tours; ride graph (a cost on an edge) |
| `balloons`; `far-towns` | tile, and the skyline file; far tiles |
### Files of the old bake and beside it
| Today | Zip Paris / SF, MB [M] | Becomes |
|---|---|---|
| `v3/index.json` | 2.5 / .25 | small index (section 5). Its parts: names, zones, `water`, `walls`, `quayWalls` (1.1 alone), `garden`, `roundabouts`, `islands`, `landmarks` all go to the tiles; `skyline` to its file |
| `v3/terrain.bin`; `v3/farmass.bin` | 3.9 / 2.3; 5.5 / 2.4 | far tiles |
| `v3/ride-bike.bin`, `.side.json` | 7.0 / 2.5 | ride graph without lines and heights (section 5) |
| `v3/ride-run.*`, `ride-bike.json` | - | go away; not declared by the game |
| `v3/river.json` | .005 | city file: routes; the shore is walls and water in the tile |
| `post/surfaces.bin`, `surfaces-report.json` | 1.6 / .43 | tile: plazas and structures; the report stays with the bake |
| `post/profile.json` | small | stays, without its fields about single places (next table) |
| `post/words.json`; `post/stamp.json`, `post/as` | small | stays: language; the release's manifest |
| `pois.bin`, `assets/poi/<city>.bin` | 1.8 / .38 | tile: shops on walls |
| `assets/poi/<city>-use.bin` | not measured (1.0 / .08 MB raw) | tile: `use` |
| `assets/ad-plan-<city>.bin`; `assets/upper/<city>.bin` (ground beside lids) | .3 / .17 raw; .01 raw | go away: `turn`; finer ground posts there, or a lid's outline |
| `assets/land/<city>.txt` (containers); `public/flags/<city>*.json` | small | tile: things |
| `assets/bridges/masks.bin`; `data/bridges-sf.txt` | .1 raw; - | app, with the bridge's builder; bake input only |
| `public/landmarks/<region>.json` and its includes, `data/landmarks/*.json` (towers) | about 3 raw | bake input; tile: `models` with parameters |
| `<region>.where.json`, `<region>-info.json` | .18 raw | city file: sights |
| statue lists (`-statues`, `-generic`, `-img2glb`), `-fountains`, `-fountains-generic`, `versailles-vases`, `-cemeteries`, `-mosaics` | about 1 raw | tile |
| `assets/statue-models*.json` | .2 raw | app catalogue: which model file, scale, credit |
| `assets/mosaics/atlas`, `public/murals`, `public/affiches`, letters, boards, rooms, graffiti, truck sides, sound banks | - | stay: pictures and sounds, by app or language |
| `data/appearance/specials.json`; `runtime/data/roads/park-roads.json`; `geo/town_heat.hpp` (compiled in) | small | tile: `look`; resolved on the street; `density` |
| `runtime/data/buildings/styles.json`, `facades/atlas.json`, species, rocks, plants, props, greens, road-sign catalogues | - | stay: app or region |
| `src/city/<x>/districts.json` (street trees by quarter); `restaurants.json` (kitchens) | small | tile: species, `mix`; shop names to the tile, dishes to a file by city style |
| `assets/cities.json` | - | app's list of cities |
### Fields of the profile that speak of single places
In `post/profile.json` [C, its keys]. All become facts in the tile, and the profile keeps only values true of a whole city or region:
`deckZones`, `elevatedWalks`, `viaductStations`, `straightDecks`, `rideFootBridges`, `bareViaducts`, `bandExclude`, `atGrade`, `wharfAprons`, `ferryIslands`: structures. `terrainTweaks` (25 KB in Paris), `surveyPins`, `levelGrounds`, `lowerQuays`, `flatStreets`: ground and heights. `modelWalks`: structures owned by the model. `retypeAreas`, `pavedSquares`, `brickStreets`, `courtSports`: areas and surfaces. `streetWidths`, `streetPaint`, `streetRules`, `stripedStreets`, `rainbowCrossings`, `rainbowStairs`, `touristStrips`, `lanternStreets`, `stairways`, `hydrantPaint`: streets and things. `shopDistricts`: `quarter`.
The repairs the game makes to each tile as it arrives go the same way: houses cut under streets (`geo/city_data.hpp:lowerUnderStreets`), park paths and squares (`geo/prepare.hpp`), floating homes and trees on courts (`geo/tile_full.hpp`).

## 5. What stays global, and why
| City file | Why global | Size, zip | For Tokyo |
|---|---|---|---|
| `city.json`: index | which tiles exist, origin, zero height, region, language, driving side, start, format, builders needed | tile list .12 / .08 MB today [M] | a grid of bits and one hash per 1.6 km block; the tile hashes are in the block |
| Ride graph | routes run through tiles that are not loaded | 7.0 / 2.5 MB [M]. **63 % (Paris) and 69 % (SF) of its raw bytes are lines and heights that the tiles hold too** [M]; without them about 2.5 / .8 [G] | **must not be one file**: a graph per 1.6 km block, and one of the main roads for the city, to plan far and fill in near |
| Transit: lines, stops, headway | a train comes from outside the loaded tiles | under .1 [G] | one file, or one per operator |
| Routes: boats, planes | the same | under .02 | one file |
| Skyline: some dozens of tall things with place, builder, height | seen from everywhere | under .01 (20 / 3 entries today) | one file, at most some hundreds |
| Labels, sights, tours, viewpoints | map and menu | under .1 | labels by block |
| Credits | needed whole | small | one file |

At the start Paris reads about 21 MB zip of city-wide data today: index, ground, far city, ride graph and shops are all marked `"when": "start"` (`data/files/city.json`, `shops.json`) [C, M]. San Francisco 7.8 MB. With V4: under 1 MB, plus the tiles around, plus the ride graph as long as that is one file.

**Tokyo must not have one file for**: ground, far buildings, ride graph, names, shops, structures, water, list of landmarks. Its size is not decided. For scale: Paris is 12,774 tiles, 511 km2. A box of 40 x 30 km is 30,000 tiles; at 5 to 10 KB each, 150 to 300 MB [G]. So a player should also be able to download part of a city, which block-wise files allow.
The city's frame is flat, x and z from one origin. Over 40 km in north-south direction widths are wrong by about .3 % at the far ends (reckoned, not tested): acceptable.

## 6. Development overrides
A landmark is moved without a new bake by a **patch file** that the reader lays over the tiles before anyone else sees them. So no builder needs to know about it.

`data/cities/<city>/patch/<name>.json`, read only by a developer build:
```json
[{"set": "temple-gate", "tile": [12, -7], "to": {"tile": [12, -8], "x": 40, "z": 190, "yaw": 172}},
 {"set": "b1002", "tile": [12, -7], "look": {"wall": "#ffffff"}},
 {"remove": "f3", "tile": [12, -7]},
 {"add": "things", "tile": [12, -7], "value": {"id": "p1", "kind": "bench", "x": 20, "z": 95, "yaw": 90}}]
```
- Four words: `set`, `remove`, `add`, and `to` for a new place. Any field of any layer.
- **The same landmark list serves both.** The bake step that puts landmarks into tiles is small and late (`PLAN.md` section 6, "Landmarks come last"). The game's developer build makes its patch by comparing the landmark files with what the tiles hold. Nobody writes a patch by hand to move a landmark; they edit the landmark's file as today.
- The houses under a landmark are kept in the tile with `by`. Move the landmark or leave it out, and they are drawn again. Today this works because the game itself removes them at load (`geo/prepare.hpp:502`); `by` keeps that.
- A patch cannot move ground or streets: that needs the bake of one tile and its neighbours.
- **A release has no patches.** The release check fails if a patch still differs from the baked tiles. That is the guard against a correction that lives only on one machine.
- Tuning numbers (`tune/*.conf`) stay as they are.

## 7. Versioning
- `format` is "major.minor". A new minor only adds; a new major may change meaning. Every game says which major it reads.
- **A field is added** in the format's description (one file, `types/tile`, from which the bake's checker is made and against which the game's reader is tested): name, type, unit, default, since which minor. The default must mean "as before".
- An older game meets an unknown field: ignores it. An unknown `kind`: leaves the thing out and counts it in the log. A word in `needs` that it does not know: it says "this map needs a newer app" when the city is opened, not in the middle of a ride. So the city index lists the sum of all `needs` and all builders.
- A newer game meets an older tile: takes the defaults. It supports the last two majors, no more.
- **A field is removed** in two steps: the game stops reading it; the bake stops writing it one release later.
- Tiles of one city always come from one bake. Each has a hash in its block's index; an update loads only what changed. Edges are equal within one bake only, so a changed street changes every tile it touches: the bake compares contents, not dates.
- **Ids must last from bake to bake**, or patches, hand lists and saves point nowhere. OSM's numbers where they exist, with a counter for pieces; for made things a hash of kind and rounded place.

## 8. Size against V3
Method: V3 tiles rewritten in the V4 way by a throwaway script: lines cut at the halo, coordinates in the thing instead of a shared table of points, no heights on outlines, names written out, unread fields left out (`ref`, `cx`, `cy`, `nodeIds` [S]). Both sides as zipped JSON, each layer zipped alone (so layers do not add up exactly to the whole). A binary form will shrink both and may shift the ratio.

| MB zip | Paris V3 | Paris V4 | SF V3 | SF V4 | |
|---|---|---|---|---|---|
| Streets | part of points 38.6 + ways 23.1 | 22.8 | 17.8 + 9.1 | 7.5 | [M] |
| Rails, outlines of bridges | in the above | .5 | in the above | .15 | [M] |
| Buildings with rings | 7.8 + in the above | 18.9 | 3.1 + in the above | 8.3 | [M] |
| Areas | .6 + in the above | 2.7 | .4 + in the above | .9 | [M] |
| Ground posts | 9.2 | 9.2 | 2.9 | 2.9 | [M] |
| Trees, furniture | 5.7 | 5.8 | 2.2 | 2.2 | [M] |
| Names, places | .8 | 1.2 | .1 | .2 | [M] |
| **The tiles as they are, rewritten** | **90.0** | **61.7** | **37.1** | **22.4** | [M] whole tiles |
| Strip of the ground | - | +1.6 | - | +.6 | [M] by count of posts |
| `foreign` rings | - | +1.5 | - | +.6 | [G] |
| Walls, bays, doors | - | +1.5 | - | +.9 | [G] |
| Shops, use, statues, looks, hand lists | (outside: 2.5) | +2.5 | (outside: .5) | +.6 | [G] |
| Quay walls, walls, gardens from the index | (outside: 1.8) | +1.6 | (outside: .02) | +.1 | [M] outside, [G] inside |
| Structures, plazas | (outside: 1.6) | +1 | (outside: .4) | +.4 | [G] |
| Heights of trees and furniture out | - | -.8 | - | -.3 | [G] |
| **V4 level 0** | | **about 71** | | **about 25** | |
| Ground and far city as far tiles | 9.4 | 9 | 4.7 | 4.5 | [G] |
| Ride graph | 7.0 | 7.0, later about 2.5 | 2.5 | 2.5, later about .8 | [M], [G] |
| Index | 2.5 | .1 | .25 | .1 | [G] |
| **City without pictures and models** | **about 113** | **about 83 to 87** | **about 45** | **about 30 to 32** | |

Where the saving comes from in Paris: 7.2 MB unread fields, 4.4 heights of outlines, the remaining 17 from cut lines and from giving up the shared table of points. That table was meant to save space and does the opposite once zipped; I did not separate its share from that of the cutting.
The numbers of the study (9.8 MB for streets standing once) are for no copies at all, which tiles that draw alone cannot have.

## 9. What has to change, in steps that can each be shipped
Not to be started before both refactors are done. Step 0 can go earlier.

| Step | Bake | Game | Shipped when |
|---|---|---|---|
| 0 | leave out `ref`, `cx`, `cy`, `nodeIds`, heights of outlines in V3 | nothing (check the old web game first: it reads `ref` in `src/map/patch.ts` [S]) | tiles are 13 % smaller; worlds unchanged |
| 1 | the format's description, a checker, a writer beside the V3 writer | - | V4 tiles exist for `cite-mini` and `sf-mini` |
| 2 | - | a second reader that fills today's `TileData` from V4. Everything behind it stays | `world-snap` equal from V3 and V4, but for named differences |
| 3 | halo, `from`, `cut`, ground strip | layers ask the tile, not its neighbours, one by one: ground, streets, areas, structures, buildings | the test "alone equals with neighbours" passes for that layer |
| 4 | the files of section 4 go into the tiles, one a time | reads the tile, else the old file | each file leaves `data/files/*.json` |
| 5 | walls with bays; then doors, shops, `turn` | facade code takes bays and doors as given, guesses where none | `ad-plan` and `foot-low` steps no longer compile the game |
| 6 | structures | readers move in the order of `SURFACES.md`, the rider last | rides in both cities |
| 7 | far tiles | replaces ground, far mass and waters of the index | start needs no city-wide ground |
| 8 | ride graph refers to the tiles' streets; then blocks | graph across blocks | before Tokyo |
| 9 | V3 writer goes | V3 reader goes | one release after all cities are V4 |
| 10 | binary form | one new reader function | sizes measured again |

Steps 3 to 6 may be done in one city while the other stays on V3, as the reader hands on the same `TileData`.
Largest risks: step 3 for ground beside quays and lids, where the rules look farther than 24 m today (I have not listed each rule's reach); step 5, because a wrong bay count is seen on every house; step 6, long known.

## 10. Open decisions
| # | Question | Recommendation | If you choose otherwise |
|---|---|---|---|
| 1 | Structures cut into tiles, or one list a city? | **Tiles** | A list is simpler to make and to look through (one record for a whole bridge), but tiles no longer draw alone, and Tokyo's list is long |
| 2 | Buildings over the edge: whole in the tile of their centre? | **Yes**, plus the thin `foreign` ring | Cutting them would make tiles truly complete, but roofs, bays and ornament would have to be cut too. Without `foreign`: 2 % smaller, and grass or a bin may stand in a house until its tile comes |
| 3 | Is the number of bays baked? | **Yes**, for walls on a street | Without it doors stay a guess of the game, and ads, pots and signs still need the game's code in the bake. Price: a new bay width for a style needs a bake |
| 4 | ~~Heights of footpaths~~ | **Settled by the owner's rule in 3.0**: no route has heights; a path that leaves the ground is on a structure | - |
| 5 | Ground baked already fitted to the streets? | **Yes, follows from 3.0**: grid plus street beds in the ground layer | A finer grid near streets: one thing to read instead of two, but far more bytes. Leaving the fitting to the game keeps today's rules, which is what 3.0 ends |
| 6 | Tile size | **Keep 200 m**, far tiles 1.6 and 12.8 km | 400 m: fewer copies and files, but four times the wait and memory per tile. Changing it later is a new bake, not a new format |
| 7 | Small placed things (benches, kiosks, buskers): all baked? | **Those the map or a person knows, and those that others must avoid.** Pots, gullies and kerb clutter stay a rule | All baked: everything can be corrected by hand, but each change of a rule needs a bake |
| 8 | May a player download part of a city? | **Plan for it** (blocks of 1.6 km) | One pack a city is simpler and is what we have, but Tokyo may be several hundred MB with its pictures |

## 11. Not known
- The reach of every ground rule beyond the halo (quay walls, squares, banks, waters). Step 3 begins with that list.
- Whether bays can be reckoned for all styles by one formula. The postwar and arcade fronts look special (`geo/facade.hpp`, `arcades.hpp`); not checked.
- What the ride graph's own heights differ in from the streets'. The rider's feel depends on them (`geo/ride/model_walks.hpp`), so dropping them needs ride tests.
- Memory in the game: only downloads were looked at.
- Whether trams, which run on over the joins of loaded rails (`geo/sim/trains.hpp:220`), are content with cut rails.
- The modelling language does not exist yet; `bml` is a reserved word.
