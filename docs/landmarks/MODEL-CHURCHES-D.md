# Churches D (coverage audit): Sainte-Jeanne-d'Arc, Notre-Dame d'Auteuil, Sainte-Odile, Notre-Dame-de-Compassion

Builders in src/render/landmarks/paris/audit/churches-d.ts; entries in public/landmarks/paris/audit.json (the generic
parisCivic:eglise objects for ways 112358505, 85615121, 84324632, 48433146 were removed from civic.json). madeBy claude-sonnet-5-5.

| church | builder | measured (lidar MNS, 2 m grid in the church's frame) | guessed |
|---|---|---|---|
| Basilique Sainte-Jeanne-d'Arc | basiliqueSainteJeanneDArc | nave 15.8 m flat; crossing mass 21.8 m with an octagonal crown to 28.6 m; front 16.8 m flanks / 19.6 m centre; plan from OSM | stone colour, lancet and slit-window counts, portal size |
| Notre-Dame d'Auteuil | notreDameDAuteuil | nave ridge ~25 m, eaves ~20, aisles 12.6-15.8, transept in the middle, tower ~8.5 m square at the front | spire outline (thin: invisible to lidar; 56 m from the brief), belfry details |
| Sainte-Odile | saintOdile | walls ~16.5 m, three domes (drum 20.6, crown ~26) at u 2/17.5/33, low choir, tower base (43.6, -6) r~4.9, top >45 m | tower taper, slit positions, relief tympanum, window blades |
| Chapelle Notre-Dame-de-Compassion | chapelleNotreDameDeCompassion | OSM Greek-cross plan, heights 7.5-10.5 m | front arm direction (civic.json front -139), arm lengths |

Refs: docs/landmarks/refs/churches-d/ (photo contact sheets from Commons categories, lidar band maps). Method: tools/ign-mns.ts,
a rotated-grid reader to find each church's own (u, v) frame, churchKit from catholic/common.ts, as audit/churches-c.ts.
All four stand inside the paris-centre detail box.
