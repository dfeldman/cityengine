# Paris audit: the suburbs (arr = out)

Rendered area used: paris-centre DETAIL box (lat 48.820-48.898, lon 2.218-2.410, from `tools/cities.ts` centre+detail), plus
`PARIS_EXTRA_REGIONS` (Cité U, Bois de Vincennes, Château de Vincennes) and `VERSAILLES_REGIONS` (Domaine de Saint-Cloud, N10 towns, Versailles).
So: La Défense, Puteaux, Courbevoie (south), Neuilly, Levallois (south), Boulogne, Issy, Suresnes (east edge), Sèvres (east edge) render.
Ivry, Charenton, Gentilly, Montrouge, Meudon, Clichy, Saint-Ouen, Pantin, Montreuil, Bagnolet, Vincennes town do not (south of 48.820 or east of 2.410 or north of 48.898).
Custom entries exist in some unrendered places (Ivry, Mercuriales); marked NOT-RENDERED, not counted as gaps.
Sources: notables.tsv (arr=out), inventory.tsv, `PARIS_BRIDGES`, builder registries. La Défense is saturated (~1000 entries: every named tower, every Takis/Miro/Calder piece, canopies); only gaps listed.

## La Défense / Puteaux / Courbevoie

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| A | Grande Arche | way/19441489 | building | CUSTOM:grandeArche | OK | monuments registry; the hollow cube |
| A | CNIT | relation/3071527 | building | CUSTOM:cnitVault | OK | thin-shell vault |
| A | Les 4 Temps | way/396802664 | building | CUSTOM:quatreTemps (+drums, fronts) | OK | multi-piece mall |
| A | Tour First | way/82466977 | building | CUSTOM:tourFirst | OK | tallest, tapering |
| A | Tour Total Coupole | relation/3071549 | building | CUSTOM:tourCoupole | OK | cupola crown |
| A | Tour Trinity | way/758211633 | building | CUSTOM:trinity | OK | stepped, spiky |
| A | Tour Majunga / Hekla / Granite / Areva / CB21 / D2 / Saint-Gobain / Carpe Diem | many | building | CUSTOM (one each) | OK | all individual builders |
| A | Esplanade, Bassin Takis, Fontaine Agam | node/5139949022 / way/19464174 | landscape | CUSTOM:bassinTakis, fontaineAgam | OK | plaza fixtures exist |
| A | Takis, Miro, Calder Araignée rouge, Colosse, Dame Lune, Pouce | - | monument | CUSTOM (each) | OK | Défense open-air art set present |
| B | Cœur Défense | relation/3071676 | building | CUSTOM:coeurDefense | OK | |
| B | Allianz One, Neptune, Initiale, Légende, Pascal A/B, Séquoia, Voltaire, W, The Link, Franklin, Gambetta, Atlantique, Ariane, Dexia/CBX | many | building | CUSTOM each | OK | |
| B | Citadines, Pullman, Renaissance, Archipel, Damiers, Kupka, Collines de l'Arche | - | building | CUSTOM each | OK | residential/hotel slabs hand-built |
| B | Temple de l'Amour (Neuilly/Courbevoie) | way/98045280 | monument | CUSTOM:templeAmour | OK | |
| B | Plenitude/Paris La Défense Arena | relation/14479234 | building | CUSTOM:plenitudeArena | OK | |
| B | Tour EDF (PB6), Tour Opus 12, Tour Adria, "Les Sisters" | - | building | NONE (no OSM name match, no inventory hit) | CHECK | named towers not in inventory; may be under other names |
| B | Hôtel de ville de Puteaux / Courbevoie | - | building | KIT:parisCivic:mairie | KIT-OK | plain |
| C | Église Notre-Dame-de-Pitié (Puteaux) | way/68850662 | church | KIT:parisCivic:eglise | KIT-OK | 1930s church, modest |
| C | Préfecture des Hauts-de-Seine | relation/4187796 | building | NONE | NOT-RENDERED | Nanterre, north of box |

