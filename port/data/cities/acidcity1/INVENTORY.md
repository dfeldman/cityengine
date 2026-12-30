# AcidCity1 inventory: every supported kind, to check the map against

**Rule (owner): one-time landmarks are NOT included.** "Every supported entity at least once" means reusable kinds and mechanisms only; no individual landmark is listed.

How: `OSM` = tag in make.py; `places/x.json` = list file in port/data/cities/acidcity1/places; `REGION` = only by region/profile (marked **R**); `RULE` = appears by itself where its context exists; **X** = a data-only map cannot place it (code/landmark only, or broken). **R** = limited by region (one region per map: acidcity1 uses san-francisco). Line refs are the first mention of the name. Made from code 29 Dec 2026; rows are what the code offers, not what was seen in the game.

## Building styles (35)

Which style a lot gets is chosen by the bake (REGION classifier: src/city/building-types.ts:31). CHECKLIST: only 11 came out in AcidCity1.

| Kind | Defined | How |
|---|---|---|
| haussmann | src/city/styles.json:5 | **R** Paris classifier/hand-looks |
| brownstone | src/city/styles.json:78 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| classical | src/city/styles.json:148 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| brick | src/city/styles.json:237 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| bauhaus | src/city/styles.json:319 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| parismodern | src/city/styles.json:389 | **R** Paris classifier/hand-looks |
| brutalist | src/city/styles.json:407 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| skyscraper-banded | src/city/styles.json:473 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| skyscraper | src/city/styles.json:475 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| marais | src/city/styles.json:617 | **R** Paris classifier/hand-looks |
| tenement | src/city/styles.json:681 | **R** Paris classifier/hand-looks |
| chicago | src/city/styles.json:766 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| victorian | src/city/styles.json:855 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| vosges | src/city/styles.json:994 | **R** Paris classifier/hand-looks |
| opera | src/city/styles.json:1058 | **R** Paris classifier/hand-looks |
| operaGlass | src/city/styles.json:1116 | **R** Paris classifier/hand-looks |
| stucco | src/city/styles.json:1174 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| sfapartment | src/city/styles.json:1256 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| chinatown | src/city/styles.json:1378 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| edwardian | src/city/styles.json:1501 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| towerblock | src/city/styles.json:403 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| presidio | src/city/styles.json:1692 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| presidioBrick | src/city/styles.json:1762 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| presidioStucco | src/city/styles.json:1826 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| capecod | src/city/styles.json:1890 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| wharf | src/city/styles.json:1960 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| shopflats | src/city/styles.json:2061 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| storefront | src/city/styles.json:2193 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| aptclassical | src/city/styles.json:2311 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| aptbrick | src/city/styles.json:2408 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| aptmed | src/city/styles.json:2512 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| aptmodern | src/city/styles.json:2616 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| aptluxe | src/city/styles.json:2720 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| flatsstucco | src/city/styles.json:2817 | OSM building tags via the region classifier; force per building with places/hand-looks.json |
| shopflatsstucco | src/city/styles.json:2904 | OSM building tags via the region classifier; force per building with places/hand-looks.json |

## Roof shapes (11)

gambrel/saltbox draw as gabled, onion as pyramidal, round as hipped.

| Kind | Defined | How |
|---|---|---|
| flat | bakery/lib/bake/building-tags.ts:71 | OSM roof:shape |
| gabled | bakery/lib/bake/building-tags.ts:71 | OSM roof:shape |
| hipped | bakery/lib/bake/building-tags.ts:71 | OSM roof:shape |
| pyramidal | bakery/lib/bake/building-tags.ts:71 | OSM roof:shape |
| skillion | bakery/lib/bake/building-tags.ts:71 | OSM roof:shape |
| mansard | bakery/lib/bake/building-tags.ts:72 | OSM roof:shape |
| dome | bakery/lib/bake/building-tags.ts:73 | OSM roof:shape |
| onion | bakery/lib/bake/building-tags.ts:73 | OSM roof:shape |
| gambrel | bakery/lib/bake/building-tags.ts:72 | OSM roof:shape |
| saltbox | bakery/lib/bake/building-tags.ts:72 | OSM roof:shape |
| round | bakery/lib/bake/building-tags.ts:73 | OSM roof:shape |

## Roof furniture and facade details (14)

| Kind | Defined | How |
|---|---|---|
| chimneys, dormers, roof pots | port/geo/buildings.hpp:1043 | **R** REGION roofscape (Paris) |
| water tanks | port/geo/flat_rooftops.hpp:1 | **R** REGION roofscape.waterTanks (New York) |
| balconies | port/geo/balcony_spots.hpp:1 | RULE on generic buildings |
| home windows (curtains, things) | port/geo/home_windows.hpp:1 | RULE on generic buildings |
| front doors, stoops, steps | port/geo/furniture_marks.hpp:19 | RULE on generic buildings |
| garage doors (8) | port/geo/garage_doors.hpp:1 | RULE on generic buildings |
| fire escapes | port/geo/buildings.hpp:329 | **R** REGION facade.fireEscapes |
| awnings | port/geo/profile/buildings.hpp:1 | **R** REGION awnings share |
| arcades | port/geo/arcades.hpp:1 | **R** REGION / OSM covered ways |
| building passage (arch) | port/geo/passages.hpp:1 | OSM tunnel=building_passage |
| building ivy | port/geo/building_ivy.hpp:1 | RULE |
| wall murals | port/geo/murals.hpp:1 | RULE; places/mural-quarters.json |
| wild posters / affiches | port/geo/ad_plan.hpp:1 | **R** REGION + OSM advertising=column |
| graffiti, litter, leaves | port/geo/leaf_fall.hpp:1 | **R** RULE/REGION, High graphics |

## Shop trades (room behind the window) (38)

A shop needs name + shop/amenity (bakery/lib/bake/named-nodes.ts:4). Shops above ground floor unsupported.

| Kind | Defined | How |
|---|---|---|
| boutique | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| boulangerie | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| patisserie | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| cafe | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| bistrot | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| restaurant | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| asian | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| tabac | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| pharmacie | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| opticien | port/geo/shop_interiors.hpp:36 | **R** REGION: French room set only |
| epicerie | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| fleuriste | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| librairie | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| mode | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| galerie | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| cafe-zinc | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| salon-the | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| coffee-shop | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| caviste | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| office | port/geo/shop_interiors.hpp:37 | **R** REGION: French room set only |
| coffee | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| diner | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| taqueria | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| chinese | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| pizza | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| corner | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| pharmacy | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| laundromat | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| bakery | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| bar | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| books | port/geo/shop_interiors.hpp:38 | **R** REGION: American room set only |
| gallery | port/geo/shop_interiors.hpp:39 | **R** REGION: American room set only |
| coffee-mod | port/geo/shop_interiors.hpp:39 | **R** REGION: American room set only |
| smoke | port/geo/shop_interiors.hpp:39 | **R** REGION: American room set only |
| optician | port/geo/shop_interiors.hpp:39 | **R** REGION: American room set only |
| liquor | port/geo/shop_interiors.hpp:39 | **R** REGION: American room set only |
| dive / cocktail / sportsbar / winebar (bar variants) | port/geo/shop_interiors.hpp:231 | by name |
| hall-lobby, hall-mall, home rooms | port/geo/shop_interiors.hpp:37 | RULE (non-shop windows) |

