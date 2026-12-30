# City names in the C++ code: inventory and work queue

Goal: no code in `geo`, `godot/src`, `engine` knows which city it draws. `runtime/tools/city-names.py` counts what is left: `list names <path part>` shows the lines, `check` fails when a file gets worse, `freeze` lowers the allowlist after a clean-up (it refuses to raise one). Design: [CITY-MODULES.md](CITY-MODULES.md).

Line numbers are those of commit 38531491 and will drift; the files and symbols will not. Work file by file; run `freeze` with each commit.

**Not counted**: comments; asset names such as `sf_plane` (tree) or `sf_houses::` (module names, to be renamed by look); landmark builders in `geo/landmarks` (each is a unique module already, their rows are in section a); tests.

Classes:
P parameter (a number, colour, share or list in the profile) ·
V style variant (a key that names a look; code has the looks) ·
F family trait (a bundle of behaviour a city has or not) ·
D data table (moves to a file; often "on when the file is there") ·
A asset or file name with a city in it ·
I id or flag only passed on, or used for lookup (goes when the sites it feeds go) ·
U unique module or one-off.

`features/<city>/x` is short for `runtime/data/features/<city>/x`. A path such as `shops.neon` is a profile field; section "Fields" has the values.

Lines per class (sites, which are the rows below, in brackets):

| | P | V | F | D | A | I | U | all |
|---|---|---|---|---|---|---|---|---|
| geo | 226 (68) | 294 (53) | 30 (14) | 957 (57) | 6 (5) | 16 (10) | 2 (2) | 1531 (209) |
| godot/src | 71 (27) | 36 (13) | 8 (5) | 31 (18) | 12 (10) | 41 (20) | 2 (2) | 201 (95) |
| engine/app | 8 (5) | 0 (0) | 0 (0) | 21 (2) | 1 (1) | 5 (3) | 0 (0) | 35 (11) |
| all | 305 (100) | 330 (66) | 38 (19) | 1009 (77) | 19 (16) | 62 (33) | 4 (4) | 1767 (315) |

## geo