## Neuilly-sur-Seine

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| A | Pont de Neuilly | way/680443650 | bridge | CUSTOM (PARIS_BRIDGES iron 2-arch, steel) | OK | Perronet's bridge is gone; modern one styled |
| B | Folie Saint-James (Parc de la Folie Saint-James) | way/81233894 | building | NONE | NEEDS-CUSTOM | 1780s Bélanger folie, grotto and rotunda; rare in suburbs |
| B | Hôtel de ville de Neuilly | - | building | KIT:parisCivic:mairie | KIT-OK | |
| B | Temple de Neuilly / Synagogue de Neuilly / Église Saint-Jacques | way/81248340 etc. | church | CUSTOM (templeNeuilly, synagogueNeuilly, saintJacquesNeuilly) | OK | |
| B | Maison du Commandant Charcot | way/81234382 | building | NONE | KIT-OK | modest villa, heritage-listed |
| B | Jardin d'Acclimatation (carrousel, volière, Séoul) | - | landscape | CUSTOM (acclim*) | OK | on Paris 16 border |
| C | Château de Madrid (ruin, Bois de Boulogne) | way/81233776 | building | NONE | KIT-OK | ruin, few remains |
| C | Théâtre des Sablons | - | building | KIT:parisCivic:salle | KIT-OK | |

## Levallois-Perret / Clichy

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| B | Pont de Levallois | - | bridge | CUSTOM (PARIS_BRIDGES stone 4-arch) | OK | |
| B | Grande Synagogue de Levallois | - | building | CUSTOM:synagogueLevallois | OK | |
| B | Pagode asiatique rouge | - | building | CUSTOM:pagodeAsiatiqueRouge | OK | |
| B | Levallois slabs (Victor Hugo) | - | building | CUSTOM:champSlab (shared) | KIT-OK | |
| C | Maison de Verre-style Villa mauresque | way/64623861 | building | NONE | KIT-OK | small villa |
| C | Hôtel Lambiotte / Pavillon des Indes | way/82250459 | building | NONE | NOT-RENDERED/KIT-OK | north of box, minor |
| - | Clichy: Église Saint-Médard, Maison du Peuple (Prouvé/Lods), Pavillon Vendôme | - | building | NONE | NOT-RENDERED | lat > 48.898; Maison du Peuple is architecturally notable |

## Boulogne-Billancourt

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| A | La Seine Musicale (Île Seguin) | way/547024399 | building | CUSTOM:seineMusicale | OK | Shigeru Ban sail; builder in venues/ |
| A | Île Seguin: Le Large, RCR building | - | building | CUSTOM:leLarge, leLargeMain | OK | |
| A | Pont de Billancourt / Pont d'Issy / Pont de Sèvres | various | bridge | CUSTOM styles in PARIS_BRIDGES | OK | girders, bespoke style entries |
| B | Basilique Notre-Dame de Boulogne | way/64304966 | church | KIT:parisCivic:eglise | NEEDS-CUSTOM | big blue-tiled dome, Art Déco, 1930s landmark |
| B | Hôtel de ville de Boulogne-Billancourt | way/63996758 | building | NONE | NEEDS-CUSTOM | Tony Garnier 1934, Modernist belfry; city's emblem |
| B | Tour Horizons | way/83653081 | building | NONE | NEEDS-CUSTOM | 110 m cylindrical tower, rides along Seine; visible from Paris |
| B | Immeuble Molitor (Le Corbusier) | way/67503044 | building | NONE | NEEDS-CUSTOM | 1934 apartment block with glass corner, UNESCO listed |
| B | Musée Albert-Kahn / Jardins | way/1055674984 | landscape | CUSTOM (kahnSerre, kahnVillage, Kuma museum) | OK | |
| B | Villa Cook, Maison Collinet, Maison Mietschaninoff, Château Buchillot, Hôtel Walewska | various | building | NONE (Walewska on parisCivic) | KIT-OK | 1930s villas, minor |
| B | Château Rothschild (ruin), Synagogue de Boulogne | way/72055923 / way/72055705 | building | CUSTOM:rothschildChateau, synagogueBoulogne | OK | |
| B | Musée des Années 30 / Paul-Landowski | node/802009091 | building | NONE | KIT-OK | |
| B | Parc des Princes, Roland-Garros, Piscine Molitor, Jean-Bouin | - | building | CUSTOM (venues) | OK | |
| C | Église Sainte-Cécile, Temple protestant | - | church | CUSTOM:sainteCecileBoulogne / templeBoulogne | OK | |
| C | Tour TF1 | relation/1141678 | building | NONE | KIT-OK | 60 m, plain |
| C | Canal Factory (Studios de Boulogne) | way/118591924 | building | NONE | KIT-OK | |