## Shop front extras (8)

| Kind | Defined | How |
|---|---|---|
| window goods / display | port/geo/shop_display.hpp:1 | RULE from the trade |
| boards and slates | port/geo/shop_goods.hpp:56 | RULE from the trade |
| cafe terrace (tables, diners) | port/geo/terraces.hpp:1 | OSM amenity food POI, outdoor_seating |
| letter signs, 3D letters | port/geo/letter_signs.hpp:1 | RULE from the trade |
| second-script signs (Chinese etc.) | port/geo/sign_scripts.hpp:1 | OSM name; shopDistricts |
| market stalls | port/geo/places/markets.hpp:1 | places/markets.json, amenity=marketplace |
| news kiosk | port/geo/kiosk_spots.hpp:1 | OSM amenity=kiosk, shop=kiosk; places/kiosks.json |
| delivery kitchens (game) | port/geo/game/delivery.hpp:1 | **R** shop POIs; REGION delivery |

## Street furniture from OSM (22)

Furniture inside park masks is dropped (only regional keepFurniture).

| Kind | Defined | How |
|---|---|---|
| metro entrance | bakery/lib/bake/furniture/furniture.ts:33 | OSM railway=subway_entrance; places/metro-entrances.json |
| drinking fountain | bakery/lib/bake/furniture/furniture.ts:34 | OSM amenity=drinking_water |
| Wallace fountain | bakery/lib/bake/furniture/furniture.ts:67 | **R** OSM drinking_water named Wallace; Paris model |
| advertising column | bakery/lib/bake/furniture/furniture.ts:35 | OSM advertising=column |
| kiosk | bakery/lib/bake/furniture/furniture.ts:36 | OSM shop/amenity=kiosk |
| bike share dock | bakery/lib/bake/furniture/furniture.ts:37 | OSM amenity=bicycle_rental |
| traffic signals | bakery/lib/bake/furniture/furniture.ts:38 | OSM highway=traffic_signals |
| tram stop shelter | bakery/lib/bake/furniture/furniture.ts:39 | OSM railway=tram_stop |
| billboard | bakery/lib/bake/furniture/furniture.ts:41 | OSM advertising=billboard + support=ground|pole|pedestal |
| stop sign | bakery/lib/bake/furniture/furniture.ts:53 | OSM highway=stop |
| bus stop (shelter=yes) | bakery/lib/bake/furniture/furniture.ts:54 | OSM highway=bus_stop |
| post box | bakery/lib/bake/furniture/furniture.ts:58 | OSM amenity=post_box |
| fire hydrant | bakery/lib/bake/furniture/furniture.ts:59 | OSM emergency=fire_hydrant; region hydrants |
| fire alarm box | bakery/lib/bake/furniture/furniture.ts:61 | OSM emergency=fire_alarm_box |
| street clock | bakery/lib/bake/furniture/furniture.ts:62 | OSM amenity=clock + support=pole |
| bike parking | bakery/lib/bake/furniture/furniture.ts:56 | OSM amenity=bicycle_parking |
| motorcycle parking | bakery/lib/bake/furniture/furniture.ts:57 | OSM amenity=motorcycle_parking |
| litter hoop/bin | bakery/lib/bake/furniture/furniture.ts:98 | **R** REGION Paris city layer (amenity=waste_basket) |
| glass recycling bell | bakery/lib/bake/furniture/furniture.ts:98 | **R** REGION Paris (amenity=recycling container) |
| sanisette toilet | bakery/lib/bake/furniture/furniture.ts:98 | **R** REGION Paris (amenity=toilets) |
| crepe/ice/souvenir stands | bakery/lib/bake/furniture/furniture.ts:143 | **R** Paris city list src/city/paris/stands.ts |
| statue / bust / sculpture | bakery/lib/bake/furniture/furniture.ts:85 | OSM tourism=artwork or historic=memorial + type; models port/assets/statue-models*.json |

## Furniture models and pieces (14)

| Kind | Defined | How |
|---|---|---|
| chair, armchair, recliner | port/geo/furniture_marks.hpp:16 | park lawns / RULE |
| benches: boulevard, downtown, plank, steel, stone | port/geo/furniture_marks.hpp:16 | OSM amenity=bench / RULE |
| bistro tables, metal chairs, dishes | port/geo/furniture_marks.hpp:16 | **R** RULE (streets, parks, shops); look by REGION furnitureSet |
| planters, flower boxes, pots (16) with plants (20+) | port/geo/furniture_marks.hpp:16 | **R** RULE (streets, parks, shops); look by REGION furnitureSet |
| bins: cage, hoop, downtown, triple, big belly | port/geo/furniture_marks.hpp:16 | **R** RULE (streets, parks, shops); look by REGION furnitureSet |
| parking meter, horodateur | port/geo/furniture_marks.hpp:17 | **R** REGION |
| bollards, potelets, cannon post | port/geo/furniture_marks.hpp:17 | **R** REGION |
| tree grates, guards, open beds | port/geo/furniture_marks.hpp:18 | **R** RULE (streets, parks, shops); look by REGION furnitureSet |
| picnic table, parasol | port/geo/furniture_marks.hpp:17 | **R** RULE (streets, parks, shops); look by REGION furnitureSet |
| poster board, map kiosk, Morris column, sucette | port/geo/furniture_marks.hpp:17 | **R** REGION |
| cabinets, covers, gullies | port/geo/furniture_marks.hpp:20 | **R** RULE (streets, parks, shops); look by REGION furnitureSet |
| delivery containers | port/geo/furniture_marks.hpp:20 | yards RULE |
| bicycles standing / locked | port/geo/furniture_marks.hpp:17 | RULE; places/locked-bikes.json |
| senior exercise / parks gear | port/geo/furniture_marks.hpp:17 | RULE |

## Furniture-set variants (22)

One region per map, so only one variant of each kind appears.

