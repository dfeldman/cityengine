# Champs-Élysées fountains and Carré Marigny (audit gap, 2026-12-07)

Already modelled before this job (monuments/minor/, monuments.json): Fontaine du Cirque, des Ambassadeurs, de Diane, de la Grille du Coq (Hittorff). There is no separate "Fontaine de Vénus" in OSM or Wikidata; the Grille du Coq fountain is the fourth sister.

Built: src/render/landmarks/paris/audit/champs-fountains.ts, entries in public/landmarks/paris/audit.json.
- `rondPointFountain`: the six round basins of the Rond-Point (OSM ways 67027580/581/582/584/586/587; ring radius 4.4-4.9 m, wall 0.4 m, both measured). Stone wall and coping, water, central jet plus ring jets (guessed pattern; static geometry). No sculpture on them.
- `carreMarignyTimbres`: the stamp market as 2 rows x 9 trestle tables with parasols on gravel. Position, orientation and layout guessed; the OSM garden "Carré Marigny" is the whole 260 m block.
Tunables sit at the top of the builder.
