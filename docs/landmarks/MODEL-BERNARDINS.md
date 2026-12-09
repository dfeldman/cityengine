# Collège des Bernardins (5e), audit/bernardins.ts

- OSM way/26584053 (unclaimed before; "Résidence des Bernardins" in civic.json is way/55894038, a different building, left alone).
- Builder `collegeDesBernardins`, manifest entry in public/landmarks/paris/audit.json.
- Frame: E/N of the OSM box centre (48.848829, 2.352035); nave axis 32.7° east of north, +v WNW toward the Piscine Pontoise court (rue de Poissy is on the −v side).
- Lidar (tools/ign-mns.ts, radius 50, read in the nave frame): nave walls ~12 m, ridge 21.5 m at v≈+1, nave u −43.8…28.3,
  width 17.2 m; north block u 28.3…45, ridge ~19 m, eaves ~13 m; stair tower u −13.7…−0.5 on the west court side ~15–18 m.
- IGN ortho: reddish-brown tile roof with a row of small dormers each side (refs/bernardins/lidar-bands-ortho.jpg).
- Photos: Commons category (mostly the vaulted interior), the 19th-c. survey plate (gable with rose), Panoramax on rue de
  Poissy (pale limestone, buttresses, railing) — refs/bernardins/photos-panoramax.jpg.
- Guessed: window/dormer counts (one pointed window and two small rectangular windows per bay, a dormer every 2 bays),
  the north block's and stair tower's openings, the south-gable composition.
- Note for other agents: the session scratchpad is shared; ign-mns caches by file name, so use a per-landmark --out dir.