| Kind | Defined | How |
|---|---|---|
| metro | port/geo/furniture_catalog.hpp:20 | **R** REGION/profile furnitureSet key only |
| plain | port/geo/furniture_catalog.hpp:21 | **R** REGION/profile furnitureSet key only |
| guimard | port/geo/furniture_catalog.hpp:22 | **R** REGION/profile furnitureSet key only |
| sunken-stair | port/geo/furniture_catalog.hpp:23 | **R** REGION/profile furnitureSet key only |
| globe-lamps | port/geo/furniture_catalog.hpp:24 | **R** REGION/profile furnitureSet key only |
| station-house | port/geo/furniture_catalog.hpp:25 | **R** REGION/profile furnitureSet key only |
| plain-pole | port/geo/furniture_catalog.hpp:26 | **R** REGION/profile furnitureSet key only |
| banded-pole | port/geo/furniture_catalog.hpp:26 | **R** REGION/profile furnitureSet key only |
| glass-shelter | port/geo/furniture_catalog.hpp:27 | **R** REGION/profile furnitureSet key only |
| ad-shelter | port/geo/furniture_catalog.hpp:27 | **R** REGION/profile furnitureSet key only |
| green-dome | port/geo/furniture_catalog.hpp:28 | **R** REGION/profile furnitureSet key only |
| green-round | port/geo/furniture_catalog.hpp:28 | **R** REGION/profile furnitureSet key only |
| blue-legs | port/geo/furniture_catalog.hpp:29 | **R** REGION/profile furnitureSet key only |
| yellow-post | port/geo/furniture_catalog.hpp:29 | **R** REGION/profile furnitureSet key only |
| gamewell-box | port/geo/furniture_catalog.hpp:30 | **R** REGION/profile furnitureSet key only |
| torch-post | port/geo/furniture_catalog.hpp:30 | **R** REGION/profile furnitureSet key only |
| slats | port/geo/furniture_catalog.hpp:31 | **R** REGION/profile furnitureSet key only |
| twin-seat | port/geo/furniture_catalog.hpp:31 | **R** REGION/profile furnitureSet key only |
| lantern | port/geo/furniture_catalog.hpp:32 | **R** REGION/profile furnitureSet key only |
| swan-neck | port/geo/furniture_catalog.hpp:32 | **R** REGION/profile furnitureSet key only |
| cornerBarrier | port/geo/furniture_catalog.hpp:33 | **R** REGION/profile furnitureSet key only |
| cross-rail | port/geo/furniture_catalog.hpp:33 | **R** REGION/profile furnitureSet key only |

## Lamps and lights (11)

| Kind | Defined | How |
|---|---|---|
| dragon lamp | port/geo/downtown_furniture.hpp:143 | places/street-lamps.json rule |
| crowned mast | port/geo/places/street_lamps.hpp:1 | places/street-lamps.json rule |
| boulevard mast | port/geo/places/street_lamps.hpp:1 | places/street-lamps.json rule |
| plain lamp post | port/geo/models.hpp:406 | RULE / OSM highway=street_lamp |
| cobra head on poles | port/geo/lamp_glow.hpp:2 | **R** REGION (SF) |
| wall lamp | port/geo/models.hpp:397 | **R** REGION wallLamps |
| park path light (hooded-stem | ring-lens) | port/geo/profile/furniture.hpp:1 | **R** REGION lamps.pathLight |
| bridge lamps | port/geo/bridge_structures.hpp:245 | RULE on bridges |
| underpass lamps | port/geo/underpass.hpp:1 | RULE in underpass |
| fairy lights / garlands / uplights | port/geo/night_lights.hpp:1 | RULE; places/night-lights.json |
| night floodlights | port/geo/landmarks/floodlights.hpp:1 | landmarks only |

## Signals, signs, wires (12)

| Kind | Defined | How |
|---|---|---|
| signal: post style | port/geo/signal_heads.hpp:1 | **R** REGION signals=post |
| signal: US mast arm | port/geo/signal_heads.hpp:1 | **R** REGION signals=mastArm |
| signal: French | port/geo/signal_heads.hpp:1 | **R** REGION signals=fr |
| pedestrian head | port/geo/signal_heads.hpp:2 | with signals |
| street name signs: blade | port/geo/street_details.hpp:1 | **R** REGION streetSigns=blade |
| street name signs: plaque | port/geo/street_details.hpp:1 | **R** REGION streetSigns=plaque |
| metro signs | port/geo/metrosigns.hpp:1 | OSM entrances |
| tram contact wire + poles | port/geo/overhead.hpp:1 | OSM railway=tram (electric) |
| utility poles and wires | port/geo/wires.hpp:1 | **R** RULE/REGION |
| flags / flagpoles | port/geo/flags.hpp:1 | list public/flags/<city>.json (OSM flagpoles); profile flags |
| public clocks (live dials) | port/geo/clocks.hpp:1 | OSM clock / landmarks |
| map board | port/geo/map_board.hpp:1 | RULE |

## Road signs: catalogue us (13)

| Kind | Defined | How |
|---|---|---|
| stop | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| all-way | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| one-way-r | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| one-way-l | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| do-not-enter | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| speed-25 | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| ped-xing | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| bike-route | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| no-trucks | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| hill | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| dead-end | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| no-parking | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |
| yield | port/assets/roadsigns/us.json:1 | **R** RULE from street shape; REGION roadSigns=us |

## Road signs: catalogue fr (14)

Only one catalogue per map; ca borrows from another (ca.json).

| Kind | Defined | How |
|---|---|---|
| no-parking | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| parking-paid | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| payant | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| limit-30 | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| crossing | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| bump | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| cyclists | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| one-way | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| no-entry | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| sauf-velos | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| give-way | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| stop | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| descent | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |
| dead-end | port/assets/roadsigns/fr.json:1 | **R** RULE from street shape; REGION roadSigns=fr |

## Tree forms (24)

CHECKLIST bug 5.

| Kind | Defined | How |
|---|---|---|
| plane | src/city/tree-forms.ts:11 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| evergreen | src/city/tree-forms.ts:12 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| laurel | src/city/tree-forms.ts:13 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| ficus | src/city/tree-forms.ts:14 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| myrtle | src/city/tree-forms.ts:15 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| olive | src/city/tree-forms.ts:16 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| bottlebrush | src/city/tree-forms.ts:17 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| plum | src/city/tree-forms.ts:18 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| blossom | src/city/tree-forms.ts:19 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| pear | src/city/tree-forms.ts:20 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| flowering | src/city/tree-forms.ts:21 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| deciduous | src/city/tree-forms.ts:22 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| columnar | src/city/tree-forms.ts:23 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| weeping | src/city/tree-forms.ts:24 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| eucalyptus | src/city/tree-forms.ts:25 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| pine | src/city/tree-forms.ts:26 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| cypress | src/city/tree-forms.ts:27 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| canary | src/city/tree-forms.ts:28 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| fan | src/city/tree-forms.ts:29 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| queen | src/city/tree-forms.ts:30 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| spiky | src/city/tree-forms.ts:31 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| windmill | src/city/tree-forms.ts:32 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| oak | src/city/tree-forms.ts:33 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |
| treefern | src/city/tree-forms.ts:35 | **R** REGION planting zones; place by OSM natural=tree / tree_row; species tag ignored |

## Palms (6)

| Kind | Defined | How |
|---|---|---|
| canary | port/geo/veg/palms.hpp:18 | **R** REGION flora / zone planting |
| fan | port/geo/veg/palms.hpp:18 | **R** REGION flora / zone planting |
| queen | port/geo/veg/palms.hpp:18 | **R** REGION flora / zone planting |
| spiky | port/geo/veg/palms.hpp:18 | **R** REGION flora / zone planting |
| windmill | port/geo/veg/palms.hpp:18 | **R** REGION flora / zone planting |
| treefern | port/geo/veg/palms.hpp:18 | **R** REGION flora / zone planting |

## Shrubs and plants (40)

