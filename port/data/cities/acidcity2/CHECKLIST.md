# AcidCity2: only the hard cases

600 x 600 m (9 to 16 tiles) at lat 45, lon -30; it never moves. One loop, Case Street, passes everything; the wishes are in [acidcity1/WISHLIST.md](../acidcity1/WISHLIST.md). **State, 30 December 2026: baked (acidcity2-6-29daf18f), every case photographed, not ridden.**

    python3 tools/acid/make2.py                                                                  # writes and PINS (shared sources: not while another session pins)
    python3 bakery/tools/downloads.py fetch acidcity2 --local --cache tools/cache/acidcity2     # no network; always after make2.py
    time python3 bakery/bake acidcity2
    python3 tools/acid/cases.py OUT.jpg [3 5 ...] [--look=paris]                                 # all 31 views, or some; says what must be seen
    python3 tools/acid/cases.py --start                                                          # the command to ride there
    python3 tools/acid/cases.py --load                                                           # load time
    python3 tools/acid/unpin.py --city=acidcity2                                                 # dry run: what of it is pinned

One case changed: `make2.py --vary=1` (the house of case 10 is a metre higher), then the fetch and `time bake`. Go back with a plain `make2.py`. `make2.py --lists` when only places, looks or cameras changed: no fetch.

## Times (fill in at the first bake, and each round after)

| Date | full bake | one case changed: make2 + fetch / bake | load | remarks |
|---|---|---|---|---|
| 30 Dec 2026 | 78 s (`bake --fresh`, 32 of 32 steps; ad-plan 36 s, foot-low about 21 s) | 37 s / 4 s (23 steps); back again 1 s | 17.9 s the first time after a bake, 1.6 s the second | make2.py 33-43 s |

make2.py itself takes 37 s (30 December), most of it make.py describing acidcity1 on import and the ground's tiles.

## Cases
Places, cameras and what must be seen: `cases.json`, made from `CASES` in `tools/acid/make2.py`. Seen on 30 December in pictures of 240-320 px, so small faults may be missed. Heights: metres over the street.

| Case | Verdict | What was seen |
|---|---|---|
| 1 | shows it | Walls beside both paths, both paved over their full width. Ground falls 5.2 m within 8 m (outside), 3.3 m into the hollow; on the plain bank 5.4 m within 8 m. **Fault**: pale shards of paving on the floor of the hollow (-140,178) |
| 2 | not built right | The bake's ground makes the 13 m a slope some 12 m wide: grass and rock, no wall, in both looks |
| 3 | shows it | Both mouths open, tube lit; camera of 3-inside is too near the ceiling |
| 4 | **fault** | Both houses stand on the floor of the pit, 8.9 m under the street (54188996 at (-85,228), Pit House (-85,262)): the bake takes the lowest ground under them |
| 5 | shows it | Two open tubes, one pier |
| 6 | shows it | Underside whole; seen at 240 px only |
| 7 | shows it, **fault beside it** | Decks at 6.50 and 7.30 in the ride graph, 0.80 apart, joined at both ends. **Fault**: Case Street before the deck climbs from (275,-140) to 5.5 m at (215,-140), where the deck begins at 0: a step of 5.5 m. As acidcity1's (1011,113), `bridges.ts`; not at the west end (-95,-140). Kept on purpose |
| 8 | unseen | Road and kerb in order, but no car or walker on the deck in the picture; flicker not tried |
| 9 | **fault** | Shops under the raised strip, but no piers or arches: the front hangs free at (-37,149). The data has what `arcades.hpp` asks for; cause not found. Nakamise's roof (15,180) is not drawn |
| 10 | **fault** | No shop front on the west wall of the bakery (-190,53); its floor is at 7.0, the pavement there at 7.7 to 8.6 |
| 11 | shows it | |
| 12 | shows it | Yard open, people at its edge; the scooters were not made out |
| 13 | shows it | One hall, not buried; pale shards of paving along its south side (-115,-108) |
| 14 | shows it | Still water; a rim was not made out |
| 15 | shows it | Three boats afloat |
| 16 | **fault** | Neither roof is drawn: bus station (-5,221), petrol station (38,221). Both are in the tiles |
| 17 | shows it | Start on Case Street, edge 23 |

An orange house with a beam over it is the delivery's stop (`beacon_port.h`), another one in each run: no fault.

Where data alone does not say it all:

- **2** `banks` is one setting for a city: San Francisco's by default, Paris's limestone with `--look=paris`.
- **3, 4, 13** need models of Paris in San Francisco's list, so they are there only through `cases.py` and `cases.py --start`. In a plain run: no painted mouth, plain houses at 4 and 13.
- **1** No wall in the map: ground heights and footways only; the game puts walls at the steps. The fault it is there for: paving within 3 m behind a new wall was removed.
- **7** OSM has only whole layers; the 0.8 m between the decks come from `fixes/walkways.json`, a list made for footways. It works on a road for cars.
- **8** Which cars park on the deck and who walks there is the game's choice.
- **9** The arcade is mapped as the Rue de Rivoli is; acidcity1's own (Nakamise, a street under a roof) stands beside it, shorter. A roof with `layer=1` is left out by the bake (`building-outlines.ts`, `canopy`).
- **12** The stand is `amenity=motorcycle_parking`: a row of scooters. No other scooter stand found.
- **16** Posts under a roof cannot be asked for. acidcity1's bus station roof was baked and not drawn (30 December).
- **17** The bake takes the street nearest the centre; a city cannot name one. Case Street is mapped in eight pieces there.

Not places, to be done on this city: the same ride twice with one seed; each tunnel ridden both ways; the menu from here to San Francisco and back (own lamps and metro entrances).

## Traps
- **Its zone is a file of its own, `data/zones/acidcity2.json`.** The bake reads zones by the names of region and map alone (`bakery/steps/city/step.json`), so the strip in `acidcity1.json` does not reach this map. No other map reads the new file.
- Between make2.py and the fetch the shared sources have nothing of this city.
- `make2.py` imports `make.py` for its classes and its map format. A fault there stops both; a changed number there does not change this city.
- The ridge is acidcity1's at Broadway, lowered so that the streets before the mouths are level. Acid Tunnel is 150 m long here, not 313.
- **The bake blurs its ground** (posts of 4 m, `bareEarthF`), so no step can be steep: 1 m came out 16 m wide. `sharpened()` in make2.py exaggerates the tiles against it (`SHARP` rounds): now 8 to 12 m. More than 8 rounds make spikes. What must keep its height has to be about 8 m wide.
- The bake's step `courts` stops at a map without boules, table tennis, skate park or baseball (an empty line of osmium): hence the boules court at (235,50).
- The fetch does not take new hand-written files into the store and stops at them: make2.py puts them there.

## Fixed since (commit 9e3b5584, untried here)
- `courts` empty-osmium-line crash and `downloads.py fetch` skipping new hand-written files are fixed: the boules court at (235,50) and make2.py's own store step can be removed once a bake confirms.
