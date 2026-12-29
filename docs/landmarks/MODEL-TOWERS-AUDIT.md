# Tour Horizons and Hôtel Méridien Étoile (audit gap, 2026-12-07, claude-sonnet-5-5)

Builders `tourHorizons`, `hotelMeridienEtoile` in src/render/landmarks/paris/audit/towers.ts; entries in public/landmarks/paris/audit.json.
Neither existed (grep of names and OSM ids). Both lie inside paris-centre's detail box (Horizons x -7195, z -3640; Méridien x -3404, z 2117).
The Hyatt Régence Étoile is the separate `hyattEtoile`; the Méridien is OSM relation 1260941 (way/relation ids from the local pbf).

- Horizons (OSM way/83653081, 88.35 m): lidar MNS (tools/ign-mns.ts) shows a ~36x55 m rotated rectangle to 88 m inside a ~27 m U-shaped base. Plan traced in HORIZONS.TOWER. Colours (red/orange stacked bands) are from the brief, no photo checked.
- Méridien: OSM outline plus courtyard ring; MNS gives a 26 m curved wing and a ~125x14 m west slab to 33 m (11 levels). Skin (pale precast, dark ribbon windows) is a guess.
Tunables: HORIZONS / MERIDIEN constants at the top of each block.