| file | lines | decides | class | goes to |
|---|---|---|---|---|
| ad_plan.hpp | 25-28 | ad quarters: where theatre, work, style ads hang | D | features/<city>/ad-quarters.json |
|  | 62, 65-66 | wide or landscape billboard, one or two posters | P | ads.billboard, ads.perFace |
| aircraft.hpp | 286, 291-293, 299, 302, 310, 313, 320, ... (11) | flight paths, heliports, soaring zones, kinds of aircraft and flocks | D | features/<city>/sky.json (routes, heliports, flocks) |
| arcades.hpp | 255 | arcade walls graded to the city's stone | P | facade.grade |
| avatarkit/spec.hpp | 501 | wardrobe | P | people.wardrobe |
| balloons.hpp | 22-23 | the Ballon de Paris and the Tuileries basin | D | features/<city>/landmark-rides.json (balloons); on when present |
| bank_close.hpp | 15-16, 29, 31 | slits in banks and terraces closed; not in Paris; nor west of COAST_X in SF | P | banks.close, banks.coastX |
| bank_edge.hpp | 15, 47 | edge pieces along banks | P | banks.edge |
| bank_mend.hpp | 18 | switch: Paris too | P | banks.mend ("all", "steep", "none") |
|  | 21 | pale limestone walls; which tiles | P | banks.stone, banks.mend |
|  | 22 | hills where Paris counts as steep | D | features/<city>/hills.json |
| beach_life.hpp | 28 | calm beaches (boxes) | D | features/<city>/beaches.json |
|  | 29, 31 | bay beaches have no surf | D | on when beaches.json has calm ones |
| birds.hpp | 698 | parrot, pelican colonies | D | features/<city>/wildlife.json colonies |
|  | 703, 718, 720, 838, 996 | which birds at which site | P | wildlife.birds (table per site) |
|  | 891, 897, 940, 982, 984 | gulls in town, the land's end is coast, seed of the draw | P | wildlife.gullsInTown, wildlife.coast, wildlife.seed |
| boat_fleet3.hpp | 12-15 | historic ships and their berths | D | features/<city>/boats.json |
| bore_cut.hpp | 15, 17 | tunnel mouth styles | D | features/<city>/tunnels.json |
| bridge_structures.hpp | 1284, 1286 | names to bridge styles (Paris), default style over water | D | features/<city>/bridges.json, bridges.overWater |
| buildings.hpp | 194 | courtyard wall face without cladding | F | traits.haussmann |
|  | 544, 936 | fascia height, ground floor of a dressed front | V | facade.dress ("haussmann") |
|  | 716, 742-743, 756, 901 | shopfront design, steps, plan | P | shops.fronts (passed on, see shopfront.hpp) |
|  | 793, 828, 885 | which room and curtain set | V | rooms.set, homes.windows |
| cafe_guests.hpp | 11 | size of a cabinet kind (enum name) | V | rename CABINET_PARIS/SF to CABINET_WIDE/SLIM |
| carkit/body.hpp | 615 | livery name | A | rename taxi-fr |
| carkit/spec.hpp | 35, 261 | livery name | A | rename taxi-fr |
| cast.hpp | 178-180 | raincoat colours | P | people.raincoats |
| cast_carry.hpp | 16 | bags, baguettes, umbrellas: share of each | P | people.carry |
| cemeteries.hpp | 37 | keep-off circle | D | features/<city>/cemeteries.json |
|  | 79, 85, 91, 359 | tomb style keys | V | rename: old, classic, suburban |
| city_bike.hpp | 14 | the city's hire bike: colours, name, number, unit | P | cities/<city>.json bike {frame, guard, letters, basket, name, number}; units |
| city_bridges.hpp | 885, 889, 898, 1031, 1034, 1187, 1192 | viaduct in iron and stone, metro over streets | V | viaduct (exists: "paris" to be "iron") |
|  | 1128, 1157, 1173-1174, 1176 | deck look, widths of ramps, lids flush with the ground | P | bridges.deck, bridges.rampWidths, bridges.lidFlush |
|  | 1166-1167 | footbridge kinds made up from tags | F | bridges.footStyles ("timber-steel" or none) |
| city_buildings.hpp | 279 | the flag: roadPaint used as identity | I | remove |
|  | 309, 357, 360, 395, 401 | houses: two flats up, seat, set-back, skyline, roof up | F | traits.woodHouses |
|  | 334 | attics on mansard roofs | F | traits.haussmann |
|  | 371 | room set, big windows | V | facade.family |
|  | 376 | no fire escapes | P | facade.fireEscapes |
|  | 378-379, 394 | stone and zinc graded, walled roofs | P | facade.grade |
| city_clutter.hpp | 445, 449 | fence kinds of greens; seams | P | fences.greens |
|  | 597, 601 | Paris street set (moped, bin, bench...) | V | pointFurniture.set |
|  | 627-628, 723, 758 | tram and bus shelters | V | pointFurniture.busStop, .tramStop |
|  | 645, 704-705, 708, 710 | kiosk and column | V | pointFurniture.kiosk, .column |
|  | 694-695, 697 | metro entrance; panel at every n-th | V | pointFurniture.metro (exists), .metroPanelEvery |
|  | 714-717 | stop sign, post box, call box, billboard | V | pointFurniture.postbox, .callBox (exists), .stopSign, .billboard |
|  | 744-745 | hand-placed kiosks moved to the kerb | D | features/<city>/kiosks.json |
|  | 832 | plane tree grilles, extra street set | V | pointFurniture.set |
| city_furniture.hpp | 83-84 | lamps of one street: Grant Avenue, Market Street, the Champs-Elysees, the outer boulevards | D | features/<city>/street-lamps.json |
|  | 247 | bench model | V | furniture.bench |
|  | 317, 324, 332, 334, 336 | tree pits: grille, brick or setts | V | furniture.treePit |
|  | 406 | call box | V | pointFurniture.callBox (exists) |
|  | 462 | bollards by the crossing | P | furniture.bollards (exists: test for null, not for Paris) |
|  | 490 | fine signals | V | signals (exists) |
| city_ground.hpp | 263 | the flag | I | remove |
|  | 272 | downtown pavement on bare ground | F | traits.downtownGrid |
|  | 321, 336, 350, 357, 434 | squares: stone colour, slab size, kind of paving | P | ground.squares {tint, uv, kinds} |
| city_helpers.hpp | 241, 244 | plaza paving by size | P | ground.squares.kinds |
| city_retaining.hpp | 56, 114, 164, 253 | viaduct used as identity: river outline walls, depth under paving | F | traits.quays |
| city_roads.hpp | 134-135, 139, 152 | parking bays along the kerb, stops, hydrants | P | parking.bays {sides, stopClear, hydrantClear} |
|  | 203, 205 | crossings on raised setts | P | crossings.table |
|  | 345 | sand-coloured park paths | P | ground.paths ("stabilised") |
|  | 557-558 | the double yellow line's second stroke | V | centreLine (exists) |
|  | 588, 748 | downtown lane marks, worn paint | F | traits.downtownGrid |
|  | 721, 863 | sea wall rim | F | traits.seaWall |
|  | 768 | viaduct used as identity: rail decks | V | viaduct (exists) |
|  | 836 | white paint, bus words, give-way marks | V | roadPaint (exists: "paris" to be "fr") |
| city_state.hpp | 653, 659, 1002 | rail decks, outline of the river | F | traits.quays |
|  | 715, 718 | hand-placed kiosks | D | features/<city>/kiosks.json, pointFurniture.kiosk |
| covers.hpp | 140 | the tea garden's bridge arch | V | bridge style "tea-arch" |
| critters.hpp | 965, 971, 1046, 1085, 1174 | which animals at which site, squirrel kinds | P | wildlife.critters, wildlife.seed |
|  | 983 | cat colonies | D | features/<city>/wildlife.json colonies |
| daylight.hpp | 59, 61, 63, 67-68 | sun height, colours of sky and haze by day | P | light {sunElevation, sun, sky, ground, fog, zenith, horizon, fogDensity} |
| dogs.hpp | 478, 553, 556 | breeds: weights 0 or 1 | P | people.dogs (weights per breed) |
| door_side.hpp | 18, 29, 39-40 | the flag as struct field | I | S.profile pointer |
|  | 47, 52, 59-60, 63-64, 68, 84, 86-89, ... (15) | what stands by a door: garage, stoop, plinth, house number, lamp, pots, cellar grid, downpipe | V | doorSide.set ("haussmann", "stoop") + doorSide.{lamps, pots, numbers} |
| dry_ground.hpp | 13-14 | the dry hills | D | features/<city>/hills.json |
|  | 20 | starts with "san-francisco" | I | on when the city has hills.json |
| extra_courts.hpp | 11, 15 | which table | D | features/<city>/courts.json |
| extra_courts_data.hpp | 5-267, 270-312 | courts OSM has and the bake lacks | D | features/<city>/courts.json |
| facade.hpp | 167, 444-446, 448-459, 462-472, 769, 848, 856, ... (38) | the Haussmann dress of a facade (the field is called paris) | V | rename ParisDress/paris to HaussmannDress/haussmann; JSON key too |
|  | 187 | flag sf | V | facade.family |
| facade_fine.hpp | 85, 133, 145, 164-165, 176 | window hoods, cornices, quoins of wooden houses | V | facade.family |
| fences.hpp | 22, 26, 29 | kinds of fence round greens | P | fences.greens (weights by size) |
| ferris.hpp | 25-26 | the wheels | D | features/<city>/landmark-rides.json (wheels) |
| flower_gardens.hpp | 168-172 | rose, tulip, iris gardens (rings) | D | features/<city>/flower-gardens.json |
| foot_bridges.hpp | 18-19, 60-64, 86, 112 | names of footbridge styles, all "sf-" | V | rename: overpass, timber, stone, steel, boardwalk, tea-arch; bridges.footStyles |
| fringe.hpp | 61, 66, 104 | far houses' colour graded | P | facade.grade |
| front_fences.hpp | 13, 52-53, 55 | flowerbeds: share, look | P | fences.beds {share, look} |
|  | 31, 43 | front garden fences | F | traits.frontGardens |
| front_styles.hpp | 35-36 | quarters of Paris by latitude: old, Haussmann | D | features/<city>/front-quarters.json |
| furniture_fine.hpp | 363, 365, 375 | names of kinds (bench, cabinet, number) | V | rename by look, not by city |
| furniture_fine2.hpp | 125, 192 | round green kiosk; edging of beds | V | pointFurniture.kiosk, ground.bedEdge |
| furniture_fine3.hpp | 47, 80-83, 86, 88 | house number, electric cabinet, manhole cover | V | furniture.houseNumber, .cabinet, .cover |
| furniture_marks.hpp | 19-20 | enum names *_PARIS, *_SF | V | rename by look |
| gallery_rows.hpp | 49-50 | test gallery; variable for the origin | I | rename |
| game/deliveries.hpp | 43-55 | routes over the bay | D | features/<city>/ride.json crossings |
|  | 71 | folder of restaurants.json | A | features/<city>/restaurants.json |
|  | 272 | bay crossings | D | features/<city>/ride.json crossings |
| game/free_glue.hpp | 22 | walks of the Golden Gate | D | features/<city>/ride.json deckWalks |
|  | 27 | height of the water | P | index.json sea / riverLevel (have both) |
| game/loop.hpp | 99, 106 | what people shout | V | language: shouts |
| game/rating.hpp | 16 | slower streets | P | delivery.timeFactor |
|  | 20, 25, 27, 30, 33-34, 36 | customers' words | V | language: customers |
| game/tours_data.hpp | 9-12, 14-29, 31-39, 42-55, 57-62, 64-66, 68-69, ... (311) | tours, stops, sights with texts | D | features/<city>/tours.json (texts in English) |
| game/transit.hpp | 104-115, 117 | stations with coordinates | D | features/<city>/stations.json |
|  | 119 | name of the metro | V | cities/<city>.json metroName |
| game/transit_loop.hpp | 23, 36, 80, 82, 115-116, 144 | words: tram or streetcar, funicular or gondola | V | cities/<city>.json gondola {names, top, bottom}; language words |
| game/viewpoints.hpp | 21-30, 39 | places with a view | D | features/<city>/viewpoints.json |
| garden_kit.hpp | 41-53 | gardens with their styles and ponds | D | features/<city>/gardens.json |
| garden_plant.hpp | 754 | ground of planted squares | F | traits.gardenWalks |
| golf.hpp | 17-36 | the Presidio course | D | features/<city>/golf-courses.json |
| green_feet.hpp | 85 | edging look of beds | V | ground.bedEdge |
| ground_conform.hpp | 104 | tunnel mouths of one city | D | features/<city>/tunnels.json |
| guimard_sites.hpp | 17-33, 38, 41 | the 86 Guimard entrances | D | features/<city>/metro-entrances.json |
| hand_looks.hpp | 64-66, 220 | looks and palettes of single buildings and areas | D | features/<city>/looks.json |
|  | 106 | "looks like Paris" in a label means haussmann | A | data/appearance |
| home_windows.hpp | 14, 16, 18, 20, 23 | curtains, blinds, lights behind flats' windows | P | homes.windows {shares up, shares low, flatWidth} |
| kerb_fine.hpp | 6, 16-17, 25 | household bin shape | V | furniture.houseBin |
| kerb_life.hpp | 20, 22, 34, 40, 43, 82-83, 88, ... (14) | bins, heaps, papers, goods, locked bikes at the kerb | P | kerbLife {heaps, bikes, newspapers, binDay, binColours} |
|  | 44 | the Mission as a box | D | features/<city>/quarters.json |
| kiosk_spots.hpp | 13, 28 | how far a kiosk slides | P | pointFurniture.kioskSlide |
|  | 15, 19, 21 | the hand-placed kiosks | D | features/<city>/kiosks.json |
| marin_houses.hpp | 26, 28 | house style north of the Golden Gate; loose lots | D | features/<city>/looks.json areas + trait hillHouses |
| marin_trees.hpp | 26, 33 | trees on Marin's lots | D | features/<city>/looks.json areas |
| murals.hpp | 25-26 | painted quarters | D | features/<city>/quarters.json; murals.rate |
| night_lights.hpp | 32-35 | places always lit | D | features/<city>/night-places.json |
|  | 51, 152, 159, 171, 178 | park path lamps: bollard or hood, mast, warmth | V | furniture.pathLamp, .pathMast, lamps.warmth |
| people.hpp | 153 | buskers' instruments | P | people.buskers |
| poi_bays.hpp | 23-24, 26-27, 121, 130 | closed and signed shares | P | shops.closed, shops.signed |
|  | 47, 57, 67, 72, 122 | trades and signs of fronts nobody knows | V | shops.trades (region) + language shopLabels |
| poi_fronts.hpp | 186-187, 189, 285 | width of a shop's lot | P | shops.lotWidth |
|  | 194, 251, 263 | flag passed on | I | S.profile |
|  | 200, 286 | room set | V | rooms.set |
|  | 215-216, 218, 228 | french: which register is trusted | P | shops.sources |
|  | 265 | only surveyed shops in Paris's inner quarters (BDCOM) | P | shops.surveyed |
|  | 266 | homes on the ground floor | P | shops.homeGround |
| pot_places.hpp | 12, 14, 58, 73 | share of doors and sills with pots | P | pots.shop, pots.sill |
|  | 52, 56, 60, 64, 66, 69, 81, 83-84 | kinds of pots and plants | P | pots.kinds |
| pots.hpp | 21, 24-26, 38-39, 42, 45, 55-56 | kinds of pots and plants | P | pots.kinds (doors, troughs, terraces) |
| prepare.hpp | 421, 424 | park walks on squares and gardens | F | traits.gardenWalks |
|  | 446 | style of a "historic" building | P | facade.historic |
| props.hpp | 30, 32, 56, 58 | which props belong here (pa, sf) | P | props.sets (list of tags) |
| quickmarks.hpp | 33, 63, 70, 78, 149-150, 153 | the national flag | P | flags.national |
|  | 116, 118, 151 | hotel stars sign, flags on every town hall | P | flags.civic, signs.hotelStars |
| rail_gaps.hpp | 11, 13 | gaps in park railings | D | features/<city>/rail-gaps.json |
| ride/foot_low.hpp | 31-32, 74 | footways to lower or leave out | D | features/<city>/foot-low.txt |
| ride/foot_low_data.hpp | 5, 169 | the same | D | features/<city>/foot-low.txt |
| ride/overrides.hpp | 51-52, 54, 59-66, 69-72, 75, 78, 81, ... (22) | roundabouts, closed ways, link repairs | D | features/<city>/ride.json overrides |
|  | 325 | streets under decks count as one deck | P | bridges.oneDeck |
| ride/ridebin.hpp | 142 | city from the folder's name | I | pass the city id |
| ride/roof_slabs.hpp | 17 | Salesforce Park; compares with "sf", which regionId never is: dead | U | features/<city>/decks.json |
| ride/stairs.hpp | 12-14 | streets that are stairs | D | features/<city>/ride.json stairStreets |
| river_traffic.hpp | 317-321, 323-326, 328-335 | boat routes and fleets | D | features/<city>/boats.json |
| rock_places.hpp | 17-18 | bare rock and rubble | D | features/<city>/rocks.json |
| room_slots.hpp | 37-38, 77, 80-81, 85, 94 | room and foyer set, homes behind shops | V | rooms.set |
| setts.hpp | 15, 18, 39, 56 | viaduct used as identity: setts or basalt blocks | P | ground.setts |
| sf_furniture.hpp | 402, 413, 426 | post-top signals | V | signals (exists: "paris" to be "fr") |
| shop_display.hpp | 14-16, 60-61, 63-64, 76 | open sign, neon picture, clutter: shares | P | shops.window {open, neon, clutter} |
|  | 30, 41, 95, 97 | flag passed on; menu board outside | P | shops.menuBoard |
|  | 82, 84, 88 | OUVERT/OPEN, notices, papers in the window | V | language: window words |
| shop_goods.hpp | 51, 58, 123 | goods at the door, boards: shares | P | shops.outside {goods, boards} |
|  | 52-53, 57, 59, 108-109, 133, 137, 151 | gas cages or ice chests; crate and board colours | V | shops.goods |
| shop_interiors.hpp | 28-30, 34, 38, 47, 51, 53, 89, ... (18) | rooms by trade, their shares, name patterns, home kitchens | V | rooms.set (table in data); name patterns per language |
|  | 162, 166, 168, 175-176, 188-189, 191, 193, ... (13) | name pools (french or not) | V | language: shopNames |
|  | 209 | name pools | V | language: shopNames |
| shop_room_look.hpp | 13, 214, 425 | look of each room sheet cell | D | public/shop-interiors/<set>.json beside its picture |
| shop_rooms.hpp | 14-15, 18 | runs of rooms in a sheet | D | public/shop-interiors/<set>.json |
| shop_signs.hpp | 69, 74, 77, 80, 93, 100 | second line: "Depuis", trades | V | language: signWords |
|  | 159, 175, 219, 266 | painted or raised letters | P | signs.letters |
|  | 176 | the tobacconist's carotte | P | signs.tradeMarks (region: carotte, green cross, barber pole) |
| shop_steps.hpp | 24, 27-28, 31, 37, 40 | how much step a shop door bears; panes to the ground | P | shops.steps |
| shop_things.hpp | 27, 29-30, 45, 49 | room runs; hanging sausages, ducks | P | shops.goods |
| shop_wish.hpp | 23, 28, 54, 89 | the flag as field; only listed shops | P | shops.surveyed |
| shopfront.hpp | 38, 40-41, 43 | neon, monograms, hoods: shares | P | shops.fronts {neon, mono, hoods} |
|  | 57, 69, 77, 79, 81-82, 84, 90, ... (31) | sills, transoms, kick plates, letters, doors | V | shops.fronts.style |
|  | 58, 60, 66, 68 | paint colours, share of stone fronts | P | shops.fronts {paints, stone} |
|  | 119 | green cross, carotte | P | signs.tradeMarks |
|  | 162, 226 | room set | V | rooms.set |
|  | 166-167 | closed share, trades | P | shops.closed, shops.trades |
| sign_scripts.hpp | 31 | signs in other scripts, by city | I | loop over what the file has |
| signs.hpp | 1185, 1192, 1194-1196, 1211, 1355, 1378, 1422, ... (15) | wording and look of a sign; "À louer"; which source is trusted | V | language: signLook, shopLabels; shops.sources |
|  | 1297 | the flag: roadPaint used as language | I | language |
| sim/common.hpp | 123 | scooters, bikes, cargo bikes | P | traffic.twoWheelers |
| sim/strollers.hpp | 61, 164, 167, 170 | raincoats, bags | P | people.carry, people.raincoats |
| sound_scene.hpp | 87 | the ocean's line | D | features/<city>/sound-spots.conf (sea line) |
|  | 89 | ocean, bay or river zone | P | sound.water ("bay", "river") |
| statues.hpp | 370 | default region of a statue model | A | assets/statue-models-<set>.json |
| step_walls.hpp | 40, 44, 84 | which walls at the river have parapets | F | traits.quays |
| street_entertainers.hpp | 50, 52 | acts: weights | P | people.acts |
|  | 113-128, 130-143, 146 | their places | D | features/<city>/entertainers.json |
| street_extras.hpp | 137 | panel at every n-th metro entrance | P | pointFurniture.metroPanelEvery |
|  | 215, 348, 353, 356, 360 | style of a market | V | markets.style |
|  | 367, 369 | markets placed by hand | D | features/<city>/markets.json |
| street_small.hpp | 9, 18 | distance of cabinets from the kerb | P | furniture.cabinetKerb |
| tile_full.hpp | 59 | golf on | D | on when golf-courses.json is there |
|  | 63 | the flag | I | remove |
|  | 65 | middle of the Cité, for the fronts' quarters | D | features/<city>/front-quarters.json |
|  | 67 | front styles, courts, golf, Marin's trees in one lambda | U | list of prep steps, each on by its data |
|  | 96 | sea wall | F | traits.seaWall |
| veg/trees.hpp | 189 | three trees seen in place | D | features/<city>/trees.json |
| waterfowl.hpp | 138, 172, 178-179 | ducks and swans: mix; none on the sea | P | wildlife.waterfowl |
| works.hpp | 39, 44-45, 47, 49-50 | cones, barriers, signs of road works | V | works.set |
| works_fine.hpp | 5-6, 12-14, 61 | the same, meshes | V | works.set; rename by look |
| zoo.hpp | 35 | headlands with wild animals | D | features/<city>/wildlife.json |
| zoo_herds.hpp | 33-88 | enclosures of the zoos | D | features/<city>/zoos.json |
| zoo_keepouts.hpp | 10-35 | buildings inside them | D | features/<city>/zoos.json |