## Issy-les-Moulineaux / Vanves / Malakoff

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| A | Tour aux Figures (Dubuffet) | way/105152323 | monument | CUSTOM:tourAuxFigures | OK | |
| B | Tour Sequana | way/89564737 | building | CUSTOM:tourSequana | OK | |
| B | Aquaboulevard, Capgemini, DGAC, mirror prism, La Barge, boat wings, heliport | - | building | CUSTOM (issy/) | OK | |
| B | Orange bridge (A86) | way/934641564 | bridge | CUSTOM:orangeBridge | OK | |
| B | Séminaire Saint-Sulpice | way/114924087 | building | NONE | NEEDS-CUSTOM | big classical seminary, Issy |
| B | Manufacture des tabacs d'Issy | way/52781897 | building | NONE | KIT-OK | industrial block |
| B | Église Saint-Étienne d'Issy | way/199694468 | church | KIT:parisCivic:eglise | KIT-OK | |
| B | Palais des Sports Robert-Charpentier | way/42560786 | building | NONE | KIT-OK | |
| C | Mairie d'Issy, Musée de la Carte à jouer | node/134299001 | building | KIT:parisCivic | KIT-OK | |
| C | Hôtel de ville de Vanves | - | building | KIT:parisCivic:mairie | KIT-OK | |
| - | Villa Schacher, Maison André-Bloc, Villa des Brillants, Viaduc de Meudon, Domaine de Bellevue | - | building | NONE | NOT-RENDERED | lat < 48.820 |

