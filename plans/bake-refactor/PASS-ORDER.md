# The order of the old bake and of the passes

Each operation of the old bake (`bake()` in tools/bake.ts, 29 December 2026, lines 520-6105) that changes something shared, from top to bottom, and where the new bake does it. Read for the recipes `paris-centre` (P) and `san-francisco` (S). "=" says: at the same place in the order, with the same things in hand. Everything not named here is a declaration, a report, or a switch for debugging.

In the step `city`, the passes stand in the order of the old lines, in both recipes, but for the ones marked **moved**. Notes under the table give the reason where something is not in the old place.

| old lines | what it does | what it changes | pass (step `city` if none is named) | P | S |
|---|---|---|---|---|---|
| 521-582 | reads OSM, joins the two boxes, stairs and ways made by hand | ways, nodes, relations | osm | = | = |
| 584 | projection, zones of the place | proj, streetRegion | place (each step does this for itself) | = | = |
| 593-602 | the river's band | bandAt, deck zones | river-band | = | none |
| 620-700 | sorts ways by kind, roundabouts | lists of ways | ways | = | = |
| 723-894 | outlines and parts of buildings | outlines | building-outlines | = | = |
| 897-1017 | cuts ways into streets; IDs from 1 (`edgeId`) | kept | streets | = | = |
| 1038 / 1050-1054 | heights and years from a register | recordOf | records-from-property-roll (S), records-from-survey (P) | note 1 | note 1 |
| 1026-1141 | what is known of a building | records | building-records | = | = |
| 1151-1346 | makes the buildings | buildings, named | buildings | = | = |
| 1348-1356 | widths of streets, room for parked cars, main roads | kept (width, walk) | street-widths, parking-lanes-from-kerb (P), main-road-widths | = | = |
| 1359-1423 | areas | areas, areaWays | areas | = | = |
| 1445-1491 | courts and playgrounds | courts | step sports-grounds | note 2 | note 2 |
| 1496-1574 | sea, squares | areas | sea-and-squares | = | = |
| 1579-1644 | areas and buildings of relations | areas, buildings, named | relations | = | = |
| 1661-1690 | takes out buildings in water and doubles | buildings | buildings-checked | = | = |
| 1694-1753 | buildings from footprints, lean-to roofs | buildings (IDs 2e12 + 2i) | buildings-from-footprints, lean-to-roofs | = | none |
| 1781-1815 | passages through buildings | kept | passages | = | = |
| 1823-1864 | rails | rails, sunkRails | rails-any-level (P), rails (S) | = | = |
| 1874-2048 | elevation tiles, then lidar over them | ground, fineGround | step ground-measured: survey, lidar | note 3 | note 3 |
| 2072-2122 | takes roofs and trees off the ground | ground, fineGround | bare-earth | = | = |
| 2129-2249 | keeps true hills | ground, fineGround | relief | = | = |
| 2260-2339 | levels set by hand | ground, fineGround | hand-levels | = | = |
| 2352-2440 | lower quays | ground, fineGround | lower-quays | = | none |
| 2454-2557 | beds of water | ground, fineGround | water-beds | = | = |
| 2567-2570 | zero of all heights | ground, fineGround, datumRaw | datum | = | = |
| 2572-2590 | slabs | fineGround | raised-slabs | = | none |
| 2598-2686 | sea bed | ground, fineGround | sea-bed | = | = |
| 2695-2823 | coarse ground from the fine | ground, terrain | coarse-ground | = | = |
| 2849-2862 | which tiles have fine ground | fineTiles, zones | fine-tiles | = | = |
| 2872-2882 | fine ground at rails | fineTiles | fine-ground-at-rails | = | none |
| 2891-3315 | the quays in detail | quayDetail, quay walls | quay-detail | = | none |
| 3324-3384 | ends of bridges on the quays | quayDetail, lists of ends | bridge-ends | = | none |
| 3386-3396 | the ground as shipped | shipped | ground-model | = | = |
| 3399 | straight funiculars | rails | funiculars-straight | note 4 | none |
| 3419-3502 | heights of streets | kept | street-heights | = | = |
| 3525-3674 | crossings brought together | kept, nodes of streets | junctions | = | = |
| 3683-3707 | levels of water | wetAreas, waterBodies | water-levels | = | = |
| 3712-3776 | covered water and roads | areas (kind; new ones), buried | covers | = | = |
| 3779-3784 | cycle lanes that are part of a bridge | kept | cycle-lanes-into-bridges | = | none |
| 3787 | ways with a cap on their layer | layerCaps | place | note 5 | note 5 |
| 3805-3944 | bridgeheads | kept | bridgeheads | = | none |
| 3953-4046 | motorway under a deck; pieces get the highest ID + 1, nodes 8e14 + n | kept | overpasses | = | none |
| 4049-4057 | heights of bridges | kept, decks | bridges | = | = |
| 4060-4082 | footbridges by the survey and by a list | kept | foot-decks-from-survey, listed-walkways | = | none |
| 4084-4090 | ends of decks; stairs there | kept | deck-ends, stairs-at-deck-ends (P) | = | = |
| 4102-4193 | clear height under decks | kept | deck-clearance | = | none |
| 4198-4226 | walks over the sea | kept | sea-walks | = | = |
| 4228-4243 | bores | kept (bore, heights) | tunnels | = | = |
| 4266-4285 | lids over tunnels | kept (cut, trench, tunnel), lidSlabsOut | lids-over-underpasses | = | none |
| 4289-4290 | sunk mouths | kept | sunk-tunnel-mouths | = | = |
| 4300-4321 | short road tunnels become streets | kept (tunnel, layer, heights) | short-underpasses | **moved** | **moved** |
| 4330-4351 | roads that end on a footbridge go | kept | false-links | **moved** | **moved** |
| 4361-4367 | bridges that are models | kept | bridge-models | = | = |
| 4378-4655 | cuts streets into the ground | ground, fineGround, shipped, kept | cuts | = | = |
| 4669-4783 | levels of rails; new rails from 900e9 | rails, ground (P) | rail-levels-by-ground (P), rail-levels (S) | = | = |
| 4790-4883 | walks beside streets | kept | laid-walks | = | = |
| 4887-4922 | names over doors | pois | step named-places | note 2 | note 2 |
| 4929-4950 | plates on buildings; sorts `named` | landmarks | step name-plates | note 6 | note 6 |
| 4953-5023 | far buildings | fringe | fringe | = | = |
| 5027-5107 | street furniture | furniture | step furniture | note 6 | note 6 |
| 5110-5112 | mapped trees | trees | mapped-trees | = | = |
| 5133-5148 | roads in open country | kept (width, walk, surface) | park-roads | = | = |
| 5157-5198 | no furniture in open country; off the road | furniture | step furniture, after its own park-roads | note 6 | note 6 |
| 5214-5292 | surface ways | kept | surface-ways | = | = |
| 5295-5302 | no walks on tracks | kept | no-walks-on-tracks | = | none |
| 5305-5337 | where the ride starts | start | start | = | = |
| 5349-5357 | buildings inside others | buildings | buildings-inside-others | = | = |
| 5363-5373 | public buildings | buildings | public-buildings | = | none |
| 5382-5436 | parts that float | buildings | floating-parts | = | = |
| 5443-5445 | arcades | buildings | arcades | = | none |
| 5458-5556 | deck zones | kept, fineGround, shipped | deck-zones | = | = |
| 5561-5623 | levels one over the other; bike ramps; holes in the river | kept, areas (holes), ground | multilevel | = | none |
| 5632-5661 | walls of trenches | kept, quay walls | trench-walls | = | = |
| 5664-5666 | buildings under decks | buildings | buildings-under-decks | = | none |
| 5700-5744 | paths through buildings; quay walls; the package | kept, quayWalls, pkg, boats | package | note 7 | note 7 |
| 5753-5822 | walls, park railings | walls | step walls: walls, park-railings (P) | note 8 | note 8 |
| 5830-5850 | gardens | garden, gardenRows, gardenClears | step plants: gardens | note 8 | none |
| 5854-5886 | outlines of bridges, lids | bridges | bridge-outlines | = | = |
| 5892-5911 | buildings on bridges go; footways to the deck | buildings, kept (heights) | bridges-cleared | = | none |
| 5917-6001 | trees; the seed is the number of streets | trees, plantings | step plants: trees | note 9 | note 9 |
| 6002-6005 | bike ramps where there is no band | kept | last-edits | none | note 9 |
| 6009-6033 | quay walls open where a road crosses | quayWalls | step walls: quay-openings | note 8 | note 8 |
| 6054-6083 | mistakes of the survey | fineGround, quayDetail, shipped | last-edits | note 10 | none |
| 6084 | tiles | files | step tiles | = | = |
| 6085 | ride graphs | files | step ride-graphs | = | = |
| 6089 | the far city | files | step far-city | = | = |

