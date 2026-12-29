# Churches E (coverage audit): Saint-Pierre de Montrouge, Saint-Germain-de-Charonne, Sainte-Anne de la Butte-aux-Cailles, Sainte-Marguerite

Builders in src/render/landmarks/paris/audit/churches-e.ts; entries in public/landmarks/paris/audit.json (the generic
parisCivic:eglise objects for ways 16929093, 70147142 + 868237761, 78470232, 115804138 were removed from civic.json). madeBy claude-sonnet-5-5.

| church | builder | measured (lidar MNS, 2 m grid read in the church's own frame) | guessed |
|---|---|---|---|
| Saint-Pierre de Montrouge | saintPierreDeMontrouge (axis -95.7) | nave ridge 23.6, eave 20, aisles ~11-14, crossing block 31-32, transept arms 23, tower 9.5 m square, spire apex ~56-58 | spire profile, belfry arches, window counts, apse |
| Saint-Germain-de-Charonne | saintGermainDeCharonne (axis -90) | OSM plan; roof heights relative to a sloping terrace; tower position from the orthophoto | all heights (+/- 2 m), tower plan, the east end |
| Sainte-Anne de la Butte-aux-Cailles | saintAnneButteAuxCailles (axis -62) | nave 29, aisles 16.5, chapels 11, transept 25-28, dome ~45, towers ~50 at +/-9 m, front plane | ornament, dome rib count, apse |
| Sainte-Marguerite | saintMarguerite (axis 202.4) | OSM plan incl. the presbytery; presbytery 19-22, clock tower ~30-33, church block 8-13 | nave/aisle split, window rhythm, wings' heights |

Refs: docs/landmarks/refs/churches-e/ (Commons contact sheets, orthophotos). Charonne lies at the east edge of paris-centre
(x 5283, inside the 8400 m radius). Photos: Commons geosearch (Montrouge exteriors are scarce; interiors were skipped).
