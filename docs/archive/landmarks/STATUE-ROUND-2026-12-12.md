# Statue round, 2026-12-12: five packages for monument agents

Owner: "create as many of the remaining models as possible, Modly for sculpted forms and procedural for simpler or bigger
forms". The sources are PARIS-STATUES.md section H and the generic rows in PROCEDURAL-STATUES.md. Each agent follows
MINOR-MONUMENT-BRIEF.md (steps 0–5) for every work in its package, one work at a time, and adds one Status line per work to
PARIS_MINOR_MONUMENTS.md.

Routes (owner's era rule): a modern or abstract work is a **builder** (TS primitives, tunable constants), even a
stylised figure. An old or hand-sculpted figure is **guided** Modly on a procedural plinth. Thin rods and plates are always
a builder: img2glb fails on them.

Generic figure: the game draws a generic figure on a plinth at every OSM statue point (render/paris/street.ts). A
statue GLB clears it within 6 m (game.ts `noFigureNear`). Check in your city shot that no generic figure is left
standing inside or beside your model; if one is, find how landmark entries clear figures (grep noFigureNear) and use that.

ml1: from 2026-12-12 20:13 a long img2glb batch runs item by item under the same gpu.lock (owner shows as `batch:<id>`),
so a guided run waits a few minutes for its turn. Run guided with run_in_background.

## P1: Parc de la Villette and the north-east (builders)
- La Bicyclette ensevelie (Oldenburg & van Bruggen 1990): saddle, pedal, handlebar and bell, wheel arc. Nodes n2353461268, n2353461269, n2353476034, n2353476941 (48.8933, 2.3918). Painted blue, red and white; the wheel arc is about 13 m long.
- Les Fourmis (Peter Kogler): n8200131077, 48.8894, 2.3963. Check what it is with photos first.
- La Forêt de Candélabres (Inges Idee): n8096262772, 48.8894, 2.3950.
- Le Balcon rouge (Inges Idee): n13759586227, 48.8840, 2.3741.
- Twisted Lamppost Star (Mark Handforth 2006): n8200131075, 48.8645, 2.4087.

## P2: abstract and modern works in the centre (builders)
- Horizontal (Calder 1974), Centre Pompidou piazza: way/203827172, 48.8604, 2.3517.
- Les Cinq Ailes (Calder): n6349478305, 48.8472, 2.3589.
- L'Oiseau lunaire (Miró): way/80236949, 48.8419, 2.3056.
- Figure couchée (Henry Moore), Tuileries: way/92316097, 48.8638, 2.3236.
- L'Arbre des voyelles (Penone), Tuileries: way/96156151, 48.8629, 2.3261. A fallen bronze tree.
- Idee di pietra (Penone): n11102224211, 48.8630, 2.3422.
- Vent des batailles (Albert Féraud): n12025332853, 48.8765, 2.2815.
- Harmonie (Volti): n1202451049, 48.8655, 2.3566.

## P3: Tuileries and Left Bank figures, modern but figurative (builder, or guided if the forms beat primitives)
- Le Bel Costumé (Dubuffet), two nodes: n2165181090 (48.8656, 2.3236) and n5341890380 (48.8643, 2.3261). Check whether both are real.
- L'Échiquier, grand (Germaine Richier): n13607744842 / way/69289032, 48.8634, 2.3265.
- La Grande Musicienne (Henri Laurens): n5342394895, 48.8639, 2.3248.
- Zadkine: Le Poète n3099199079 (Luxembourg); Le Prométhée n5710574856; Lavoisier n6766093127; La Naissance des formes way/169987897; Le Retour du fils prodigue n8930105478.
- Le Centaure (César), Croix-Rouge: n866466828, 48.8519, 2.3296. A large bronze, important.
- Vénus des Arts (Arman), Pont des Arts end: n4546850480.

## P4: memorials and monuments with figures (procedural base, guided figures)
- Statue du général Leclerc, Porte d'Orléans: way/162670438, 48.8211, 2.3248. Figure on a tall pedestal. Check for a roundabout stand-in there.
- Monument aux morts pour la France en opérations extérieures (Stéphane Vigny 2019), Parc André-Citroën: way/672001632, 48.8384, 2.2768. Six bronze soldiers carrying a coffin.
- Monument à Lamarck (Léon Fagel 1909), Jardin des Plantes by place Valhubert: way/83976069, 48.8440, 2.3635.
- Le Grand Assistant (Max Ernst 1967): n11177101369, 48.8615, 2.3526.
- Monument Maréchal Leclerc, Boulogne: n3574923487, 48.8296, 2.2291. Check what it is first.

## P5: repeats, columns and street pieces
- Les Enfants du monde (Rachid Khimoune), Passerelle Simone-de-Beauvoir: 14 bronze children on nodes n9238331708…n9238354927 (all tagged name="Les enfants du monde", around 48.8360, 2.3797). Make two or three guided models, then repeat them with varied bearings. Photo folders are in ../assetkit/statues_to_model/paris/les-enfants-du-monde*/. The figures stand on the bridge deck: take their height from the deck (bridge-structures / ride graph), not from the ground.
- Obélisque d'Aguesseau, place d'Auteuil: n4681878945, 48.8474, 2.2686.
- Colonne Daubenton, Jardin des Plantes: n1125740344, 48.8432, 2.3563. (The Daubenton statue's photo folder is in the ml1 batch run; this is the column.)
- Boris Lejeune's Les Champs, Les Vignes, La Rivière, La Mer on the 17e boulevards: Wikidata Q23608140/Q23608168/Q23608158/Q23608150, about 48.879–48.884, 2.287–2.296. The positions are coarse: find them on Panoramax or by OSM search first.
- Physichromie double face (Cruz-Diez): Q23593649, about 48.8718, 2.2867. A coarse position; verify it.