## What was wrong

**Short underpasses and false links** stood at the end of the pass `tunnels`, so before the lids and the sunk mouths. A road tunnel under 60 m was a street already when `lids-over-underpasses` and `sunk-tunnel-mouths` looked for it: no lid over it, no trench, no ramps down to it, no pieces of deck over it. With the pieces the number of streets changed, and with it the seed of the trees. In S there are no lids; the sunk mouths stood after the two rules there as well. Both are passes of their own now, after `sunk-tunnel-mouths`. Their entries in the table say `after`, and an order that breaks it is an error before anything runs (`checkOrder`).

In the river's band the mistake does not show: `lids-over-underpasses` makes tunnels again of the roads that the survey has under ground. So `cite-mini` was equal all the time, and so are the areas at the Pont National (with the Quai de Bercy under the Avenue des Terroirs de France) and the Pont de Neuilly. `maillot-mini` has the short tunnels of the ring road away from the river: 255 tiles and the index were different before the change, none after it. It has a recipe now, as a test.

The whole of `paris-centre`, 29 December 2026: of 12,783 files, `5_-26.json` differs, by the height of one building (550934869: none in the old bake, 24 m in the new), and with it the size of that tile in the index and the far city. The whole of `san-francisco`, the same day: of 9,215 files only `index.json` (`bake`, `baked`) and `farmass.bin` differ; the old tool wrote the latter in random order, and with one worker it is equal.