## Sèvres / Saint-Cloud / Suresnes / Ville-d'Avray (Saint-Cloud domaine region)

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| A | Domaine national de Saint-Cloud: Grande Cascade, Grand Jet, basins, Allée des statues | relation/10885726 | landscape | CUSTOM:cloudCascade, cloudBasins, cloudGrandJet, cloudStatues | OK | |
| A | Pavillon de Breteuil (BIPM) | - | building | CUSTOM:breteuil | OK | |
| A | Manufacture / Musée national de céramique de Sèvres | way/43402166 | building | KIT:sevresMusee via civicOf (parisCivic) | NEEDS-CUSTOM | 18th-c brick-and-stone; famous porcelain works; currently generic civic kit with word |
| B | Hôtel de ville de Sèvres | - | building | KIT:sevresMairie (parisCivic) | KIT-OK | |
| B | Pont de Sèvres / Pont de Saint-Cloud / Viaduc de Saint-Cloud | - | bridge | CUSTOM styles in PARIS_BRIDGES | OK | A13 viaduct has bespoke box girder |
| B | Pont de Suresnes, Mairie de Suresnes | - | bridge/building | CUSTOM style / KIT | OK | |
| B | Hippodrome de Saint-Cloud | relation/9926145 | landscape | NONE | KIT-OK | track and stands; check roof |
| B | Pavillon de Valois / Lanterne de Diogène (Saint-Cloud park) | way/132289132 | building | NONE | NEEDS-CUSTOM | park folly; Lanterne has no inventory entry at all |
| B | Église Saint-Clodoald, Église Saint-Romain | way/132283371 | church | KIT:parisCivic:eglise | KIT-OK | |
| C | Fontaine du Roi, Mairie, Église (Ville-d'Avray) | - | fountain/building | CUSTOM (avray*) | OK | |
| - | Mont-Valérien (fortress, Mémorial, American Cemetery Suresnes) | way/4410555 | monument | NONE | NOT-RENDERED | lon 2.213, west of box; moving memorial, rank lower |

## Vincennes / Saint-Mandé / Saint-Maurice / Charenton

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| A | Château de Vincennes: donjon, enceinte, Sainte-Chapelle, pavillons du Roi et de la Reine | way/23032971 | building | CUSTOM:donjonVincennes, enceinteVincennes, chapelleVincennes, pavillonsVincennes | OK | each its own builder, 100-165 lines |
| A | Parc zoologique de Paris (Grand Rocher, serre, voliere) | - | landscape | CUSTOM (zoo.ts 264 lines, grandRocher) | OK | |
| B | Hippodrome de Vincennes grandstand | - | building | CUSTOM:hippodromeVincennes | CHECK | 64-line builder for a big modern stand |
| B | Parc floral (Les Cèdres etc., Espace Delta) | - | landscape | CUSTOM:pavillonFloral, espaceDelta | OK | |
| B | Jardin d'agronomie tropicale (Pavillons Réunion, Indochine, Porte chinoise) | - | monument | CUSTOM | OK | |
| B | Cartoucherie (Théâtre du Soleil, Épée de Bois) | - | building | NONE | KIT-OK | in Bois region; low priority, Art Déco sheds |
| B | Mairie de Vincennes, Église Saint-Louis | way/83816816 | building | NONE | NOT-RENDERED | east of Château ring |
| C | Fort neuf, INSEP | - | building | NONE | KIT-OK | |
| - | Charenton (Mairie Pavillon d'Antoine de Navarre), Maisons-Alfort (Fragonard, Esquirol) | - | building | NONE | NOT-RENDERED | |

## Ivry / Gentilly / Montrouge / Kremlin-Bicêtre / Malakoff (south of 48.820)

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| B | Les Étoiles d'Ivry (Renaudie), Tour Raspail, Théâtre d'Ivry | way/79154895 | building | CUSTOM:ivryEtoile, ivryTourRaspail; KIT for théâtre | NOT-RENDERED | entries exist; detail box ends at 48.820 so only render if a region covers it |
| B | Aqueduc Médicis (Arcueil-Cachan) | way/755054076 | monument | NONE | NOT-RENDERED | |
| B | Passerelle industrielle, Pont Nelson-Mandela | way/440494787 | bridge | NONE | NOT-RENDERED | |
| C | Église Saint-Pierre-Saint-Paul d'Ivry, Mairie de Montrouge, Beffroi de Montrouge | - | building | KIT:parisCivic | NOT-RENDERED | |

## Pantin / Pré-Saint-Gervais / Les Lilas / Bagnolet / Montreuil

| tier | name | osm | kind | state | verdict | note |
|---|---|---|---|---|---|---|
| B | Usine élévatrice des eaux (Pantin/Paris border) | way/73111790 | building | CUSTOM:usineElevatrice | OK | |
| B | Regard de la Prise des Eaux du Pré-Saint-Gervais | way/73248961 | fountain | CUSTOM:fontainePreSaintGervais | OK | |
| B | Les Mercuriales tours (Bagnolet) | way/26129669 | building | CUSTOM:tourMercuriales | NOT-RENDERED | |
| C | Centre national de la danse (Pantin) | way/67561076 | building | KIT:parisCivic:salle | KIT-OK | Brutalist; modest |
| C | Fort de Romainville, Tour TDF des Lilas, Mairie de Montreuil | - | building | NONE | NOT-RENDERED | |

## Versailles

Not counted here: the Versailles group (Château, Trianons, Hameau, bassins) has ~60 custom entries (versailles*, Hameau*, Grand/Petit Trianon) and is handled in the Versailles audit; no suburbs rows reach it.

## Top gaps

1. Basilique Notre-Dame de Boulogne (way/64304966): a Boulogne landmark on generic parisCivic:eglise; the large dome would show from afar.
2. Hôtel de ville de Boulogne-Billancourt (way/63996758): Tony Garnier belfry, nothing built.
3. Tour Horizons (way/83653081): 110 m cylinder on the Seine, no entry.
4. Immeuble Molitor (way/67503044): Le Corbusier block, UNESCO, NONE.
5. Manufacture de Sèvres / Musée de céramique (way/43402166): famous but a generic civic kit.
6. Folie Saint-James (way/81233894), Neuilly: a rare 18th-c folie with a rotunda.
7. Séminaire Saint-Sulpice (way/114924087), Issy: big classical complex, NONE.
8. Pavillon de Valois and the Lanterne de Diogène (Domaine de Saint-Cloud): park follies lacking models.
9. Hippodrome de Vincennes grandstand: 64-line builder, likely thin for the large stand.
10. Tour EDF (PB6) / Opus 12 / Adria / "Sisters": unnamed in inventory; check against OSM names for any missing Défense towers.
11. Hippodrome de Saint-Cloud (relation/9926145): NONE, stands and track.
12. Cartoucherie (Vincennes): Théâtre du Soleil sheds in the Bois region, nothing.
13. Maison du Peuple (Clichy, Prouvé): notable modernist but outside the box.
