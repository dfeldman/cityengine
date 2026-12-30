# The 50 landmarks for the first native release (goal set 2026-12-13)

Rule: line-by-line port like the 5 done ones (`// file.ts:N` tags, same names), golden in golden/landmarks.ts at eps 0,
case in tests/landmarks_test.cpp, dispatch in godot/src/landmarks_port.cpp. Port shared deps (parts.ts rest, tower.ts,
church.ts, palaces/common.ts, monuments/gothic.ts, signage stubs) once, as needed. Mark status here: V = golden-checked, U = ported, - = todo.

Order: mini-map sights first (cite-mini, louvre-mini, bir-hakeim-mini), then icons.

| # | builder | source | St |
|---|---|---|---|
| 1 | colonneVendome | paris/colonne-vendome | V |
| 2 | tourSaintJacques | paris/tour-saint-jacques | V |
| 3 | flamelHouse | paris/flamel-house | V |
| 4 | coitTower | sf/coit-tower | V |
| 5 | goldenHydrant | sf (sights) | V |
| 6 | louvrePyramid | paris/louvre-pyramid.ts (72) | V |
| 7 | colonneDeJuillet | paris/colonne-de-juillet.ts (54) | V |
| 8 | institutDome | paris/institut-dome.ts (73) | V |
| 9 | salesforceTower | sf/salesforce-tower.ts (84) | V |
| 10 | transamericaPyramid | sf/transamerica.ts (91) | V |
| 11 | pompidou | paris/pompidou.ts (113) | V |
| 12 | hotelDeVille | paris/hotel-de-ville.ts (130) | V |
| 13 | madeleine | paris/temple-front.ts (142) | V |
| 14 | ferryBuilding | sf/ferry-building.ts (151) | V |
| 15 | eiffelTowerFull | paris/eiffel-tower-full.ts (161) | V |
| 16 | sutroTowerNear | sf/sutro-tower.ts (166) | V |
| 17 | sainteChapelle | paris/sainte-chapelle.ts (172) | V |
| - | parisCivic | paris/kit/recipes.ts + civic.ts + hotel.ts (+ facade, church, tower; 2526 civic.json entries) | V |
| 18 | institutWings | paris/palaces/institut-wings.ts (169) | V |
| 19 | grandeArche | paris/defense-famous/grandeArche.ts | V |
| 20 | saintSulpice | paris/monuments/saint-sulpice.ts (152) | V |
| 21 | conciergerie | paris/conciergerie.ts (211) | V |
| 22 | bourseCommerce | paris/museums/bourse-commerce.ts (188) | V |
| 23 | luxembourgPalace | paris/palaces/luxembourg.ts (192) | V |
| 24 | pantheonFull | paris/monuments/pantheon.ts (202) | V |
| 25 | petitPalais | paris/petit-palais.ts (214) | V |
| 26 | carrouselArch | paris/monuments/gates.ts (215) | V |
| 27 | grandPalais | paris/grand-palais.ts (217) | V |
| 28 | invalidesDome | paris/invalides-dome.ts (229) | V |
| 29 | museeOrsay | paris/musee-orsay.ts (239) | V |
| 30 | invalides | paris/palaces/invalides.ts (264) | V |
| 31 | legionOfHonor | sf/legion.ts (265) | V |
| 32 | cityHall | sf/city-hall.ts (279) | V |
| 33 | moulinRouge | paris/palaces/moulin-rouge.ts (287) | V |
| 34 | conservatoryGlasshouse | sf/ggp-buildings.ts | V |
| 35 | deYoungMuseum | sf/de-young.ts (293) | V |
| 36 | goldenGateBridgeNear | sf/golden-gate.ts (314) | V |
| 37 | sacreCoeurFull | paris/monuments/sacre-coeur.ts (322) | V |
| 38 | palaceOfFineArts_3301_lyon | sf/palace-of-fine-arts.ts (326) | V |
| 39 | operaBastille | paris/museums/opera-bastille.ts (336) | V |
| 40 | columbusTower_916_kearny | sf/columbus-tower.ts (371) | V |
| 41 | bayBridgeNear | sf/bay-bridge.ts (379) | V |
| 42 | notreDameFull | paris/notre-dame-full.ts (391) | V |
| 43 | saintEustache | paris/monuments/saint-eustache.ts (409) | V |
| 44 | palaisGarnier | paris/palais-garnier.ts (440) | V |
| 45 | galeriesLafayette | paris/batch3/grands.ts (441) | V |
| 46 | missionDoloresBasilica | sf/civic-center.ts | V |
| 47 | alcatrazCellhouse | sf/alcatraz.ts | V |
| 48 | palaisChaillot | paris/palais-chaillot.ts (179) | V |
| 49 | arcDeTriomphe | paris/arc-de-triomphe.ts (927) | V |
| 50 | louvrePalace | paris/louvre-palace.ts (1046) | V |