## Notes

1. The records were read a few lines earlier or later than here. They depend on the place only and change nothing else.
2. Reads a list handed over at the end (`HANDED` in parts.ts). Nobody changes `nodes`, or `areaWays` after pass `areas`: the old code has no other assignment, `push` or `sort` of them.
3. Measured before anything of OSM is read, not after the buildings. It needs the box of the place only; the sports grounds, buildings and rails before it in the old code do not touch the ground.
4. The ground model has the funiculars' own heights for a moment. `funiculars-straight` reads points and ground, and writes all heights anew.
5. A look-up made of the region's list. It is read first in `bridges`.
6. The steps get the streets as they were after `laid-walks` (`laid-streets.json`). The plates (4929) saw them so. The furniture is measured against the streets only once, at 5185, after `park-roads`; so the step furniture runs `park-roads` on them itself. The one thing the two do not have is heights, which neither reads. `named` is sorted in place at 4932 and read by nobody after. The areas are the finished ones: after 5134 only holes in water change, and the mask of the parks asks for the rings of parks, woods and lawns.
7. The old code sends the quay walls through `withStepWalls`. It is off unless `SW=1` is set (tools/step-walls.ts), and gives the same list back; it was left out.
8. These see the finished city. After 5822 and 5850, the old bake changed: heights of some footways (5910), buildings (5896), the ramps (none after the gardens in P), the ground (6054). Walls, railings and gardens read none of those: they use points, widths, kinds and areas. The quay openings (6009) ran after the last change to the streets in the old code too.
9. The trees see the streets with the bike ramps, on a map that has ramps and no band: the ramps were laid after them (6002). No map is one: S has no list of ramps, and P has the band. Named in SPLIT.md. Everything else that plantCity takes (areas, buildings, garden, trees) is final before 5917.
10. In the old order. The leaves run after it, and none reads the fine ground but the step tiles, as before.