## godot/src

| file | lines | decides | class | goes to |
|---|---|---|---|---|
| affiches_port.h | 42, 47 | round kiosk's racks | V | pointFurniture.kiosk |
| arcades_port.cpp | 34 | arcades only in Paris | F | traits.arcades |
| balloons_geo.cpp | 4 | the balloon | D | features/<city>/landmark-rides.json |
| balloons_port.cpp | 69 | balloon in Paris only | D | on when present |
| boats_port.cpp | 80, 95 | kit of moored boats | V | boats.moored |
|  | 84 | hand-placed boats | A | features/<city>/boats.json |
|  | 110, 233 | historic ships; houseboats | D | features/<city>/boats.json |
|  | 112, 235-236, 241, 257 | routes on river or bay; rowing lakes | D | features/<city>/boats.json |
|  | 218-219 | sea or river, its level | P | water.kind, water.level |
| cars_port.cpp | 312, 546-547, 567, 680, 683, 739-740 | wear, roof lights, the flag | P | traffic.taxi, traffic.wear |
|  | 423-424 | bus livery | P | traffic.busLivery |
|  | 426-427, 480-481 | mix of car kinds | P | traffic.mix |
|  | 444-445, 457 | taxis' colours | P | traffic.taxi |
|  | 493, 540, 543 | share of real models, wear, seed | P | traffic.models |
|  | 559 | words on vans | V | language: vehicleSides |
| cars_port.h | 21 | constructor's flag | I | take the profile |
| cars_real.h | 105, 107, 109, 112, 114 | which model for a kind | P | traffic.models |
| cast_port.cpp | 44, 82, 103 | the flag | I | take the profile |
| cast_port.h | 36 | the flag | I | take the profile |
| cast_riders.cpp | 23, 53, 75, 101 | share of helmets | P | people.helmets |
| cast_riders.h | 14 | the flag | I | take the profile |
| cemeteries_port.cpp | 169-170 | main line rails stay on their bed under a street | P | rails.onBed |
| city_port.cpp | 51, 155, 316 | the flag | I | take the profile |
|  | 150 | Paris looks read in every city | A | features/<city>/looks.json |
| city_port.h | 49 | default city cite-mini | I | first city of the list |
| crowd_port.cpp | 248, 348-349, 531-532, 544, 702, 706 | hire bike; the flag | P | cities/<city>.json bike |
|  | 538 | wardrobe | P | people.wardrobe |
|  | 660 | km/h or mph on the bike | P | units (exists) |
| crowd_port.h | 32, 41 | the flag | I | take the profile |
| dogs_port.cpp | 62, 83, 236, 238, 242 | breeds | P | people.dogs |
| dogs_port.h | 21 | the flag | I | take the profile |
| entertainers_port.cpp | 75 | default region | I | no default |
| extras_port.cpp | 70 | cliff ring of the Buttes-Chaumont | D | features/<city>/cliffs.json |
| ferris_port.cpp | 69-70 | the wheel | D | features/<city>/landmark-rides.json |
| furniture_port.cpp | 38-39 | draw distance by enum range | V | rename; a flag per kind, not a range |
| goods_port.cpp | 45-46, 56 | sheets of letters and boards | A | signs/boards-<city>.png; language: scripts |
|  | 61, 65, 72-73 | goods and pots | P | shops.goods, props.sets |
| goods_port.h | 15 | the flag | I | take the profile |
| ground_port.h | 398, 439, 1133 | the flag: roadPaint used as identity | I | take the profile |
|  | 435 | square benches read in every city | A | features/<city>/benches.json |
|  | 462, 933 | poster set, kiosk page | V | language: pictures.posters, pictures.kiosk |
|  | 639 | landmarks' paving | P | ground.squares |
|  | 805, 807 | rooms, steps | V | rooms.set, shops.steps |
|  | 917 | flowerbeds | P | fences.beds |
|  | 1041 | tunnel mouths | D | features/<city>/tunnels.json |
|  | 1203-1204, 1214, 1222 | shader defines PAVE, KERB, GRASS_GROUND, COURTS, grit | V | ground.pavement, ground.kerb, ground.grass, ground.sand |
| houses_port.cpp | 33 | the house of Paris | F | traits.haussmann |
| landmarks_port.cpp | 1097 | one church, told from its namesake in SF | U | the builder's own row |
| landmarks_port.h | 14 | the flag | I | take the profile |
| layers_port.cpp | 232, 268, 287 | river steps | F | traits.quays |
|  | 300-301 | stairs drawn by a landmark; named stairways | D | features/<city>/stairs.json |
|  | 303 | tunnel styles | D | features/<city>/tunnels.json |
| mosaics_port.cpp | 35, 40 | street mosaics | D | features/<city>/mosaics.json, on when present |
| night_lights_port.h | 45-46 | not SF means Paris | V | furniture.pathLamp |
| people_port.cpp | 46 | default region | I | no default |
|  | 48 | surf | D | features/<city>/beaches.json |
|  | 64 | courts | D | features/<city>/courts.json |
| quickmarks_port.cpp | 21, 42 | flags, hotel signs | P | flags.national, signs.hotelStars |
| quickmarks_port.h | 21 | the flag | I | take the profile |
| ride_port.cpp | 648, 1011, 1198, 1201, 1414, 1486, 1488, 1501-1502 | the flag passed on | I | take the profile |
|  | 1004 | Paris looks read in every city | A | features/<city>/looks.json |
|  | 1013 | litter region | I | region id; litter.json per region |
|  | 1099 | long decks, downtown crowds, lazy fill | F | traits.downtownGrid, bridges.longDecks; quality, not city: lazy |
|  | 1100 | more bikes and people, colours of clothes | P | people.density, people.cycling, people.colours |
|  | 1432, 1436-1437 | two-wheelers, lazy cars | P | traffic.twoWheelers |
|  | 1507, 1510 | funicular or gondola | V | cities/<city>.json gondola |
|  | 1523 | shouts | V | language: shouts |
|  | 1763 | warm lamps in the town | P | lamps.warmth |
|  | 1865 | Eiffel Tower's lights (beam) | U | modules: eiffel-lights |
|  | 1929 | sound bank | P | sound.bank |
|  | 1959 | delivery time | P | delivery.timeFactor |
| ride_port.h | 133 | default city cite-mini | I | first city of the list |
| shop_interiors_port.h | 64, 71, 75 | room sheet | V | rooms.set |
| signs_port.cpp | 113-114 | invented names | V | language: shopNames |
|  | 117, 341, 344-345 | the flag: roadPaint used as language | I | language, shops.* |
|  | 125 | stations named on wayfinding boards (carried in glyphs.json) | D | features/<city>/stations.json |
| sky_life_port.cpp | 231 | model name to seat height | A | ask the bench model for its height |
|  | 387-388 | waterfowl | P | wildlife.waterfowl |
| sky_port.cpp | 97-98 | kinds of cloud by day | P | sky.days |
| skyline_geo.cpp | 16 | far clusters | A | features/<city>/far/*.json |
| skyline_port.cpp | 120, 122 | far clusters only in SF | D | on when far/ is there |
| statues_port.cpp | 113 | model lists of both cities read everywhere | A | assets/statue-models-<set>.json: the city's and generic |
|  | 167, 169 | roundabouts of the old list | D | features/<city>/statues.json |
|  | 188 | vases of Versailles | D | on when vases.json is there |
| street_rules.h | 39-40 | downtown traffic | F | traits.downtownGrid |
|  | 42-43 | Market Street without cars; the Sunset grid | D | features/<city>/traffic-rules.json |
|  | 50 | slow streets | A | features/<city>/slow-streets.json |
| studio_port.cpp | 102, 173, 229, 235 | test studio: the flag | I | take the profile |
| terraces_port.cpp | 49 | pots on terraces | P | pots.kinds |
| trams_port.cpp | 88-89, 92, 94-95, 112, 131, 174, 190, ... (11) | own trains: metro and tram, or streetcar, cable car | V | transit.stock |
| trams_port.h | 22 | the flag | I | take the profile |
| veg_port.h | 452-453 | flora | P | flora |
|  | 454 | garden districts | A | features/<city>/tree-districts.json |
|  | 486 | fences of woods | P | fences.woods |
|  | 494, 497, 500 | props and gardens | D | props.sets, features/<city>/gardens.json |

## engine/app

| file | lines | decides | class | goes to |
|---|---|---|---|---|
| app.cpp | 76, 240 | default city; test city | I | first city of the list |
| loading.cpp | 49-50 | the title | P | city name (exists) |
| map/map_data.cpp | 78-93, 96-98, 100 | names of quarters, parks, waters; outlines of parks | D | features/<city>/map-names.json |
| tours.cpp | 93 | the title | P | city name (exists) |
| transit.cpp | 60, 70 | region from region | I | pass region through |
| ui/jobs.cpp | 31, 37, 39 | delivery time, customers' words | P | delivery.timeFactor; language: customers |
| ui/menu.cpp | 23 | list of cities | D | runtime/data/cities (list written by post-bake) |
|  | 79 | credits file | A | credits/<city>.md |
| ui/options.cpp | 138 | latitude for the sun, by name | P | city lat, lon (exists) |
|  | 204 | mph or km/h | P | units (exists) |
| viewpoints.cpp | 79 | region from region | I | pass region through |

## Order of work

1. `geo/profile`: typed structs, read once from `post/profile.json`; `City`, `RidePort` and the layers get a `const Profile&` instead of `bool paris`.
2. The identity tests (class I and the misused `roadPaint == "paris"`, `viaduct == "paris"`): the flag comes from one place. No picture changes.
3. Data tables (D), one file each: most coordinates leave with a dozen commits, and world-snap proves them equal.
4. Shares and colours (P), group by group as in "Fields".
5. Variants and traits (V, F), with the enum names renamed by look.
6. Language: `runtime/data/languages/<lang>/`.

## Fields

Existing fields keep their names. "=" marks one that exists. The values are those compiled in today; where a cell names a file, table or function, the values are there.

### Light and sky
| field | Paris | San Francisco |
|---|---|---|
| ~~light.sunElevation (degrees)~~ done | 44 | 58 |
| ~~light.fogDensity~~ done | .0015 | .0010 |
| ~~light.sun, sky, ground, fog, zenith, horizon~~ done | daylight.hpp:61-62 | daylight.hpp:59-60 |
| ~~sky.days (one per weather day)~~ done | broken fair cirrus broken haze fair cirrus | fair fog cirrus fair fog haze broken |
| ~~lamps.warmth~~ done | warm town; paths .15 | not warm; paths .35 |

### Roads and ground
| field | Paris | San Francisco |
|---|---|---|
| traffic.side (done) | right | right |
| = roadPaint | paris, to be fr | not set (us) |
| = signals | paris, to be fr | mastArm |
| = roadSigns.catalogue | fr | us |
| = viaduct | paris, to be iron | not set |
| ~~ground.pavement, ground.kerb (shader keys 1, 2)~~ done: surface.pavement, surface.kerb | `-paris` materials | defaults |
| ~~ground.grass, ground.sand (GRASS_GROUND, COURTS)~~ done: surface.grass | 1, 1 | 1, 2 |
| ~~ground.paths~~ done: surface.stabilisedPaths | stabilised | plain |
| ~~ground.setts~~ done: surface.setts | granite kinds from setts file | basalt |
| ~~ground.squares {tint, uv, kinds}~~ done: surface.setts, surface.stoneSquares | uv 24 for paved | uv 2.4 |
| ~~ground.bedEdge~~ done: surface.bedEdge | 1 (EDGING_LOOK) | 2 |
| ~~parking.bays~~ done: trait downtownGrid | off | on (town.hpp) |
| crossings.table (raised setts) | yes | no |
| ~~banks.mend, banks.stone, banks.close, banks.edge~~ done: banks.* | none, limestone (PALE), no, no | all, default, yes, yes |
| ~~banks.coastX (wild cliffs west of it)~~ done: banks.wildCoast | none | -8640 (local metres: store as a longitude) |
| rails.onBed | yes | no |
| ~~bridges.overWater, footStyles, deck, rampWidths, lidFlush, oneDeck, longDecks~~ done: bridges.*, trait quays | parisBridges; none; oneDeck yes; longDecks no | sf- keys; oneDeck no; longDecks yes |
| ~~water.kind, water.level (from index.json and =riverLevel)~~ done: wetBelow | river, -5.9 | sea, -85 |

### Traits (bundles; each a bool, all off by default)
| trait | Paris | SF | what it switches |
|---|---|---|---|
| haussmann | on | | dressed fronts, attics, court walls, house of Paris |
| woodHouses | | on | two flats up, seat on slopes, skyline things on flat roofs |
| hillHouses | | on | Marin houses and their trees (areas from looks.json) |
| downtownGrid | | on | bays, lane marks, worn paint, paved lots, crowds (town.hpp heat grid) |
| quays | on | | river outline walls, rail decks, river steps, parapets |
| seaWall | | on | Embarcadero rim |
| gardenWalks | on | | walks and ground of planted squares |
| frontGardens | | on | front garden fences |
| arcades | on | | arcaded streets |

### Buildings
| field | Paris | San Francisco |
|---|---|---|
| facade.family | haussmann | sf, to be bay-window |
| facade.dress | haussmann | none |
| ~~facade.grade~~ done: facade.graded | stone and zinc graded | none |
| ~~facade.fireEscapes~~ done | no | yes |
| ~~facade.historic (prepare.hpp:446)~~ done | marais | victorian (new-york brownstone, chicago brick, else classical) |
| homes.windows {shares, flatWidth} | home_windows.hpp table 1; 9.0 | table 0; 7.6 |
| ~~doorSide.set~~ done: facade.doors | porte | stoop, garage |
| ~~fences.greens, fences.woods, fences.beds.share~~ done: surface.fences | 4, 2, 0 (fences.hpp:22), on, .30 | 13, 11, off, .40 |
| pots.shop, pots.sill (follow facade.doors); ~~pots.kinds~~ done: furnitureSet.plants | .34, .08 | .50, .07 |
| murals.rate, rateHot | .004, .05 | .004, .05 |

### Shops
| field | Paris | San Francisco |
|---|---|---|
| shops.lotWidth (m) | 5.2 | 7.0 |
| shops.closed, shops.signed | .10, .30 | .18, .50 |
| shops.homeGround (shops near by that make a shop street) | off | 2 within 38 m |
| shops.surveyed (areas where the list is complete) | inner quarters (BDCOM) | none |
| shops.sources (order of trust) | sources 3 and 4 first (poi_fronts.hpp:251) | any |
| shops.fronts {neon, mono, hoods, tall} | .12, .35, .16, - | .55, .50, .34, .22 |
| shops.fronts {paints, stone, style} | shopfront.hpp:58-68 | same place |
| shops.window {open, neon, clutter} | .50, .07, .70 | .45, .28, .85 |
| shops.outside {boards, doorside} | .62, .60 | .55, .85 |
| shops.goods | gas cages, crates | ice chests, racks |
| shops.steps (tolerance) | STEP_TOL_FLAT | STEP_TOL |
| signs.tradeMarks, signs.letters, signs.hotelStars | carotte, green cross; painted; yes | none; raised; no |
| rooms.set | paris sheets, home kitchens, foyers 0 | sf sheets, foyers 1 |

### Street furniture
| field | Paris | San Francisco |
|---|---|---|
| ~~pointFurniture.metro, kiosk, busStop, callBox~~ done: furnitureSet | guimard, paris, paris, - | bart, plain, muni, sf |
| ~~pointFurniture.set, tramStop, column, postbox, stopSign, billboard~~ done: furnitureSet | the `paris` half of city_clutter.hpp:597-832 | the other half |
| kiosk slide (kiosk_spots.hpp SLIDE_FAR), metro panel at every n-th | 21; n | 48; - |
| = furniture.lampPosts, benches, bollards | exist | exist (bollards null) |
| ~~furniture.treePit, houseNumber, cabinet~~ done: furnitureSet.treePit, cabinet; the number follows facade.doors | |  |
| furniture.houseBin, cover, pathLamp, pathMast | cast grille or bed, enamel plate, wheeled bin, ...; lamp head .62 m | open bed only, brass figures, cart, ...; lamp head .50 m |
| ~~furniture.cabinetKerb (m)~~ done: furnitureSet.cabinetKerb (.62 live in SF: tune/city.conf) | .85 | .57 |
| kerbLife {heaps, bikes} | .22, .20 | .16, .06 (Mission .22) |
| ~~works.set~~ done: furnitureSet.works; markets.style | fr, Style::Paris | us, Style::Sf |
| ~~flags.national, flags.civic~~ done: flags | tricolour; an EU flag beside it on town halls | stars and stripes; no second flag |
| ads.billboard, ads.perFace | landscape, 2 | wide, 1 |
| ~~props.sets~~ done: furnitureSet.props | pa | sf |

### People and bikes
| field | Paris | San Francisco |
|---|---|---|
| ~~people.density, people.cycling~~ done | 2, 1.6 | 1, 1 |
| ~~people.wardrobe, people.colours~~ done | PARIS_WARDROBE, PARIS_TOPS/BOTTOMS | CITY_WARDROBE, default |
| ~~people.warmShare (done; under 0: from the wardrobe)~~ done | from wardrobe | from wardrobe |
| ~~people.helmets~~ done | .34 | .72 |
| ~~people.carry~~ done | 0 10 8 5 7 2 2 1.5 4.5 2 0 | 0 18 7 4 6 6 1 1 0 0 0 |
| ~~people.raincoats, people.dogs~~ done | cast.hpp; weights[1] | cast.hpp; weights[0] |
| ~~people.buskers~~ done | 3 3 1.5 | 4 .8 2 |
| ~~people.acts~~ done | 3 2 1 3 0 1 | 1 3 .5 3 0 1.5 |
| ~~bike {frame, name, number} (city)~~ done | 2c6e57, LUTECE, 4 217 | b8452c, KARL, 1 906 |
| = units | metric | imperial |

### Traffic
| field | Paris | San Francisco |
|---|---|---|
| ~~traffic.mix, traffic.models, traffic.wear~~ done | PARIS_MIX (cars_port.cpp:77) | SF_MIX (:71) |
| ~~traffic.twoWheelers~~ done | 3 6 2.2 .8 | 3 2 1.5 1.5 |
| ~~traffic.busLivery, traffic.taxi~~ done | ratp, taxi-paris | transit, yellow |
| traffic.density, traffic.parked (done) | 1 | 1 |
| ~~transit.stock, gondola (city)~~ done: transit.stock, transit.tram, transit.cabin | metro, tram; funicular | streetcar, cable car; gondola |
| ~~delivery.timeFactor~~ done | 1.8 | 1 |

### Nature, water, sound
| field | Paris | San Francisco |
|---|---|---|
| ~~flora~~ done: flora | paris | sf, with tree-districts.json |
| ~~wildlife.birds, critters, waterfowl, gullsInTown, coast, seed~~ done: wildlife | tables in birds.hpp, critters.hpp, waterfowl.hpp | same place |
| ~~boats.moored~~ done | parisBoats() | sfBoats() |
| ~~sound.bank, sound.water~~ done | paris, river | sf, ocean and bay |

### Language (`runtime/data/languages/<lang>/`, today fr for Paris, en for San Francisco)
shopNames (pools by trade), shopLabels (À louer / For Lease, trades of unknown fronts), signWords (Depuis / Since, second lines), windowWords (OUVERT / OPEN, notices), signLook, roomNamePatterns, streetTypes (RUE, AVENUE; St, Ave), shouts, customers, vehicleSides, writing (across or upright; Tokyo needs upright), pictures {posters, kiosk, boards, graffiti, vehicleSides}. A city may add its own over it: metroName, quarters' own shop names, KARL.

## a. City data compiled into code

Size in KB of the whole header. Everything goes to `runtime/data/features/<city>/`, unless a place is given.

| header | KB | content | file |
|---|---|---|---|
| data/landmarks/*.json (was landmarks/paris_d3_rows*, sf_tower_rows*) | 563 | rows of landmark parts | done 2026-12-29: read by geo/landmarks/tower_rows.hpp |
| (done) letters3d_data | 712 | glyph outlines, 13 alphabets: no city data, but not code | runtime/assets/signs/letters3d.bin |
| (done) bridge_masks_data | 197 | carved heads of one Paris bridge | runtime/assets/bridges/masks.bin |
| (done) ride/foot_low_data | 164 | footways to lower, both cities | foot-low.bin |
| (done) setts_data | 85 | squares and streets in setts | setts.bin |
| shop_room_look | 83 | light and colour of each room picture | public/shop-interiors/<set>.json |
| moored | 65 | boat kit (code) and named boats | boats.json |
| game/tours_data | 54 | tours with texts | tours.json |
| (done: geo/shop_names.hpp, words/) shop_names_sf, shop_names_wit | 45, 28 | name pools; quarters | languages/<lang>/shop-names.json; quarters.json |
| (done) street_entertainers | 43 | places | entertainers.json |
| extra_courts_data | 42 | sports courts | courts.json |
| (done) zoo_herds, zoo_keepouts | 35, 8 | enclosures | zoos.json |
| shop_interiors | 32 | trades to rooms, weights | public/shop-interiors/<set>.json |
| (done) cemeteries | 30 | keep-offs (few); the rest is code | cemeteries.json |
| engine/app/map/map_data.cpp | 28 | names and outlines on the map | map-names.json |
| river_traffic, boat_fleet3 | 26, 33 | routes, ships, berths | boats.json |
| night_lights | 26 | lit places (few) | night-places.json |
| (done) garden_kit | 20 | gardens | gardens.json |
| game/deliveries | 18 | crossings | ride.json |
| ride/overrides, stairs, rail_gaps | 17, 4, 1 | repairs keyed by OSM id | ride.json, stairs.json |
| sf_philharmonik_picture | 16 | an embedded picture | runtime/assets/landmarks/ |
| hand_looks | 16 | palettes of areas | looks.json |
| (done) flower_gardens, rock_places, golf | 14, 8, 5 | rings | flower-gardens, rocks, golf-courses .json |
| (done) ad_plan | 14 | quarters | ad-quarters.json |
| bridge_styles_json, bore_cut | 9, 7 | JSON in a string; tunnel mouths | bridges.json, tunnels.json |
| kiosk_spots, guimard_sites | 9, 4 | kiosks, metro entrances | kiosks.json, metro-entrances.json |
| game/transit, game/viewpoints | 8, 7 | stations, views | stations.json, viewpoints.json |
| town | 6 | heat grid of downtown SF, by local tile number | town-heat.json (with its origin) |
| murals, front_styles | 6, 6 | quarters | quarters.json, front-quarters.json |
| balloons, ferris | 6, 12 | rides | landmark-rides.json |
| aircraft, birds, critters, beach_life, dry_ground, bank_mend | few lines each | routes, colonies, beaches, hills | sky, wildlife, beaches, hills .json |
| city_furniture:83-87, veg/trees:189, extras_port:70, boats_port:235, street_extras:367, street_rules:42 | few lines each | single streets and places | street-lamps, trees, cliffs, boats, markets, traffic-rules .json |

Tables in local metres or tile numbers (town, bank_close COAST_X, street_rules MARKET_CAR_FREE_X, sound_scene S_OCEAN_X) depend on the city's origin: convert to lat/lon when moving.

## b. Words of a language in code

| where | words |
|---|---|
| geo/game/tours_data.hpp, viewpoints.hpp, transit.hpp | tour, sight and station names; the texts are English UI |
| geo/signs.hpp, shop_signs.hpp, shop_interiors.hpp, poi_bays.hpp, shop_display.hpp | trades, "Depuis", "À louer", OUVERT, name patterns that choose a room |
| geo/sign_letters.hpp:156, 266-268 | street types (RUE...) and English abbreviations |
| geo/city_roads.hpp:563, us_furniture.hpp:267 | STOP on the road; PATH OF GOLD plate |
| geo/city_bike.hpp, sf_trains.hpp:359-364, moored.hpp | names on the bike, the trains, the boats |
| geo/quickmarks.hpp, night_lights.hpp | HOTEL, TABAC; name words that mean waterside |
| geo/bridge_styles_json.hpp | bridge names as keys (lookup, not shown) |
| geo/game/rating.hpp, loop.hpp, transit_loop.hpp | customers, shouts, banners |
| godot/src/cars_port.cpp:86, 446 | BREAD, PAIN...; POMPIERS |
| engine/app | menus, options, help: English only, no string table |

## c. Pictures with words

| pictures | files | chosen by |
|---|---|---|
| posters | public/affiches/{paris,sf}.webp, runtime/data/posters/{paris,sf}.json | region (ground_port.h:462), then ad_plan quarters and `runtime/assets/ad-plan-<city>.bin` |
| magazines, newspapers | public/affiches/kiosk.webp, kiosk-sf.webp (and -lo) | kiosk family (ground_port.h:933, affiches_port.h) |
| truck and van sides | runtime/assets/cars/sides-{fr,en}.webp | language: pictures.vans |
| graffiti | runtime/assets/litter/tags-{fr,en}.png, litter.json | language: pictures.graffiti; amounts by region |
| murals | public/murals/00-99.webp | hash of the building; shared by all cities |
| chalk and shop boards | runtime/assets/signs/boards-{fr,en}.png | language: pictures.boards |
| signs in other scripts | runtime/assets/signs/scripts.{json,png} | city key inside the file (sign_scripts.hpp:31) |
| road signs | runtime/assets/roadsigns/{fr,us}.{json,png} | roadSigns.catalogue: already right |
| shop rooms (packaging, menus) | public/shop-interiors/{paris,sf}*.webp | flag (shop_interiors.hpp, ground_port.h:805) |
| street mosaics | public/landmarks/paris-mosaics.json, runtime/assets/mosaics | region paris (mosaics_port.cpp:40) |
| metro sign, wayfinding | runtime/assets/metrosign.png, stations in signs/glyphs.json | pointFurniture.metro; region (signs_port.cpp:124) |
| landmark letters | ext-ghirardelli, ext-galeries-lafayette | the landmark: right |
| bus and van skins | skin_NN of the car models | model lists (cars_real.h) |

Posters, kiosk, sides, graffiti, boards and scripts belong to the language; road signs to the region; mosaics to the city.

## d. Where configuration enters

At runtime:

| file read | by |
|---|---|
| bakery/lib/city-model/regions.json (now generated by post-bake) | geo/city_data.hpp:239, geo/tile_full.hpp:52, and the ride tables through them |
| runtime/data/buildings/styles.json | tile_full.hpp:53, city_port.cpp:149, ride_port.cpp:1003, studio_port.cpp:86 |
| bakery/lib/city-model/buildings/paris-looks.json | city_port.cpp:150, ride_port.cpp:1004: in every city |
| runtime/data/roads/park-roads.json | tile_full.hpp:56 |
| src/city/{sf,paris}/restaurants.json | game/deliveries.hpp:74 |
| runtime/data/cities/san-francisco/districts.json, slow-streets.json, far/*.json | veg_port.h:454, street_rules.h:50, skyline_geo.cpp:16 |
| runtime/data/posters/<set>.json | affiches_port.h:27 |
| src/render/paris/square-benches.json, hand-boats.json | ground_port.h:435 (every city), boats_port.cpp:84 |
| public/landmarks/<city or region>.json | tile_full.hpp:55, signs_port.cpp:119, ground_port.h:517, skyline_port.cpp:36, statues_port.cpp:119, 169-171, map_data.cpp:224 |
| public/landmarks/<name>-{cemeteries,fountains,fountains-generic,info,mosaics}.json, .where.json, versailles-vases.json | cemeteries_port.cpp:86, extras_port.cpp:78-82, facts.cpp:22, mosaics_port.cpp:40, studio_port.cpp:88, statues_port.cpp:190 |
| runtime/assets/statue-models-{sf,paris,generic}.json | statues_port.cpp:114: all three in every city |
| public/cities/<city>/v3/index.json (`region`, `legacy`) | city_data.hpp:235, tile_full.hpp:50, ground_port.h:436, boats_port.cpp:221-250, skyline_port.cpp:56, map_data.cpp:111, 192, ride_port.cpp:985 |
| src/cities.json | no C++ code; the list of cities is typed again in engine/app/ui/menu.cpp:23 and app.cpp |

Packs and tools: `pack-lists.py` (CITIES, STATUES, SHARED_ANYWAY, STATUE_ENTRIES, city_of(): tells a file's city from its path, so new folders need a rule), `build-packs.py` (--city, box), `postbake/bake_regions.py` (writes regions.json), `credits-page.py`, `look.py`, `studio_mac.py`, `tours-bake.mjs`, `ui-food.py`, `fountain-spots.py`, `generic-statues.py`, `statue-{audit,makers,credits}.py`, `sign-glyphs.mjs`, `poi/build.py`, `gen-pier39-style-data.ts`, `ad-plan.sh`, `ml1.sh`, `litter-bake.mjs`.

Web: `runtime/web-site/start-paris-centre.txt` and `start-san-francisco.txt` name every file of the first picture (including public/landmarks/... and src/city/...): moving a file means making them again. `splash.js` has its own CITIES, STATS and blurbs; `trainer.js:32` a city name. About 50 files in `runtime/tests` read src/city or public/landmarks by path.

(29 December: `pack-lists.py` is gone and the start lists are generated; a file is declared in `runtime/data/files`, see ASSETS.md.)

## Upwards includes (the gate's second rule)

None left (25 before). The helpers without game knowledge are in `runtime/base` (`runtime/base/README.md`), the lowest layer. The height grid goes up through `engine/height_windows.hpp`, filled by `godot/src/trace_grid_feed.h`. The window's events, script and pad are the game's (`engine/app/window*.cpp`, `gamepad.cpp`, `mac.mm`); the platform files get `WindowCalls` and `eng::Host`. Map of the engine: `runtime/engine/src/README.md`.
