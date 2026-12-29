# Landmarks the TypeScript game has and the C++ game does not

Written by `port/tools/landmarks-left.py`: run it again, do not edit. It asks both games, so a landmark leaves the list when it is built.

4152 builders in TypeScript, 3884 of them placed by the manifests; 0 placed ones have no C++ builder.

## paris-centre: placed

None.

Far stand-ins on the skyline that draw nothing: Tour Montparnasse (`montparnasse`), Sacré-Cœur (`sacreCoeur`), Panthéon (`pantheon`), Notre-Dame (`notreDame`), Tribunal de Paris (`tribunal`).

Statues placed in the main checkout with nothing within 15 m here (models, no code; a fountain among them may be drawn by its builder): Bassin de l'Encelade 48.80820,2.11258; Fontaine de la rue de l'Ermitage 48.81632,2.12174; Fontaine de Neptune 48.84855,2.32203; Fontaine des Mers 48.86496,2.32075; Fontaine des Mers 48.86570,2.32110; François Coppée 48.85164,2.31422; Geoffroy Saint-Hilaire 48.84221,2.35669; Georges Cuvier 48.84217,2.35671; Jeanne d'Arc 48.89150,2.36002; L'enfance de Bacchus 48.86556,2.29616; Le Festin des Lions 48.84366,2.35543; Mercure et la Musique 48.86705,2.35375; Monument aux fusillés de la cascade du bois de Boulogne 48.86170,2.24470; Nantes 48.86511,2.31956; Raoul Follereau 48.87634,2.36400.

## san-francisco: placed

| priority | name | builder | file (src/render/landmarks) | lines | place | why |
|---|---|---|---|---|---|---|
| middle | Ripley's sign | `models/signs/ripleys.glb` | model file |  | 37.80817, -122.41553 | 62 m from a tour stop |

Far stand-ins on the skyline that draw nothing: none.

Statues placed in the main checkout with nothing within 15 m here (models, no code; a fountain among them may be drawn by its builder): none.

## Not placed anywhere (experiments, demo pieces, builders something better replaced)

- ../buildings.ts: kit_arc_stair
- paris/bugs/vendome.ts: vendomeFronts
- paris/extras.ts: bnfEsplanade
- paris/montparnasse.ts: montparnasse
- paris/montsud/montsud-buildings.ts: montsudPasteurCurve
- paris/notre-dame.ts: notreDame
- paris/pantheon.ts: pantheon
- paris/sacre-coeur.ts: sacreCoeur
- paris/synagogue-abravanel.ts: synagogueAbravanel
- sf/lyon-steps.ts: lyonStreetSteps (drawn as a stairway, geo/landmarks/sf_lyon_steps.hpp)
- sf/recipes.ts: e9_AlvinzaHayward_400Montgomery
- paris/defense3/small1.ts: d3s1W573378903, d3s1W68850953
- sf/districts/churches-1.ts: kit_church_ssp, kit_church_stmarys
- kit.ts: kit_beam, kit_column, kit_courtFacade, kit_dome
- sf/far-clusters.ts: berkeleyDowntown, burlingameShore, emeryvilleTowers, oaklandDowntown, portOfOaklandCranes (drawn by geo/far_clusters.hpp)
- parts.ts: kit_arc_esplanade, kit_deckCut_rooflight, kit_folsom_stair, kit_friezes, kit_notch, kit_notch_edge
- facade.ts: e13_federalReserveBank_32612362, e13_parkTowerTransbay_611390934, e14_mixedUseTower_1249412094, e14_residentialTower_320721969, kit_church_before_ssp, kit_church_before_stmarys and 12 more
- tower.ts: e13_federalBuilding_32863953, e13_hiltonFinancialDistrict_260922316, e13_usAppraisersBuilding_32965865, e5_pacificExchange_301_Pine, e6_pacificExchange_301_Pine, e7_leidesdorffPlace_340Pine and 41 more
- sf/experiments/kit-demo.ts: kit_arcade, kit_arcade_naive, kit_arcade_piers, kit_archedPane, kit_bladeSign, kit_bulbText and 47 more