| Kind | Defined | How |
|---|---|---|
| aeonium | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| agapanthus | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| agave | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| aloe | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| artemisia | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| bamboo | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| barrel_cactus | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| black_pine_grand | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| bracken | port/geo/veg/plants.hpp:227 | RULE in parks, shore gardens, zoo, garden plans |
| bush_flowering | port/geo/veg/plants.hpp:217 | RULE in parks, shore gardens, zoo, garden plans |
| bush_green | port/geo/veg/plants.hpp:217 | RULE in parks, shore gardens, zoo, garden plans |
| calla_lily | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| cattail | port/geo/veg/plants.hpp:227 | RULE in parks, shore gardens, zoo, garden plans |
| daisy | port/geo/veg/plants.hpp:218 | RULE in parks, shore gardens, zoo, garden plans |
| deer_grass | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| echeveria | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| fern | port/geo/veg/plants.hpp:227 | RULE in parks, shore gardens, zoo, garden plans |
| golden_barrel | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| hazel | port/geo/veg/plants.hpp:217 | RULE in parks, shore gardens, zoo, garden plans |
| ice_plant | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| japanese_iris | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| karikomi | port/geo/veg/plants.hpp:222 | RULE in parks, shore gardens, zoo, garden plans |
| lavender | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| lupine | port/geo/veg/plants.hpp:218 | RULE in parks, shore gardens, zoo, garden plans |
| mondo_grass | port/geo/veg/plants.hpp:222 | RULE in parks, shore gardens, zoo, garden plans |
| niwaki | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| nz_flax | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| prickly_pear | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| red_japanese_maple | port/geo/veg/plants.hpp:222 | RULE in parks, shore gardens, zoo, garden plans |
| reeds | port/geo/veg/plants.hpp:227 | RULE in parks, shore gardens, zoo, garden plans |
| rhododendron | port/geo/veg/plants.hpp:217 | RULE in parks, shore gardens, zoo, garden plans |
| san_pedro | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| strelitzia | port/geo/veg/plants.hpp:220 | RULE in parks, shore gardens, zoo, garden plans |
| tamazukuri_juniper | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| tulip | port/geo/veg/plants.hpp:218 | RULE in parks, shore gardens, zoo, garden plans |
| weeping_cherry | port/geo/veg/plants.hpp:222 | RULE in parks, shore gardens, zoo, garden plans |
| wildflower | port/geo/veg/plants.hpp:218 | RULE in parks, shore gardens, zoo, garden plans |
| poppy | port/geo/veg/plants.hpp:218 | RULE in parks, shore gardens, zoo, garden plans |
| yucca | port/geo/veg/plants.hpp:221 | RULE in parks, shore gardens, zoo, garden plans |
| grass | port/geo/veg/plants.hpp:138 | RULE in parks, shore gardens, zoo, garden plans |

## Flowers, parterres, garden pieces (16)

| Kind | Defined | How |
|---|---|---|
| dahlia | port/geo/flower_gardens.hpp:166 | places/flower-gardens.json |
| tulip | port/geo/flower_gardens.hpp:166 | places/flower-gardens.json |
| iris | port/geo/flower_gardens.hpp:166 | places/flower-gardens.json |
| lawn | port/geo/flower_gardens.hpp:196 | places/flower-gardens.json |
| rose beds / standards / climbers / pergolas | port/geo/roses.hpp:1 | list of rose rings (src/render/roses.ts) |
| flower bed | bakery/lib/bake/garden-plans.ts:144 | OSM landuse=flowerbed / natural=shrubbery |
| gravel / lawn / rimmed bed parterre | bakery/lib/bake/garden-plans.ts:174 | fixes/gardens/plans.json |
| topiary cone | bakery/lib/bake/garden-plan.ts:41 | garden plans |
| topiary ball | bakery/lib/bake/garden-plan.ts:41 | garden plans |
| topiary box | bakery/lib/bake/garden-plan.ts:41 | garden plans |
| topiary shrub | bakery/lib/bake/garden-plan.ts:41 | garden plans |
| tree row | bakery/lib/bake/garden-plans.ts:140 | OSM natural=tree_row |
| hedge | bakery/lib/bake/garden-plans.ts:2 | OSM barrier=hedge |
| shore garden pond planting | port/geo/places/shore_gardens.hpp:1 | places/shore-gardens.json |
| near grass | port/geo/grass_near.hpp:1 | RULE |
| rocks, boulders | port/geo/rock_places.hpp:1 | OSM natural=rock/bare_rock; places rocks.json |

## Walls, fences, edges (18)

Stone/brick/chain-link types are chosen by rule; OSM fence_type/material not read.

| Kind | Defined | How |
|---|---|---|
| wall (mapped) | bakery/lib/bake/walls/park-railings.ts:2 | OSM barrier=wall |
| bar railing (mapped fence) | bakery/lib/bake/walls/park-railings.ts:67 | OSM barrier=fence |
| retaining wall | bakery/lib/bake/walls/park-railings.ts:58 | OSM barrier=retaining_wall |
| city wall | bakery/lib/bake/osm-queries.ts:73 | OSM barrier=city_wall |
| spear fence | port/geo/fence_parts.hpp:4 | **R** RULE (REGION surface.fences) |
| square-bar fence | port/geo/fence_parts.hpp:4 | RULE |
| hoop edging | port/geo/fence_parts.hpp:4 | RULE flowerbeds |
| area railing with gate | port/geo/fence_parts.hpp:4 | RULE house fronts |
| picket fence | port/geo/fence_parts.hpp:4 | RULE |
| boards fence | port/geo/fence_parts.hpp:4 | RULE |
| chain-link | port/geo/fence_parts.hpp:4 | RULE courts/schools |
| rail | port/geo/fence_parts.hpp:4 | RULE |
| open tree-bed iron / arcs | port/geo/fence_parts.hpp:9 | **R** REGION |
| low wall with rail at drops | port/geo/bank_edge.hpp:1 | **R** RULE (not Paris) |
| quay walls, parapets | port/geo/quays.hpp:1 | OSM river/quay |
| street retaining walls | port/geo/city_retaining.hpp:1 | RULE from terrain |
| step walls | port/geo/step_walls.hpp:1 | RULE |
| zoo paddock fence | port/geo/places/zoo_herds.hpp:29 | places/zoo-herds.json fence |

## Surfaces and ground areas (29)

| Kind | Defined | How |
|---|---|---|
| area: park | src/city/package.ts:223 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: grass | src/city/package.ts:223 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: water | src/city/package.ts:223 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: wood | src/city/package.ts:23 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: pitch | src/city/package.ts:223 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: paved | src/city/package.ts:223 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: sand | src/city/package.ts:223 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: dirt | src/city/package.ts:23 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| area: lot | src/city/package.ts:223 | OSM area tags (bakery/lib/bake/area-tags.ts) |
| road surface: asphalt | src/city/package.ts:23 | OSM surface= / region lists |
| road surface: concrete | src/city/package.ts:23 | OSM surface= / region lists |
| road surface: cobblestone | src/city/package.ts:23 | OSM surface= / region lists |
| road surface: gravel | src/city/package.ts:23 | OSM surface= / region lists |
| road surface: dirt | src/city/package.ts:23 | OSM surface= / region lists |
| road surface: wood | src/city/package.ts:23 | OSM surface= / region lists |
| road surface: brick | src/city/package.ts:23 | OSM surface= / region lists |
| beach (people, surf) | port/geo/beach_life.hpp:1 | OSM natural=beach |
| cliffs | port/geo/cliffs.hpp:1 | terrain + places/cliffs.json |
| golf course | port/geo/golf.hpp:1 | places/golf-courses.json |
| cemetery (chapel, slab, stele, cross, obelisk, tablet, statue, railing, latin cross) | port/geo/cemeteries.hpp:43 | OSM landuse=cemetery / grave_yard |
| surface car park stalls | port/geo/parking.hpp:1 | OSM amenity=parking |
| painted streets / rainbow crossings, stairs | src/city/regions.json:5716 | **R** REGION/profile lists (SF) |
| brick / striped / lantern streets | src/city/regions.json:5755 | **R** REGION/profile lists |
| Paris street mosaics | port/geo/street_mosaics.hpp:1 | **R** RULE Paris + OSM mosaic |
| plaza surface | port/geo/surfaces/surface.hpp:14 | places (post/surfaces.bin) |
| hole (sunk court) | port/geo/surfaces/surface.hpp:14 | **X** places/holes.json; NOT VISIBLE in AcidCity1 (bug 3) |
| deck surface | port/geo/surfaces/surface.hpp:14 | post/surfaces.bin |
| underground tunnel surface | port/geo/surfaces/surface.hpp:14 | OSM tunnel |
| zebra/crossing paint | src/city/regions.json:11 | **R** OSM highway=crossing; REGION crossings |

