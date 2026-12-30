# Plants and parks

Collected from old docs on 30 December 2026, not checked in the game: many items, above all those marked "[status unknown]", are probably done. Look before you start on one.
The source stands after each; its line numbers are those of the archived file.

## Plants, parks and beaches

- Lay the big parks out by hand: Golden Gate Park, Presidio Main Post, Alamo Square, Lafayette, Alta Plaza, Washington Square, Union Square, Yerba Buena, Salesforce; then a ten-park round and the small slope parks (Huntington, Ina Coolbrith, Michelangelo, Jack Early, Vallejo steps). [status unknown] (source: docs/archive/root/SF_PLAN.md, §10)
- One shared playground kit. [status unknown] (source: docs/archive/root/SF_PLAN.md, §10)
- Forest that reads as forest: species by zone, height and slope (eucalyptus, Monterey cypress and pine; the Presidio has its own mix), denser inside than at the edge, understorey, distant trees that also look right from above. Per-region palettes, not San Francisco lists in code. [status unknown] (source: docs/archive/PARKS.md, lines 93-170; docs/archive/root/BUGS.md line 7148)
- Forest floor and trails should be dirt and litter, not mown lawn; read natural=sand, beach, bare_earth, grassland and heath from OSM. [status unknown] (source: docs/archive/PARKS.md A1-A3; docs/archive/root/BUGS.md #219, line 7448)
- Beaches in bands: rock, dry sand, wet sand, water; Ocean, Baker and China Beach with a dune-grass edge. [status unknown] (source: docs/archive/STATUS.md #200; docs/archive/PARKS.md A2)
- Golden Gate Park square by square, in the order a rider meets them, using street photos for looks and OSM only for positions; widths, surface and kerbs per road in a checked table. [status unknown] (source: docs/archive/GGP-GRID.md, line 55)
- Golden Gate Park faults: JFK Drive has city lane markings, trails too wide, lawn one bright colour, no Polo Field track or grandstand. [status unknown] (source: docs/archive/root/BUGS.md, #201 and line 7148)
- Stadiums and tracks invisible to the pipeline: Kezar way/30675203, Polo Field way/476267889, City College way/1457105303, Negoesco, Boxer, West Sunset, Galileo way/32839512; include leisure=stadium, pitch and track. [status unknown] (source: docs/archive/root/PLAN.md, item V, line 1981)
- 1,421 sports pitches are flat polygons; pitches should use their real surface (clay, sand) and have players. [status unknown] (source: docs/archive/STATUS.md #214; docs/archive/PANORAMAX-COMPARISON.md A10; docs/archive/PARIS_MINOR_BUGS.md intro)
- Trees grow inside buildings; choose the species by the room it has. [status unknown] (source: docs/archive/root/BUGS.md, #93, line 1632)
- Salesforce Park's gardens by hand (palm, redwood, wetland, prairie, California, amphitheatre); its outline should be 435 x 92 m at 51 degrees, which may also clear the walls below and the neighbours it cuts. [status unknown] (source: docs/archive/root/PLAN.md item X, line 1961; docs/archive/NEXT.md job 3; docs/archive/root/BUGS.md #66, #67)
- Raised walkways that make no sense in Golden Gate Park, over creeks that are not drawn. [status unknown] (source: docs/archive/root/BUGS.md, #189)
- Japanese Tea Garden: which pines stand where, the bonsai by the tea house, wisteria on the tea house and Long Bridge, two bronze cranes, stone pagodas. [status unknown] (source: docs/archive/TEA-GARDEN.md, line 245)
- Mount Sutro's eucalyptus forest; Lombard Street's flower beds; Stow Lake's boats. [status unknown] (source: docs/archive/IMPROVEMENTS-2026-10-03.md, line 326)
- Meadows in the big Paris parks need a flag from the bake (landuse=meadow, natural=grassland or whole-park area); tall-grass tufts were sparse and Marin's hills too yellow. [status unknown] (source: docs/archive/GRASS-PLAN.md, line 100)
- Paris boulevard trees: plane rows missing or drawn as round lollipops; use OSM tree rows and the city's street-tree data, with higher, broader, thinner crowns. [status unknown] (source: docs/archive/PANORAMAX-COMPARISON.md, row 9)
- Canopy too thin in parks and block interiors; leaves should be darker, lawns duller and less lime. [status unknown] (source: docs/archive/PANORAMAX-COMPARISON.md, A3, A4)
- Paris squares, malls and paths are sand or paving, not lawn; block courtyards are grey paving with a few trees. [status unknown] (source: docs/archive/PANORAMAX-COMPARISON.md, row 2 and A6)
- Cemeteries are open lawn: they need a dense field of tombs, walls and trees (Montparnasse; also the war cemetery at 48.892454, 2.229128). [status unknown] (source: docs/archive/PANORAMAX-COMPARISON.md A10; docs/archive/PARIS_MINOR_BUGS.md 20)
- Auteuil hippodrome: a wide grass track with two rugby fields inside, drawn as grass and trees (48.849863, 2.255302). [status unknown] (source: docs/archive/PARIS_MINOR_BUGS.md, 21)
- The Carrousel garden shows dirt where there is a long continuous hedge (48.861462, 2.334068). [status unknown] (source: docs/archive/PARIS_MINOR_BUGS.md, 4)
- Paris box hedges need a proper look. [status unknown] (source: docs/archive/root/PARIS_PARITY.md, §5)
- Herds at Meudon and the San Francisco Zoo are out of the rider's reach; dogs only appear near walkers within 70 m. [status unknown] (source: docs/archive/LIFE-CENSUS.md, line 38)
- The Jardin des Plantes (owner): "we have the conservatory, but no gardens (but paths between the gardens)": OSM has the École de botanique, the Roseraie, the Jardin Alpin, the iris garden as areas, and they are drawn as lawn. The zoo's buildings are all in the package but dressed as Haussmann; the Grande Rotonde's roof is a hole. For wave 5. (source: docs/archive/root/PARIS_BUGS.md, #68, line 277)
- [P2] garden hedges around 48.863552, 2.252926 are ugly -- probably most garden hedges (source: docs/archive/root/PARIS_BUGS.md, #141, line 459)
- [P2] random patches of grass on huge versailles plaza / terrace (source: docs/archive/root/PARIS_BUGS.md, #154, line 479)
- [P3] park buildings at 48.845742, 2.360858 look unrealistc (source: docs/archive/root/PARIS_BUGS.md, #158, line 487)
- [P2] super dumb looking giant square hedges at 48.841137, 2.336603, they're not nearly that square and boxy (source: docs/archive/root/PARIS_BUGS.md, #159, line 490)
- [P2] the park area at 48.842151, 2.442686 is really ugly, no gardens geenric buildings (source: docs/archive/root/PARIS_BUGS.md, #206, line 578)
- [P2] we should improve the tuileries plots at 48.863972, 2.325790 (source: docs/archive/root/PARIS_BUGS.md, #222, line 611)
- [P3] tree near 48.860215, 2.295144 has a floating portion and missing chunk (source: docs/archive/root/PARIS_BUGS.md, #309, line 763)
