# Known missing statues

Generated 2026-12-04 by tools/known-missing-statues.py from tools/procedural-statues.ts (which OSM figures the game draws generically) and the
assetkit statue pipeline records (photo folders, review batches, give-ups, overrides, sizes). See docs/landmarks/PROCEDURAL-STATUES.md for all classes.

Paris proper was meant to be done completely, so every Paris row here is a gap with a reason: no photo, or something in the pipeline. 
La Défense and Versailles were never surveyed comprehensively, so their gaps are expected. (Versailles' named works did go through the photo search, as tools/paris-statues.ts section V, so many have a photo folder or even a model held back.)

A "missing" statue here is one drawn as the generic figure on a plinth (render/paris/street.ts), one on a roundabout island, or one with a GLB too far off
to hide the generic figure. Indoor works and works owned by a procedural landmark builder are not counted (the builders are listed at the end).

## Summary

| Reason | Paris | La Défense | Versailles | Other regions |
|---|---|---|---|---|
| no photo | 195 | 0 | 98 | 27 |
| unnamed | 209 | 7 | 18 | 28 |
| not on the list | 8 | 0 | 0 | 0 |
| photos, never modelled | 8 | 0 | 2 | 0 |
| in a batch, never made | 7 | 0 | 0 | 0 |
| photo rejected in review | 46 | 0 | 12 | 0 |
| given up in review | 2 | 0 | 0 | 0 |
| rejected: bad model | 18 | 0 | 0 | 0 |
| rejected: wrong photo | 7 | 0 | 11 | 0 |
| rejected: other | 1 | 0 | 0 | 0 |
| skipped at placement | 7 | 0 | 0 | 0 |
| placed but not matched | 23 | 0 | 0 | 0 |
| model outside the detail box | 0 | 0 | 0 | 2 |
| Versailles: model held back | 0 | 0 | 44 | 0 |
| never surveyed | 0 | 0 | 2 | 20 |
| **total** | 531 | 7 | 187 | 77 |

## Paris

### Paris: no photo (195)

The photo search (tools/paris-statues.ts, Wikimedia Commons by category or geotag within 200 m) found nothing usable.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Alice Guy | statue |  | 48.89679, 2.35900 | node/13634815501 | no usable photograph found (alice-guy/ has none) |
| Antoine Parmentier | statue |  | 48.88445, 2.26941 | node/7636832977 | no usable photograph found (antoine-parmentier/ has none) |
| Athlète | statue | Gaston Cadenat | 48.87862, 2.24532 | node/13286855204 | no usable photograph found (athlete/ has none) |
| Auguste Bartholdi | statue |  | 48.83724, 2.32999 | node/7835202686 | no usable photograph found (auguste-bartholdi/ has none) |
| Aux travailleurs Chinois pendant la Première Guerre Mondiale | statue |  | 48.84532, 2.37248 | node/12383005498 | no usable photograph found (aux-travailleurs-chinois-pendant-la-premiere-guerre-mondiale/ has none) |
| Belle | statue | Achiam | 48.82030, 2.26602 | node/11927064634 | no usable photograph found (belle/ has none) |
| Buchenwald-Dora | statue |  | 48.86017, 2.39980 | node/13990513306 | no usable photograph found (buchenwald-dora/ has none) |
| Buste d'André Gill | statue |  | 48.88284, 2.34035 | node/1789318312 | no usable photograph found (buste-d-andre-gill/ has none) |
| Buste du Baron Taylor | statue |  | 48.86841, 2.36023 | way/78548956 | no usable photograph found (buste-du-baron-taylor/ has none) |
| Carpeaux au travail | statue | Antoine Bourdelle | 48.84119, 2.30026 | node/12783816386 | no usable photograph found (carpeaux-au-travail/ has none) |
| Christine de Pizan | statue |  | 48.89551, 2.35910 | node/13634793201 | no usable photograph found (christine-de-pizan/ has none) |
| Dans le bonheur | statue | Diadji Diop | 48.83509, 2.40855 | node/7141833662 | no usable photograph found (dans-le-bonheur/ has none) |
| E. Branly | statue | Charles Sarrabezoles | 48.84668, 2.33327 | way/62874954 | no usable photograph found (e-branly/ has none) |
| En mémoire des animaux de guerre | statue | Gérard Collin-Thiébaut | 48.85123, 2.32614 | node/12473203556 | no usable photograph found (en-memoire-des-animaux-de-guerre/ has none) |
| Femme se regardant dans un miroir | statue | Ludwig Georges Matrai | 48.84877, 2.33438 | node/3099607893 | no usable photograph found (femme-se-regardant-dans-un-miroir/ has none) |
| Flore | statue |  | 48.84872, 2.33601 | node/3099607894 | no usable photograph found (flore-488487-23360/ has none) |
| Force et Tendresse | statue | Eugene Dodeigne | 48.86339, 2.33146 | node/5341852786 | no usable photograph found (force-et-tendresse/ has none) |
| Gisèle Halimi | statue |  | 48.89677, 2.35946 | node/13634739601 | no usable photograph found (gisele-halimi/ has none) |
| Génie au trident | statue | André Massoulle | 48.86313, 2.31379 | node/6064833264 | no usable photograph found (genie-au-trident/ has none) |
| Général Leclerc | statue |  | 48.82483, 2.27359 | node/10135382902 | no usable photograph found (general-leclerc/ has none) |
| Homme couché nu | statue | Lucien Gibert | 48.89477, 2.33462 | node/12498025907 | no usable photograph found (homme-couche-nu/ has none) |
| J. H. Mansart | statue |  | 48.85444, 2.31186 | node/12110427101 | no usable photograph found (j-h-mansart/ has none) |
| Jean Baptiste Carpeaux | statue |  | 48.89179, 2.33142 | node/4905532822 | no usable photograph found (jean-baptiste-carpeaux/ has none) |
| Jeanne Barret | statue |  | 48.89552, 2.35955 | node/13634748102 | no usable photograph found (jeanne-barret/ has none) |
| L'Enfance de Bacchus | statue | Pierre Traverse | 48.88257, 2.39740 | node/11282877585 | no usable photograph found (l-enfance-de-bacchus/ has none) |
| L'Enfant au crabe | statue | Léopold Morice | 48.86413, 2.31386 | node/6064833266 | no usable photograph found (l-enfant-au-crabe/ has none) |
| L'Espérance | statue | Carlo Sarrabezolles | 48.83708, 2.27335 | node/5200180273 | no usable photograph found (l-esperance/ has none) |
| La Montmartoise | statue | Théophile Camel | 48.89177, 2.33207 | node/4905532704 | no usable photograph found (la-montmartoise/ has none) |
| Lapin Violet | statue |  | 48.87098, 2.22649 | node/5805248208 | no usable photograph found (lapin-violet/ has none) |
| Le Gouffre | statue | Sylvain Kinsburger | 48.88009, 2.38200 | node/5153411225 | no usable photograph found (le-gouffre/ has none) |
| Le Poète | statue | Ossip Zadkine | 48.84539, 2.33419 | node/3099199079 | no usable photograph found (le-poete/ has none) |
| Les Trois Grâces | statue | Mme Baumel-Schwenck | 48.84855, 2.33504 | node/3099606924 | no usable photograph found (les-trois-graces/ has none) |
| Louise Michel | statue |  | 48.89611, 2.35906 | node/13634815401 | no usable photograph found (louise-michel/ has none) |
| L’Enfant au poisson | statue | André Massoulle | 48.86414, 2.31332 | node/6064833263 | no usable photograph found (l-enfant-au-poisson/ has none) |
| Maréchal de Lattre de Tassigny | statue | Philippe Kaeppelin | 48.82383, 2.27263 | node/4962441445 | no usable photograph found (marechal-de-lattre-de-tassigny/ has none) |
| Mihai Eminescu | statue |  | 48.84925, 2.34676 | way/182697262 | no usable photograph found (mihai-eminescu/ has none) |
| Molière - Jean-Baptiste Poquelin | statue |  | 48.86554, 2.33667 | node/1492900647 | no usable photograph found (moliere-jean-baptiste-poquelin/ has none) |
| Mongolian | statue | Shen HongBiao | 48.84458, 2.34292 | node/5200152120 | no usable photograph found (mongolian/ has none) |
| Monument au Maréchal Juin | statue | André Greck | 48.83118, 2.35574 | node/4718119342 | on a roundabout island (a generic roundabout monument stands in); no usable photograph found (monument-au-marechal-juin/ has none) |
| Nymphes de la Neva avec les armes de la Russie | statue | Georges Récipon | 48.86367, 2.31382 | node/6064833267 | no usable photograph found (nymphes-de-la-neva-avec-les-armes-de-la-russie/ has none) |
| Oranienburg-Sachsenhausen | statue |  | 48.86025, 2.39975 | node/13990513305 | no usable photograph found (oranienburg-sachsenhausen/ has none) |
| Parole portée à la mémoire des victimes du terrorisme | statue | Nicolas Alquin | 48.85455, 2.31030 | node/11586617363 | no usable photograph found (parole-portee-a-la-memoire-des-victimes-du-terrorisme/ has none) |
| Paulette Nardal | statue |  | 48.89604, 2.35950 | node/13634748101 | no usable photograph found (paulette-nardal/ has none) |
| Pierre Mendès France | statue | Pierre Peignot | 48.84526, 2.33548 | node/3099199075 | no usable photograph found (pierre-mendes-france/ has none) |
| René Goscinny | statue |  | 48.85694, 2.27493 | node/6622448988 | no usable photograph found (rene-goscinny/ has none) |
| Saint-Denis | statue |  | 48.88820, 2.33720 | node/4379056702 | no usable photograph found (saint-denis/ has none) |
| Salon | statue | Alison Saar | 48.86548, 2.31855 | node/13124751946 | no usable photograph found (salon/ has none) |
| Simone Veil | statue |  | 48.89676, 2.35900 | node/13634801103 | no usable photograph found (simone-veil/ has none) |
| Simone de Beauvoir | statue |  | 48.89668, 2.35946 | node/13634739602 | no usable photograph found (simone-de-beauvoir/ has none) |
| Statue de Bernard Palissy | statue | Louis-Ernest Barrias | 48.82875, 2.22335 | node/2579101643 | no usable photograph found (statue-de-bernard-palissy-barrias/ has none) |
| Statue de Georges Bernanos | statue | William Chattaway | 48.84058, 2.33730 | node/4687566189 | no usable photograph found (statue-de-georges-bernanos/ has none) |
| Statue de Maryse Bastié | statue |  | 48.83729, 2.27209 | node/3507316664 | no usable photograph found (statue-de-maryse-bastie/ has none) |
| Statue de Saint-Louis | statue |  | 48.84922, 2.34132 | node/676907609 | no usable photograph found (statue-de-saint-louis/ has none) |
| Statue de Valentin Haüy | statue | Jacques Joseph Émile Badiou de la Tronchère | 48.84742, 2.31577 | way/1351508557 | no usable photograph found (statue-de-valentin-hauy/ has none) |
| Statue de la Liberté | statue | Auguste Bartholdi | 48.84638, 2.33315 | node/2549604493 | no usable photograph found (statue-de-la-liberte-bartholdi/ has none) |
| Statue de l’étalon Amiral | statue |  | 48.86792, 2.26189 | node/6381380585 | no usable photograph found (statue-de-l-etalon-amiral/ has none) |
| Statue du Chevalier Bayard | statue |  | 48.84543, 2.32769 | node/3294534610 | no usable photograph found (statue-du-chevalier-bayard/ has none) |
| Sépulture anticipée de Violaine VANOYEKE | statue |  | 48.86088, 2.39346 | node/13811442601 | no usable photograph found (sepulture-anticipee-de-violaine-vanoyeke/ has none) |
| Vierge | statue |  | 48.85181, 2.32346 | node/13520014478 | no usable photograph found (vierge/ has none) |
| Vierge à l'enfant | statue |  | 48.84929, 2.33098 | node/785653586 | no usable photograph found (vierge-a-l-enfant-488493-23310/ has none) |
| Zeus | statue | Atelier blam | 48.86584, 2.35551 | node/1202444861 | no usable photograph found (zeus/ has none) |
| Édith Piaf 1915 1963 | statue | Lisbeth Delisle | 48.86481, 2.40534 | node/1151571145 | no usable photograph found (edith-piaf-1915-1963/ has none) |
| 1897 PONT ALEXANDRE III 1900 | sculpture |  | 48.86321, 2.31376 | node/11112345645 | no usable photograph found (1897-pont-alexandre-iii-1900/ has none) |
| 1SQMH | sculpture | Didier Fiuza Faustino | 48.82131, 2.36899 | node/3800734930 | no usable photograph found (1sqmh/ has none) |
| 2 CV Citroën | sculpture |  | 48.84037, 2.27561 | node/10832163981 | no usable photograph found (2-cv-citroen/ has none) |
| Agrippine d'après l'antique | sculpture | Robert Doisy | 48.86401, 2.32407 | node/4086247183 | no usable photograph found (agrippine-d-apres-l-antique/ has none) |
| Alexandre Brongniart | sculpture |  | 48.84233, 2.35661 | node/1125740122 | no usable photograph found (alexandre-brongniart/ has none) |
| Alliance 2020 | sculpture | Victoire d'Harcourt | 48.84594, 2.31463 | node/11198072370 | no usable photograph found (alliance-2020/ has none) |
| Angel Bear | sculpture | Richard Texier | 48.88003, 2.35482 | node/4825695214 | no usable photograph found (angel-bear/ has none) |
| Antoine de Saint-Exupéry | sculpture | Madeleine Tézenas Du Montcel | 48.85757, 2.31109 | node/11233623926 | no usable photograph found (antoine-de-saint-exupery/ has none) |
| Aphrodite | sculpture | Rodin | 48.85513, 2.31522 | way/278489392 | no usable photograph found (aphrodite/ has none) |
| Athéna | sculpture | Philippe-Laurent Roland | 48.86223, 2.31905 | node/2387428446 | no usable photograph found (athena/ has none) |
| Aux victimes des Révolutions | sculpture | Paul Moreau-Vauthier | 48.86357, 2.39115 | node/1688357881 | no usable photograph found (aux-victimes-des-revolutions/ has none) |
| Aux Évadés | sculpture |  | 48.86386, 2.27705 | node/1449497785 | no usable photograph found (aux-evades/ has none) |
| Baby Bear | sculpture | Bordalo II | 48.82825, 2.37798 | node/12861557458 | no usable photograph found (baby-bear/ has none) |
| Balzac | sculpture | Rodin | 48.85542, 2.31532 | node/2833186300 | no usable photograph found (balzac/ has none) |
| Baron Haussmann | sculpture | François Cogné | 48.87532, 2.31641 | node/825260268 | no usable photograph found (baron-haussmann/ has none) |
| Belt II | sculpture | Kyubei Kiyomizu | 48.84859, 2.35959 | node/5549948705 | no usable photograph found (belt-ii/ has none) |
| Buffon | sculpture |  | 48.84213, 2.35673 | node/1125740351 | no usable photograph found (georges-cuvier/ has none) |
| Chat | sculpture |  | 48.87483, 2.36069 | node/13274492570 | no usable photograph found (chat/ has none) |
| Cheval cabré | sculpture | Camilo Otero | 48.84189, 2.34809 | node/4691939008 | no usable photograph found (cheval-cabre/ has none) |
| Cheval du Monument au général Alvear | sculpture | Antoine Bourdelle | 48.84305, 2.31864 | node/7973345012 | no usable photograph found (cheval-du-monument-au-general-alvear/ has none) |
| Chien Bleu | sculpture |  | 48.87075, 2.22715 | node/5805248240 | no usable photograph found (chien-bleu/ has none) |
| Claude Gelée dit le Lorrain | sculpture | Rodin | 48.85414, 2.31514 | way/278789689 | no usable photograph found (claude-gelee-dit-le-lorrain/ has none) |
| Confidence | sculpture | Daniel Dezeuz | 48.86291, 2.32743 | node/5341809811 | no usable photograph found (confidence/ has none) |
| Coq Rouge | sculpture |  | 48.87087, 2.22682 | node/5805248209 | no usable photograph found (coq-rouge/ has none) |
| Cristal Cheminée | sculpture | Pascale Marthine Tayou | 48.89637, 2.39865 | node/7392146885 | no usable photograph found (cristal-cheminee/ has none) |
| Cœur de Gaucho | sculpture | Sesostris Vitullo | 48.84905, 2.35878 | node/9667186290 | no usable photograph found (c-ur-de-gaucho/ has none) |
| Demeure I | sculpture | Etienne Martin | 48.84763, 2.36109 | node/4905284716 | no usable photograph found (demeure-i/ has none) |
| Dispatchwork | sculpture | Jan Vormann | 48.89150, 2.38644 | node/8095080520 | no usable photograph found (dispatchwork/ has none) |
| En attendant le mo(nu)ment | sculpture | Société Réaliste | 48.87415, 2.37329 | node/6535610385 | no usable photograph found (en-attendant-le-mo-nu-ment/ has none) |
| Figure Couchee | sculpture | Henry Moore | 48.86378, 2.32359 | way/92316097 | no usable photograph found (figure-couchee/ has none) |
| Fontaine Bela Bartok | sculpture | Jean-Yves Lechevallier | 48.85134, 2.28521 | way/242954694 | no usable photograph found (fontaine-bela-bartok/ has none) |
| Francisco de Paula Santander | sculpture |  | 48.86287, 2.26765 | node/1825830263 | no usable photograph found (francisco-de-paula-santander/ has none) |
| Fresque de Gischia | sculpture | Léon Gischia | 48.84651, 2.35508 | node/6552657917 | no usable photograph found (fresque-de-gischia/ has none) |
| From Boullée to Eternity | sculpture | Dan Graham | 48.83267, 2.28765 | node/2456767492 | no usable photograph found (from-boullee-to-eternity/ has none) |
| Geoffroy Saint-Hilaire | sculpture |  | 48.84221, 2.35669 | node/1125739686 | no usable photograph found (geoffroy-saint-hilaire/ has none) |
| Georges Cuvier | sculpture |  | 48.84217, 2.35671 | node/1125739969 | no usable photograph found (georges-cuvier/ has none) |
| Grand Labour | sculpture | Didier Marcel | 48.82352, 2.23301 | node/13633041562 | no usable photograph found (grand-labour/ has none) |
| Granit | sculpture | Ruggero Pazzi | 48.84720, 2.36122 | node/11813823751 | no usable photograph found (granit/ has none) |
| Guy de la Brosse | sculpture |  | 48.84204, 2.35678 | node/1125740442 | no usable photograph found (guy-de-la-brosse/ has none) |
| Harmonie | sculpture | Volti | 48.86547, 2.35663 | node/1202451049 | no usable photograph found (harmonie/ has none) |
| Henri-François d'Aguesseau - L'unificateur | sculpture | Jean-Joseph Foucou | 48.86248, 2.31863 | node/2387435776 | no usable photograph found (henri-francois-d-aguesseau-l-unificateur/ has none) |
| Hommage au Capitaine Dreyfus | sculpture |  | 48.86113, 2.35543 | node/11139538126 | no usable photograph found (hommage-au-capitaine-dreyfus-488611-23554/ has none) |
| Hommage à Cézanne | sculpture | Aristide Maillol | 48.86280, 2.33142 | node/11111297483 | no usable photograph found (hommage-a-cezanne/ has none) |
| Hommage à Paul Celan | sculpture | Alexander Polzin | 48.86157, 2.35459 | node/5486097645 | no usable photograph found (hommage-a-paul-celan/ has none) |
| Homme au Bras levé | sculpture | Olivier Brice | 48.86815, 2.34850 | node/1754652815 | no usable photograph found (homme-au-bras-leve/ has none) |
| Homo consummator deperditus | sculpture | Ngoc Duong Varoqui | 48.84176, 2.34035 | way/1119539480 | no usable photograph found (homo-consummator-deperditus/ has none) |
| Hydrorrhage | sculpture | Jean-Robert Ipoustéguy | 48.84817, 2.35994 | node/11813823747 | no usable photograph found (hydrorrhage/ has none) |
| Idee di pietra | sculpture | Giuseppe Penone | 48.86298, 2.34223 | node/11102224211 | no usable photograph found (idee-di-pietra/ has none) |
| Jacques Offenbach | sculpture |  | 48.88976, 2.32897 | node/6019004746 | no usable photograph found (jacques-offenbach/ has none) |
| L'Apinaute | sculpture | Matali Crasset | 48.89499, 2.38931 | node/13624946514 | no usable photograph found (l-apinaute/ has none) |
| L'Echiquier, Grand | sculpture | Germaine Richier | 48.86338, 2.32650 | way/69289032 | no usable photograph found (l-echiquier-grand/ has none) |
| L'Echiquier, Grand | sculpture | Germaine Richier | 48.86338, 2.32648 | way/69289032 | no usable photograph found (l-echiquier-grand/ has none) |
| L'arbre De La Paix | sculpture | Hedva Ser | 48.86394, 2.27644 | node/12644373850 | no usable photograph found (l-arbre-de-la-paix/ has none) |
| L'arbre des frères Martel | sculpture |  | 48.83595, 2.23964 | node/9604265416 | no usable photograph found (l-arbre-des-freres-martel/ has none) |
| L'arche de la fraternité | sculpture | Georges Rousse | 48.82377, 2.36205 | node/7647521691 | no usable photograph found (l-arche-de-la-fraternite/ has none) |
| L'hiver | sculpture | Jean Raon | 48.86464, 2.32479 | node/4086247186 | no usable photograph found (l-hiver-raon/ has none) |
| L'homme aux semelles devant | sculpture | Jean-Robert Ipoustéguy | 48.84675, 2.36217 | node/2366444199 | no usable photograph found (l-homme-aux-semelles-devant/ has none) |
| L'oiseau | sculpture | Niki de Saint Phalle | 48.83917, 2.32908 | node/12741105490 | no usable photograph found (l-oiseau/ has none) |
| L'ombre | sculpture | Rodin | 48.85399, 2.31568 | way/278789664 | no usable photograph found (l-ombre/ has none) |
| L'Échiquier, grand | sculpture | Germaine Richier | 48.86392, 2.32712 | node/13607744842 | no usable photograph found (l-echiquier-grand/ has none) |
| L'Équilibre | sculpture | André Hogommat | 48.89697, 2.30983 | node/8397836795 | no usable photograph found (l-equilibre/ has none) |
| L'âne | sculpture |  | 48.83121, 2.30089 | node/9534706111 | no usable photograph found (l-ane/ has none) |
| La Femme maure | sculpture | Anna Quinquaud | 48.86414, 2.29704 | way/1214526926 | no usable photograph found (la-femme-maure/ has none) |
| La Fontaine aux Cygnes | sculpture | Marcel Loyau | 48.84340, 2.24615 | node/1178996346 | no usable photograph found (la-fontaine-aux-cygnes/ has none) |
| La Foule | sculpture | Raymond Mason | 48.86180, 2.32850 | node/4487801090 | no usable photograph found (la-foule/ has none) |
| La Grande Fenêtre | sculpture | Agustin Càrdenas | 48.84804, 2.36046 | node/11813823750 | no usable photograph found (la-grande-fenetre/ has none) |
| La Jeune Vendangeuse | sculpture | Pierre Vigoureux | 48.86388, 2.29773 | way/1214526927 | no usable photograph found (la-jeune-vendangeuse/ has none) |
| La Naissance des formes | sculpture | Ossip Zadkine | 48.83946, 2.33001 | way/169987897 | no usable photograph found (la-naissance-des-formes/ has none) |
| La Science | sculpture | Eugène Guillaume | 48.84225, 2.35666 | node/1125739569 | no usable photograph found (la-science-guillaume/ has none) |
| La Tour d'exercice | sculpture | Wang Du | 48.88435, 2.28910 | node/1015358604 | no usable photograph found (la-tour-d-exercice/ has none) |
| La Victoire du droit | sculpture | Antoine Bourdelle | 48.84316, 2.31807 | node/13108749160 | no usable photograph found (la-victoire-du-droit/ has none) |
| La tête de l'homme oiseau | sculpture |  | 48.85817, 2.36192 | node/11846412282 | no usable photograph found (la-tete-de-l-homme-oiseau/ has none) |
| Lamarck | sculpture |  | 48.84229, 2.35664 | node/1125739759 | no usable photograph found (lamarck/ has none) |
| Lavoisier | sculpture | Zadkine | 48.86051, 2.31683 | node/6766093127 | no usable photograph found (lavoisier-zadkine/ has none) |
| Le Baiser | sculpture | Constantin Brâncuși | 48.83923, 2.32767 | node/9582816262 | no usable photograph found (le-baiser/ has none) |
| Le Bel Costumé | sculpture | Jean Dubuffet | 48.86428, 2.32609 | node/5341890380 | no usable photograph found (le-bel-costume-dubuffet/ has none) |
| Le Bel costumé | sculpture | Jean Dubuffet | 48.86556, 2.32357 | node/2165181090 | no usable photograph found (le-bel-costume/ has none) |
| Le Chat | sculpture |  | 48.84679, 2.40854 | node/2785107129 | no usable photograph found (le-chat-488468-24085/ has none) |
| Le Cèdre d'or | sculpture | Dominique Bailly | 48.82750, 2.25893 | node/10911747809 | no usable photograph found (le-cedre-d-or/ has none) |
| Le Grand Signe | sculpture | Marta Colvin | 48.84799, 2.36017 | node/11813823748 | no usable photograph found (le-grand-signe/ has none) |
| Le Prométhée | sculpture | Zadkine | 48.85422, 2.33339 | node/5710574856 | no usable photograph found (le-promethee/ has none) |
| Le Repos du Soir | sculpture |  | 48.82938, 2.27943 | node/11087149714 | no usable photograph found (le-repos-du-soir/ has none) |
| Le beau rêveur | sculpture | Arne Quinze | 48.83008, 2.29198 | node/10302250559 | no usable photograph found (le-beau-reveur/ has none) |
| Le retour du fils prodigue | sculpture | Ossip Zadkine | 48.83210, 2.35547 | node/8930105478 | no usable photograph found (le-retour-du-fils-prodigue/ has none) |
| Les Amours | sculpture | Henri Désiré Gauquié | 48.86317, 2.31379 | node/11112345644 | no usable photograph found (les-amours/ has none) |
| Les Amours | sculpture | Henri Désiré Gauquié | 48.86419, 2.31391 | node/11255289456 | no usable photograph found (les-amours-gauquie/ has none) |
| Les Amours | sculpture | Henri Désiré Gauquié | 48.86416, 2.31329 | node/11255289457 | no usable photograph found (l-enfant-au-crabe-morice/ has none) |
| Les Arbres | sculpture | Boris LE JEUNE | 48.88275, 2.29308 | node/13800780422 | no usable photograph found (les-arbres/ has none) |
| Les cinq ailes | sculpture | Alexander Calder | 48.84717, 2.35887 | node/6349478305 | no usable photograph found (les-cinq-ailes/ has none) |
| Lion | sculpture | Giuseppe Franchi | 48.86618, 2.32333 | node/5342147477 | no usable photograph found (lion-franchi/ has none) |
| Lucien Guitry | sculpture |  | 48.85757, 2.29871 | way/69034522 | no usable photograph found (lucien-guitry/ has none) |
| L’enfant au crabe | sculpture | Lépold Morice | 48.86419, 2.31328 | node/11255289458 | no usable photograph found (l-enfant-au-crabe-morice/ has none) |
| Melmoth | sculpture | Reinhoud d'Haese | 48.84833, 2.35959 | node/11813823745 | no usable photograph found (melmoth/ has none) |
| Mon Fils Marin | sculpture | Chana ORLOFF | 48.82753, 2.33225 | node/12072313744 | no usable photograph found (mon-fils-marin/ has none) |
| Monument à Frantz Reichel | sculpture | Tony Garnier & Alexandre Maspoli | 48.84503, 2.25527 | node/7043885624 | no usable photograph found (monument-a-frantz-reichel/ has none) |
| Monument à Henri Sellier | sculpture |  | 48.87100, 2.22562 | node/5419164009 | no usable photograph found (monument-a-henri-sellier/ has none) |
| Mosaïque et bassin d'André Baudoin | sculpture | André Baudoin | 48.84764, 2.35699 | node/6552432280 | no usable photograph found (mosaique-et-bassin-d-andre-baudoin/ has none) |
| Neptune II | sculpture | François Stahly | 48.84801, 2.36032 | node/11813823749 | no usable photograph found (neptune-ii/ has none) |
| Open Book | sculpture | Diane Maclean | 48.89340, 2.31202 | node/10303261914 | no usable photograph found (open-book/ has none) |
| Pelletier et Caventou | sculpture |  | 48.84405, 2.33918 | way/182697269 | no usable photograph found (pelletier-et-caventou/ has none) |
| Pierre Puvis de Chavannes | sculpture |  | 48.85018, 2.34416 | node/9426205208 | no usable photograph found (pierre-puvis-de-chavannes/ has none) |
| Poisson-sirène | sculpture |  | 48.83790, 2.32676 | node/11117157072 | no usable photograph found (poisson-sirene/ has none) |
| Pour la Chimère | sculpture | Paul Landowski | 48.84774, 2.24094 | node/1232263944 | no usable photograph found (pour-la-chimere/ has none) |
| Poème mythique | sculpture | Jimenez Deridia | 48.88601, 2.29016 | node/13244746547 | no usable photograph found (poeme-mythique/ has none) |
| Promesse de Bonheur | sculpture | Maria Papa Rostkowska | 48.86205, 2.31821 | node/6057089888 | no usable photograph found (promesse-de-bonheur/ has none) |
| Rulpidon | sculpture | Ulysse Lacoste | 48.84421, 2.34435 | node/12036161669 | no usable photograph found (rulpidon/ has none) |
| Saint-Georges terrassant le dragon | sculpture | Appel·les Fenosa | 48.85802, 2.35661 | node/12941441105 | no usable photograph found (saint-georges-terrassant-le-dragon/ has none) |
| Sculpture | sculpture | Márta Pán | 48.84689, 2.36166 | node/11813823752 | no usable photograph found (sculpture/ has none) |
| Sculpture musicale | sculpture | A. Zuber | 48.84095, 2.40236 | node/8284069787 | no usable photograph found (sculpture-musicale/ has none) |
| Sous le Chapeau | sculpture | Andras Lapis | 48.84912, 2.33264 | node/4376626690 | no usable photograph found (sous-le-chapeau/ has none) |
| Souvenir | sculpture |  | 48.83821, 2.32613 | node/10086459948 | on a roundabout island (a generic roundabout monument stands in); no usable photograph found (souvenir/ has none) |
| Speakers' Corner | sculpture |  | 48.85940, 2.35062 | node/11168091667 | no usable photograph found (speakers-corner/ has none) |
| Statue de Larrey | sculpture |  | 48.84094, 2.34148 | way/210308182 | no usable photograph found (statue-de-larrey/ has none) |
| Statue de femme nue debout | sculpture |  | 48.82881, 2.27647 | node/5375202485 | no usable photograph found (statue-de-femme-nue-debout/ has none) |
| Structure architecturale | sculpture | Francesco Marino Di Teana | 48.84752, 2.36094 | node/13794275949 | no usable photograph found (structure-architecturale/ has none) |
| Stèle | sculpture | Liuba Kirova | 48.84822, 2.35967 | node/5548107517 | no usable photograph found (stele/ has none) |
| Tot’Aime, Monuments aux Vivants | sculpture | Jean-Charles de Castelbajac | 48.82431, 2.23128 | node/13602674510 | no usable photograph found (tot-aime-monuments-aux-vivants/ has none) |
| buffet d'eau | sculpture | Félix Févola | 48.86417, 2.29715 | way/1214526919 | no usable photograph found (buffet-d-eau/ has none) |
| Édicule Guimard | sculpture | Hector Guimard | 48.84494, 2.40130 | node/5313588579 | no usable photograph found (edicule-guimard-488449-24013/ has none) |
| Éléphant | sculpture | Emmanuel Fleury | 48.88723, 2.26003 | node/11200325999 | no usable photograph found (elephant/ has none) |
| Buste d'Honoré de Balzac | bust |  | 48.86278, 2.39312 | node/11443337306 | no usable photograph found (buste-d-honore-de-balzac/ has none) |
| Buste de Carlo Goldoni | bust |  | 48.85252, 2.35085 | node/4631205166 | no usable photograph found (buste-de-carlo-goldoni/ has none) |
| Buste du Général de Gaulle | bust |  | 48.82360, 2.39664 | node/4663069213 | no usable photograph found (buste-du-general-de-gaulle/ has none) |
| Chateaubriand | bust | Gambier | 48.85256, 2.32404 | node/10903313541 | no usable photograph found (chateaubriand/ has none) |
| D. Tagore | bust |  | 48.82058, 2.36057 | node/12923949941 | no usable photograph found (d-tagore/ has none) |
| Dora Maar | bust | Picasso | 48.85429, 2.33389 | node/1506812726 | no usable photograph found (dora-maar/ has none) |
| Grand Commandement Blanc | bust |  | 48.86425, 2.32239 | node/5342242205 | no usable photograph found (grand-commandement-blanc/ has none) |
| Gustave Flaubert | bust | Jean-Baptiste Clesinger | 48.84613, 2.33928 | way/62874967 | no usable photograph found (gustave-flaubert/ has none) |
| Sergent Jules Bobillot | bust | Georges Saupique | 48.82771, 2.35254 | node/10919548030 | no usable photograph found (sergent-jules-bobillot/ has none) |
| St-Exupery | bust | Consuelo de Saint Exupery | 48.85074, 2.31267 | node/9791175805 | no usable photograph found (st-exupery/ has none) |
| Statue Léon Dierx | bust |  | 48.88731, 2.31655 | node/7778236536 | no usable photograph found (statue-leon-dierx/ has none) |
| Édouard Pailleron | bust | Léopold Bernstamm | 48.87932, 2.31170 | node/4861495923 | no usable photograph found (edouard-pailleron/ has none) |
| (unnamed) | bust | Pierre Jean David d’Angers | 48.86280, 2.39314 | node/1915793659 | no usable photograph found (buste-d-honore-de-balzac/ has none) |

### Paris: unnamed (209)

OSM gives no name; the statue list only took named works, so nobody looked for photos.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| (unnamed) | statue |  | 48.84643, 2.32051 | node/801199891 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Charles-Auguste Lebourg | 48.86491, 2.40520 | node/918204829 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Mathurin Moreau | 48.86597, 2.35560 | node/1202457766 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83368, 2.27614 | node/1568010105 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82412, 2.33833 | node/3456937515 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82286, 2.27903 | node/3797779862 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Henri Dieupart | 48.86543, 2.39388 | node/4011524116 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82266, 2.26913 | node/4225184427 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Paul Richer | 48.85108, 2.33966 | node/4225805594 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84393, 2.34394 | node/4634012309 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84400, 2.34360 | node/4634012310 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83129, 2.33122 | node/6318235727 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82440, 2.28069 | node/8028027674 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82502, 2.27964 | node/8028027675 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.88526, 2.40123 | node/8096897169 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.88295, 2.40273 | node/8108042940 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.88963, 2.26296 | node/8124758318 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.86525, 2.33794 | node/9188677174 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82224, 2.32307 | node/9935100703 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84797, 2.32248 | node/10147417422 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84794, 2.32194 | node/10147417424 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82734, 2.26783 | node/10264886357 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84665, 2.26678 | node/10734313293 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84655, 2.26669 | node/10734337575 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.85215, 2.32176 | node/10903313581 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83697, 2.32543 | node/11117157073 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84006, 2.32676 | node/11117397887 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Louis Villeminot | 48.86064, 2.39088 | node/11229594326 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84185, 2.38781 | node/11327633155 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84469, 2.23381 | node/11360508206 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.88747, 2.32956 | node/11497434525 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83814, 2.36411 | node/11770239537 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.85834, 2.36167 | node/11846412279 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.88482, 2.29759 | node/11880019597 | on a roundabout island (a generic roundabout monument stands in); unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84316, 2.34099 | node/11984488408 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.87467, 2.30207 | node/12183015085 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84538, 2.25989 | node/12234019911 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.86802, 2.31677 | node/12281784023 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82848, 2.34015 | node/12547517080 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.85097, 2.37177 | node/12757729321 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.88138, 2.28332 | node/12765578488 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.86619, 2.26240 | node/12798296320 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.88251, 2.24383 | node/12854942843 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.87933, 2.24283 | node/12862004544 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.87926, 2.24299 | node/12862004545 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.87918, 2.24291 | node/12862004546 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.87925, 2.24275 | node/12862004547 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.89615, 2.28624 | node/13141765819 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.89606, 2.28633 | node/13141765820 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83248, 2.33181 | node/13186392823 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82309, 2.27626 | node/13658912534 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82302, 2.27912 | node/13729824248 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.84532, 2.39568 | node/13933772168 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.85816, 2.27088 | node/14119228470 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83662, 2.29060 | node/14119514484 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.85037, 2.31260 | way/68893293 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Antoine Vaudoyer | 48.83664, 2.23401 | way/73019550 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Antoine Vaudoyer | 48.83673, 2.23400 | way/73019761 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82093, 2.33822 | way/993266454 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Charles-Auguste Lebourg | 48.88601, 2.34145 | node/528275434 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Charles-Auguste Lebourg | 48.86715, 2.35318 | node/569927613 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83283, 2.23136 | node/1000092836 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Jean-François Briant | 48.84486, 2.38880 | node/1091703727 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84417, 2.35664 | node/1125739567 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84694, 2.23879 | node/1232263982 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86198, 2.32844 | node/2165181097 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86259, 2.32786 | node/2165181104 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86269, 2.32793 | node/2165181106 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86367, 2.32865 | node/2165181117 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86372, 2.33010 | node/2165181118 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86376, 2.32872 | node/2165181119 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86381, 2.32979 | node/2165181120 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84187, 2.38734 | node/2361728730 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84202, 2.38706 | node/2361728739 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85533, 2.36410 | node/2386595355 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87563, 2.30357 | node/2415681449 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Davos Hanich | 48.88542, 2.37711 | node/2432317066 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Laurence Jenkell | 48.87360, 2.29677 | node/2680737661 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86188, 2.32875 | node/3404801947 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82966, 2.27787 | node/5375202514 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82933, 2.27833 | node/5375202515 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Shamaï Haber | 48.84990, 2.32679 | node/5978053557 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82605, 2.22567 | node/6422742221 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87792, 2.36932 | node/6459434548 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Wim Delvoye | 48.83490, 2.33663 | node/6842746639 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87082, 2.24688 | node/7302427660 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87086, 2.24687 | node/7302427661 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87078, 2.24687 | node/7302427662 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87074, 2.24682 | node/7302427663 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87071, 2.24674 | node/7302427664 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87070, 2.24666 | node/7302427665 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87073, 2.24655 | node/7302427666 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87077, 2.24650 | node/7302427667 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87081, 2.24648 | node/7302427668 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87086, 2.24648 | node/7302427669 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87091, 2.24651 | node/7302427670 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87094, 2.24657 | node/7302427671 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82447, 2.31406 | node/7918375385 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87393, 2.37632 | node/8016053585 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85726, 2.36681 | node/8140118772 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84144, 2.33414 | node/8578611471 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82415, 2.26033 | node/8886856084 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85958, 2.36216 | node/9089019622 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86509, 2.35698 | node/9386410852 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82951, 2.37055 | node/9509756811 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83649, 2.23328 | node/9732818364 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82220, 2.32297 | node/9935100715 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87789, 2.37175 | node/9988054063 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83341, 2.23751 | node/10069160162 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86396, 2.27619 | node/10086459927 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82351, 2.25210 | node/10304023953 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82637, 2.25644 | node/10558929699 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.89766, 2.35968 | node/10587027563 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Pawel Jocz | 48.83432, 2.24728 | node/10704907422 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.89439, 2.31815 | node/10831845887 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Magda Frank | 48.83732, 2.32275 | node/10966380223 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86450, 2.27360 | node/11030459996 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.89295, 2.28723 | node/11030838827 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.89243, 2.28770 | node/11030838828 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83526, 2.36321 | node/11080379740 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82702, 2.22372 | node/11085885916 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82682, 2.22444 | node/11085885917 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85163, 2.36209 | node/11114591317 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85161, 2.36213 | node/11114591318 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83833, 2.32643 | node/11117108500 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Denis Mondineu | 48.83792, 2.32651 | node/11117157071 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83761, 2.33176 | node/11119949548 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85597, 2.35294 | node/11161114694 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85603, 2.35298 | node/11161114695 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85566, 2.37384 | node/11197377925 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.89381, 2.31735 | node/11200427120 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Paul Gasq | 48.86323, 2.39101 | node/11211024127 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86284, 2.39297 | node/11215712821 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Aimé Millet | 48.86267, 2.39252 | node/11215729570 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Auguste Clésinger | 48.86013, 2.39282 | node/11218161907 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Jack VANARSKY | 48.86002, 2.39293 | node/11218161916 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86054, 2.39253 | node/11218230438 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Adolphe Wansart | 48.86073, 2.39279 | node/11227563631 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Albert-Ernest Carrier-Belleuse | 48.85862, 2.39333 | node/11227602703 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Victor Edmond Leharivel-Durocher | 48.86065, 2.39087 | node/11229594327 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86811, 2.31459 | node/11229781855 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86812, 2.31458 | node/11229781856 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86814, 2.31457 | node/11229781857 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86816, 2.31458 | node/11229781858 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86818, 2.31459 | node/11229781859 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86409, 2.29865 | node/11253842725 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82792, 2.24877 | node/11385317903 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86378, 2.28195 | node/11434746165 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85955, 2.32837 | node/11443278055 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Ludmilla Tcherina | 48.88756, 2.33091 | node/11497434529 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82546, 2.38578 | node/11627968304 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82536, 2.38573 | node/11627968311 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83804, 2.36418 | node/11770239539 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83995, 2.36260 | node/11770239545 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86415, 2.29282 | node/12025262621 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Shamaï HABER | 48.83413, 2.31388 | node/12055564842 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86040, 2.35969 | node/12087731505 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86983, 2.37841 | node/12197770475 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83001, 2.23380 | node/12229838532 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85937, 2.28878 | node/12314297227 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Aristide Maillol | 48.85452, 2.32490 | node/12478044900 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83146, 2.30087 | node/12631340883 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82460, 2.21995 | node/12730648538 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82861, 2.33914 | node/12785250595 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86904, 2.34074 | node/12787675575 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86945, 2.34093 | node/12787675576 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86914, 2.34195 | node/12787675577 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86892, 2.34184 | node/12787675578 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86052, 2.36529 | node/12789644441 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83155, 2.30129 | node/12850869361 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.88383, 2.23191 | node/13065563919 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.88699, 2.28612 | node/13142889773 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84768, 2.37037 | node/13255661971 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.86487, 2.38910 | node/13255661976 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Émile Gilioli | 48.84873, 2.36831 | node/13278130377 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82537, 2.27045 | node/13366451317 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.87600, 2.36141 | node/13760969156 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85784, 2.26821 | node/13814369528 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85517, 2.39779 | node/13936773706 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84722, 2.34951 | node/14002630650 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83714, 2.38167 | node/14006408680 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82827, 2.29824 | node/14020390512 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82854, 2.29705 | node/14020410802 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84444, 2.30629 | node/14277349908 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83998, 2.30076 | way/120726128 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.84051, 2.30041 | way/120726146 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82064, 2.34068 | way/993266405 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Auguste Guénot | 48.86389, 2.29756 | way/1214526932 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture | Léon Drivier | 48.86387, 2.29748 | way/1214526933 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85675, 2.29834 | way/69034493 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.85695, 2.29863 | way/69034507 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Philippe Grass | 48.86284, 2.39318 | node/2765555559 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | JH Coeffin | 48.87920, 2.29103 | node/4294378829 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Maria Kwietniewska | 48.84412, 2.34456 | node/5371367038 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.88143, 2.31572 | node/7722291295 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.84969, 2.36788 | node/7942727044 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Charles Romain Capellaro | 48.86232, 2.39435 | node/10555420254 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.89760, 2.30416 | node/11034676044 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Renato Carvillani | 48.86335, 2.39057 | node/11211039170 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.86273, 2.39301 | node/11215712810 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Ferdinand Taluet | 48.86276, 2.39299 | node/11215712819 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Hendrik Andersen | 48.86077, 2.39429 | node/11218230499 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Michel Béguine | 48.86091, 2.39463 | node/11218230531 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | David d'Angers | 48.86066, 2.39087 | node/11229594325 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.88758, 2.33088 | node/11497434528 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.88730, 2.33107 | node/11497434530 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.83806, 2.36407 | node/11770239538 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust |  | 48.86262, 2.30594 | node/13928462929 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | bust | Denis Saula | 48.82784, 2.35224 | node/14029667808 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |

### Paris: not on the list (8)

Named, but no photo folder matches it by name and position. Possibly a name or position mismatch between OSM and the list, or added to OSM since.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Ch LeBrun 1619-1690 | statue |  | 48.83498, 2.35235 | node/14027511753 | no photo folder found for it (not on the statue list, or its name/position there differs) |
| Le monument a été élevé par l’Aéroclub de France p | statue |  | 48.85680, 2.22003 | node/1370423879 | no photo folder found for it (not on the statue list, or its name/position there differs) |
| Léon Serpollet | statue | Jean Boucher | 48.87796, 2.28808 | node/4352845169 | on a roundabout island (a generic roundabout monument stands in); no photo folder found for it (not on the statue list, or its name/position there differs) |
| Notre-Dame de Paris | statue |  | 48.85327, 2.34789 | node/11111197772 | no photo folder found for it (not on the statue list, or its name/position there differs) |
| Sapeurs Pompiers Sauver ou Périr | sculpture |  | 48.85557, 2.36197 | node/7717421053 | no photo folder found for it (not on the statue list, or its name/position there differs) |
| A Benjamin Godard | bust | Jean-Baptiste Champeil | 48.86498, 2.27513 | node/6137041421 | no photo folder found for it (not on the statue list, or its name/position there differs) |
| Hommage à Gaston Monnerville Homme d'état né en Gu | bust |  | 48.84420, 2.33702 | node/7608924633 | no photo folder found for it (not on the statue list, or its name/position there differs) |
| Émile Verhaeren | bust |  | 48.85165, 2.34573 | node/7130414162 | no photo folder found for it (not on the statue list, or its name/position there differs) |

### Paris: photos, never modelled (8)

Photographs were gathered but the work never went into an img2glb review batch.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Statue de Léon Gambetta | statue | Aubé | 48.86594, 2.39993 | node/2517453242 | 4 photo(s) in statue-de-leon-gambetta/ but never put in a review batch |
| Vulcain | statue | Charles Antoine Bridan | 48.84678, 2.33832 | node/3099188150 | 4 photo(s) in vulcain/ but never put in a review batch |
| Vénus au Dauphin | statue |  | 48.84683, 2.33606 | node/3099608130 | 2 photo(s) in venus-au-dauphin/ but never put in a review batch |
| Vertumne | sculpture | François Barois | 48.86414, 2.32453 | node/4086247185 | 3 photo(s) in vertumne/ but never put in a review batch |
| Vision du Poète | sculpture | Georges Bareau | 48.86173, 2.26805 | node/1752811315 | 4 photo(s) in vision-du-poete/ but never put in a review batch |
| Vénus des Arts | sculpture | Arman | 48.85531, 2.33702 | node/4546850480 | 1 photo(s) in venus-des-arts/ but never put in a review batch |
| Véturie | sculpture | Pierre Le Gros jr. | 48.86488, 2.32471 | node/2165181094 | 3 photo(s) in veturie/ but never put in a review batch |
| (unnamed) | sculpture |  | 48.86175, 2.26806 | node/4036295139 | 4 photo(s) in vision-du-poete/ but never put in a review batch |

### Paris: in a batch, never made (7)

In a review batch, but no model is on the Mac: not made on ml1, or not copied back.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Eugène Carrière | statue | Jean-René Carrière | 48.88946, 2.33720 | way/868154414 | eugene-carriere: in review batch paris-001 but no model on the Mac (not made, or not copied from ml1) |
| Frédéric Chopin | statue | Jacques Froment-Meurice | 48.87945, 2.30609 | node/11144474532 | frederic-chopin: in review batch paris-003 but no model on the Mac (not made, or not copied from ml1) |
| La Danse Triomphale | statue | Carlo Sarrabezolles | 48.86232, 2.29203 | node/7133659723 | la-danse-triomphale: in review batch paris-003 but no model on the Mac (not made, or not copied from ml1) |
| La Moisson | statue |  | 48.88203, 2.39306 | node/3007509895 | on a roundabout island (a generic roundabout monument stands in); la-moisson: in review batch paris-001 but no model on the Mac (not made, or not copied from ml1) |
| La Renommée de l'agriculture | statue | Emmanuel Frémiet | 48.86423, 2.31326 | node/2387521928 | la-renommee-de-l-agriculture: in review batch paris-003 but no model on the Mac (not made, or not copied from ml1) |
| La Seine | sculpture | Louis Petitot | 48.85887, 2.33239 | node/4839163375 | la-seine: in review batch paris-003 but no model on the Mac (not made, or not copied from ml1) |
| La Ville de Paris | sculpture | Louis Petitot | 48.85876, 2.33284 | node/4839163372 | la-ville-de-paris: in review batch paris-003 but no model on the Mac (not made, or not copied from ml1) |

### Paris: photo rejected in review (46)

A model was made, but from a photo later rejected on the review page (a painting, the wrong work, a poor shot); the pipeline will not size or publish it until it is remade from a new photo.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Edouard VII | statue |  | 48.87126, 2.32919 | node/4118826592 | model edouard-vii was made from a photo since rejected on the review page: needs a new photo and a remake |
| François Arago | statue |  | 48.83448, 2.33652 | way/79611253 | model francois-arago was made from a photo since rejected on the review page: needs a new photo and a remake |
| Général Dumas | statue |  | 48.88271, 2.31083 | way/115131625 | model general-dumas was made from a photo since rejected on the review page: needs a new photo and a remake |
| L'Oiseau Lunaire | statue | Joan Miró | 48.84189, 2.30558 | way/80236949 | model l-oiseau-lunaire was made from a photo since rejected on the review page: needs a new photo and a remake |
| La France Renaissante | statue | Holger Wenderkinch | 48.85576, 2.28784 | node/3610838785 | model la-france-renaissante was made from a photo since rejected on the review page: needs a new photo and a remake |
| Lyon | statue |  | 48.86444, 2.32166 | way/54191271 | model lyon was made from a photo since rejected on the review page: needs a new photo and a remake |
| Maréchal Gallieni | statue | Jean Boucher | 48.85370, 2.31177 | way/103344097 | model marechal-gallieni was made from a photo since rejected on the review page: needs a new photo and a remake |
| Maréchal Hubert Lyautey | statue | Francois Cogne | 48.85377, 2.30981 | node/3723996979 | model marechal-hubert-lyautey was made from a photo since rejected on the review page: needs a new photo and a remake |
| Montaigne assis | statue |  | 48.84993, 2.34400 | node/1904888793 | model montaigne-assis was made from a photo since rejected on the review page: needs a new photo and a remake |
| Monument au Pape Jean-Paul II | statue | Zurab Tsereteli | 48.85248, 2.34960 | node/4631150053 | model monument-au-pape-jean-paul-ii was made from a photo since rejected on the review page: needs a new photo and a remake |
| Monument à Alexandre Ier de Yougoslavie et Pierre Ier de Serbie | statue |  | 48.86346, 2.26813 | way/573363031 | model monument-a-alexandre-ier-de-yougoslavie-et-pierre-ier-de-ser was made from a photo since rejected on the review page: needs a new photo and a remake |
| Monument à Watteau | statue | Henri-Désiré Gauquié | 48.84518, 2.33425 | node/3099606112 | model monument-a-watteau was made from a photo since rejected on the review page: needs a new photo and a remake |
| Monument à l'Amiral de Grasse | statue |  | 48.85987, 2.28782 | node/10081457485 | model monument-a-l-amiral-de-grasse was made from a photo since rejected on the review page: needs a new photo and a remake |
| Mort de Laïs | statue | Roland Mathieu-Meusnier | 48.86196, 2.32903 | node/5341863353 | model mort-de-lais was made from a photo since rejected on the review page: needs a new photo and a remake |
| Nymphes de la Seine avec les armes de Paris | statue | Georges Récipon | 48.86367, 2.31327 | node/6064833268 | model nymphes-de-la-seine-avec-les-armes-de-paris was made from a photo since rejected on the review page: needs a new photo and a remake |
| Pierre-Jean de Béranger | statue | Henri Lagriffoul | 48.86494, 2.36028 | node/3657641339 | model pierre-jean-de-beranger was made from a photo since rejected on the review page: needs a new photo and a remake |
| Saint-François-Régis Clet | statue |  | 48.84788, 2.32208 | node/10147417423 | model saint-francois-regis-clet was made from a photo since rejected on the review page: needs a new photo and a remake |
| Sainte Geneviève | statue | Paul Landowski | 48.85024, 2.35534 | node/4629141584 | model sainte-genevieve was made from a photo since rejected on the review page: needs a new photo and a remake |
| Simón Bolívar | statue |  | 48.86452, 2.31421 | way/952499300 | model simon-bolivar was made from a photo since rejected on the review page: needs a new photo and a remake |
| Sir Winston Churchill | statue | Jean Cardot | 48.86528, 2.31400 | way/77441386 | model sir-winston-churchill was made from a photo since rejected on the review page: needs a new photo and a remake |
| Statue de Dalida | statue |  | 48.88855, 2.33807 | node/5133346044 | model statue-de-dalida was made from a photo since rejected on the review page: needs a new photo and a remake |
| Stefan Zweig | statue |  | 48.84837, 2.33345 | node/3099604764 | model stefan-zweig was made from a photo since rejected on the review page: needs a new photo and a remake |
| Venus | statue |  | 48.84694, 2.33643 | node/3099206305 | model venus-488469-23364 was made from a photo since rejected on the review page: needs a new photo and a remake |
| Bossuet | sculpture |  | 48.85089, 2.33327 | node/2757845104 | model bossuet was made from a photo since rejected on the review page: needs a new photo and a remake |
| Cuvier | sculpture |  | 48.84450, 2.35693 | node/1125739790 | model cuvier was made from a photo since rejected on the review page: needs a new photo and a remake |
| Cyprian Norwid | sculpture | Aleksander Sliwa | 48.82816, 2.37721 | node/6987051304 | model cyprian-norwid was made from a photo since rejected on the review page: needs a new photo and a remake |
| Fontaine, Place des Grès | sculpture | Daniel Milhaud | 48.85897, 2.40594 | node/1151571164 | model fontaine-place-des-gres was made from a photo since rejected on the review page: needs a new photo and a remake |
| Guy-Crescent Fagon | sculpture |  | 48.84208, 2.35676 | node/1125739636 | model guy-crescent-fagon was made from a photo since rejected on the review page: needs a new photo and a remake |
| La Nuit | sculpture |  | 48.84395, 2.33700 | way/63745607 | model la-nuit-488439-23370 was made from a photo since rejected on the review page: needs a new photo and a remake |
| La Victoire ou l'Hommage à l'abolition de l'esclavage | sculpture | Yvan Maston | 48.87606, 2.36094 | node/13235344531 | model la-victoire-ou-l-hommage-a-l-abolition-de-l-esclavage was made from a photo since rejected on the review page: needs a new photo and a remake |
| Le Centaure | sculpture | César | 48.85192, 2.32957 | node/866466828 | model le-centaure was made from a photo since rejected on the review page: needs a new photo and a remake |
| Le cri, l'écrit | sculpture | Fabrice Hyber | 48.84624, 2.33903 | node/3099606111 | model le-cri-l-ecrit was made from a photo since rejected on the review page: needs a new photo and a remake |
| Monument à la Mission Flatters | sculpture |  | 48.82261, 2.33769 | way/79805328 | model monument-a-la-mission-flatters was made from a photo since rejected on the review page: needs a new photo and a remake |
| ONU Corée | sculpture | Roger Kressmann | 48.85394, 2.35662 | node/4523602718 | model onu-coree was made from a photo since rejected on the review page: needs a new photo and a remake |
| Retour de Chasse | sculpture | Antonin Carles | 48.86358, 2.33150 | node/5341852787 | model retour-de-chasse was made from a photo since rejected on the review page: needs a new photo and a remake |
| Statue du Maréchal Ney | sculpture | François Rude | 48.84004, 2.33634 | way/63844704 | model statue-du-marechal-ney was made from a photo since rejected on the review page: needs a new photo and a remake |
| Statue les Naufrages | sculpture |  | 48.82213, 2.33963 | node/10864611805 | model statue-les-naufrages was made from a photo since rejected on the review page: needs a new photo and a remake |
| The Welcoming Hands | sculpture | Louise Bourgeois | 48.86530, 2.32295 | node/4086219315 | model the-welcoming-hands was made from a photo since rejected on the review page: needs a new photo and a remake |
| Turenne enfant | sculpture | Lucien-Benoit Hercule | 48.86246, 2.36449 | node/428151169 | model turenne-enfant was made from a photo since rejected on the review page: needs a new photo and a remake |
| Charles Gounod | bust |  | 48.84334, 2.21990 | node/12812458578 | model charles-gounod-488433-22199 was made from a photo since rejected on the review page: needs a new photo and a remake |
| Charles Gounod | bust | Antonin Mercié | 48.87902, 2.30969 | way/68335800 | model charles-gounod was made from a photo since rejected on the review page: needs a new photo and a remake |
| Elie Wiesel | bust | Denis Chetboune | 48.86405, 2.36111 | node/11011417765 | model elie-wiesel was made from a photo since rejected on the review page: needs a new photo and a remake |
| Jean Moulin | bust |  | 48.82340, 2.24981 | node/2523782453 | model jean-moulin was made from a photo since rejected on the review page: needs a new photo and a remake |
| Monument commémoratif à Paul Huet | bust |  | 48.83904, 2.22127 | node/5741426787 | model monument-commemoratif-a-paul-huet was made from a photo since rejected on the review page: needs a new photo and a remake |
| Raoul Follereau | bust |  | 48.87634, 2.36400 | node/5519226589 | model raoul-follereau was made from a photo since rejected on the review page: needs a new photo and a remake |
| Tarass Chevtchenko | bust |  | 48.85470, 2.33082 | node/9743275919 | model tarass-chevtchenko was made from a photo since rejected on the review page: needs a new photo and a remake |

### Paris: given up in review (2)

Given up after attempts in review (notes from paris.json).

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Entourage à écusson Guimard | sculpture | Hector Guimard | 48.83087, 2.35482 | node/5313588576 | entourage-a-ecusson-guimard: given up in review; tries: already have this object |
| Édicule Guimard | sculpture | Hector Guimard | 48.85521, 2.34715 | way/996669195 | edicule-guimard: given up in review; tries: already have this object |

### Paris: rejected: bad model (18)

A model was made but rejected in review (override in data/statues/paris-img2glb-overrides.json).

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Ambroise Thomas | statue | Alexandre Falguière | 48.87933, 2.30982 | way/68335779 | ambroise-thomas: bad model (review r1: made from a print or portrait, fragments, or a slab fused in); tries: bad photo |
| Daphné | statue | Nicolas Coustou | 48.86299, 2.32763 | node/5341809810 | daphne: bad model (review r1: made from a print or portrait, fragments, or a slab fused in) |
| Diderot | statue | Jean Gautherin | 48.85339, 2.33436 | way/62299605 | diderot: bad model (review r1: made from a print or portrait, fragments, or a slab fused in); tries: bad photo |
| Harde de Cerfs | statue | Arthur Jacques Leduc | 48.84513, 2.33579 | way/62874916 | harde-de-cerfs: bad model (review r1: made from a print or portrait, fragments, or a slab fused in) |
| Hercule Farnese | statue | Giovanni Comino | 48.86309, 2.32823 | node/5341812795 | hercule-farnese: bad model (review r4); tries: missing head |
| Hippomene | statue | Guillaume Coustou the Elder | 48.86359, 2.32807 | node/5341809805 | hippomene: bad model (review r1: made from a print or portrait, fragments, or a slab fused in) |
| Hommage à Arago | statue | Jan Dibbets | 48.84556, 2.33648 | node/9587569634 | hommage-a-arago: bad model (review r4) |
| Jeanne d'Albret | statue | Jean-Louis Brian | 48.84639, 2.33810 | node/3099199085 | jeanne-d-albret: bad model (review r1: made from a print or portrait, fragments, or a slab fused in) |
| Luís de Camões | statue | Clara Menerès | 48.85940, 2.28706 | node/3066566738 | luis-de-camoes: bad model (review r4); tries: bad segmentation |
| À la mémoire de Théophile Alexandre Steinlen | statue |  | 48.88908, 2.33811 | node/8092261891 | a-la-memoire-de-theophile-alexandre-steinlen: bad model (review r1: made from a print or portrait, fragments, or a slab fused in) |
| Aux oubliées et oubliés ! | sculpture | Jean-Luc Verna | 48.85075, 2.36828 | node/12843775407 | aux-oubliees-et-oublies: bad model (review r1: made from a print or portrait, fragments, or a slab fused in) |
| Chevalier de La Barre | sculpture | Emmanuel Ball | 48.88600, 2.34157 | node/2422037552 | chevalier-de-la-barre: bad model (review r1: made from a print or portrait, fragments, or a slab fused in) |
| Horizons suspendus | sculpture | Dominique Labauvie | 48.88555, 2.37266 | node/2534652214 | horizons-suspendus: bad model (review r4) |
| L'Arbre Neuronal | sculpture | Marc Vellay | 48.85414, 2.32526 | node/13758998803 | l-arbre-neuronal: bad model (review r3) |
| L'Arbre des voyelles | sculpture | Giuseppe Penone | 48.86294, 2.32611 | way/96156151 | l-arbre-des-voyelles: bad model (review r4); tries: model is a flat box  |
| La Grande Musicienne | sculpture | Henri Laurens | 48.86391, 2.32481 | node/5342394895 | la-grande-musicienne: bad model (review r3) |
| Édicule Guimard | sculpture | Hector Guimard | 48.86906, 2.38042 | way/1226581020 | edicule-guimard-488691-23804: bad model (review r4) |
| Ronsard | bust |  | 48.84903, 2.34635 | node/3370212881 | ronsard: bad model (review r4) |

### Paris: rejected: wrong photo (7)

Rejected: the source photo showed something else.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Albert Ier de Belgique | statue | Armand Martial | 48.86461, 2.31828 | way/92316083 | albert-ier-de-belgique: its source photo is the Brussels statue (Kunstberg), not the Paris one |
| Flore Farnèse | statue | Antoine André | 48.86223, 2.32760 | node/2165181098 | flore-farnese: the same model as flore-farnese-raon (one photo for several works): which it shows is unchecked |
| Léon Blum | statue |  | 48.85830, 2.37984 | node/12782550250 | leon-blum: photo shows something else (sizes reader) |
| L'Homme | sculpture | Pierre Traverse | 48.86156, 2.28912 | node/2680395469 | l-homme: the same model as hercule-et-le-taureau-de-crete (one photo for several works): which it shows is unchecked |
| Le Passe-Muraille | sculpture | Jean Marais | 48.88754, 2.33807 | node/4379056701 | le-passe-muraille: photo shows something else (sizes reader) |
| Les Mangoustes de Beauvais | sculpture | Stefan Rinck | 48.85418, 2.32511 | node/13758986074 | les-mangoustes-de-beauvais: photo shows something else (sizes reader) |
| Les Trois Ombres | sculpture | Rodin | 48.85551, 2.31637 | way/278789668 | les-trois-ombres: photo shows something else (sizes reader) |

### Paris: rejected: other (1)

Rejected in review for another reason.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Monument du Corps expéditionnaire russe | statue |  | 48.86443, 2.31073 | node/8815952820 | monument-du-corps-expeditionnaire-russe: flat slab, no figures (sizes reader) |

### Paris: skipped at placement (7)

A model exists but tools/img2glb-statues.ts skipped it when placing (reason given).

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Cariatide à l'urne | statue | Auguste Rodin | 48.85519, 2.31553 | node/13667364119 | cariatide-a-l-urne: the name says relief/façade piece, not a free-standing statue |
| Cariatide à la pierre | statue | Auguste Rodin | 48.85512, 2.31611 | node/13667335742 | cariatide-a-la-pierre: the name says relief/façade piece, not a free-standing statue |
| Cariatide à l'urne | sculpture | Rodin | 48.85503, 2.31548 | node/6796052296 | cariatide-a-l-urne: the name says relief/façade piece, not a free-standing statue |
| Cariatide à la pierre | sculpture | Rodin | 48.85496, 2.31607 | node/6796052297 | cariatide-a-la-pierre: the name says relief/façade piece, not a free-standing statue |
| Le lion, gardien du Jardin des plantes | sculpture | Alfred Jacquemart | 48.84369, 2.35551 | node/1107054357 | le-lion-gardien-du-jardin-des-plantes: already in paris-statues.json: jdp-lions-west (on Fontaine aux lions du Jardin des plantes) |
| Statue équestre de Louis XIV | sculpture | François-Joseph Bosio | 48.86575, 2.34116 | way/368793311 | on a roundabout island (a generic roundabout monument stands in); statue-equestre-de-louis-xiv: drawn by the landmark "Louis XIV — Place des Victoires" |
| (unnamed) | statue |  | 48.87540, 2.31951 | node/12729264496 | statue-equestre-de-jeanne-d-arc: already in paris-statues.json: jeanne-augustin-equestre (on Jeanne d'Arc équestre (place Saint-Augustin)) |

### Paris: placed but not matched (23)

A model is placed, but more than 6 m from the OSM point: the generic figure probably still stands beside it.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Flore | statue |  | 48.84654, 2.33783 | node/3099607379 | model flore is placed, but not within 6 m of this OSM point: check its position |
| Les Lions | statue | Jean Baptiste Henraux | 48.84573, 2.33678 | node/2047063911 | model les-lions is placed, but not within 6 m of this OSM point: check its position |
| Pierre de Wissant | sculpture | Rodin | 48.85491, 2.31627 | node/6796052295 | model pierre-de-wissant is placed, but not within 6 m of this OSM point: check its position |
| Pierre de Wissant | sculpture | Rodin | 48.85493, 2.31644 | way/279114996 | model pierre-de-wissant is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86257, 2.32984 | node/830365593 | model la-misere is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86334, 2.32944 | node/830365705 | GLB le-centaur-nessus-enlevant-dejanire, 10 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86319, 2.32874 | node/830365843 | model le-serment-de-spartacus is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86279, 2.33001 | node/830365844 | model cain-venant-de-tuer-son-frere-abel is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86329, 2.32931 | node/830365915 | GLB le-centaur-nessus-enlevant-dejanire, 8 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86320, 2.32889 | node/830365947 | model le-serment-de-spartacus is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.84342, 2.36363 | node/1125739593 | GLB stegosaure, 14 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86242, 2.32915 | node/2165181099 | GLB le-bon-samaritain, 9 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86247, 2.32927 | node/2165181100 | GLB le-bon-samaritain, 8 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86252, 2.32884 | node/2165181102 | GLB alexandre-combattant, 9 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86256, 2.32969 | node/2165181103 | model la-misere is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86261, 2.32881 | node/2165181105 | GLB alexandre-combattant, 8 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86287, 2.32992 | node/2165181109 | model cain-venant-de-tuer-son-frere-abel is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86289, 2.32866 | node/2165181110 | model medee is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86297, 2.32858 | node/2165181111 | model medee is placed, but not within 6 m of this OSM point: check its position |
| (unnamed) | sculpture |  | 48.86315, 2.32977 | node/2165181114 | GLB thesee-combattant-le-minotaure, 8 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86325, 2.32975 | node/2165181115 | GLB thesee-combattant-le-minotaure, 10 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86298, 2.31395 | node/11112345643 | GLB la-france-a-la-renaissance, 12 m off: the generic figure probably still stands beside it |
| (unnamed) | sculpture |  | 48.86438, 2.31408 | node/11112603688 | GLB la-france-de-charlemagne, 13 m off: the generic figure probably still stands beside it |

## La Défense

### La Défense: unnamed (7)

OSM gives no name; the statue list only took named works, so nobody looked for photos.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| (unnamed) | statue |  | 48.89348, 2.22380 | node/5531586768 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.89348, 2.22388 | node/5531586769 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.89357, 2.22393 | node/5531586772 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.88416, 2.23694 | node/10172273438 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.88691, 2.24511 | node/11418357017 | on a roundabout island (a generic roundabout monument stands in); unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.89473, 2.24107 | node/12726552729 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.89132, 2.22958 | way/712259121 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |

## Versailles

### Versailles: no photo (98)

The photo search (tools/paris-statues.ts, Wikimedia Commons by category or geotag within 200 m) found nothing usable.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Achille à Scyros | statue | Vigier | 48.80681, 2.11200 | node/1385957819 | no usable photograph found (achille-a-scyros/ has none) |
| Amazone | statue | Buirette | 48.80672, 2.11236 | node/1385957749 | no usable photograph found (amazone/ has none) |
| Apollon à la Lyre | statue |  | 48.80826, 2.11024 | node/5158712524 | no usable photograph found (apollon-a-la-lyre/ has none) |
| Artemise | statue | Armand Lefebvre;Desjardins | 48.80714, 2.11221 | node/1385957999 | no usable photograph found (artemise/ has none) |
| Cléopâtre Mourant | statue | Jean-Baptiste Goy | 48.80853, 2.10932 | node/5158726721 | no usable photograph found (cleopatre-mourant/ has none) |
| Cyparisse | statue | Flamen | 48.80704, 2.11256 | node/1385957965 | no usable photograph found (cyparisse/ has none) |
| Cérès Mattei, dite aussi Faustine | statue | François Lespingola | 48.80939, 2.12172 | node/12847273676 | no usable photograph found (ceres-mattei-dite-aussi-faustine/ has none) |
| Faune au Chevreau | statue |  | 48.80634, 2.11377 | node/1385957215 | no usable photograph found (faune-au-chevreau-488063-21138/ has none) |
| Gladiateur combattant | statue | Nicolas Coustou | 48.80315, 2.11685 | node/1385954928 | no usable photograph found (gladiateur-combattant/ has none) |
| Hercule et Télèphe | statue |  | 48.80667, 2.11397 | node/1385957717 | no usable photograph found (hercule-et-telephe/ has none) |
| Junon | statue |  | 48.80644, 2.11486 | node/1385957295 | no usable photograph found (junon-488064-21149/ has none) |
| Junon Cesi, dite aussi Bérénice | statue | François Lespingola | 48.80888, 2.12369 | node/12847273675 | no usable photograph found (junon-cesi-dite-aussi-berenice/ has none) |
| L'hiver | statue | François Girardon | 48.80661, 2.12074 | node/1385957677 | no usable photograph found (l-hiver-girardon/ has none) |
| L'été | statue | Hutinot | 48.80667, 2.12052 | node/1385957721 | no usable photograph found (l-ete-hutinot/ has none) |
| La Fidélité | statue | Armand Lefebvre | 48.80600, 2.11506 | node/1385956926 | no usable photograph found (la-fidelite/ has none) |
| La Fourberie | statue | Le Conte | 48.80633, 2.11524 | node/1385957203 | no usable photograph found (la-fourberie/ has none) |
| Laocoon | statue |  | 48.81633, 2.10520 | node/3660683598 | no usable photograph found (laocoon/ has none) |
| Leucothée | statue | Rayol | 48.80733, 2.11351 | node/1385958086 | no usable photograph found (leucothee/ has none) |
| Molière | statue | Xavier Veilhan | 48.80009, 2.12800 | node/9789880345 | no usable photograph found (moliere-veilhan/ has none) |
| Personnage romain | statue |  | 48.80841, 2.10970 | node/5158726621 | no usable photograph found (personnage-romain/ has none) |
| Statue de Jean-Baptiste de la Quintinie | statue |  | 48.79909, 2.12137 | node/366702541 | no usable photograph found (statue-de-jean-baptiste-de-la-quintinie/ has none) |
| Statue de Le Nôtre | statue |  | 48.80548, 2.14118 | way/127612020 | no usable photograph found (statue-de-le-notre/ has none) |
| Vénus Médicis | statue |  | 48.80677, 2.11359 | node/1385957790 | no usable photograph found (venus-medicis/ has none) |
| statue de l'Abbé de l'Epée | statue |  | 48.79863, 2.12400 | node/2456601097 | no usable photograph found (statue-de-l-abbe-de-l-epee/ has none) |
| ANCHIMOLE, DIT AUSSI MORPHÉE | sculpture | Nicolas Poussin | 48.80555, 2.11480 | node/11150667053 | no usable photograph found (anchimole-dit-aussi-morphee/ has none) |
| Achéloüs | sculpture | Simon Mazière | 48.80547, 2.11594 | node/1385956126 | no usable photograph found (achelous/ has none) |
| Adrastée | sculpture |  | 48.80692, 2.11590 | node/1386900288 | no usable photograph found (adrastee/ has none) |
| Afonso Henrique Le Conquérent | sculpture | Jano Aão Gutileiro | 48.80082, 2.12985 | node/3825613302 | no usable photograph found (afonso-henrique-le-conquerent/ has none) |
| Antinoüs du Belvédère | sculpture |  | 48.80554, 2.11159 | node/1385956150 | no usable photograph found (antinous-du-belvedere-488055-21116/ has none) |
| Aruncus | sculpture |  | 48.80503, 2.11422 | node/12604031678 | no usable photograph found (aruncus/ has none) |
| BACCHANTE, DITE AUSSI POMONE | sculpture | Pierre Laviron | 48.80559, 2.11495 | node/11150667054 | no usable photograph found (bacchante-dite-aussi-pomone/ has none) |
| Bacchus | sculpture | Louis-Aimé Lejeune | 48.80819, 2.11054 | node/5158712523 | no usable photograph found (bacchus-lejeune/ has none) |
| Castor et Pollux | sculpture | Antoine Coysevox | 48.80557, 2.11594 | node/1385956159 | no usable photograph found (castor-et-pollux/ has none) |
| Circlè | sculpture | Laurent Magnier | 48.80499, 2.11576 | node/11150667048 | no usable photograph found (circle/ has none) |
| Empereur romain | sculpture |  | 48.80812, 2.11086 | node/10151369327 | no usable photograph found (empereur-romain/ has none) |
| Faune à la Flûte | sculpture | Simon Hurtrelle | 48.80634, 2.11830 | node/2334432669 | no usable photograph found (faune-a-la-flute/ has none) |
| Faustine | sculpture | Regnaudin | 48.80649, 2.11778 | node/1385957323 | no usable photograph found (faustine/ has none) |
| Femme à l’enfant | sculpture |  | 48.80697, 2.10909 | node/12604127529 | no usable photograph found (femme-a-l-enfant/ has none) |
| Ganymède et Zeus | sculpture |  | 48.80669, 2.11702 | node/1385957733 | no usable photograph found (ganymede-et-zeus/ has none) |
| Génie conduisant un dragon marin | sculpture | Edmé Bouchardon | 48.80830, 2.12341 | node/6283632485 | no usable photograph found (genie-conduisant-un-dragon-marin/ has none) |
| Génocide de Arméniens de 1915 | sculpture |  | 48.80086, 2.12954 | node/3825613305 | no usable photograph found (genocide-de-armeniens-de-1915/ has none) |
| HERCULE, DIT AUSSI VERTUMNE | sculpture | Nicolas Poussin | 48.80549, 2.11501 | node/11150667055 | no usable photograph found (hercule-dit-aussi-vertumne/ has none) |
| Hercule | sculpture | René Grégoire | 48.80704, 2.10878 | node/12604127530 | no usable photograph found (hercule-gregoire/ has none) |
| Hercule Commode | sculpture | Coustou | 48.80655, 2.11753 | node/1385957353 | no usable photograph found (hercule-commode/ has none) |
| Hercule Mazarin | sculpture |  | 48.80690, 2.10938 | node/12604127528 | no usable photograph found (hercule-mazarin/ has none) |
| Hercule au serpent | sculpture | Poussin | 48.80523, 2.11490 | node/9827823217 | no usable photograph found (hercule-au-serpent/ has none) |
| Junon | sculpture |  | 48.80711, 2.10849 | node/12604127531 | no usable photograph found (junon-488071-21085/ has none) |
| L'abondance | sculpture |  | 48.80712, 2.11604 | node/1386900305 | no usable photograph found (l-abondance-488071-21160/ has none) |
| La Clarté | sculpture | Lazzaro Baldi | 48.80833, 2.10994 | node/5829770985 | no usable photograph found (la-clarte/ has none) |
| Le Couple | sculpture | Jano Ayrel | 48.80089, 2.12974 | node/3825613306 | no usable photograph found (le-couple/ has none) |
| Le Gladiateur mourant Ludovisi | sculpture | Monier | 48.80507, 2.11600 | node/1385955995 | no usable photograph found (le-gladiateur-mourant-ludovisi/ has none) |
| Le Poème Lyrique | sculpture | Tuby | 48.80476, 2.11804 | node/1385955876 | no usable photograph found (le-poeme-lyrique/ has none) |
| Le Poéme pastoral | sculpture | Pierre Granier | 48.80665, 2.11951 | node/1385957703 | no usable photograph found (le-poeme-pastoral/ has none) |
| L’Hiver | sculpture | Jean-Baptiste Théodon | 48.80577, 2.11468 | node/12604031677 | no usable photograph found (l-hiver-theodon/ has none) |
| Mercure | sculpture |  | 48.80911, 2.11701 | node/1410096037 | no usable photograph found (mercure-488091-21170/ has none) |
| Minerve | sculpture | Guidi | 48.80528, 2.11489 | node/6943751406 | no usable photograph found (minerve-guidi/ has none) |
| Méléagre | sculpture |  | 48.80568, 2.11188 | node/1385956384 | no usable photograph found (meleagre/ has none) |
| Pandore | sculpture | Pierre Legros | 48.80530, 2.11584 | node/1385956100 | no usable photograph found (pandore/ has none) |
| Personnage romain | sculpture |  | 48.80676, 2.11000 | node/12604127526 | no usable photograph found (personnage-romain-488068-21100/ has none) |
| Platon | sculpture | Joseph Rayol | 48.80503, 2.11567 | node/11150667047 | no usable photograph found (platon/ has none) |
| Podalire | sculpture |  | 48.80740, 2.11568 | node/12604000123 | no usable photograph found (podalire/ has none) |
| Pomone | sculpture | Nicolas Poussin | 48.80545, 2.11487 | node/11150667052 | no usable photograph found (pomone-poussin/ has none) |
| Taridate | sculpture | Antoine André | 48.80464, 2.11752 | node/4267057847 | no usable photograph found (taridate/ has none) |
| Uranie | sculpture |  | 48.80662, 2.11727 | node/1385957680 | no usable photograph found (uranie-488066-21173/ has none) |
| Vénus Callipyge | sculpture | Jean-Jacques Clérion | 48.80461, 2.11725 | node/4267057846 | no usable photograph found (venus-callipyge-clerion/ has none) |
| Agrippine | bust |  | 48.81698, 2.10462 | node/6920526585 | no usable photograph found (agrippine/ has none) |
| Alexandre le Grand | bust |  | 48.80569, 2.11147 | node/1385956399 | no usable photograph found (alexandre-le-grand/ has none) |
| Alexandre le Grand | bust |  | 48.81699, 2.10479 | node/2053327521 | no usable photograph found (alexandre-le-grand-488170-21048/ has none) |
| Antonin | bust |  | 48.81665, 2.10487 | node/6920515040 | no usable photograph found (antonin/ has none) |
| Caracalla | bust |  | 48.81696, 2.10452 | node/6920526587 | no usable photograph found (caracalla/ has none) |
| Claude | bust |  | 48.81684, 2.10488 | node/6920526592 | no usable photograph found (claude/ has none) |
| Cléopatre/Lucrèce | bust |  | 48.81683, 2.10418 | node/6920515043 | no usable photograph found (cleopatre-lucrece/ has none) |
| Didon | bust |  | 48.81651, 2.10485 | node/6920515037 | no usable photograph found (didon-488165-21048/ has none) |
| Démostène | bust |  | 48.81693, 2.10483 | node/6920526589 | no usable photograph found (demostene/ has none) |
| Esculape | bust |  | 48.81644, 2.10483 | node/6920515034 | no usable photograph found (esculape/ has none) |
| Faune | bust |  | 48.81932, 2.11230 | node/7107780600 | no usable photograph found (faune-488193-21123/ has none) |
| Femme Romaine | bust |  | 48.81645, 2.10482 | node/6920515035 | no usable photograph found (femme-romaine-488164-21048/ has none) |
| Femme Romaine | bust |  | 48.81675, 2.10403 | node/6920515047 | no usable photograph found (femme-romaine-488168-21040/ has none) |
| Femme romaine | bust |  | 48.81661, 2.10487 | node/6920515039 | no usable photograph found (femme-romaine/ has none) |
| Femme, dite à tort l'Europe | bust |  | 48.81694, 2.10448 | node/6920526588 | no usable photograph found (femme-dite-a-tort-l-europe/ has none) |
| Hadrien | bust |  | 48.81680, 2.10412 | node/6920515044 | no usable photograph found (hadrien/ has none) |
| Hadrien, dit à tort Antonin le Pieux | bust |  | 48.80586, 2.11164 | node/1385956535 | no usable photograph found (hadrien-dit-a-tort-antonin-le-pieux/ has none) |
| Hannibal, dit à tort Octavien | bust |  | 48.80553, 2.11199 | node/1385956148 | no usable photograph found (hannibal-dit-a-tort-octavien/ has none) |
| Jeune Romain | bust |  | 48.81676, 2.10405 | node/6920515046 | no usable photograph found (jeune-romain/ has none) |
| L'Afrique | bust |  | 48.81697, 2.10457 | node/6920526586 | no usable photograph found (l-afrique-488170-21046/ has none) |
| L'Afrique | bust |  | 48.81680, 2.10488 | node/6920526593 | no usable photograph found (claude/ has none) |
| L'Amérique | bust |  | 48.81677, 2.10409 | node/6920515045 | no usable photograph found (l-amerique-488168-21041/ has none) |
| L'Asie | bust |  | 48.81690, 2.10485 | node/6920526590 | no usable photograph found (l-asie-488169-21049/ has none) |
| L'Europe | bust |  | 48.81647, 2.10483 | node/6920515036 | no usable photograph found (l-europe-488165-21048/ has none) |
| Marc Aurèle | bust |  | 48.80536, 2.11182 | node/1385956106 | no usable photograph found (marc-aurele/ has none) |
| Mithridate | bust |  | 48.81656, 2.10486 | node/6920515038 | no usable photograph found (mithridate/ has none) |
| Néron jeune, dit à tort Géta | bust |  | 48.81687, 2.10428 | node/6920515041 | no usable photograph found (neron-jeune-dit-a-tort-geta/ has none) |
| Personnage antique, dit à tort Hannibal | bust |  | 48.80547, 2.11205 | node/1385956127 | no usable photograph found (personnage-antique-dit-a-tort-hannibal/ has none) |
| Personnage romain, dit à tort Septime Sévère | bust |  | 48.80580, 2.11171 | node/1385956491 | no usable photograph found (personnage-romain-dit-a-tort-septime-severe/ has none) |
| Scipion | bust |  | 48.81698, 2.10467 | node/6920515084 | no usable photograph found (scipion/ has none) |
| Vitellius | bust |  | 48.81685, 2.10423 | node/6920515042 | no usable photograph found (vitellius/ has none) |
| Vitellius | bust |  | 48.81687, 2.10487 | node/6920526591 | no usable photograph found (claude/ has none) |
| (unnamed) | sculpture |  | 48.80531, 2.11495 | node/11150667051 | no usable photograph found (minerve-guidi/ has none) |

### Versailles: unnamed (18)

OSM gives no name; the statue list only took named works, so nobody looked for photos.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| (unnamed) | statue |  | 48.80501, 2.11696 | node/1385955973 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.80506, 2.11731 | node/1385955989 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.80601, 2.11789 | node/1385956922 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.80620, 2.11772 | node/1385957009 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.81764, 2.09864 | node/6920526624 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80463, 2.11028 | node/1385955809 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80804, 2.11687 | node/1410095735 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80811, 2.11639 | node/1410095764 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80837, 2.11551 | node/1410095860 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80846, 2.11723 | node/1410095897 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80855, 2.11561 | node/1410095924 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80887, 2.11744 | node/1410096000 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80918, 2.11601 | node/1410096092 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80927, 2.11592 | node/1410096116 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80929, 2.11334 | node/1410096125 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80956, 2.11411 | node/1410096174 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.81482, 2.10775 | node/11151248189 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.81479, 2.10763 | node/11151248190 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |

### Versailles: photos, never modelled (2)

Photographs were gathered but the work never went into an img2glb review batch.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Vénus Richelieu | statue | Pierre Legros | 48.80611, 2.11466 | node/1385956979 | 2 photo(s) in venus-richelieu/ but never put in a review batch |
| Vertumne | bust | Étienne Le Hongre | 48.80786, 2.11147 | node/2334433158 | 3 photo(s) in vertumne-hongre/ but never put in a review batch |

### Versailles: photo rejected in review (12)

A model was made, but from a photo later rejected on the review page (a painting, the wrong work, a poor shot); the pipeline will not size or publish it until it is remade from a new photo.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Acis | statue | Jean-Baptiste Tuby | 48.80744, 2.11322 | node/1385958180 | model acis was made from a photo since rejected on the review page: needs a new photo and a remake |
| Ino et Mélicerte | statue | Pierre Granier | 48.80693, 2.11139 | node/1385957902 | model ino-et-melicerte was made from a photo since rejected on the review page: needs a new photo and a remake |
| L'Amérique | statue | Gilles Guérin | 48.80674, 2.12029 | node/1385957751 | model l-amerique was made from a photo since rejected on the review page: needs a new photo and a remake |
| Lazare Hoche | statue |  | 48.80606, 2.12785 | way/48854324 | model lazare-hoche was made from a photo since rejected on the review page: needs a new photo and a remake |
| Silène portant Bacchus | statue |  | 48.80797, 2.11144 | node/1385958956 | model silene-portant-bacchus-488080-21114 was made from a photo since rejected on the review page: needs a new photo and a remake |
| Bacchus | sculpture | Granier | 48.80642, 2.11805 | node/2334432681 | model bacchus-granier was made from a photo since rejected on the review page: needs a new photo and a remake |
| Feu | sculpture | Nicolas Dossier | 48.80467, 2.11778 | node/4267057849 | model feu was made from a photo since rejected on the review page: needs a new photo and a remake |
| La Nuit | sculpture | Jean Raon | 48.80636, 2.11933 | node/1385957225 | model la-nuit-raon was made from a photo since rejected on the review page: needs a new photo and a remake |
| Le colérique | sculpture |  | 48.80684, 2.12108 | node/1385957840 | model le-colerique was made from a photo since rejected on the review page: needs a new photo and a remake |
| Mercure | sculpture | Mélo | 48.80481, 2.11645 | node/1385955899 | model mercure was made from a photo since rejected on the review page: needs a new photo and a remake |
| Mercure | sculpture | Corneille Van Clève | 48.80512, 2.11573 | node/10948895425 | model mercure was made from a photo since rejected on the review page: needs a new photo and a remake |
| Pan | sculpture | Domenico Guidi | 48.80695, 2.11597 | node/12598283732 | model pan-guidi was made from a photo since rejected on the review page: needs a new photo and a remake |

### Versailles: rejected: wrong photo (11)

Rejected: the source photo showed something else.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Flore Farnèse | statue | Jean Raon | 48.80422, 2.10987 | node/1385955521 | flore-farnese-raon: the same model as flore-farnese (one photo for several works): which it shows is unchecked |
| Le Mélancolique | statue | Michel de la Perdrix | 48.80587, 2.11873 | node/1385956538 | le-melancolique: photo shows something else (sizes reader) |
| Le Point du Jour | statue | Legros | 48.80733, 2.11341 | node/1385958089 | le-point-du-jour: photo shows something else (sizes reader) |
| Silène portant Bacchus | statue | Simon Mazière | 48.80466, 2.11698 | node/4267057848 | silene-portant-bacchus: photo shows a bearded head, not the group (sizes reader) |
| Antinoüs | sculpture | Pierre Le Gros | 48.80474, 2.11671 | node/1385955866 | antinous: the same model as antinous-gros, apollon-du-belvedere-mazeline, uranie (one photo for several works): which it shows is unchecked |
| Antinoüs | sculpture | Pierre Le Gros | 48.80606, 2.11862 | node/1385956945 | antinous-gros: the same model as antinous, apollon-du-belvedere-mazeline, uranie (one photo for several works): which it shows is unchecked |
| Apollon du Belvédère | sculpture | Pierre Mazeline | 48.80495, 2.11594 | node/2040723418 | apollon-du-belvedere-mazeline: the same model as antinous, antinous-gros, uranie (one photo for several works): which it shows is unchecked |
| Tigrane | sculpture | Mathieu Lespagnandelle | 48.80620, 2.11847 | node/1385957013 | tigrane: the same model as le-melancolique (one photo for several works): which it shows is unchecked |
| Uranie | sculpture | Martin Cartier | 48.80488, 2.11620 | node/1385955934 | uranie: the same model as antinous, antinous-gros, apollon-du-belvedere-mazeline (one photo for several works): which it shows is unchecked |
| Isocrate | bust | Pierre Granier | 48.80687, 2.11946 | node/1385957869 | isocrate: the same model as ulysse (one photo for several works): which it shows is unchecked |
| Ulysse | bust | Philippe_Magnier | 48.80695, 2.11986 | node/1388348794 | ulysse: the same model as isocrate (one photo for several works): which it shows is unchecked |

### Versailles: Versailles: model held back (44)

A model exists, but tools/img2glb-statues.ts skips everything west of lon 2.2 ("Versailles: out of scope for now"). Lifting that would place these.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Amphitrite | statue | Jacques Bourdet;Nicolas Massé;Michel Anguier | 48.80768, 2.11354 | node/1385958812 | model amphitrite exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Apollon | statue |  | 48.80401, 2.11324 | node/1385955389 | model apollon-488040-21132 exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Arion | statue | Jean Raon | 48.80757, 2.11372 | node/1385958650 | model arion exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Aristée et Protée | statue | Sébastien Slodtz | 48.80733, 2.11164 | node/1385958093 | model aristee-et-protee exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Bacchus | statue |  | 48.80656, 2.11054 | node/10955686455 | model bacchus exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Callisto | statue | Anselme Flamen | 48.80750, 2.11374 | node/1385958608 | model callisto exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Didon | statue | Jean-Baptiste Poultier | 48.80644, 2.11339 | node/1385957298 | model didon exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Femme drapée | statue |  | 48.80359, 2.11269 | node/1385955060 | model femme-drapee exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Galatée | statue | Jean-Baptiste Tuby | 48.80769, 2.11343 | node/1385958815 | model galatee exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Hercule Farnèse | statue | Jean Cornu | 48.80511, 2.11042 | node/1385956014 | model hercule-farnese-cornu exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| L'Aurore | statue | Philippe Magnier | 48.80751, 2.11320 | node/1385958619 | model l-aurore-magnier exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| L'Automne | statue | Thomas Regnaudin | 48.80680, 2.12005 | node/1385957801 | model l-automne exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| La Renommée du Roi | statue | Domenico Guidi | 48.80959, 2.12296 | node/6920741880 | model la-renommee-du-roi exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Milon de Crotone | statue | Pierre Puget | 48.80580, 2.11571 | node/1385956494 | model milon-de-crotone exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Nymphe à la coquille Borghèse | statue | Antoine Coysevox;Auguste Suchetet | 48.80657, 2.11693 | node/1385957363 | model nymphe-a-la-coquille-borghese exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Paetus et Arria Ludovisi | statue | François Lespingola | 48.80625, 2.11636 | node/1385957027 | model paetus-et-arria-ludovisi exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Persée et Andromède | statue | Pierre Puget | 48.80619, 2.11593 | node/1385957010 | model persee-et-andromede exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Statue de Jules Hardouin-Mansart | statue |  | 48.80589, 2.14119 | way/74625218 | model statue-de-jules-hardouin-mansart exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Statue équestre de Louis XIV | statue | Pierre Cartellier;Louis Petitot | 48.80329, 2.12598 | way/124861532 | model statue-equestre-de-louis-xiv-cartellier exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Statue équestre de Louis XIV sous les traits de Marcus Curtius | statue | Bernin et Girardon | 48.79391, 2.11330 | node/13250002211 | model statue-equestre-de-louis-xiv-sous-les-traits-de-marcus-curti exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Vénus | statue |  | 48.80372, 2.11306 | node/1385955147 | model venus-488037-21131 exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Bacchus | sculpture | Robert Le Lorrain | 48.80682, 2.10970 | node/12604127527 | model bacchus exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Faune | sculpture | Domenico Guidi | 48.80687, 2.11592 | node/12598283731 | model faune exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Flore | sculpture | Lacroix | 48.80719, 2.11578 | node/1386900307 | model flore-lacroix exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| L'Afrique | sculpture | Jean Cornu;Sibrayque | 48.80621, 2.11925 | node/1385957016 | model l-afrique-cornu exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| L'Europe | sculpture | Pierre Mazeline | 48.80607, 2.11916 | node/1385956953 | model l-europe-mazeline exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| La Terre | sculpture | Benoît Massou | 48.80650, 2.11942 | node/1385957325 | model la-terre-massou exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Le sanguin | sculpture | Jouvenet | 48.80674, 2.12142 | node/1385957756 | model le-sanguin exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Apollon | bust |  | 48.80575, 2.11141 | node/1385956447 | model apollon-488058-21114 exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Appolonius | bust | Barthélémy de Mélo | 48.80678, 2.11950 | node/1385957908 | model appolonius exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Bacchante | bust | Jean Dedieu | 48.80648, 2.11657 | node/1385957307 | model bacchante exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Bacchus | bust | Jean Degoullons;Jean Raon | 48.80666, 2.11090 | node/1385957712 | model bacchus exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Cérès | bust | Jean-Baptiste Poultier | 48.80673, 2.11683 | node/6920741881 | model ceres exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Diogène | bust | Matthieu Lespagnandelle | 48.80676, 2.11673 | node/1385957815 | model diogene exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Faune | bust | Jacques Houzeau | 48.80666, 2.11666 | node/1385957675 | model faune exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Flore | bust | Marc Arcis;Simon Mazière | 48.80672, 2.11110 | node/1385957743 | model flore-arcis exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Hercule | bust | Louis Le Conte | 48.80631, 2.11646 | node/1385957195 | model hercule exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Junon | bust | Jean-Jacques Clérion | 48.80775, 2.11159 | node/2334433157 | model junon exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Jupiter | bust | Jean-Jacques Clérion | 48.80762, 2.11165 | node/1385958700 | model jupiter exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Lysias | bust | Jean Dedieu | 48.80700, 2.11965 | node/1385957936 | model lysias exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Pan | bust | Simon Mazière | 48.80681, 2.11126 | node/1385957816 | model pan-maziere exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Pomone | bust | Étienne Le Hongre | 48.80663, 2.11068 | node/10955350308 | model pomone-hongre exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Syrinx | bust | Simon Mazière | 48.80748, 2.11169 | node/1385958592 | model syrinx exists; img2glb-statues.ts skips Versailles ("out of scope for now") |
| Théophraste | bust | Simon Hurtrelle | 48.80695, 2.11952 | node/1385957911 | model theophraste exists; img2glb-statues.ts skips Versailles ("out of scope for now") |

### Versailles: never surveyed (2)

This area was never surveyed for statues.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Ferdinand de Lesseps | statue |  | 48.80731, 2.14722 | node/9833696185 | never looked for (no survey of this area) |
| Louis Pasteur | statue |  | 48.83090, 2.17742 | node/1786694885 | never looked for (no survey of this area) |

## Other regions

### Other regions: no photo (27)

The photo search (tools/paris-statues.ts, Wikimedia Commons by category or geotag within 200 m) found nothing usable.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Apollon | statue |  | 48.83800, 2.21147 | node/5457941560 | no usable photograph found (apollon-488380-22115/ has none) |
| Astrid, Reine des Belges (1905 - 1935) | statue | R. Couveirgnes | 48.81932, 2.34066 | node/10034843816 | no usable photograph found (astrid-reine-des-belges-1905-1935/ has none) |
| Bacchus | statue |  | 48.83671, 2.21212 | node/5457941562 | no usable photograph found (bacchus-488367-22121/ has none) |
| Cérès | statue |  | 48.83674, 2.21133 | node/5457946538 | no usable photograph found (ceres-488367-22113/ has none) |
| Flore | statue |  | 48.83792, 2.21113 | node/5457941559 | no usable photograph found (flore-488379-22111/ has none) |
| Hercule | statue |  | 48.83668, 2.21169 | node/5457941561 | no usable photograph found (hercule-488367-22117/ has none) |
| Hippomène et Atalante | statue |  | 48.83771, 2.21557 | node/5457933338 | no usable photograph found (hippomene-et-atalante/ has none) |
| Jules Bastien-Lepage | statue | Auguste Rodin | 48.82563, 2.21718 | node/1415194162 | no usable photograph found (jules-bastien-lepage/ has none) |
| Jupiter | statue |  | 48.83708, 2.21062 | node/5457933337 | no usable photograph found (jupiter-488371-22106/ has none) |
| Le Défi du soleil | statue | Gérard Garouste | 48.83609, 2.21603 | node/5928368775 | no usable photograph found (le-defi-du-soleil/ has none) |
| Le Second Versant de la Vie | statue | Henri-Edouard Vernhes | 48.83915, 2.21745 | node/13045893665 | no usable photograph found (le-second-versant-de-la-vie/ has none) |
| Le Soir | statue |  | 48.83920, 2.21713 | node/13045893664 | no usable photograph found (le-soir/ has none) |
| Lion de Médicis | statue |  | 48.83695, 2.21222 | node/5457933340 | no usable photograph found (lion-de-medicis/ has none) |
| Lion de Médicis | statue |  | 48.83784, 2.21208 | node/5457933341 | no usable photograph found (lion-de-medicis/ has none) |
| Lion de Médicis | statue |  | 48.83739, 2.21100 | node/5457933342 | no usable photograph found (lion-de-medicis/ has none) |
| Lion de Médicis | statue |  | 48.83724, 2.21102 | node/5457933343 | no usable photograph found (lion-de-medicis/ has none) |
| Neptune | statue |  | 48.83751, 2.21055 | node/5457935333 | no usable photograph found (neptune/ has none) |
| Pèlerins des nuages et de l’eau | statue | Torao Yazaki | 48.82902, 2.41374 | way/62820150 | no usable photograph found (pelerins-des-nuages-et-de-l-eau/ has none) |
| Swami Vivekananda | statue |  | 48.81830, 2.34312 | node/3139015548 | no usable photograph found (swami-vivekananda/ has none) |
| Vénus | statue |  | 48.83777, 2.21075 | node/5457935334 | no usable photograph found (venus-488378-22108/ has none) |
| Arbre Sculpté | sculpture |  | 48.82749, 2.42496 | node/6617879412 | no usable photograph found (arbre-sculpte/ has none) |
| Arcal | sculpture | Claude Viseux | 48.81952, 2.33314 | node/7264803001 | no usable photograph found (arcal/ has none) |
| Fontana 1971 | sculpture | Baltasar lobo | 48.81853, 2.34153 | node/8097793845 | no usable photograph found (fontana-1971/ has none) |
| Instantanea melancolica 1971 | sculpture | Oscar Estruga | 48.81838, 2.34131 | node/3588040150 | no usable photograph found (instantanea-melancolica-1971/ has none) |
| Le Faune dansant | sculpture | Georges Chauvel | 48.83718, 2.21417 | node/11161919258 | no usable photograph found (le-faune-dansant-chauvel/ has none) |
| Wingfly | sculpture | Claude Viseux | 48.81962, 2.33319 | node/7264803002 | no usable photograph found (wingfly/ has none) |
| Albert-Ernest Carrier-Belleuse | bust |  | 48.82484, 2.21654 | node/11152771614 | no usable photograph found (albert-ernest-carrier-belleuse/ has none) |

### Other regions: unnamed (28)

OSM gives no name; the statue list only took named works, so nobody looked for photos.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| (unnamed) | statue |  | 48.84504, 2.43922 | node/2452863266 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83759, 2.21559 | node/5457933339 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83611, 2.21777 | node/8443617635 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83609, 2.21767 | node/8443617636 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83591, 2.21761 | node/8443617637 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83587, 2.21769 | node/8443617638 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.83579, 2.21768 | node/8443617639 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.82515, 2.21631 | node/12730448816 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.81666, 2.19524 | node/12873973004 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Henri-Edouard Vernhes | 48.83955, 2.21753 | node/13045893666 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue | Henri-Edouard Vernhes | 48.83958, 2.21720 | node/13045893667 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | statue |  | 48.81919, 2.34163 | node/14183738693 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83030, 2.19263 | node/1803864711 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.81803, 2.33568 | node/3588040136 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.81323, 2.19240 | node/4983797769 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83334, 2.45364 | node/9122096846 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83640, 2.45567 | node/11146983896 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83618, 2.45577 | node/11146983897 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83936, 2.44180 | node/11146993655 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82950, 2.42380 | node/12244660151 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80944, 2.18833 | node/13980824784 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80963, 2.18818 | node/13980824785 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.80974, 2.18875 | node/13980848776 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83727, 2.44184 | node/14246353133 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83960, 2.44295 | node/14246385176 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83956, 2.44287 | node/14246388708 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.82564, 2.41462 | way/1202404674 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |
| (unnamed) | sculpture |  | 48.83714, 2.44177 | way/1202384922 | unnamed in OSM: the statue list (tools/paris-statues.ts) took named works only |

### Other regions: model outside the detail box (2)

A model exists, but its point is outside the modelled area.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| André Honnorat | sculpture |  | 48.81966, 2.33858 | node/3122813121 | model andre-honnorat exists but its point is outside the detail box (outside the paris-centre detail box (no city modelled there)) |
| PAJARO XIII | sculpture | Jouan Soriano | 48.81858, 2.34083 | node/3588040158 | model pajaro-xiii exists but its point is outside the detail box (outside the paris-centre detail box (no city modelled there)) |

### Other regions: never surveyed (20)

This area was never surveyed for statues.

| Work | Kind | Sculptor | lat, lon | OSM | Reason |
|---|---|---|---|---|---|
| Aux athlètes du Stade Français morts pour la Patri | statue |  | 48.83503, 2.19409 | node/12812458597 | never looked for (no survey of this area) |
| Chasseur à pied | statue | Auguste Arnaud | 48.81815, 2.45547 | node/8671121169 | never looked for (no survey of this area) |
| Fontaine Corot | statue | Adolphe Geoffroy Dechaume | 48.82193, 2.18406 | node/7570544886 | never looked for (no survey of this area) |
| Ourasi 1980-2013 | statue | Arnaud Kasper | 48.82092, 2.44986 | node/3995352206 | never looked for (no survey of this area) |
| Saint-Louis | statue |  | 48.84475, 2.43471 | node/1244401779 | never looked for (no survey of this area) |
| Socle de la statue de Beethoven | statue | José de Charmoy | 48.84261, 2.45554 | way/1049293259 | never looked for (no survey of this area) |
| Statue d'Eugène Étienne | statue |  | 48.83367, 2.46756 | node/9592834017 | never looked for (no survey of this area) |
| Statue équestre de Lafayette | statue |  | 48.81333, 2.15564 | way/74627563 | never looked for (no survey of this area) |
| Statue équestre de Pershing | statue |  | 48.81368, 2.15520 | way/74631099 | never looked for (no survey of this area) |
| Azimutage II | sculpture | Marcel Van Thiene | 48.83790, 2.44146 | node/9107956722 | never looked for (no survey of this area) |
| Borne du Segment de Koufra | sculpture |  | 48.80423, 2.17656 | node/12526854892 | never looked for (no survey of this area) |
| Goen | sculpture |  | 48.83957, 2.43787 | node/10587565316 | never looked for (no survey of this area) |
| Grande lave | sculpture | Marcel Petit | 48.83937, 2.44603 | node/9124646502 | never looked for (no survey of this area) |
| Le Crisalide | sculpture | Johann Le Guillerm | 48.83379, 2.46672 | node/9592931114 | never looked for (no survey of this area) |
| Le Grand Dialogue | sculpture | Alicia Penalba | 48.83880, 2.44233 | node/9107956721 | never looked for (no survey of this area) |
| Ligne Volume | sculpture | Yaacov Agam | 48.83847, 2.44308 | node/3925536327 | never looked for (no survey of this area) |
| Totem | sculpture |  | 48.83347, 2.46074 | node/9144673951 | never looked for (no survey of this area) |
| Charles V | bust |  | 48.84557, 2.43780 | node/8379029120 | never looked for (no survey of this area) |
| Charles de Gaulle | bust |  | 48.82408, 2.21262 | node/8443392051 | never looked for (no survey of this area) |
| Marianne | bust |  | 48.81046, 2.18723 | node/10676888234 | never looked for (no survey of this area) |

## Statues built procedurally by a landmark builder, no GLB (20)

Hand-built on purpose; listed in case a model is wanted. Reason: built from primitives by the named builder.

| Entry | Builder | lat, lon |
|---|---|---|
| Foch — Place du Trocadéro | fochTrocadero | 48.86290, 2.28740 |
| Le Lion de Belfort | lionDeBelfort | 48.83433, 2.33247 |
| Louis XIV — Place des Victoires | louisXIV | 48.86565, 2.34124 |
| Monument aux combattants de la campagne de Tunisie | monumentCampagneTunisie | 48.86250, 2.30450 |
| Monument aux fusillés de la Cascade | fusillesCascade | 48.86175, 2.24430 |
| Monument aux morts parisiens de la Première Guerre mondiale | monumentMortsParisiensWw1 | 48.86133, 2.38849 |
| Monument aux morts pour la France en Afrique du Nord (Père-Lachaise) | monumentMortsAfriqueDuNord | 48.86281, 2.39761 |
| Monument aux soldats morts pendant le siège de Paris 1870-1871 (Père-Lachaise) | monumentSiegeParis1870 | 48.86339, 2.39082 |
| Monument aux victimes de Juin (Père-Lachaise) | monumentVictimesJuin | 48.85908, 2.39373 |
| Monument aux victimes de l'Opéra-Comique | monumentVictimesOperaComique | 48.85922, 2.39846 |
| Monument aux victimes non reconnues de l'incendie du Bazar de la Charité | monumentBazarCharite | 48.86098, 2.39676 |
| Monument de Solidarność (esplanade des Invalides) | monumentSolidarnosc | 48.85887, 2.31446 |
| Monument de l'Assistance publique (Père-Lachaise) | monumentAssistancePublique | 48.85984, 2.39060 |
| Monument du Maréchal Moncey | monumentMoncey | 48.88352, 2.32743 |
| Monument à Pasteur | monumentPasteur | 48.84727, 2.31162 |
| Parc Georges-Brassens: the bull on the east | brassensBullEast | 48.83258, 2.30082 |
| Parc Georges-Brassens: the bull on the west | brassensBullWest | 48.83266, 2.30059 |
| Saint-Cloud: l'Allée des Statues | cloudStatues | 48.83747, 2.21319 |
| Square d'Ajaccio: La Défense du foyer | ajaccioGroup | 48.85730, 2.31460 |
| Statue de la Liberté — Île aux Cygnes | statueLiberte | 48.85002, 2.27970 |