## Roads, levels, structures (14)

| Kind | Defined | How |
|---|---|---|
| street classes (residential..primary, service, living, pedestrian) | bakery/lib/bake/osm-queries.ts:29 | OSM highway/bridge/tunnel/layer |
| footway / path / track / bridleway / cycleway | bakery/lib/bake/osm-queries.ts:11 | OSM highway/bridge/tunnel/layer |
| motorway / trunk and links | bakery/lib/bake/osm-queries.ts:7 | OSM highway/bridge/tunnel/layer |
| public stairs | port/geo/stairs.hpp:1 | OSM highway=steps |
| quay steps | port/geo/quay_steps.hpp:1 | RULE quay walls |
| bridges as structures | port/geo/bridge_structures.hpp:1 | **R** man_made=bridge; named styles Paris/REGION |
| footbridge styles (timber, stone arch, steel) | port/geo/foot_bridges.hpp:1 | **R** REGION bridges.footStyles |
| tunnel + portal styles | port/geo/places/tunnel_styles.hpp:1 | OSM tunnel; places/tunnel-styles.json, hand portals |
| underpass under lid | port/geo/underpass.hpp:1 | OSM tunnel layer=-1 |
| roundabout island monument | port/geo/places/roundabouts.hpp:1 | **R** OSM junction=roundabout; places/roundabouts.json (monuments Paris) |
| elevated rail viaduct | port/data/regions/paris.json:68 | **R** REGION viaduct (iron) |
| piers | bakery/lib/bake/osm-queries.ts:52 | OSM man_made=pier |
| road works (trestles / cabins) | port/geo/works.hpp:1 | **R** RULE; REGION works |
| kerb clutter (wheeled bins, bags, cardboard, van) | port/geo/kerb_life.hpp:1 | RULE |

## Sports courts (16)

| Kind | Defined | How |
|---|---|---|
| tennis | src/city/sports.ts:74 | OSM leisure=pitch + sport= |
| basketball | src/city/sports.ts:83 | OSM leisure=pitch + sport= |
| volleyball | src/city/sports.ts:86 | OSM leisure=pitch + sport= |
| padel | src/city/sports.ts:78 | OSM leisure=pitch + sport= |
| pickleball | src/city/sports.ts:76 | OSM leisure=pitch + sport= |
| handball | src/city/sports.ts:94 | OSM leisure=pitch + sport= |
| four_square | src/city/sports.ts:85 | OSM leisure=pitch + sport= |
| soccer | src/city/sports.ts:90 | **R** REGION courtSports (names the pitch) only |
| rugby | src/city/sports.ts:92 | **R** REGION courtSports (names the pitch) only |
| american_football | src/city/sports.ts:80 | **R** REGION courtSports (names the pitch) only |
| boules | port/geo/extra_courts.hpp:8 | OSM sport= (places/courts, built by postbake) |
| table_tennis | port/geo/extra_courts.hpp:8 | OSM sport= (places/courts, built by postbake) |
| skate | port/geo/extra_courts.hpp:8 | OSM sport= (places/courts, built by postbake) |
| baseball | port/geo/extra_courts.hpp:8 | OSM sport= (places/courts, built by postbake) |
| clay tennis | bakery/lib/bake/sports-grounds/sports-grounds.ts:13 | surface=clay |
| players, rackets, balls | port/geo/sim/players.hpp:1 | RULE on courts |

## Playground items (4)

| Kind | Defined | How |
|---|---|---|
| play tower / structure | port/geo/furniture_marks.hpp:18 | OSM leisure=playground (fitted) |
| swings (2, 3, 4) | port/geo/furniture_marks.hpp:18 | OSM leisure=playground (fitted) |
| climbing net | port/geo/furniture_marks.hpp:18 | OSM leisure=playground (fitted) |
| spring rider | port/geo/furniture_marks.hpp:18 | OSM leisure=playground (fitted) |

## Water things (9)

| Kind | Defined | How |
|---|---|---|
| sea + coastline | bakery/lib/bake/coastline.ts:1 | OSM natural=coastline (open line; see bugs 6,7) |
| river, quays | bakery/lib/bake/area-tags.ts:5 | OSM water=river |
| lake / pond | bakery/lib/bake/area-tags.ts:6 | OSM natural=water |
| waves / beach surf | port/geo/beach_surf.hpp:1 | zone water: waves; beach |
| rowing boats lake | port/geo/places/rowing_lakes.hpp:1 | places/rowing-lakes.json |
| fountain jets, sheets, pools, splashes | port/geo/water_features.hpp:1 | **X** LANDMARK models only (generic fountain dressing via landmarks) |
| waterfall | port/geo/landmarks/sf_lmt23_tea_landscape.hpp:62 | **X** LANDMARK code only; sloping water unsupported by format |
| stream / canal pools | bakery/lib/bake/area-tags.ts:6 | OSM water polygons, flat only |
| painted water | port/geo/painted_water.hpp:1 | RULE |

## Boats and ships (28)

building=boat|ship in OSM also gives a boat fitted to its footprint.

