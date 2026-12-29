# Square du Vert-Galant, Place Dauphine, BnF esplanade (audit 2026-12-07, claude-sonnet-5-5)

- Check first: only `terrePlein` (bugs/terre-plein.ts, the Henri IV platform) existed at the Vert-Galant; the park itself (OSM way/53570787, 560..643 E, -373..-316 N in the city frame) had nothing. `bnfEsplanade` (extras.ts) was in the 13e (lat 48.83362; the audit's 48.883 was a misreading), but axis-guessed (glass opening 0.72 x 0.42 of the deck, OSM garden is 178 x 50 m) and had no trees.
- `squareVertGalant`, `bnfEsplanadeDeck` in src/render/landmarks/paris/audit/landscape.ts, entries at the end of public/landmarks/paris/audit.json. The old extras.json bnfEsplanade entry was removed (extras.ts function left in place, unused).
- Both place fixed details by world coordinates through fit.toLocal. Tunable constants at the top of the file.
- Refs: docs/landmarks/refs/landscape-vg-bnf/.
- Guessed: tree count/heights, bench count, the BnF opening margin, deck level (taken from the lidar ground).