| Kind | Defined | How |
|---|---|---|
| houseboat | port/geo/boat_fleet.hpp:13 | OSM building=houseboat |
| floathome | port/geo/boat_fleet.hpp:13 | moored (Sausalito kit) |
| peniche | port/geo/boat_fleet.hpp:13 | **R** places/hand-boats.json (Seine) |
| luxemotor | port/geo/boat_fleet.hpp:13 | **R** Seine fleet |
| workbarge | port/geo/boat_fleet.hpp:13 | river traffic |
| pusher | port/geo/boat_fleet.hpp:13 | **R** Seine moored |
| pontoon | port/geo/boat_fleet.hpp:13 | moored |
| venue | port/geo/moored.hpp:255 | moored |
| tripboat | port/geo/boat_fleet.hpp:13 | **R** Seine routes |
| riverbus | port/geo/boat_fleet.hpp:13 | **R** Seine routes |
| sloop | port/geo/boat_fleet.hpp:13 | boat-routes.json / moored |
| ketch | port/geo/boat_fleet.hpp:13 | moored |
| rowboat | port/geo/boat_fleet.hpp:13 | moored |
| kayak | port/geo/boat_fleet.hpp:13 | boat-routes.json |
| speedboat | port/geo/boat_fleet.hpp:13 | boat-routes.json |
| motoryacht | port/geo/boat_fleet.hpp:13 | boat-routes.json |
| tug | port/geo/boat_fleet.hpp:13 | boat-routes.json |
| fisher | port/geo/boat_fleet.hpp:13 | moored |
| ferry | port/geo/boat_fleet.hpp:13 | stations.json + boat-routes.json |
| police | port/geo/boat_fleet.hpp:13 | moored |
| shingled | port/geo/boat_fleet.hpp:13 | moored shore hut boat |
| container ship | port/geo/ships.hpp:1 | moored-ships.json / routes |
| cruise ship | port/geo/ships.hpp:1 | moored-ships.json |
| Queen Mary 2 | port/geo/ships.hpp:1 | **R** moored-ships.json (SF) |
| destroyer | port/geo/ships.hpp:1 | moored-ships.json |
| carrier | port/geo/ships.hpp:1 | moored-ships.json |
| amphib | port/geo/ships.hpp:1 | moored-ships.json |
| historic ships (balclutha, pampanito, obrien, eureka, thayer, alma, hercules, ark, taj, cruiser) | port/geo/boat_fleet.hpp:1 | moored-ships.json by name |

## Road vehicles (27)

| Kind | Defined | How |
|---|---|---|
| sedan | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| hatchback | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| suv | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| coupe | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| convertible | port/geo/carkit/spec.hpp:26 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| minivan | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| van | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| pickup | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| smart | port/geo/carkit/spec.hpp:26 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| taxi | port/geo/carkit/spec.hpp:36 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| bus | port/geo/carkit/spec.hpp:25 | **R** RULE/REGION busLivery |
| schoolbus | port/geo/carkit/spec.hpp:25 | **R** REGION |
| police | port/geo/carkit/spec.hpp:36 | **R** REGION livery |
| ambulance | port/geo/carkit/spec.hpp:36 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| firetruck | port/geo/carkit/spec.hpp:26 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| boxtruck | port/geo/carkit/spec.hpp:25 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| boxambulance | port/geo/carkit/spec.hpp:26 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| delivery | port/geo/carkit/spec.hpp:37 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| postvan | port/geo/carkit/spec.hpp:26 | **R** REGION France |
| mail | port/geo/carkit/spec.hpp:37 | **R** REGION US |
| cargo | port/geo/carkit/spec.hpp:98 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| stepvan | port/geo/carkit/spec.hpp:26 | **R** REGION US |
| truckus | port/geo/carkit/spec.hpp:26 | **R** REGION US |
| trucheu | port/geo/carkit/spec.hpp:26 | **R** REGION Europe |
| transit | port/geo/carkit/spec.hpp:37 | **R** RULE traffic/parked mix (REGION traffic.mix) |
| refuse truck | port/geo/profile/traffic.hpp:24 | traffic.refuseTrucks |
| tow truck | port/geo/profile/traffic.hpp:25 | traffic.towTrucks |

## Two wheels and rolling people (9)

| Kind | Defined | How |
|---|---|---|
| bicycle | port/geo/cast_riding.hpp:58 | **R** RULE traffic / crowd shares (REGION) |
| kick scooter | port/geo/cast_riding.hpp:2 | **R** RULE traffic / crowd shares (REGION) |
| motor scooter (classic, modern, top box, windscreen) | port/geo/scooters.hpp:1 | **R** RULE traffic / crowd shares (REGION) |
| motorcycle | port/geo/cast_riding.hpp:2 | **R** RULE traffic / crowd shares (REGION) |
| cruiser motorcycle | port/geo/cast_riding.hpp:113 | **R** RULE traffic / crowd shares (REGION) |
| wheelchair | port/geo/cast_riding.hpp:2 | **R** RULE traffic / crowd shares (REGION) |
| skateboard | port/geo/cast_riding.hpp:2 | **R** RULE traffic / crowd shares (REGION) |
| pram / pushed chair | port/geo/cast_riding.hpp:2 | **R** RULE traffic / crowd shares (REGION) |
| rider bike (player) | port/geo/profile/people.hpp:52 | profile.bike |

## Rail and other transit (10)

Livery/model per REGION transit.stock: one city style per map.

| Kind | Defined | How |
|---|---|---|
| mainline train | port/geo/sim/trains.hpp:1 | OSM railway=rail |
| metro train | port/geo/sim/trains.hpp:84 | **R** railway=subway (open sections) / REGION stock |
| tram / streetcar | port/geo/sim/trains.hpp:3 | railway=tram |
| cable car | port/geo/sim/trains.hpp:29 | railway=tram + electrified=no |
| light rail | port/geo/sim/trains.hpp:54 | railway=light_rail |
| funicular / gondola cabin | port/geo/sim/trains.hpp:30 | railway=funicular |
| metro travel (game) | port/geo/places/stations.hpp:1 | places/stations.json |
| ferry ride (game) | port/geo/game/transit.hpp:1 | places/stations.json ferry |
| level crossing | port/geo/sim/trains.hpp:1 | OSM railway=level_crossing: unverified |
| disused rails (no train) | bakery/lib/bake/city/rails.ts:1 | railway=disused, region rule |

## Aircraft and sky (11)

| Kind | Defined | How |
|---|---|---|
| airliner jet | port/geo/aircraft.hpp:261 | **R** RULE sky traffic; places/sky.json; REGION air |
| light / prop plane | port/geo/aircraft.hpp:33 | **R** RULE sky traffic; places/sky.json; REGION air |
| float (sea) plane | port/geo/aircraft.hpp:122 | sky.json seaPlanes |
| helicopter | port/geo/aircraft.hpp:1 | **R** RULE sky traffic; places/sky.json; REGION air |
| heliport | port/geo/aircraft.hpp:326 | sky.json heliports |
| airship | port/geo/aircraft.hpp:326 | **R** REGION air.airship |
| free hot-air balloon | port/geo/aircraft.hpp:150 | **R** RULE sky traffic; places/sky.json; REGION air |
| flocks | port/geo/aircraft.hpp:273 | **R** RULE sky traffic; places/sky.json; REGION air |
| soaring birds | port/geo/aircraft.hpp:322 | sky.json soaring |
| tethered balloon (rideable) | port/geo/places/balloons.hpp:1 | places/balloons.json |
| ferris wheel (rideable) | port/geo/ferris.hpp:1 | places/ferris-wheels.json |

## People: who (11)

| Kind | Defined | How |
|---|---|---|
| adult walkers (scanned outfits) | port/geo/cast.hpp:49 | **R** RULE crowd; REGION people.density |
| old people (slow walk) | port/geo/cast.hpp:86 | **R** RULE crowd; REGION people.density |
| children | port/geo/cast_children.hpp:1 | **R** RULE crowd; REGION people.density |
| school bags | port/geo/profile/people.hpp:14 | **R** REGION people.schoolBags |
| runners | port/geo/sim/crowd.hpp:12 | **R** RULE crowd; REGION people.density |
| cyclists | port/geo/sim/crowd.hpp:12 | **R** RULE crowd; REGION people.density |
| sitters on benches/chairs | port/geo/cast_sitting.hpp:1 | **R** RULE crowd; REGION people.density |
| cafe diners and guests | port/geo/cafe_diners.hpp:1 | food POIs |
| beach party (lying, strolling) | port/geo/beach_life.hpp:1 | beach areas |
| sports players | port/geo/cast_sport.hpp:1 | courts |
| dog walkers | port/geo/dogs.hpp:1 | **R** RULE crowd; REGION people.density |

## People: clothing and things carried (24)

| Kind | Defined | How |
|---|---|---|
| PACK | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| TOTE | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| HANDBAG | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| PAPER | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| CUP | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| UMBRELLA | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| CASE | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| BAGUETTE | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| NET | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| OPEN_GOLF | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| OPEN_RIM | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| OPEN_DOME | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| OPEN_RAINBOW | port/geo/cast_carry.hpp:7 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| helmets | port/geo/profile/people.hpp:13 | **R** REGION people.helmets |
| raincoats (9 colours) | port/geo/profile/people.hpp:16 | rain weather |
| suits (business) | port/geo/cast_sitting.hpp:17 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| jackets / coats | port/geo/cast_sitting.hpp:17 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| dresses, skirts | port/geo/avatarkit/spec.hpp:478 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| sweaters, shirts, v-neck, t-shirt | port/geo/avatarkit/spec.hpp:475 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| jeans, cargo pants, shorts | port/geo/avatarkit/spec.hpp:365 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| winter coat | port/geo/avatarkit/spec.hpp:489 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| wide-leg trousers | port/geo/cast_carry.hpp:1 | **R** RULE; REGION people.carry/wardrobe/raincoats (no per-place control) |
| beachwear, sarong | port/geo/beach_life.hpp:113 | beach |
| beards, shoes | port/geo/avatarkit/spec.hpp:40 | avatar kit |

## Street entertainers (6)

| Kind | Defined | How |
|---|---|---|
| mime | port/geo/street_entertainers.hpp:33 | places/entertainers.json (else generic squares) |
| juggler | port/geo/street_entertainers.hpp:33 | places/entertainers.json (else generic squares) |
| painter | port/geo/street_entertainers.hpp:33 | places/entertainers.json (else generic squares) |
| statue | port/geo/street_entertainers.hpp:33 | places/entertainers.json (else generic squares) |
| slackline | port/geo/street_entertainers.hpp:33 | places/entertainers.json (else generic squares) |
| unicycle | port/geo/street_entertainers.hpp:33 | places/entertainers.json (else generic squares) |

## Ground birds (41)

Species pool is by REGION wildlife set; a named colony can be asked for in wildlife.json.

| Kind | Defined | How |
|---|---|---|
| pigeon | port/geo/birds_presets.hpp:9 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| pigeonChecker | port/geo/birds_presets.hpp:14 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| pigeonDark | port/geo/birds_presets.hpp:19 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| pigeonPale | port/geo/birds_presets.hpp:24 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| dove | port/geo/birds_presets.hpp:29 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| crow | port/geo/birds_presets.hpp:34 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| gull | port/geo/birds_presets.hpp:39 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| gullWestern | port/geo/birds_presets.hpp:44 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| sparrow | port/geo/birds_presets.hpp:49 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| sparrowHen | port/geo/birds_presets.hpp:54 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| woodPigeon | port/geo/birds_presets.hpp:59 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| magpie | port/geo/birds_presets.hpp:64 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| blackbird | port/geo/birds_presets.hpp:69 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| blackbirdHen | port/geo/birds_presets.hpp:74 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| brewers | port/geo/birds_presets.hpp:80 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| brewersHen | port/geo/birds_presets.hpp:85 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| starling | port/geo/birds_presets.hpp:90 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| mourningDove | port/geo/birds_presets.hpp:96 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| bhGull | port/geo/birds_presets.hpp:101 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| bhGullHooded | port/geo/birds_presets.hpp:106 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| raven | port/geo/birds_presets.hpp:111 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| jackdaw | port/geo/birds_presets.hpp:116 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| houseFinch | port/geo/birds_presets.hpp:121 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| houseFinchHen | port/geo/birds_presets.hpp:126 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| americanRobin | port/geo/birds_presets.hpp:132 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| junco | port/geo/birds_presets.hpp:137 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| whiteCrowned | port/geo/birds_presets.hpp:142 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| chaffinch | port/geo/birds_presets.hpp:147 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| chaffinchHen | port/geo/birds_presets.hpp:152 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| greatTit | port/geo/birds_presets.hpp:157 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| robin | port/geo/birds_presets.hpp:162 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| scrubJay | port/geo/birds_presets.hpp:167 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| jay | port/geo/birds_presets.hpp:172 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| parakeet | port/geo/birds_presets.hpp:177 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| redMasked | port/geo/birds_presets.hpp:182 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| blackPhoebe | port/geo/birds_presets.hpp:187 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| heron | port/geo/birds_presets.hpp:192 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| greatEgret | port/geo/birds_presets.hpp:197 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| snowyEgret | port/geo/birds_presets.hpp:202 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| cormorant | port/geo/birds_presets.hpp:207 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |
| cormorantSF | port/geo/birds_presets.hpp:212 | RULE by region wildlife (river-town / bay-town); colonies places/wildlife.json |

## Waterfowl (12)

| Kind | Defined | How |
|---|---|---|
| mallard | port/geo/waterfowl.hpp:42 | RULE on ponds/lakes; wildlife.json ponds |
| mallardHen | port/geo/waterfowl.hpp:43 | RULE on ponds/lakes; wildlife.json ponds |
| duckling | port/geo/waterfowl.hpp:44 | RULE on ponds/lakes; wildlife.json ponds |
| coot | port/geo/waterfowl.hpp:45 | RULE on ponds/lakes; wildlife.json ponds |
| moorhen | port/geo/waterfowl.hpp:46 | RULE on ponds/lakes; wildlife.json ponds |
| canadaGoose | port/geo/waterfowl.hpp:47 | RULE on ponds/lakes; wildlife.json ponds |
| muteSwan | port/geo/waterfowl.hpp:48 | RULE on ponds/lakes; wildlife.json ponds |
| grebe | port/geo/waterfowl.hpp:49 | RULE on ponds/lakes; wildlife.json ponds |
| bufflehead | port/geo/waterfowl.hpp:50 | RULE on ponds/lakes; wildlife.json ponds |
| ruddyDuck | port/geo/waterfowl.hpp:51 | RULE on ponds/lakes; wildlife.json ponds |
| brownPelican | port/geo/waterfowl.hpp:52 | RULE on ponds/lakes; wildlife.json ponds |
| cormorant | port/geo/waterfowl.hpp:53 | RULE on ponds/lakes; wildlife.json ponds |

## Critters (17)

| Kind | Defined | How |
|---|---|---|
| greySquirrel | port/geo/critters_presets.hpp:9 | RULE parks by region; cats at places/wildlife.json |
| foxSquirrel | port/geo/critters_presets.hpp:15 | RULE parks by region; cats at places/wildlife.json |
| redSquirrel | port/geo/critters_presets.hpp:21 | RULE parks by region; cats at places/wildlife.json |
| redSquirrelDark | port/geo/critters_presets.hpp:27 | RULE parks by region; cats at places/wildlife.json |
| rabbit | port/geo/critters_presets.hpp:33 | RULE parks by region; cats at places/wildlife.json |
| brushRabbit | port/geo/critters_presets.hpp:39 | RULE parks by region; cats at places/wildlife.json |
| jackrabbit | port/geo/critters_presets.hpp:45 | RULE parks by region; cats at places/wildlife.json |
| redFox | port/geo/critters_presets.hpp:51 | RULE parks by region; cats at places/wildlife.json |
| grayFox | port/geo/critters_presets.hpp:57 | RULE parks by region; cats at places/wildlife.json |
| coyote | port/geo/critters_presets.hpp:63 | RULE parks by region; cats at places/wildlife.json |
| catTabby | port/geo/critters_presets.hpp:69 | RULE parks by region; cats at places/wildlife.json |
| catTabbyWhite | port/geo/critters_presets.hpp:75 | RULE parks by region; cats at places/wildlife.json |
| catBlack | port/geo/critters_presets.hpp:81 | RULE parks by region; cats at places/wildlife.json |
| catGinger | port/geo/critters_presets.hpp:87 | RULE parks by region; cats at places/wildlife.json |
| catTuxedo | port/geo/critters_presets.hpp:93 | RULE parks by region; cats at places/wildlife.json |
| catCalico | port/geo/critters_presets.hpp:99 | RULE parks by region; cats at places/wildlife.json |
| catGrey | port/geo/critters_presets.hpp:105 | RULE parks by region; cats at places/wildlife.json |

## Dogs (15)

Mutts mix breeds.

| Kind | Defined | How |
|---|---|---|
| dachshund | port/geo/dog_presets.hpp:53 | **R** RULE on leads; REGION people.dogs |
| newfoundland | port/geo/dog_presets.hpp:54 | **R** RULE on leads; REGION people.dogs |
| labrador | port/geo/dog_presets.hpp:55 | **R** RULE on leads; REGION people.dogs |
| golden | port/geo/dog_presets.hpp:56 | **R** RULE on leads; REGION people.dogs |
| germanShepherd | port/geo/dog_presets.hpp:57 | **R** RULE on leads; REGION people.dogs |
| greyhound | port/geo/dog_presets.hpp:58 | **R** RULE on leads; REGION people.dogs |
| beagle | port/geo/dog_presets.hpp:59 | **R** RULE on leads; REGION people.dogs |
| husky | port/geo/dog_presets.hpp:60 | **R** RULE on leads; REGION people.dogs |
| borderCollie | port/geo/dog_presets.hpp:61 | **R** RULE on leads; REGION people.dogs |
| mastiff | port/geo/dog_presets.hpp:62 | **R** RULE on leads; REGION people.dogs |
| dalmatian | port/geo/dog_presets.hpp:63 | **R** RULE on leads; REGION people.dogs |
| corgi | port/geo/dog_presets.hpp:64 | **R** RULE on leads; REGION people.dogs |
| rottweiler | port/geo/dog_presets.hpp:65 | **R** RULE on leads; REGION people.dogs |
| jackRussell | port/geo/dog_presets.hpp:66 | **R** RULE on leads; REGION people.dogs |
| aussie | port/geo/dog_presets.hpp:67 | **R** RULE on leads; REGION people.dogs |

## Zoo / paddock animals (13)

| Kind | Defined | How |
|---|---|---|
| giraffe | port/geo/zoo_species.hpp:13 | places/zoo-herds.json |
| bison | port/geo/zoo_species.hpp:14 | places/zoo-herds.json |
| elephant | port/geo/zoo_species.hpp:15 | places/zoo-herds.json |
| lion | port/geo/zoo_species.hpp:16 | places/zoo-herds.json |
| deer | port/geo/zoo_species.hpp:17 | places/zoo-herds.json |
| doe | port/geo/zoo_species.hpp:18 | places/zoo-herds.json |
| fawn | port/geo/zoo_species.hpp:19 | places/zoo-herds.json |
| bear | port/geo/zoo_species.hpp:20 | places/zoo-herds.json |
| peacock | port/geo/zoo_species.hpp:21 | places/zoo-herds.json |
| flamingo | port/geo/zoo_species.hpp:22 | places/zoo-herds.json |
| swan | port/geo/zoo_species.hpp:23 | places/zoo-herds.json |
| goose | port/geo/zoo_species.hpp:24 | places/zoo-herds.json |
| rabbit | port/geo/zoo_species.hpp:25 | places/zoo-herds.json |

## Other animals (1)

| Kind | Defined | How |
|---|---|---|
| sea lions / seals | port/geo/landmarks/sf_lmt17_sealions.hpp:1 | **X** LANDMARK code only (sf_lmt17_sealions.hpp) |

## Landmark mechanisms and game (22)

Individual landmarks are deliberately not listed.

| Kind | Defined | How |
|---|---|---|
| view from the top (O) | port/geo/game/viewpoints.hpp:37 | places/viewpoints.json top |
| view from aloft | port/geo/game/viewpoints.hpp:29 | viewpoints.json aloft |
| camera obscura (inside, turning lens) | port/geo/game/viewpoints.hpp:29 | viewpoints.json obscura; expects a place named Camera Obscura |
| skyspace (sit inside) | port/geo/game/viewpoints.hpp:29 | viewpoints.json skyspace |
| courtyard (building with hole, passages) | port/geo/passages.hpp:1 | OSM multipolygon + building_passage |
| rideable deck / raised way | src/city/regions.json:450 | **R** OSM bridge+layer; REGION deckZones/elevatedWalks |
| hole in ground | port/geo/surfaces/surface.hpp:14 | **X** places/holes.json (bug 3) |
| ride-under cover (canopy, skybridge) | port/geo/covers.hpp:1 | **X** LANDMARK code only |
| walk through a model | src/city/regions.json:1291 | **X** code only (modelWalks, region) |
| carousel | port/geo/landmarks/sf_lmt5_strawberry_hill.hpp:1 | **X** LANDMARK model only |
| ferris ride | port/geo/game/ferris_ride.hpp:1 | ferris-wheels.json |
| balloon ride | port/geo/game/balloon_ride.hpp:1 | balloons.json |
| generic landmark (extruded from OSM) | port/geo/landmark_extruded.hpp:1 | landmark list public/landmarks/<city>.json |
| landmark name plate / signs / shops | port/geo/landmark_signs.hpp:1 | landmark list |
| far skyline objects, far towns | port/geo/places/far_towns.hpp:1 | city.json skyline; places/far-towns.json |
| map name labels | port/geo/places/map_names.hpp:1 | places/map-names.json |
| ad quarters | port/geo/places/ad_quarters.hpp:1 | places/ad-quarters.json |
| guided tours / sights | port/geo/places/tours.hpp:1 | places/tours.json |
| deliveries game | port/geo/game/deliveries.hpp:1 | shop POIs |
| weather: rain, sky days | port/data/regions/default.json:63 | **R** REGION sky; runtime |
| sound scene (buskers, sirens, nature) | port/geo/sound_scene.hpp:1 | RULE |
| left-hand traffic | port/geo/traffic/side.hpp:1 | profile.traffic.side |
