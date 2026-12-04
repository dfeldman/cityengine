# Statues still drawn procedurally (Paris, La Défense, Versailles)

Written by tools/procedural-statues.ts, 2026-12-04, from the local OSM pbf with the bake's own statue filter (tools/bake.ts parisStreetKind: artwork_type or memorial = statue|bust|sculpture, not indoor, no level, not on a wall), inside the paris-centre detail box and its detail regions. A work OSM tags otherwise is not drawn as a figure and is not in the OSM tables; the hand-built builders are listed separately at the end.

Classes:

- **glb**: a model in paris-statues.json / paris-statues-img2glb.json within 6 m (the game's STATUE_FIGURE_CLEAR); not listed.
- **doubled**: a model of the same name within 120 m, or any model within 15 m, but beyond 6 m — the generic figure probably still stands beside the model.
- **generic**: the generic procedural figure on a plinth (render/paris/street.ts). The main list.
- **landmark**: a landmark builder owns the spot and has no GLB on it — the figure is procedural, or not drawn at all (the bake drops OSM figures there).
- **landmark-glb**: a landmark builder owns the spot and a GLB attaches to or replaces it.
- **roundabout**: on a roundabout island; a generic roundabout monument (render/paris/roundabout-monuments.ts) stands in.
- **inside**: inside a building outline (courtyards excluded) — indoor, not worth modelling.

| Area | glb | doubled | generic | landmark | landmark-glb | roundabout | inside |
|---|---|---|---|---|---|---|---|
| Paris | 338 | 50 | 475 | 197 | 21 | 6 | 110 |
| La Défense | 0 | 0 | 6 | 25 | 0 | 1 | 2 |
| Versailles | 0 | 0 | 187 | 66 | 1 | 0 | 3 |
| Other regions | 0 | 0 | 77 | 3 | 5 | 0 | 0 |

## Paris: generic procedural figure (475)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| À la mémoire de Théophile Alexandre Steinlen | statue |  | Paris | 48.88908, 2.33811 | node/8092261891 | Q706041 |
| Albert Ier de Belgique | statue | Armand Martial | Paris | 48.86461, 2.31828 | way/92316083 | Q18168592 |
| Alice Guy | statue |  | Paris | 48.89679, 2.35900 | node/13634815501 |  |
| Ambroise Thomas | statue | Alexandre Falguière | Paris | 48.87933, 2.30982 | way/68335779 | Q297717 |
| Antoine Parmentier | statue |  | Paris | 48.88445, 2.26941 | node/7636832977 |  |
| Athlète | statue | Gaston Cadenat | Paris | 48.87862, 2.24532 | node/13286855204 |  |
| Auguste Bartholdi | statue |  | Paris | 48.83724, 2.32999 | node/7835202686 |  |
| Aux travailleurs Chinois pendant la Première Guerre Mondiale | statue |  | Paris | 48.84532, 2.37248 | node/12383005498 |  |
| Belle | statue | Achiam | Paris | 48.82030, 2.26602 | node/11927064634 |  |
| Buste d'André Gill | statue |  | Paris | 48.88284, 2.34035 | node/1789318312 |  |
| Buste du Baron Taylor | statue |  | Paris | 48.86841, 2.36023 | way/78548956 | Q23646399 |
| Carpeaux au travail | statue | Antoine Bourdelle | Paris | 48.84119, 2.30026 | node/12783816386 |  |
| Ch LeBrun 1619-1690 | statue |  | Paris | 48.83498, 2.35235 | node/14027511753 | Q271676 |
| Christine de Pizan | statue |  | Paris | 48.89551, 2.35910 | node/13634793201 |  |
| Dans le bonheur | statue | Diadji Diop | Paris | 48.83509, 2.40855 | node/7141833662 | Q23315502 |
| Diderot | statue | Jean Gautherin | Paris | 48.85339, 2.33436 | way/62299605 | Q448 |
| E. Branly | statue | Charles Sarrabezoles | Paris | 48.84668, 2.33327 | way/62874954 | Q18191126 |
| Édith Piaf 1915 1963 | statue | Lisbeth Delisle | Paris | 48.86481, 2.40534 | node/1151571145 | Q23638215 |
| Edouard VII | statue |  | Paris | 48.87126, 2.32919 | node/4118826592 |  |
| En mémoire des animaux de guerre | statue | Gérard Collin-Thiébaut | Paris | 48.85123, 2.32614 | node/12473203556 |  |
| Eugène Carrière | statue | Jean-René Carrière | Paris | 48.88946, 2.33720 | way/868154414 | Q461464 |
| Femme se regardant dans un miroir | statue | Ludwig Georges Matrai | Paris | 48.84877, 2.33438 | node/3099607893 | Q18191134 |
| Flore | statue |  | Paris | 48.84872, 2.33601 | node/3099607894 |  |
| Flore Farnèse | statue | Antoine André | Paris | 48.86223, 2.32760 | node/2165181098 | Q18147625 |
| Force et Tendresse | statue | Eugene Dodeigne | Paris | 48.86339, 2.33146 | node/5341852786 | Q3076887 |
| François Arago | statue |  | Paris | 48.83448, 2.33652 | way/79611253 | Q3139724 |
| Frédéric Chopin | statue | Jacques Froment-Meurice | Paris | 48.87945, 2.30609 | node/11144474532 | Q1268 |
| Général Dumas | statue |  | Paris | 48.88271, 2.31083 | way/115131625 | Q137274559 |
| Général Leclerc | statue |  | Paris | 48.82483, 2.27359 | node/10135382902 |  |
| Gisèle Halimi | statue |  | Paris | 48.89677, 2.35946 | node/13634739601 |  |
| Harde de Cerfs | statue | Arthur Jacques Leduc | Paris | 48.84513, 2.33579 | way/62874916 | Q18191157 |
| Hercule Farnese | statue | Giovanni Comino | Paris | 48.86309, 2.32823 | node/5341812795 | Q18147624 |
| Hommage à Arago | statue | Jan Dibbets | Paris | 48.84556, 2.33648 | node/9587569634 | Q3139724 |
| Homme couché nu | statue | Lucien Gibert | Paris | 48.89477, 2.33462 | node/12498025907 |  |
| J. H. Mansart | statue |  | Paris | 48.85444, 2.31186 | node/12110427101 |  |
| Jean Baptiste Carpeaux | statue |  | Paris | 48.89179, 2.33142 | node/4905532822 |  |
| Jeanne Barret | statue |  | Paris | 48.89552, 2.35955 | node/13634748102 |  |
| L'Enfance de Bacchus | statue | Pierre Traverse | Paris | 48.88257, 2.39740 | node/11282877585 |  |
| L’Enfant au poisson | statue | André Massoulle | Paris | 48.86414, 2.31332 | node/6064833263 |  |
| L'Espérance | statue | Carlo Sarrabezolles | Paris | 48.83708, 2.27335 | node/5200180273 | Q23459497 |
| L'Oiseau Lunaire | statue | Joan Miró | Paris | 48.84189, 2.30558 | way/80236949 | Q23459543 |
| La Danse Triomphale | statue | Carlo Sarrabezolles | Paris | 48.86232, 2.29203 | node/7133659723 | Q82308941 |
| La France Renaissante | statue | Holger Wenderkinch | Paris | 48.85576, 2.28784 | node/3610838785 | Q3209234 |
| La Montmartoise | statue | Théophile Camel | Paris | 48.89177, 2.33207 | node/4905532704 |  |
| Lapin Violet | statue |  | Paris | 48.87098, 2.22649 | node/5805248208 |  |
| Le Gouffre | statue | Sylvain Kinsburger | Paris | 48.88009, 2.38200 | node/5153411225 |  |
| Le monument a été élevé par l’Aéroclub de France p | statue |  | Paris | 48.85680, 2.22003 | node/1370423879 | Q100323376 |
| Le Poète | statue | Ossip Zadkine | Paris | 48.84539, 2.33419 | node/3099199079 | Q18191166 |
| Léon Blum | statue |  | Paris | 48.85830, 2.37984 | node/12782550250 | Q23646418 |
| Les Trois Grâces | statue | Mme Baumel-Schwenck | Paris | 48.84855, 2.33504 | node/3099606924 | Q18191170 |
| Louise Michel | statue |  | Paris | 48.89611, 2.35906 | node/13634815401 |  |
| Luís de Camões | statue | Clara Menerès | Paris | 48.85940, 2.28706 | node/3066566738 | Q23593212 |
| Lyon | statue |  | Paris | 48.86444, 2.32166 | way/54191271 | Q23641882 |
| Maréchal de Lattre de Tassigny | statue | Philippe Kaeppelin | Paris | 48.82383, 2.27263 | node/4962441445 |  |
| Maréchal Gallieni | statue | Jean Boucher | Paris | 48.85370, 2.31177 | way/103344097 | Q23639907 |
| Maréchal Hubert Lyautey | statue | Francois Cogne | Paris | 48.85377, 2.30981 | node/3723996979 | Q23640042 |
| Mihai Eminescu | statue |  | Paris | 48.84925, 2.34676 | way/182697262 | Q18180812 |
| Molière - Jean-Baptiste Poquelin | statue |  | Paris | 48.86554, 2.33667 | node/1492900647 |  |
| Mongolian | statue | Shen HongBiao | Paris | 48.84458, 2.34292 | node/5200152120 |  |
| Monument à Alexandre Ier de Yougoslavie et Pierre Ier de Serbie | statue |  | Paris | 48.86346, 2.26813 | way/573363031 | Q18168591 |
| Monument à l'Amiral de Grasse | statue |  | Paris | 48.85987, 2.28782 | node/10081457485 |  |
| Monument à Watteau | statue | Henri-Désiré Gauquié | Paris | 48.84518, 2.33425 | node/3099606112 | Q18191183 |
| Monument au Pape Jean-Paul II | statue | Zurab Tsereteli | Paris | 48.85248, 2.34960 | node/4631150053 | Q989 |
| Monument du Corps expéditionnaire russe | statue |  | Paris | 48.86443, 2.31073 | node/8815952820 | Q18168657 |
| Mort de Laïs | statue | Roland Mathieu-Meusnier | Paris | 48.86196, 2.32903 | node/5341863353 | Q18147641 |
| Notre-Dame de Paris | statue |  | Paris | 48.85327, 2.34789 | node/11111197772 | Q7934019 |
| Nymphes de la Neva avec les armes de la Russie | statue | Georges Récipon | Paris | 48.86367, 2.31382 | node/6064833267 |  |
| Nymphes de la Seine avec les armes de Paris | statue | Georges Récipon | Paris | 48.86367, 2.31327 | node/6064833268 |  |
| Oranienburg-Sachsenhausen | statue |  | Paris | 48.86025, 2.39975 | node/13990513305 |  |
| Parole portée à la mémoire des victimes du terrorisme | statue | Nicolas Alquin | Paris | 48.85455, 2.31030 | node/11586617363 |  |
| Paulette Nardal | statue |  | Paris | 48.89604, 2.35950 | node/13634748101 |  |
| Pierre Mendès France | statue | Pierre Peignot | Paris | 48.84526, 2.33548 | node/3099199075 | Q18191187 |
| Pierre-Jean de Béranger | statue | Henri Lagriffoul | Paris | 48.86494, 2.36028 | node/3657641339 | Q324998 |
| René Goscinny | statue |  | Paris | 48.85694, 2.27493 | node/6622448988 | Q129078375 |
| Saint-Denis | statue |  | Paris | 48.88820, 2.33720 | node/4379056702 | Q23637014 |
| Saint-François-Régis Clet | statue |  | Paris | 48.84788, 2.32208 | node/10147417423 | Q1448655 |
| Sainte Geneviève | statue | Paul Landowski | Paris | 48.85024, 2.35534 | node/4629141584 | Q18180825 |
| Salon | statue | Alison Saar | Paris | 48.86548, 2.31855 | node/13124751946 |  |
| Sépulture anticipée de Violaine VANOYEKE | statue |  | Paris | 48.86088, 2.39346 | node/13811442601 |  |
| Simón Bolívar | statue |  | Paris | 48.86452, 2.31421 | way/952499300 | Q3497628 |
| Simone de Beauvoir | statue |  | Paris | 48.89668, 2.35946 | node/13634739602 |  |
| Simone Veil | statue |  | Paris | 48.89676, 2.35900 | node/13634801103 |  |
| Sir Winston Churchill | statue | Jean Cardot | Paris | 48.86528, 2.31400 | way/77441386 | Q23641896 |
| Statue de Bernard Palissy | statue | Louis-Ernest Barrias | Paris | 48.82875, 2.22335 | node/2579101643 |  |
| Statue de Dalida | statue |  | Paris | 48.88855, 2.33807 | node/5133346044 | Q539171 |
| Statue de Georges Bernanos | statue | William Chattaway | Paris | 48.84058, 2.33730 | node/4687566189 |  |
| Statue de l’étalon Amiral | statue |  | Paris | 48.86792, 2.26189 | node/6381380585 |  |
| Statue de la Liberté | statue | Auguste Bartholdi | Paris | 48.84638, 2.33315 | node/2549604493 |  |
| Statue de Léon Gambetta | statue | Aubé | Paris | 48.86594, 2.39993 | node/2517453242 | Q3497585 |
| Statue de Maryse Bastié | statue |  | Paris | 48.83729, 2.27209 | node/3507316664 | Q23459507 |
| Statue de Saint-Louis | statue |  | Paris | 48.84922, 2.34132 | node/676907609 |  |
| Statue de Valentin Haüy | statue | Jacques Joseph Émile Badiou de la Tronchère | Paris | 48.84742, 2.31577 | way/1351508557 | Q23640066 |
| Statue du Chevalier Bayard | statue |  | Paris | 48.84543, 2.32769 | node/3294534610 |  |
| Venus | statue |  | Paris | 48.84694, 2.33643 | node/3099206305 | Q18191201 |
| Vénus au Dauphin | statue |  | Paris | 48.84683, 2.33606 | node/3099608130 | Q18191200 |
| Vierge | statue |  | Paris | 48.85181, 2.32346 | node/13520014478 |  |
| Vierge à l'enfant | statue |  | Paris | 48.84929, 2.33098 | node/785653586 |  |
| Vulcain | statue | Charles Antoine Bridan | Paris | 48.84678, 2.33832 | node/3099188150 | Q18191202 |
| Zeus | statue | Atelier blam | Paris | 48.86584, 2.35551 | node/1202444861 |  |
| 1897 PONT ALEXANDRE III 1900 | sculpture |  | Paris | 48.86321, 2.31376 | node/11112345645 |  |
| 1SQMH | sculpture | Didier Fiuza Faustino | Paris | 48.82131, 2.36899 | node/3800734930 | Q2813480 |
| 2 CV Citroën | sculpture |  | Paris | 48.84037, 2.27561 | node/10832163981 |  |
| Agrippine d'après l'antique | sculpture | Robert Doisy | Paris | 48.86401, 2.32407 | node/4086247183 | Q18147660 |
| Alexandre Brongniart | sculpture |  | Paris | 48.84233, 2.35661 | node/1125740122 |  |
| Alliance 2020 | sculpture | Victoire d'Harcourt | Paris | 48.84594, 2.31463 | node/11198072370 |  |
| Angel Bear | sculpture | Richard Texier | Paris | 48.88003, 2.35482 | node/4825695214 | Q24798244 |
| Antoine de Saint-Exupéry | sculpture | Madeleine Tézenas Du Montcel | Paris | 48.85757, 2.31109 | node/11233623926 |  |
| Aphrodite | sculpture | Rodin | Paris | 48.85513, 2.31522 | way/278489392 |  |
| Aux Évadés | sculpture |  | Paris | 48.86386, 2.27705 | node/1449497785 |  |
| Aux oubliées et oubliés ! | sculpture | Jean-Luc Verna | Paris | 48.85075, 2.36828 | node/12843775407 | Q134499285 |
| Aux victimes des Révolutions | sculpture | Paul Moreau-Vauthier | Paris | 48.86357, 2.39115 | node/1688357881 |  |
| Baby Bear | sculpture | Bordalo II | Paris | 48.82825, 2.37798 | node/12861557458 |  |
| Balzac | sculpture | Rodin | Paris | 48.85542, 2.31532 | node/2833186300 |  |
| Baron Haussmann | sculpture | François Cogné | Paris | 48.87532, 2.31641 | node/825260268 |  |
| Belt II | sculpture | Kyubei Kiyomizu | Paris | 48.84859, 2.35959 | node/5549948705 | Q2895130 |
| Cariatide à l'urne | sculpture | Rodin | Paris | 48.85503, 2.31548 | node/6796052296 |  |
| Cariatide à la pierre | sculpture | Rodin | Paris | 48.85496, 2.31607 | node/6796052297 |  |
| Chat | sculpture |  | Paris | 48.87483, 2.36069 | node/13274492570 |  |
| Cheval cabré | sculpture | Camilo Otero | Paris | 48.84189, 2.34809 | node/4691939008 | Q18168586 |
| Chevalier de La Barre | sculpture | Emmanuel Ball | Paris | 48.88600, 2.34157 | node/2422037552 | Q23637015 |
| Chien Bleu | sculpture |  | Paris | 48.87075, 2.22715 | node/5805248240 |  |
| Claude Gelée dit le Lorrain | sculpture | Rodin | Paris | 48.85414, 2.31514 | way/278789689 |  |
| Cœur de Gaucho | sculpture | Sesostris Vitullo | Paris | 48.84905, 2.35878 | node/9667186290 | Q3010810 |
| Confidence | sculpture | Daniel Dezeuz | Paris | 48.86291, 2.32743 | node/5341809811 | Q2992476 |
| Coq Rouge | sculpture |  | Paris | 48.87087, 2.22682 | node/5805248209 |  |
| Cristal Cheminée | sculpture | Pascale Marthine Tayou | Paris | 48.89637, 2.39865 | node/7392146885 |  |
| Cuvier | sculpture |  | Paris | 48.84450, 2.35693 | node/1125739790 |  |
| Cyprian Norwid | sculpture | Aleksander Sliwa | Paris | 48.82816, 2.37721 | node/6987051304 |  |
| Demeure I | sculpture | Etienne Martin | Paris | 48.84763, 2.36109 | node/4905284716 |  |
| Dispatchwork | sculpture | Jan Vormann | Paris | 48.89150, 2.38644 | node/8095080520 |  |
| Édicule Guimard | sculpture | Hector Guimard | Paris | 48.84494, 2.40130 | node/5313588579 |  |
| Édicule Guimard | sculpture | Hector Guimard | Paris | 48.85521, 2.34715 | way/996669195 | Q3579100 |
| Édicule Guimard | sculpture | Hector Guimard | Paris | 48.86906, 2.38042 | way/1226581020 | Q3579100 |
| Éléphant | sculpture | Emmanuel Fleury | Paris | 48.88723, 2.26003 | node/11200325999 |  |
| En attendant le mo(nu)ment | sculpture | Société Réaliste | Paris | 48.87415, 2.37329 | node/6535610385 |  |
| Entourage à écusson Guimard | sculpture | Hector Guimard | Paris | 48.83087, 2.35482 | node/5313588576 | Q16828178 |
| Figure Couchee | sculpture | Henry Moore | Paris | 48.86378, 2.32359 | way/92316097 | Q3422002 |
| Fontaine Bela Bartok | sculpture | Jean-Yves Lechevallier | Paris | 48.85134, 2.28521 | way/242954694 | Q17347027 |
| Fontaine, Place des Grès | sculpture | Daniel Milhaud | Paris | 48.85897, 2.40594 | node/1151571164 |  |
| Francisco de Paula Santander | sculpture |  | Paris | 48.86287, 2.26765 | node/1825830263 |  |
| Fresque de Gischia | sculpture | Léon Gischia | Paris | 48.84651, 2.35508 | node/6552657917 |  |
| From Boullée to Eternity | sculpture | Dan Graham | Paris | 48.83267, 2.28765 | node/2456767492 | Q3088245 |
| Geoffroy Saint-Hilaire | sculpture |  | Paris | 48.84221, 2.35669 | node/1125739686 |  |
| Georges Cuvier | sculpture |  | Paris | 48.84217, 2.35671 | node/1125739969 |  |
| Grand Labour | sculpture | Didier Marcel | Paris | 48.82352, 2.23301 | node/13633041562 |  |
| Granit | sculpture | Ruggero Pazzi | Paris | 48.84720, 2.36122 | node/11813823751 |  |
| Guy de la Brosse | sculpture |  | Paris | 48.84204, 2.35678 | node/1125740442 |  |
| Guy-Crescent Fagon | sculpture |  | Paris | 48.84208, 2.35676 | node/1125739636 |  |
| Harmonie | sculpture | Volti | Paris | 48.86547, 2.35663 | node/1202451049 | Q3127515 |
| Hommage à Cézanne | sculpture | Aristide Maillol | Paris | 48.86280, 2.33142 | node/11111297483 |  |
| Hommage à Paul Celan | sculpture | Alexander Polzin | Paris | 48.86157, 2.35459 | node/5486097645 |  |
| Hommage au Capitaine Dreyfus | sculpture |  | Paris | 48.86113, 2.35543 | node/11139538126 |  |
| Homme au Bras levé | sculpture | Olivier Brice | Paris | 48.86815, 2.34850 | node/1754652815 |  |
| Homo consummator deperditus | sculpture | Ngoc Duong Varoqui | Paris | 48.84176, 2.34035 | way/1119539480 |  |
| Horizons suspendus | sculpture | Dominique Labauvie | Paris | 48.88555, 2.37266 | node/2534652214 | Q3140571 |
| Hydrorrhage | sculpture | Jean-Robert Ipoustéguy | Paris | 48.84817, 2.35994 | node/11813823747 |  |
| Idee di pietra | sculpture | Giuseppe Penone | Paris | 48.86298, 2.34223 | node/11102224211 |  |
| Jacques Offenbach | sculpture |  | Paris | 48.88976, 2.32897 | node/6019004746 |  |
| L'âne | sculpture |  | Paris | 48.83121, 2.30089 | node/9534706111 | Q3205083 |
| L'Apinaute | sculpture | Matali Crasset | Paris | 48.89499, 2.38931 | node/13624946514 | Q138601361 |
| L'arbre De La Paix | sculpture | Hedva Ser | Paris | 48.86394, 2.27644 | node/12644373850 |  |
| L'arbre des frères Martel | sculpture |  | Paris | 48.83595, 2.23964 | node/9604265416 |  |
| L'Arbre des voyelles | sculpture | Giuseppe Penone | Paris | 48.86294, 2.32611 | way/96156151 | Q2859769 |
| L'Arbre Neuronal | sculpture | Marc Vellay | Paris | 48.85414, 2.32526 | node/13758998803 |  |
| L'arche de la fraternité | sculpture | Georges Rousse | Paris | 48.82377, 2.36205 | node/7647521691 |  |
| L'Echiquier, Grand | sculpture | Germaine Richier | Paris | 48.86338, 2.32650 | way/69289032 | Q3205132 |
| L'Echiquier, Grand | sculpture | Germaine Richier | Paris | 48.86338, 2.32648 | way/69289032 | Q3205132 |
| L'Échiquier, grand | sculpture | Germaine Richier | Paris | 48.86392, 2.32712 | node/13607744842 |  |
| L'Équilibre | sculpture | André Hogommat | Paris | 48.89697, 2.30983 | node/8397836795 |  |
| L'homme aux semelles devant | sculpture | Jean-Robert Ipoustéguy | Paris | 48.84675, 2.36217 | node/2366444199 | Q3203611 |
| L'oiseau | sculpture | Niki de Saint Phalle | Paris | 48.83917, 2.32908 | node/12741105490 |  |
| L'ombre | sculpture | Rodin | Paris | 48.85399, 2.31568 | way/278789664 |  |
| La Fontaine aux Cygnes | sculpture | Marcel Loyau | Paris | 48.84340, 2.24615 | node/1178996346 |  |
| La Foule | sculpture | Raymond Mason | Paris | 48.86180, 2.32850 | node/4487801090 | Q3209192 |
| La Grande Fenêtre | sculpture | Agustin Càrdenas | Paris | 48.84804, 2.36046 | node/11813823750 | Q3209497 |
| La Grande Musicienne | sculpture | Henri Laurens | Paris | 48.86391, 2.32481 | node/5342394895 | Q3209529 |
| La Jeune Vendangeuse | sculpture | Pierre Vigoureux | Paris | 48.86388, 2.29773 | way/1214526927 |  |
| La Naissance des formes | sculpture | Ossip Zadkine | Paris | 48.83946, 2.33001 | way/169987897 | Q23448433 |
| La Nuit | sculpture |  | Paris | 48.84395, 2.33700 | way/63745607 | Q18199068 |
| La Science | sculpture | Eugène Guillaume | Paris | 48.84225, 2.35666 | node/1125739569 |  |
| La Seine | sculpture | Louis Petitot | Paris | 48.85887, 2.33239 | node/4839163375 | Q589000 |
| La tête de l'homme oiseau | sculpture |  | Paris | 48.85817, 2.36192 | node/11846412282 |  |
| La Tour d'exercice | sculpture | Wang Du | Paris | 48.88435, 2.28910 | node/1015358604 | Q3213193 |
| La Victoire du droit | sculpture | Antoine Bourdelle | Paris | 48.84316, 2.31807 | node/13108749160 |  |
| La Victoire ou l'Hommage à l'abolition de l'esclavage | sculpture | Yvan Maston | Paris | 48.87606, 2.36094 | node/13235344531 |  |
| La Ville de Paris | sculpture | Louis Petitot | Paris | 48.85876, 2.33284 | node/4839163372 | Q589000 |
| Lamarck | sculpture |  | Paris | 48.84229, 2.35664 | node/1125739759 |  |
| Lavoisier | sculpture | Zadkine | Paris | 48.86051, 2.31683 | node/6766093127 |  |
| Le Baiser | sculpture | Constantin Brâncuși | Paris | 48.83923, 2.32767 | node/9582816262 | Q3220192 |
| Le beau rêveur | sculpture | Arne Quinze | Paris | 48.83008, 2.29198 | node/10302250559 |  |
| Le Bel costumé | sculpture | Jean Dubuffet | Paris | 48.86556, 2.32357 | node/2165181090 | Q3220400 |
| Le Bel Costumé | sculpture | Jean Dubuffet | Paris | 48.86428, 2.32609 | node/5341890380 | Q3220400 |
| Le Cèdre d'or | sculpture | Dominique Bailly | Paris | 48.82750, 2.25893 | node/10911747809 |  |
| Le Centaure | sculpture | César | Paris | 48.85192, 2.32957 | node/866466828 | Q2377453 |
| Le Chat | sculpture |  | Paris | 48.84679, 2.40854 | node/2785107129 |  |
| Le cri, l'écrit | sculpture | Fabrice Hyber | Paris | 48.84624, 2.33903 | node/3099606111 | Q3221933 |
| Le Grand Signe | sculpture | Marta Colvin | Paris | 48.84799, 2.36017 | node/11813823748 |  |
| Le Passe-Muraille | sculpture | Jean Marais | Paris | 48.88754, 2.33807 | node/4379056701 | Q23637009 |
| Le Prométhée | sculpture | Zadkine | Paris | 48.85422, 2.33339 | node/5710574856 |  |
| Le Repos du Soir | sculpture |  | Paris | 48.82938, 2.27943 | node/11087149714 |  |
| Le retour du fils prodigue | sculpture | Ossip Zadkine | Paris | 48.83210, 2.35547 | node/8930105478 | Q23385498 |
| Les Amours | sculpture | Henri Désiré Gauquié | Paris | 48.86416, 2.31329 | node/11255289457 |  |
| Les Arbres | sculpture | Boris LE JEUNE | Paris | 48.88275, 2.29308 | node/13800780422 | Q23608105 |
| Les cinq ailes | sculpture | Alexander Calder | Paris | 48.84717, 2.35887 | node/6349478305 |  |
| Les Mangoustes de Beauvais | sculpture | Stefan Rinck | Paris | 48.85418, 2.32511 | node/13758986074 |  |
| Les Trois Ombres | sculpture | Rodin | Paris | 48.85551, 2.31637 | way/278789668 |  |
| Lion | sculpture | Giuseppe Franchi | Paris | 48.86618, 2.32333 | node/5342147477 |  |
| Lucien Guitry | sculpture |  | Paris | 48.85757, 2.29871 | way/69034522 |  |
| Melmoth | sculpture | Reinhoud d'Haese | Paris | 48.84833, 2.35959 | node/11813823745 |  |
| Mon Fils Marin | sculpture | Chana ORLOFF | Paris | 48.82753, 2.33225 | node/12072313744 |  |
| Monument à Frantz Reichel | sculpture | Tony Garnier & Alexandre Maspoli | Paris | 48.84503, 2.25527 | node/7043885624 |  |
| Monument à Henri Sellier | sculpture |  | Paris | 48.87100, 2.22562 | node/5419164009 |  |
| Monument à la Mission Flatters | sculpture |  | Paris | 48.82261, 2.33769 | way/79805328 | Q23418752 |
| Mosaïque et bassin d'André Baudoin | sculpture | André Baudoin | Paris | 48.84764, 2.35699 | node/6552432280 |  |
| Neptune II | sculpture | François Stahly | Paris | 48.84801, 2.36032 | node/11813823749 | Q3338299 |
| ONU Corée | sculpture | Roger Kressmann | Paris | 48.85394, 2.35662 | node/4523602718 |  |
| Open Book | sculpture | Diane Maclean | Paris | 48.89340, 2.31202 | node/10303261914 |  |
| Pelletier et Caventou | sculpture |  | Paris | 48.84405, 2.33918 | way/182697269 |  |
| Pierre Puvis de Chavannes | sculpture |  | Paris | 48.85018, 2.34416 | node/9426205208 |  |
| Poisson-sirène | sculpture |  | Paris | 48.83790, 2.32676 | node/11117157072 |  |
| Pour la Chimère | sculpture | Paul Landowski | Paris | 48.84774, 2.24094 | node/1232263944 |  |
| Promesse de Bonheur | sculpture | Maria Papa Rostkowska | Paris | 48.86205, 2.31821 | node/6057089888 |  |
| Retour de Chasse | sculpture | Antonin Carles | Paris | 48.86358, 2.33150 | node/5341852787 | Q18147652 |
| Rulpidon | sculpture | Ulysse Lacoste | Paris | 48.84421, 2.34435 | node/12036161669 |  |
| Saint-Georges terrassant le dragon | sculpture | Appel·les Fenosa | Paris | 48.85802, 2.35661 | node/12941441105 |  |
| Sapeurs Pompiers Sauver ou Périr | sculpture |  | Paris | 48.85557, 2.36197 | node/7717421053 |  |
| Sculpture | sculpture | Márta Pán | Paris | 48.84689, 2.36166 | node/11813823752 |  |
| Sculpture musicale | sculpture | A. Zuber | Paris | 48.84095, 2.40236 | node/8284069787 |  |
| Sous le Chapeau | sculpture | Andras Lapis | Paris | 48.84912, 2.33264 | node/4376626690 |  |
| Speakers' Corner | sculpture |  | Paris | 48.85940, 2.35062 | node/11168091667 |  |
| Statue de femme nue debout | sculpture |  | Paris | 48.82881, 2.27647 | node/5375202485 |  |
| Statue de Larrey | sculpture |  | Paris | 48.84094, 2.34148 | way/210308182 |  |
| Statue du Maréchal Ney | sculpture | François Rude | Paris | 48.84004, 2.33634 | way/63844704 | Q22924605 |
| Statue les Naufrages | sculpture |  | Paris | 48.82213, 2.33963 | node/10864611805 | Q23418743 |
| Stèle | sculpture | Liuba Kirova | Paris | 48.84822, 2.35967 | node/5548107517 | Q3501400 |
| Structure architecturale | sculpture | Francesco Marino Di Teana | Paris | 48.84752, 2.36094 | node/13794275949 |  |
| The Welcoming Hands | sculpture | Louise Bourgeois | Paris | 48.86530, 2.32295 | node/4086219315 | Q3523338 |
| Tot’Aime, Monuments aux Vivants | sculpture | Jean-Charles de Castelbajac | Paris | 48.82431, 2.23128 | node/13602674510 |  |
| Turenne enfant | sculpture | Lucien-Benoit Hercule | Paris | 48.86246, 2.36449 | node/428151169 |  |
| Vénus des Arts | sculpture | Arman | Paris | 48.85531, 2.33702 | node/4546850480 | Q3564171 |
| Vision du Poète | sculpture | Georges Bareau | Paris | 48.86173, 2.26805 | node/1752811315 | Q23593295 |
| A Benjamin Godard | bust | Jean-Baptiste Champeil | Paris | 48.86498, 2.27513 | node/6137041421 | Q817524 |
| Buste d'Honoré de Balzac | bust |  | Paris | 48.86278, 2.39312 | node/11443337306 |  |
| Buste de Carlo Goldoni | bust |  | Paris | 48.85252, 2.35085 | node/4631205166 |  |
| Buste du Général de Gaulle | bust |  | Paris | 48.82360, 2.39664 | node/4663069213 |  |
| Charles Gounod | bust |  | Paris | 48.84334, 2.21990 | node/12812458578 | Q180278 |
| Charles Gounod | bust | Antonin Mercié | Paris | 48.87902, 2.30969 | way/68335800 | Q180278 |
| Chateaubriand | bust | Gambier | Paris | 48.85256, 2.32404 | node/10903313541 |  |
| D. Tagore | bust |  | Paris | 48.82058, 2.36057 | node/12923949941 |  |
| Dora Maar | bust | Picasso | Paris | 48.85429, 2.33389 | node/1506812726 |  |
| Édouard Pailleron | bust | Léopold Bernstamm | Paris | 48.87932, 2.31170 | node/4861495923 | Q2427436 |
| Elie Wiesel | bust | Denis Chetboune | Paris | 48.86405, 2.36111 | node/11011417765 | Q18391 |
| Émile Verhaeren | bust |  | Paris | 48.85165, 2.34573 | node/7130414162 | Q193680 |
| Grand Commandement Blanc | bust |  | Paris | 48.86425, 2.32239 | node/5342242205 | Q3113567 |
| Gustave Flaubert | bust | Jean-Baptiste Clesinger | Paris | 48.84613, 2.33928 | way/62874967 | Q18191142 |
| Hommage à Gaston Monnerville Homme d'état né en Gu | bust |  | Paris | 48.84420, 2.33702 | node/7608924633 |  |
| Jean Moulin | bust |  | Paris | 48.82340, 2.24981 | node/2523782453 | Q632 |
| Monument commémoratif à Paul Huet | bust |  | Paris | 48.83904, 2.22127 | node/5741426787 | Q1354027 |
| Raoul Follereau | bust |  | Paris | 48.87634, 2.36400 | node/5519226589 |  |
| Ronsard | bust |  | Paris | 48.84903, 2.34635 | node/3370212881 |  |
| Sergent Jules Bobillot | bust | Georges Saupique | Paris | 48.82771, 2.35254 | node/10919548030 |  |
| St-Exupery | bust | Consuelo de Saint Exupery | Paris | 48.85074, 2.31267 | node/9791175805 |  |
| Statue Léon Dierx | bust |  | Paris | 48.88731, 2.31655 | node/7778236536 |  |
| Tarass Chevtchenko | bust |  | Paris | 48.85470, 2.33082 | node/9743275919 |  |
| (unnamed) | statue |  | Paris | 48.84643, 2.32051 | node/801199891 |  |
| (unnamed) | statue | Charles-Auguste Lebourg | Paris | 48.86491, 2.40520 | node/918204829 |  |
| (unnamed) | statue | Mathurin Moreau | Paris | 48.86597, 2.35560 | node/1202457766 | Q113333844 |
| (unnamed) | statue |  | Paris | 48.83368, 2.27614 | node/1568010105 |  |
| (unnamed) | statue |  | Paris | 48.82412, 2.33833 | node/3456937515 | Q23418749 |
| (unnamed) | statue |  | Paris | 48.82286, 2.27903 | node/3797779862 |  |
| (unnamed) | statue | Henri Dieupart | Paris | 48.86543, 2.39388 | node/4011524116 |  |
| (unnamed) | statue |  | Paris | 48.82266, 2.26913 | node/4225184427 |  |
| (unnamed) | statue | Paul Richer | Paris | 48.85108, 2.33966 | node/4225805594 | Q1190865 |
| (unnamed) | statue |  | Paris | 48.84393, 2.34394 | node/4634012309 |  |
| (unnamed) | statue |  | Paris | 48.84400, 2.34360 | node/4634012310 |  |
| (unnamed) | statue |  | Paris | 48.83129, 2.33122 | node/6318235727 |  |
| (unnamed) | statue |  | Paris | 48.82440, 2.28069 | node/8028027674 |  |
| (unnamed) | statue |  | Paris | 48.82502, 2.27964 | node/8028027675 |  |
| (unnamed) | statue |  | Paris | 48.88526, 2.40123 | node/8096897169 |  |
| (unnamed) | statue |  | Paris | 48.88295, 2.40273 | node/8108042940 |  |
| (unnamed) | statue |  | Paris | 48.88963, 2.26296 | node/8124758318 |  |
| (unnamed) | statue |  | Paris | 48.86525, 2.33794 | node/9188677174 |  |
| (unnamed) | statue |  | Paris | 48.82224, 2.32307 | node/9935100703 |  |
| (unnamed) | statue |  | Paris | 48.84797, 2.32248 | node/10147417422 |  |
| (unnamed) | statue |  | Paris | 48.84794, 2.32194 | node/10147417424 |  |
| (unnamed) | statue |  | Paris | 48.82734, 2.26783 | node/10264886357 |  |
| (unnamed) | statue |  | Paris | 48.84665, 2.26678 | node/10734313293 |  |
| (unnamed) | statue |  | Paris | 48.84655, 2.26669 | node/10734337575 |  |
| (unnamed) | statue |  | Paris | 48.85215, 2.32176 | node/10903313581 |  |
| (unnamed) | statue |  | Paris | 48.83697, 2.32543 | node/11117157073 |  |
| (unnamed) | statue |  | Paris | 48.84006, 2.32676 | node/11117397887 |  |
| (unnamed) | statue | Louis Villeminot | Paris | 48.86064, 2.39088 | node/11229594326 |  |
| (unnamed) | statue |  | Paris | 48.84185, 2.38781 | node/11327633155 |  |
| (unnamed) | statue |  | Paris | 48.84469, 2.23381 | node/11360508206 | Q524252 |
| (unnamed) | statue |  | Paris | 48.88747, 2.32956 | node/11497434525 |  |
| (unnamed) | statue |  | Paris | 48.83814, 2.36411 | node/11770239537 |  |
| (unnamed) | statue |  | Paris | 48.85834, 2.36167 | node/11846412279 |  |
| (unnamed) | statue |  | Paris | 48.84316, 2.34099 | node/11984488408 |  |
| (unnamed) | statue |  | Paris | 48.87467, 2.30207 | node/12183015085 |  |
| (unnamed) | statue |  | Paris | 48.84538, 2.25989 | node/12234019911 |  |
| (unnamed) | statue |  | Paris | 48.86802, 2.31677 | node/12281784023 |  |
| (unnamed) | statue |  | Paris | 48.82848, 2.34015 | node/12547517080 | Q18168587 |
| (unnamed) | statue |  | Paris | 48.87540, 2.31951 | node/12729264496 |  |
| (unnamed) | statue |  | Paris | 48.85097, 2.37177 | node/12757729321 |  |
| (unnamed) | statue |  | Paris | 48.88138, 2.28332 | node/12765578488 |  |
| (unnamed) | statue |  | Paris | 48.86619, 2.26240 | node/12798296320 |  |
| (unnamed) | statue |  | Paris | 48.88251, 2.24383 | node/12854942843 |  |
| (unnamed) | statue |  | Paris | 48.87933, 2.24283 | node/12862004544 |  |
| (unnamed) | statue |  | Paris | 48.87926, 2.24299 | node/12862004545 |  |
| (unnamed) | statue |  | Paris | 48.87918, 2.24291 | node/12862004546 |  |
| (unnamed) | statue |  | Paris | 48.87925, 2.24275 | node/12862004547 |  |
| (unnamed) | statue |  | Paris | 48.89615, 2.28624 | node/13141765819 |  |
| (unnamed) | statue |  | Paris | 48.89606, 2.28633 | node/13141765820 |  |
| (unnamed) | statue |  | Paris | 48.83248, 2.33181 | node/13186392823 |  |
| (unnamed) | statue |  | Paris | 48.82309, 2.27626 | node/13658912534 |  |
| (unnamed) | statue |  | Paris | 48.82302, 2.27912 | node/13729824248 |  |
| (unnamed) | statue |  | Paris | 48.84532, 2.39568 | node/13933772168 |  |
| (unnamed) | statue |  | Paris | 48.85816, 2.27088 | node/14119228470 |  |
| (unnamed) | statue |  | Paris | 48.83662, 2.29060 | node/14119514484 |  |
| (unnamed) | statue |  | Paris | 48.85037, 2.31260 | way/68893293 | Q23640019 |
| (unnamed) | statue | Antoine Vaudoyer | Paris | 48.83664, 2.23401 | way/73019550 |  |
| (unnamed) | statue | Antoine Vaudoyer | Paris | 48.83673, 2.23400 | way/73019761 |  |
| (unnamed) | statue |  | Paris | 48.82093, 2.33822 | way/993266454 |  |
| (unnamed) | sculpture | Charles-Auguste Lebourg | Paris | 48.88601, 2.34145 | node/528275434 | Q829304 |
| (unnamed) | sculpture | Charles-Auguste Lebourg | Paris | 48.86715, 2.35318 | node/569927613 |  |
| (unnamed) | sculpture |  | Paris | 48.83283, 2.23136 | node/1000092836 |  |
| (unnamed) | sculpture | Jean-François Briant | Paris | 48.84486, 2.38880 | node/1091703727 |  |
| (unnamed) | sculpture |  | Paris | 48.84417, 2.35664 | node/1125739567 |  |
| (unnamed) | sculpture |  | Paris | 48.84694, 2.23879 | node/1232263982 |  |
| (unnamed) | sculpture |  | Paris | 48.86198, 2.32844 | node/2165181097 |  |
| (unnamed) | sculpture |  | Paris | 48.86259, 2.32786 | node/2165181104 |  |
| (unnamed) | sculpture |  | Paris | 48.86269, 2.32793 | node/2165181106 |  |
| (unnamed) | sculpture |  | Paris | 48.86367, 2.32865 | node/2165181117 |  |
| (unnamed) | sculpture |  | Paris | 48.86372, 2.33010 | node/2165181118 |  |
| (unnamed) | sculpture |  | Paris | 48.86376, 2.32872 | node/2165181119 |  |
| (unnamed) | sculpture |  | Paris | 48.86381, 2.32979 | node/2165181120 |  |
| (unnamed) | sculpture |  | Paris | 48.84187, 2.38734 | node/2361728730 | Q23310554 |
| (unnamed) | sculpture |  | Paris | 48.84202, 2.38706 | node/2361728739 |  |
| (unnamed) | sculpture |  | Paris | 48.85533, 2.36410 | node/2386595355 |  |
| (unnamed) | sculpture |  | Paris | 48.87563, 2.30357 | node/2415681449 |  |
| (unnamed) | sculpture | Davos Hanich | Paris | 48.88542, 2.37711 | node/2432317066 |  |
| (unnamed) | sculpture | Laurence Jenkell | Paris | 48.87360, 2.29677 | node/2680737661 |  |
| (unnamed) | sculpture |  | Paris | 48.86188, 2.32875 | node/3404801947 |  |
| (unnamed) | sculpture |  | Paris | 48.86175, 2.26806 | node/4036295139 |  |
| (unnamed) | sculpture |  | Paris | 48.82966, 2.27787 | node/5375202514 |  |
| (unnamed) | sculpture |  | Paris | 48.82933, 2.27833 | node/5375202515 |  |
| (unnamed) | sculpture | Shamaï Haber | Paris | 48.84990, 2.32679 | node/5978053557 |  |
| (unnamed) | sculpture |  | Paris | 48.82605, 2.22567 | node/6422742221 |  |
| (unnamed) | sculpture |  | Paris | 48.87792, 2.36932 | node/6459434548 |  |
| (unnamed) | sculpture | Wim Delvoye | Paris | 48.83490, 2.33663 | node/6842746639 |  |
| (unnamed) | sculpture |  | Paris | 48.87082, 2.24688 | node/7302427660 |  |
| (unnamed) | sculpture |  | Paris | 48.87086, 2.24687 | node/7302427661 |  |
| (unnamed) | sculpture |  | Paris | 48.87078, 2.24687 | node/7302427662 |  |
| (unnamed) | sculpture |  | Paris | 48.87074, 2.24682 | node/7302427663 |  |
| (unnamed) | sculpture |  | Paris | 48.87071, 2.24674 | node/7302427664 |  |
| (unnamed) | sculpture |  | Paris | 48.87070, 2.24666 | node/7302427665 |  |
| (unnamed) | sculpture |  | Paris | 48.87073, 2.24655 | node/7302427666 |  |
| (unnamed) | sculpture |  | Paris | 48.87077, 2.24650 | node/7302427667 |  |
| (unnamed) | sculpture |  | Paris | 48.87081, 2.24648 | node/7302427668 |  |
| (unnamed) | sculpture |  | Paris | 48.87086, 2.24648 | node/7302427669 |  |
| (unnamed) | sculpture |  | Paris | 48.87091, 2.24651 | node/7302427670 |  |
| (unnamed) | sculpture |  | Paris | 48.87094, 2.24657 | node/7302427671 |  |
| (unnamed) | sculpture |  | Paris | 48.82447, 2.31406 | node/7918375385 |  |
| (unnamed) | sculpture |  | Paris | 48.87393, 2.37632 | node/8016053585 |  |
| (unnamed) | sculpture |  | Paris | 48.85726, 2.36681 | node/8140118772 |  |
| (unnamed) | sculpture |  | Paris | 48.84144, 2.33414 | node/8578611471 |  |
| (unnamed) | sculpture |  | Paris | 48.82415, 2.26033 | node/8886856084 |  |
| (unnamed) | sculpture |  | Paris | 48.85958, 2.36216 | node/9089019622 |  |
| (unnamed) | sculpture |  | Paris | 48.86509, 2.35698 | node/9386410852 |  |
| (unnamed) | sculpture |  | Paris | 48.82951, 2.37055 | node/9509756811 |  |
| (unnamed) | sculpture |  | Paris | 48.83649, 2.23328 | node/9732818364 |  |
| (unnamed) | sculpture |  | Paris | 48.82220, 2.32297 | node/9935100715 |  |
| (unnamed) | sculpture |  | Paris | 48.87789, 2.37175 | node/9988054063 |  |
| (unnamed) | sculpture |  | Paris | 48.83341, 2.23751 | node/10069160162 |  |
| (unnamed) | sculpture |  | Paris | 48.86396, 2.27619 | node/10086459927 |  |
| (unnamed) | sculpture |  | Paris | 48.82351, 2.25210 | node/10304023953 |  |
| (unnamed) | sculpture |  | Paris | 48.82637, 2.25644 | node/10558929699 |  |
| (unnamed) | sculpture |  | Paris | 48.89766, 2.35968 | node/10587027563 |  |
| (unnamed) | sculpture | Pawel Jocz | Paris | 48.83432, 2.24728 | node/10704907422 |  |
| (unnamed) | sculpture |  | Paris | 48.89439, 2.31815 | node/10831845887 |  |
| (unnamed) | sculpture | Magda Frank | Paris | 48.83732, 2.32275 | node/10966380223 |  |
| (unnamed) | sculpture |  | Paris | 48.86450, 2.27360 | node/11030459996 |  |
| (unnamed) | sculpture |  | Paris | 48.89295, 2.28723 | node/11030838827 |  |
| (unnamed) | sculpture |  | Paris | 48.89243, 2.28770 | node/11030838828 |  |
| (unnamed) | sculpture |  | Paris | 48.83526, 2.36321 | node/11080379740 |  |
| (unnamed) | sculpture |  | Paris | 48.82702, 2.22372 | node/11085885916 |  |
| (unnamed) | sculpture |  | Paris | 48.82682, 2.22444 | node/11085885917 |  |
| (unnamed) | sculpture |  | Paris | 48.85163, 2.36209 | node/11114591317 |  |
| (unnamed) | sculpture |  | Paris | 48.85161, 2.36213 | node/11114591318 |  |
| (unnamed) | sculpture |  | Paris | 48.83833, 2.32643 | node/11117108500 |  |
| (unnamed) | sculpture | Denis Mondineu | Paris | 48.83792, 2.32651 | node/11117157071 |  |
| (unnamed) | sculpture |  | Paris | 48.83761, 2.33176 | node/11119949548 |  |
| (unnamed) | sculpture |  | Paris | 48.85597, 2.35294 | node/11161114694 |  |
| (unnamed) | sculpture |  | Paris | 48.85603, 2.35298 | node/11161114695 |  |
| (unnamed) | sculpture |  | Paris | 48.85566, 2.37384 | node/11197377925 |  |
| (unnamed) | sculpture |  | Paris | 48.89381, 2.31735 | node/11200427120 |  |
| (unnamed) | sculpture | Paul Gasq | Paris | 48.86323, 2.39101 | node/11211024127 |  |
| (unnamed) | sculpture |  | Paris | 48.86284, 2.39297 | node/11215712821 |  |
| (unnamed) | sculpture | Aimé Millet | Paris | 48.86267, 2.39252 | node/11215729570 |  |
| (unnamed) | sculpture | Auguste Clésinger | Paris | 48.86013, 2.39282 | node/11218161907 |  |
| (unnamed) | sculpture | Jack VANARSKY | Paris | 48.86002, 2.39293 | node/11218161916 |  |
| (unnamed) | sculpture |  | Paris | 48.86054, 2.39253 | node/11218230438 |  |
| (unnamed) | sculpture | Adolphe Wansart | Paris | 48.86073, 2.39279 | node/11227563631 |  |
| (unnamed) | sculpture | Albert-Ernest Carrier-Belleuse | Paris | 48.85862, 2.39333 | node/11227602703 |  |
| (unnamed) | sculpture | Victor Edmond Leharivel-Durocher | Paris | 48.86065, 2.39087 | node/11229594327 |  |
| (unnamed) | sculpture |  | Paris | 48.86811, 2.31459 | node/11229781855 |  |
| (unnamed) | sculpture |  | Paris | 48.86812, 2.31458 | node/11229781856 |  |
| (unnamed) | sculpture |  | Paris | 48.86814, 2.31457 | node/11229781857 |  |
| (unnamed) | sculpture |  | Paris | 48.86816, 2.31458 | node/11229781858 |  |
| (unnamed) | sculpture |  | Paris | 48.86818, 2.31459 | node/11229781859 |  |
| (unnamed) | sculpture |  | Paris | 48.86409, 2.29865 | node/11253842725 |  |
| (unnamed) | sculpture |  | Paris | 48.82792, 2.24877 | node/11385317903 |  |
| (unnamed) | sculpture |  | Paris | 48.86378, 2.28195 | node/11434746165 |  |
| (unnamed) | sculpture |  | Paris | 48.85955, 2.32837 | node/11443278055 |  |
| (unnamed) | sculpture | Ludmilla Tcherina | Paris | 48.88756, 2.33091 | node/11497434529 |  |
| (unnamed) | sculpture |  | Paris | 48.82546, 2.38578 | node/11627968304 |  |
| (unnamed) | sculpture |  | Paris | 48.82536, 2.38573 | node/11627968311 |  |
| (unnamed) | sculpture |  | Paris | 48.83804, 2.36418 | node/11770239539 |  |
| (unnamed) | sculpture |  | Paris | 48.83995, 2.36260 | node/11770239545 |  |
| (unnamed) | sculpture |  | Paris | 48.86415, 2.29282 | node/12025262621 |  |
| (unnamed) | sculpture | Shamaï HABER | Paris | 48.83413, 2.31388 | node/12055564842 |  |
| (unnamed) | sculpture |  | Paris | 48.86040, 2.35969 | node/12087731505 |  |
| (unnamed) | sculpture |  | Paris | 48.86983, 2.37841 | node/12197770475 |  |
| (unnamed) | sculpture |  | Paris | 48.83001, 2.23380 | node/12229838532 |  |
| (unnamed) | sculpture |  | Paris | 48.85937, 2.28878 | node/12314297227 |  |
| (unnamed) | sculpture | Aristide Maillol | Paris | 48.85452, 2.32490 | node/12478044900 |  |
| (unnamed) | sculpture |  | Paris | 48.83146, 2.30087 | node/12631340883 |  |
| (unnamed) | sculpture |  | Paris | 48.82460, 2.21995 | node/12730648538 |  |
| (unnamed) | sculpture |  | Paris | 48.82861, 2.33914 | node/12785250595 |  |
| (unnamed) | sculpture |  | Paris | 48.86904, 2.34074 | node/12787675575 |  |
| (unnamed) | sculpture |  | Paris | 48.86945, 2.34093 | node/12787675576 |  |
| (unnamed) | sculpture |  | Paris | 48.86914, 2.34195 | node/12787675577 |  |
| (unnamed) | sculpture |  | Paris | 48.86892, 2.34184 | node/12787675578 |  |
| (unnamed) | sculpture |  | Paris | 48.86052, 2.36529 | node/12789644441 |  |
| (unnamed) | sculpture |  | Paris | 48.83155, 2.30129 | node/12850869361 |  |
| (unnamed) | sculpture |  | Paris | 48.88383, 2.23191 | node/13065563919 |  |
| (unnamed) | sculpture |  | Paris | 48.88699, 2.28612 | node/13142889773 |  |
| (unnamed) | sculpture |  | Paris | 48.84768, 2.37037 | node/13255661971 |  |
| (unnamed) | sculpture |  | Paris | 48.86487, 2.38910 | node/13255661976 |  |
| (unnamed) | sculpture | Émile Gilioli | Paris | 48.84873, 2.36831 | node/13278130377 |  |
| (unnamed) | sculpture |  | Paris | 48.82537, 2.27045 | node/13366451317 |  |
| (unnamed) | sculpture |  | Paris | 48.87600, 2.36141 | node/13760969156 |  |
| (unnamed) | sculpture |  | Paris | 48.85784, 2.26821 | node/13814369528 |  |
| (unnamed) | sculpture |  | Paris | 48.85517, 2.39779 | node/13936773706 |  |
| (unnamed) | sculpture |  | Paris | 48.84722, 2.34951 | node/14002630650 |  |
| (unnamed) | sculpture |  | Paris | 48.83714, 2.38167 | node/14006408680 |  |
| (unnamed) | sculpture |  | Paris | 48.82827, 2.29824 | node/14020390512 |  |
| (unnamed) | sculpture |  | Paris | 48.82854, 2.29705 | node/14020410802 |  |
| (unnamed) | sculpture |  | Paris | 48.84444, 2.30629 | node/14277349908 |  |
| (unnamed) | sculpture |  | Paris | 48.83998, 2.30076 | way/120726128 | Q17984024 |
| (unnamed) | sculpture |  | Paris | 48.84051, 2.30041 | way/120726146 | Q23459643 |
| (unnamed) | sculpture |  | Paris | 48.82064, 2.34068 | way/993266405 |  |
| (unnamed) | sculpture | Auguste Guénot | Paris | 48.86389, 2.29756 | way/1214526932 |  |
| (unnamed) | sculpture | Léon Drivier | Paris | 48.86387, 2.29748 | way/1214526933 |  |
| (unnamed) | sculpture |  | Paris | 48.85675, 2.29834 | way/69034493 |  |
| (unnamed) | sculpture |  | Paris | 48.85695, 2.29863 | way/69034507 |  |
| (unnamed) | bust | Pierre Jean David d’Angers | Paris | 48.86280, 2.39314 | node/1915793659 |  |
| (unnamed) | bust | Philippe Grass | Paris | 48.86284, 2.39318 | node/2765555559 |  |
| (unnamed) | bust | JH Coeffin | Paris | 48.87920, 2.29103 | node/4294378829 | Q23608361 |
| (unnamed) | bust | Maria Kwietniewska | Paris | 48.84412, 2.34456 | node/5371367038 |  |
| (unnamed) | bust |  | Paris | 48.88143, 2.31572 | node/7722291295 |  |
| (unnamed) | bust |  | Paris | 48.84969, 2.36788 | node/7942727044 |  |
| (unnamed) | bust | Charles Romain Capellaro | Paris | 48.86232, 2.39435 | node/10555420254 | Q240643 |
| (unnamed) | bust |  | Paris | 48.89760, 2.30416 | node/11034676044 |  |
| (unnamed) | bust | Renato Carvillani | Paris | 48.86335, 2.39057 | node/11211039170 |  |
| (unnamed) | bust |  | Paris | 48.86273, 2.39301 | node/11215712810 |  |
| (unnamed) | bust | Ferdinand Taluet | Paris | 48.86276, 2.39299 | node/11215712819 |  |
| (unnamed) | bust | Hendrik Andersen | Paris | 48.86077, 2.39429 | node/11218230499 |  |
| (unnamed) | bust | Michel Béguine | Paris | 48.86091, 2.39463 | node/11218230531 |  |
| (unnamed) | bust | David d'Angers | Paris | 48.86066, 2.39087 | node/11229594325 |  |
| (unnamed) | bust |  | Paris | 48.88758, 2.33088 | node/11497434528 |  |
| (unnamed) | bust |  | Paris | 48.88730, 2.33107 | node/11497434530 |  |
| (unnamed) | bust |  | Paris | 48.83806, 2.36407 | node/11770239538 |  |
| (unnamed) | bust |  | Paris | 48.86262, 2.30594 | node/13928462929 | Q643348 |
| (unnamed) | bust | Denis Saula | Paris | 48.82784, 2.35224 | node/14029667808 |  |

## Paris: generic figure beside a GLB (probably drawn twice) (50)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Buchenwald-Dora | statue |  | Paris | 48.86017, 2.39980 | node/13990513306 | auschwitz-birkenau, 13 m off |
| Cariatide à l'urne | statue | Auguste Rodin | Paris | 48.85519, 2.31553 | node/13667364119 | la-muse-whistler, 13 m off |
| Cariatide à la pierre | statue | Auguste Rodin | Paris | 48.85512, 2.31611 | node/13667335742 | cybele, 12 m off |
| Daphné | statue | Nicolas Coustou | Paris | 48.86299, 2.32763 | node/5341809810 | Q18147632; apollon, 9 m off |
| Flore | statue |  | Paris | 48.84654, 2.33783 | node/3099607379 | flore, 96 m off |
| Génie au trident | statue | André Massoulle | Paris | 48.86313, 2.31379 | node/6064833264 | la-france-a-la-renaissance, 11 m off |
| Hippomene | statue | Guillaume Coustou the Elder | Paris | 48.86359, 2.32807 | node/5341809805 | Q18147630; atalante, 8 m off |
| Jeanne d'Albret | statue | Jean-Louis Brian | Paris | 48.84639, 2.33810 | node/3099199085 | Q18145893; clemence-isaure, 13 m off |
| L'Enfant au crabe | statue | Léopold Morice | Paris | 48.86413, 2.31386 | node/6064833266 | la-renommee-des-arts, 14 m off |
| La Renommée de l'agriculture | statue | Emmanuel Frémiet | Paris | 48.86423, 2.31326 | node/2387521928 | Q18168650; la-france-moderne, 9 m off |
| Les Lions | statue | Jean Baptiste Henraux | Paris | 48.84573, 2.33678 | node/2047063911 | Q18191173; les-lions, 50 m off |
| Montaigne assis | statue |  | Paris | 48.84993, 2.34400 | node/1904888793 | Q18180821; louve-romaine-allaitant-remus-et-romulus, 13 m off |
| Stefan Zweig | statue |  | Paris | 48.84837, 2.33345 | node/3099604764 | Q18191193; l-effort, 10 m off |
| Athéna | sculpture | Philippe-Laurent Roland | Paris | 48.86223, 2.31905 | node/2387428446 | Q23640105; michel-de-l-hospital-le-conciliateur, 12 m off |
| Bossuet | sculpture |  | Paris | 48.85089, 2.33327 | node/2757845104 | massillon, 6 m off |
| buffet d'eau | sculpture | Félix Févola | Paris | 48.86417, 2.29715 | way/1214526919 | la-france, 8 m off |
| Buffon | sculpture |  | Paris | 48.84213, 2.35673 | node/1125740351 | buffon, 89 m off |
| Cheval du Monument au général Alvear | sculpture | Antoine Bourdelle | Paris | 48.84305, 2.31864 | node/7973345012 | le-fruit, 11 m off |
| Henri-François d'Aguesseau - L'unificateur | sculpture | Jean-Joseph Foucou | Paris | 48.86248, 2.31863 | node/2387435776 | Q23639970; jean-baptiste-colbert-l-organisateur, 10 m off |
| L’enfant au crabe | sculpture | Lépold Morice | Paris | 48.86419, 2.31328 | node/11255289458 | la-france-moderne, 13 m off |
| L'hiver | sculpture | Jean Raon | Paris | 48.86464, 2.32479 | node/4086247186 | ceres-ou-l-ete, 13 m off |
| L'Homme | sculpture | Pierre Traverse | Paris | 48.86156, 2.28912 | node/2680395469 | trocadero-taureau, 15 m off |
| La Femme maure | sculpture | Anna Quinquaud | Paris | 48.86414, 2.29704 | way/1214526926 | la-france, 13 m off |
| Le lion, gardien du Jardin des plantes | sculpture | Alfred Jacquemart | Paris | 48.84369, 2.35551 | node/1107054357 | Q61782608; le-festin-des-lions, 7 m off |
| Les Amours | sculpture | Henri Désiré Gauquié | Paris | 48.86317, 2.31379 | node/11112345644 | la-renommee-au-combat, 11 m off |
| Les Amours | sculpture | Henri Désiré Gauquié | Paris | 48.86419, 2.31391 | node/11255289456 | la-france-de-charlemagne, 13 m off |
| Pierre de Wissant | sculpture | Rodin | Paris | 48.85491, 2.31627 | node/6796052295 | pierre-de-wissant, 13 m off |
| Pierre de Wissant | sculpture | Rodin | Paris | 48.85493, 2.31644 | way/279114996 | pierre-de-wissant, 8 m off |
| Poème mythique | sculpture | Jimenez Deridia | Paris | 48.88601, 2.29016 | node/13244746547 | Q23608189; jose-enrique-rodo, 13 m off |
| Vertumne | sculpture | François Barois | Paris | 48.86414, 2.32453 | node/4086247185 | Q18147628; pomone, 9 m off |
| Véturie | sculpture | Pierre Le Gros jr. | Paris | 48.86488, 2.32471 | node/2165181094 | Q18147627; ceres-ou-l-ete, 15 m off |
| (unnamed) | sculpture |  | Paris | 48.86257, 2.32984 | node/830365593 | la-misere, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.86334, 2.32944 | node/830365705 | le-centaur-nessus-enlevant-dejanire, 10 m off |
| (unnamed) | sculpture |  | Paris | 48.86319, 2.32874 | node/830365843 | le-serment-de-spartacus, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.86279, 2.33001 | node/830365844 | cain-venant-de-tuer-son-frere-abel, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.86329, 2.32931 | node/830365915 | le-centaur-nessus-enlevant-dejanire, 8 m off |
| (unnamed) | sculpture |  | Paris | 48.86320, 2.32889 | node/830365947 | le-serment-de-spartacus, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.84342, 2.36363 | node/1125739593 | stegosaure, 14 m off |
| (unnamed) | sculpture |  | Paris | 48.86242, 2.32915 | node/2165181099 | le-bon-samaritain, 9 m off |
| (unnamed) | sculpture |  | Paris | 48.86247, 2.32927 | node/2165181100 | le-bon-samaritain, 8 m off |
| (unnamed) | sculpture |  | Paris | 48.86252, 2.32884 | node/2165181102 | alexandre-combattant, 9 m off |
| (unnamed) | sculpture |  | Paris | 48.86256, 2.32969 | node/2165181103 | la-misere, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.86261, 2.32881 | node/2165181105 | alexandre-combattant, 8 m off |
| (unnamed) | sculpture |  | Paris | 48.86287, 2.32992 | node/2165181109 | cain-venant-de-tuer-son-frere-abel, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.86289, 2.32866 | node/2165181110 | medee, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.86297, 2.32858 | node/2165181111 | medee, 7 m off |
| (unnamed) | sculpture |  | Paris | 48.86315, 2.32977 | node/2165181114 | thesee-combattant-le-minotaure, 8 m off |
| (unnamed) | sculpture |  | Paris | 48.86325, 2.32975 | node/2165181115 | thesee-combattant-le-minotaure, 10 m off |
| (unnamed) | sculpture |  | Paris | 48.86298, 2.31395 | node/11112345643 | la-france-a-la-renaissance, 12 m off |
| (unnamed) | sculpture |  | Paris | 48.86438, 2.31408 | node/11112603688 | la-france-de-charlemagne, 13 m off |

## Paris: on a landmark builder's spot, no GLB (197)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Carolina | statue | Marcello Tommasi | Paris | 48.85701, 2.33667 | node/5355026411 | Q2939929; Institut de France (institutWings) |
| Champollion | statue |  | Paris | 48.84893, 2.34545 | node/4547721846 | Collège de France (collegeDeFrance) |
| Chevaux de Marly | statue | Guillaume Coustou | Paris | 48.86603, 2.31989 | way/553416270 | Q2963060; Concorde: Chevaux de Marly, north (marlyPedestal) |
| Chevaux de Marly | statue | Guillaume Coustou | Paris | 48.86578, 2.31971 | way/553416271 | Q2963060; Concorde: Chevaux de Marly, south (marlyPedestal) |
| Claude Bernard | statue |  | Paris | 48.84921, 2.34561 | node/3370212880 | Q208230; Collège de France (collegeDeFrance) |
| Couple de lutteurs corps à corps (série Nouba) | statue | Ousman Sow | Paris | 48.86314, 2.33810 | node/9188677171 | Palais du Louvre (louvrePalace) |
| Daubenton | statue |  | Paris | 48.87889, 2.26394 | node/1000196804 | Jardin d’Acclimatation: la Grande Volière (acclimVoliere) |
| Docteur Guillaume Dupuytren | statue | Max Barneaud | Paris | 48.85478, 2.34891 | node/13611512808 | Hôtel-Dieu (hotelDieu) |
| Europe | statue | Pierre Margara | Paris | 48.82546, 2.39460 | node/4543821705 | Bercy 2 (bercy2) |
| Ève | statue | Raymond Couvègnes | Paris | 48.88234, 2.39933 | node/2529015915 | Q23637997; Butte du Chapeau Rouge: la fontaine d'Ève (chapeauEve) |
| Flore | statue | Marcel Gimond | Paris | 48.86255, 2.28826 | node/5718823305 | Palais de Chaillot (palaisChaillot) |
| Fontaine Saint-Michel | statue |  | Paris | 48.85320, 2.34367 | way/1175175570 | Q692839; Fontaine Saint-Michel (fontaineSaintMichel) |
| Henri de Monantheuil | statue |  | Paris | 48.84907, 2.34489 | node/4547721845 | Collège de France (collegeDeFrance) |
| Jean Jaures | statue |  | Paris | 48.88175, 2.23883 | node/13022876349 | Puteaux: Jean Jaurès (jauresPuteaux) |
| Jean-Rodolphe Perronet | statue |  | Paris | 48.88729, 2.25513 | node/8640934930 | Courbevoie: Jean-Rodolphe Perronet (perronetStatue) |
| L'Equité | statue | Jean-Louis Jaley | Paris | 48.85615, 2.34331 | node/2556891778 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| L'Instant Rond | statue | Patrice Tabart | Paris | 48.85740, 2.36078 | node/11194580268 | Hôtel d’Albret (parisCivic) |
| La Campagne | statue | Paul Cornet | Paris | 48.86242, 2.28847 | node/5718823307 | Palais de Chaillot (palaisChaillot) |
| La Force | statue | Jean-Louis Jaley | Paris | 48.85620, 2.34335 | node/2556891807 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| La Jeunesse | statue | Alexandre Descatoire | Paris | 48.86262, 2.28816 | node/5718823304 | Palais de Chaillot (palaisChaillot) |
| La Protection | statue | François Jouffroy | Paris | 48.85625, 2.34339 | node/2556891835 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| La Prudence | statue | Augustin Dumont | Paris | 48.85644, 2.34354 | node/2556891942 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| La Vérité | statue | Augustin Dumont | Paris | 48.85639, 2.34351 | node/2556891913 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| Le Châtiment | statue | François Jouffroy | Paris | 48.85634, 2.34347 | node/2556891885 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| Le Matin | statue | Pryas | Paris | 48.86248, 2.28837 | node/5718823306 | Palais de Chaillot (palaisChaillot) |
| Le Printemps | statue | Paul Niclausse | Paris | 48.86218, 2.28793 | node/5718823309 | Palais de Chaillot (palaisChaillot) |
| Le Triomphe de la République | statue | Aimé-Jules Dalou | Paris | 48.84839, 2.39592 | way/114877477 | Q3227834; Le Triomphe de la République (triompheRepublique) |
| Les fruits | statue | Félix Desruelles | Paris | 48.86212, 2.28804 | node/5718823310 | Palais de Chaillot (palaisChaillot) |
| Les jardins | statue | Robert Couturier | Paris | 48.86225, 2.28783 | node/5718823311 | Palais de Chaillot (palaisChaillot) |
| Les oiseaux | statue | Louis Brasseur | Paris | 48.86232, 2.28772 | node/5718823308 | Palais de Chaillot (palaisChaillot) |
| Les Taureaux | statue | Isidore Bonheur | Paris | 48.83258, 2.30082 | way/80146212 | Q3235705; Parc Georges-Brassens: the bull on the east (brassensBullEast) |
| Les Taureaux | statue | Isidore Bonheur | Paris | 48.83266, 2.30058 | way/80146226 | Q3235705; Parc Georges-Brassens: the bull on the west (brassensBullWest) |
| Lion | statue | Isidore Bonheur | Paris | 48.85627, 2.34330 | node/13038980892 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| Lion | statue | Isidore Bonheur | Paris | 48.85638, 2.34338 | node/13038980893 | Palais de Justice — the Harlay front (palaisJusticeHarlay) |
| Louis XIII | statue | Charles Dupaty | Paris | 48.85563, 2.36554 | way/948652816 | Q3497619; Square Louis-XIII (vosgesGarden) |
| Monument de l’amiral Gaspard de Coligny | statue | Gustave Crauk | Paris | 48.86145, 2.33975 | node/5687347684 | Palais du Louvre (louvrePalace) |
| Monument du Maréchal Moncey | statue |  | Paris | 48.88352, 2.32743 | way/68247750 | Q23637013; Monument du Maréchal Moncey (monumentMoncey) |
| Ours brun | statue | Georges Lucien Guyot | Paris | 48.84491, 2.35979 | node/3663080442 | Jardin des Plantes: the perspective (jardinPerspective) |
| Pouce | statue | Cesar | Paris | 48.82526, 2.23171 | node/6456309528 | Q56717881; La Seine Musicale (seineMusicale) |
| Statue d'Urbain Le Verrier | statue |  | Paris | 48.83682, 2.33653 | way/79611353 | Q23448474; Observatoire de Paris (observatoire) |
| Statue de Bernard Palissy | statue | Louis Barrias;Thiébaut | Paris | 48.85370, 2.33463 | node/9860140282 | Église Saint-Germain-des-Prés (saintGermainDesPres) |
| Statue de George Washington | statue | Daniel Chester French | Paris | 48.86474, 2.29391 | node/570349020 | Q3497629; George Washington — Place d'Iéna (washingtonIena) |
| Statue de la Liberté | statue | Auguste Bartholdi | Paris | 48.85002, 2.27970 | node/465294103 | Q1454363; Statue de la Liberté — Île aux Cygnes (statueLiberte) |
| Statue Equestre du Maréchal Ferdinand Foch | statue | Robert Wlérick et Raymond Martin | Paris | 48.86288, 2.28731 | way/79866636 | Q15726575; Foch — Place du Trocadéro (fochTrocadero) |
| Vénus genitrix | statue | Charles Dupaty | Paris | 48.84225, 2.35863 | node/6516371978 | Q18177096; Jardin des Plantes: the perspective (jardinPerspective) |
| Cariatides | sculpture | Jean Louis Brian | Paris | 48.86022, 2.33650 | node/11263923672 | Palais du Louvre (louvrePalace) |
| Cariatides | sculpture | Jean Louis Brian | Paris | 48.86020, 2.33659 | node/11263923673 | Palais du Louvre (louvrePalace) |
| Chevaux et Chien | sculpture | Georges Guyot | Paris | 48.86165, 2.28953 | node/2680395487 | Q18168647; Palais de Chaillot (palaisChaillot) |
| Chronos 10 | sculpture | Nicolas Schöffer | Paris | 48.84715, 2.36171 | node/5548108421 | Q2967310; Chronos 10 (chronos10) |
| Colonnes de Buren | sculpture | Daniel Buren | Paris | 48.86358, 2.33696 | way/244102108 | Q3232046; Colonnes de Buren (burenColumns) |
| Fers | sculpture | Driss Sans-Arcidet | Paris | 48.88283, 2.31059 | node/7952476083 | Q3069759; Fers (fers) |
| Flamme de la Liberté | sculpture | Auguste Bartholdi | Paris | 48.86419, 2.30088 | way/92316094 | Q3036228; Flamme de la Liberté (flammeLiberte) |
| Flore | sculpture | Louis-Aimé Lejeune | Paris | 48.86171, 2.28870 | node/5310162927 | Palais de Chaillot (palaisChaillot) |
| Gay-Lussac | sculpture |  | Paris | 48.84245, 2.35654 | node/1125739693 | Jardin des Plantes: the Grandes Serres (grandesSerres) |
| Hautes Herbes | sculpture | Béatrice Guichard | Paris | 48.85991, 2.34057 | node/8458628895 | Q3128616; Hautes Herbes (hautesHerbes) |
| Hommage à Charlie Parker | sculpture | Alain Kirili | Paris | 48.82878, 2.37884 | node/2378280508 | Q3139725; Hommage à Charlie Parker (charlieParker) |
| Hommage à Saint-John Perse | sculpture | Patrice Alexandre | Paris | 48.84353, 2.35675 | node/6516452098 | Q18177090; Jardin des Plantes: the Grandes Serres (grandesSerres) |
| Interpénétration des deux espaces | sculpture | Guy de Rougemont | Paris | 48.84822, 2.35948 | node/11813823746 | Q3153574; Interpénétration des deux espaces (rougemontEspaces) |
| Jussieu | sculpture |  | Paris | 48.84237, 2.35659 | node/1125740071 | Jardin des Plantes: the Grandes Serres (grandesSerres) |
| L'Abondance | sculpture | Louis Petitot | Paris | 48.85993, 2.33298 | node/4839163374 | Q589000; Palais du Louvre (louvrePalace) |
| L'apporteur de l'espoir | sculpture | Denis Monfleur | Paris | 48.84266, 2.36654 | node/7911947885 | Gare d'Austerlitz (gareDAusterlitz) |
| L'Arc | sculpture | Urs Fischer | Paris | 48.83446, 2.37031 | node/9507816975 | L'Arc (Urs Fischer, parvis Alan-Turing) (sculptureLArc) |
| L'Arche | sculpture | Pierre Tual | Paris | 48.86520, 2.34400 | node/4905280031 | Q3202261; Poste centrale du Louvre (posteLouvre) |
| L'Art | sculpture | Auguste Ottin | Paris | 48.86024, 2.33643 | node/11263923670 | Palais du Louvre (louvrePalace) |
| L'Industrie | sculpture | Louis Petitot | Paris | 48.85982, 2.33346 | node/4839163373 | Q589000; Palais du Louvre (louvrePalace) |
| La Défense du Foyer | sculpture | Émile Boisseau | Paris | 48.85729, 2.31460 | node/9791175814 | Q23639918; Square d'Ajaccio: La Défense du foyer (ajaccioGroup) |
| La Femme | sculpture | Daniel Bacqué | Paris | 48.86171, 2.28935 | node/2680395492 | Palais de Chaillot (palaisChaillot) |
| La Sculpture et la Peinture | sculpture | Jean Louis Brian | Paris | 48.86021, 2.33654 | node/11263923671 | Palais du Louvre (louvrePalace) |
| La sphère des droits de l'homme | sculpture | Walter De Maria | Paris | 48.86148, 2.31854 | way/664165869 | Q23640124; Palais Bourbon — ranges and cour d'honneur (bourbonCourts) |
| Le Globe symbolique | sculpture |  | Paris | 48.84937, 2.30483 | node/4680186199 | Q3223122; Le Globe symbolique (globeSymbolique) |
| Le Kiosque des Noctambules - Bouche de Métro | sculpture |  | Paris | 48.86313, 2.33606 | way/1279485597 | Q3223836; Le Kiosque des Noctambules (bouche de métro Palais-Royal) (kiosqueNoctambules) |
| Le Lion de Belfort | sculpture | Auguste Bartholdi | Paris | 48.83434, 2.33248 | way/79629168 | Q3241785; Le Lion de Belfort (lionDeBelfort) |
| Le Travail manuel | sculpture | Auguste Ottin | Paris | 48.86019, 2.33666 | node/11263923669 | Palais du Louvre (louvrePalace) |
| Les vautours | sculpture | Louis de Monard | Paris | 48.88789, 2.31582 | node/7810946181 | Q3236018; Square des Batignolles: the pond’s rock and Vautours (batignollesRocks) |
| Madame Boucicaut et Madame de Hirsch | sculpture | Paul Moreau | Paris | 48.85152, 2.32637 | node/2824347401 | Q23640079; Square Boucicaut: the monument (boucicautMonument) |
| Mind Accumulation | sculpture | Micha Laury | Paris | 48.84710, 2.36149 | node/5548108422 | Q3314761; Mind Accumulation (mindAccumulation) |
| Molosse | sculpture | André Abbal | Paris | 48.83334, 2.35126 | node/14029449792 | Mobilier National — Perret (mobilierNational) |
| Monochrome for Paris | sculpture | Nancy Rubins | Paris | 48.82972, 2.38187 | node/8319722248 | Q15726556; Halle aux Farines (halleAuxFarines) |
| Montesquieu | sculpture |  | Paris | 48.86170, 2.31786 | way/644565245 | Palais Bourbon — ranges and cour d'honneur (bourbonCourts) |
| Monument des Martyrs de la Résistance | sculpture |  | Paris | 48.88354, 2.23313 | node/2155909506 | Puteaux: Monument des Martyrs de la Résistance (martyrsResistance) |
| Parmentier | sculpture |  | Paris | 48.84289, 2.33610 | node/11128844988 | Faculté de Pharmacie de Paris (facultePharmacie) |
| Pasteur | sculpture |  | Paris | 48.84727, 2.31162 | way/238841686 | Q23639908; Monument à Pasteur (monumentPasteur) |
| Pomone | sculpture | Robert Wlérick | Paris | 48.86199, 2.28911 | node/5310162926 | Q23593489; Palais de Chaillot (palaisChaillot) |
| Quelque chose de... | sculpture | Bertrand Lavier | Paris | 48.83989, 2.37890 | node/9088729008 | Q108537261; Ministère de l'Économie et des Finances (Bercy) (bercyMinistry) |
| René-Just Haüy | sculpture |  | Paris | 48.84242, 2.35656 | node/1125740465 | Jardin des Plantes: the Grandes Serres (grandesSerres) |
| Théodore Monod | sculpture |  | Paris | 48.84331, 2.35624 | node/1125740266 | Jardin des Plantes: the Grandes Serres (grandesSerres) |
| Tierra de México en tierra de Francia | sculpture | Águeda Lozano | Paris | 48.86549, 2.28331 | node/10771834138 | Q23593554; Tierra de México en tierra de Francia (tierraDeMexico) |
| Vertebrata | sculpture | Quentin Garel | Paris | 48.84272, 2.35849 | node/6516420010 | Jardin des Plantes: the perspective (jardinPerspective) |
| Alphonse de Lamartine | bust |  | Paris | 48.84184, 2.34448 | node/1750393708 | École normale supérieure: the Rue d'Ulm |
| André Marie Ampère | bust |  | Paris | 48.84213, 2.34475 | node/1750393712 | École normale supérieure: the Rue d'Ulm |
| Antoine Laurent de Jussieu | bust |  | Paris | 48.84189, 2.34515 | node/1750393717 | École normale supérieure: the Rue d'Ulm |
| Antoine Lavoisier | bust |  | Paris | 48.84206, 2.34506 | node/14058947901 | École normale supérieure: the Rue d'Ulm |
| Augustin Fresnel | bust |  | Paris | 48.84214, 2.34470 | node/1750393722 | École normale supérieure: the Rue d'Ulm |
| Augustin Louis Cauchy | bust |  | Paris | 48.84209, 2.34461 | node/1750393739 | École normale supérieure: the Rue d'Ulm |
| Augustin Thierry | bust |  | Paris | 48.84191, 2.34452 | node/1750393743 | École normale supérieure: the Rue d'Ulm |
| BAILLARGER | bust |  | Paris | 48.83986, 2.36365 | node/11770239543 | La Salpêtrière — the main front (salpetriere) |
| Blaise Pascal | bust |  | Paris | 48.84179, 2.34510 | node/1750393748 | École normale supérieure: the Rue d'Ulm |
| Buste d'August Strindberg | bust | Carl Eldh | Paris | 48.85122, 2.33551 | node/5324451135 | Q7724; Église Saint-Sulpice (saintSulpice) |
| Charles Rollin | bust |  | Paris | 48.84181, 2.34447 | node/1750393751 | École normale supérieure: the Rue d'Ulm |
| Claude Louis Berthollet | bust |  | Paris | 48.84205, 2.34511 | node/1750393754 | École normale supérieure: the Rue d'Ulm |
| Claude Pouillet | bust |  | Paris | 48.84207, 2.34501 | node/1750393757 | École normale supérieure: the Rue d'Ulm |
| Étienne Geoffroy Saint-Hilaire | bust |  | Paris | 48.84199, 2.34520 | node/1750393886 | École normale supérieure: the Rue d'Ulm |
| Fénelon | bust |  | Paris | 48.84169, 2.34480 | node/1750393769 | École normale supérieure: the Rue d'Ulm |
| François Arago | bust |  | Paris | 48.84211, 2.34485 | node/1750393760 | École normale supérieure: the Rue d'Ulm |
| François Sulpice Beudant | bust |  | Paris | 48.84192, 2.34517 | node/1750393763 | École normale supérieure: the Rue d'Ulm |
| François-René de Chateaubriand | bust |  | Paris | 48.84188, 2.34450 | node/1750393766 | École normale supérieure: the Rue d'Ulm |
| George Cuvier | bust |  | Paris | 48.84446, 2.35723 | node/10036333703 | Jardin des Plantes: the perspective (jardinPerspective) |
| Georges Cuvier | bust |  | Paris | 48.84186, 2.34513 | node/1750393783 | École normale supérieure: the Rue d'Ulm |
| Georges-Louis Leclerc de Buffon | bust |  | Paris | 48.84203, 2.34458 | node/1750393788 | École normale supérieure: the Rue d'Ulm |
| Gustave Larroumet 1852-1903 | bust |  | Paris | 48.86332, 2.33627 | node/12748789250 | Palais-Royal — the Conseil d'État and the Cour d'honneur (palaisRoyal) |
| Jacques-Bénigne Bossuet | bust |  | Paris | 48.84168, 2.34485 | node/1750393793 | École normale supérieure: the Rue d'Ulm |
| Jean de La Bruyère | bust |  | Paris | 48.84172, 2.34469 | node/1750393801 | École normale supérieure: the Rue d'Ulm |
| Jean de La Fontaine | bust |  | Paris | 48.84167, 2.34491 | node/1750393804 | École normale supérieure: the Rue d'Ulm |
| Jean Racine | bust |  | Paris | 48.84169, 2.34504 | node/1750393796 | École normale supérieure: the Rue d'Ulm |
| Jean-Baptiste Biot | bust |  | Paris | 48.84208, 2.34496 | node/1750393807 | École normale supérieure: the Rue d'Ulm |
| Jean-Baptiste Massillon | bust |  | Paris | 48.84173, 2.34464 | node/1750393810 | École normale supérieure: the Rue d'Ulm |
| Jean-Jacques Rousseau | bust |  | Paris | 48.84176, 2.34449 | node/1750393814 | École normale supérieure: the Rue d'Ulm |
| Joseph-Louis Lagrange | bust |  | Paris | 48.84206, 2.34459 | node/1750393817 | École normale supérieure: the Rue d'Ulm |
| Léon Foucault | bust |  | Paris | 48.84212, 2.34480 | node/1750393835 | École normale supérieure: the Rue d'Ulm |
| Louis Jacques Thénard | bust |  | Paris | 48.84196, 2.34518 | node/1750393826 | École normale supérieure: the Rue d'Ulm |
| Louis Joseph Gay Lussac | bust |  | Paris | 48.84204, 2.34515 | node/1750393830 | École normale supérieure: the Rue d'Ulm |
| Molière | bust |  | Paris | 48.84172, 2.34507 | node/1750393839 | École normale supérieure: the Rue d'Ulm |
| Montesqieu | bust |  | Paris | 48.84175, 2.34454 | node/1750393844 | École normale supérieure: the Rue d'Ulm |
| Monument en la mémoire du Général de Gaulle | bust |  | Paris | 48.88381, 2.23296 | node/2155909509 | Puteaux: Monument Général de Gaulle (gaullePuteaux) |
| Nicolas Boileau | bust |  | Paris | 48.84166, 2.34497 | node/1750393849 | École normale supérieure: the Rue d'Ulm |
| Nicolas Malebranche | bust |  | Paris | 48.84171, 2.34475 | node/1750393852 | École normale supérieure: the Rue d'Ulm |
| Pierre Corneille | bust |  | Paris | 48.84176, 2.34508 | node/1750393857 | École normale supérieure: the Rue d'Ulm |
| Pierre-Simon Laplace | bust |  | Paris | 48.84210, 2.34490 | node/1750393860 | École normale supérieure: the Rue d'Ulm |
| René Descartes | bust |  | Paris | 48.84182, 2.34511 | node/1750393863 | École normale supérieure: the Rue d'Ulm |
| Siméon Denis Poisson | bust |  | Paris | 48.84212, 2.34462 | node/1750393871 | École normale supérieure: the Rue d'Ulm |
| Théodore Simon Jouffroy | bust |  | Paris | 48.84200, 2.34456 | node/1750393874 | École normale supérieure: the Rue d'Ulm |
| Victor Cousin | bust |  | Paris | 48.84195, 2.34454 | node/1750393876 | École normale supérieure: the Rue d'Ulm |
| Voltaire | bust |  | Paris | 48.84174, 2.34459 | node/1750393881 | École normale supérieure: the Rue d'Ulm |
| (unnamed) | statue |  | Paris | 48.86633, 2.31335 | node/5311981632 | Grand Palais (grandPalais) |
| (unnamed) | statue |  | Paris | 48.86589, 2.31330 | node/5311981633 | Grand Palais (grandPalais) |
| (unnamed) | statue |  | Paris | 48.85356, 2.28890 | node/7166506795 | Jardin mémorial des enfants du Vél' d'Hiv' (jardinMemorialVelDHiv) |
| (unnamed) | statue |  | Paris | 48.83976, 2.37710 | node/7927010717 | Ministère de l'Économie et des Finances (Bercy) (bercyMinistry) |
| (unnamed) | statue |  | Paris | 48.84038, 2.37824 | node/7927010720 | Ministère de l'Économie et des Finances (Bercy) (bercyMinistry) |
| (unnamed) | statue |  | Paris | 48.83997, 2.37748 | node/7927010721 | Ministère de l'Économie et des Finances (Bercy) (bercyMinistry) |
| (unnamed) | statue |  | Paris | 48.83955, 2.37673 | node/7927010725 | Ministère de l'Économie et des Finances (Bercy) (bercyMinistry) |
| (unnamed) | statue |  | Paris | 48.84017, 2.37786 | node/7927010726 | Ministère de l'Économie et des Finances (Bercy) (bercyMinistry) |
| (unnamed) | statue |  | Paris | 48.84568, 2.35950 | node/9610338335 | Ménagerie: the Reptiles (reptiles) |
| (unnamed) | statue |  | Paris | 48.84559, 2.35926 | node/9610342623 | Ménagerie: the Reptiles (reptiles) |
| (unnamed) | statue |  | Paris | 48.83845, 2.36397 | node/11770239536 | La Salpêtrière — the main front (salpetriere) |
| (unnamed) | statue |  | Paris | 48.86026, 2.33333 | node/12547488524 | Q25915503; Palais du Louvre (louvrePalace) |
| (unnamed) | statue | Aimé Millet | Paris | 48.86700, 2.35528 | node/14196698763 | Q137430913; Conservatoire national des arts et métiers |
| (unnamed) | statue |  | Paris | 48.86704, 2.35515 | node/14196698764 | Q14307; Conservatoire national des arts et métiers |
| (unnamed) | sculpture |  | Paris | 48.84460, 2.36013 | node/1125739755 | Grande Rotonde (grandeRotonde) |
| (unnamed) | sculpture |  | Paris | 48.84457, 2.36008 | node/1125740117 | Grande Rotonde (grandeRotonde) |
| (unnamed) | sculpture |  | Paris | 48.85936, 2.33857 | node/1869379711 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.85949, 2.33863 | node/1869379715 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.85952, 2.33850 | node/1869379717 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.85967, 2.33781 | node/1869379727 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.85970, 2.33768 | node/1869379728 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.85973, 2.33755 | node/1869379729 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.86033, 2.33490 | node/2358775472 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.86016, 2.33480 | node/2358775478 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.86028, 2.33484 | node/2358775484 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.86023, 2.33481 | node/2358775502 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.85255, 2.30314 | node/2561354466 | École Militaire — portico (ecoleMilitairePortico) |
| (unnamed) | sculpture |  | Paris | 48.85258, 2.30318 | node/2561354469 | École Militaire — portico (ecoleMilitairePortico) |
| (unnamed) | sculpture |  | Paris | 48.85270, 2.30336 | node/2561354471 | École Militaire — portico (ecoleMilitairePortico) |
| (unnamed) | sculpture |  | Paris | 48.85273, 2.30340 | node/2561354474 | École Militaire — portico (ecoleMilitairePortico) |
| (unnamed) | sculpture |  | Paris | 48.84952, 2.30563 | node/5455390851 | UNESCO: the Y and the Conference hall (unescoSiege) |
| (unnamed) | sculpture |  | Paris | 48.84928, 2.30587 | node/5455390852 | UNESCO: the Y and the Conference hall (unescoSiege) |
| (unnamed) | sculpture |  | Paris | 48.82583, 2.36516 | node/5768515291 | Les Olympiades: la dalle (olympiadesDalle) |
| (unnamed) | sculpture |  | Paris | 48.85430, 2.34739 | node/7683284792 | Préfecture de police — Caserne de la Cité (prefecturePolice) |
| (unnamed) | sculpture |  | Paris | 48.84221, 2.35828 | node/7948782795 | Jardin des Plantes: the perspective (jardinPerspective) |
| (unnamed) | sculpture |  | Paris | 48.86287, 2.28828 | node/8754464630 | Palais de Chaillot (palaisChaillot) |
| (unnamed) | sculpture |  | Paris | 48.83316, 2.38538 | node/9238307957 | Bercy Village — the north-west chais (bercyVillageNorth) |
| (unnamed) | sculpture |  | Paris | 48.86337, 2.33759 | node/10737319190 | Palais-Royal — the Conseil d'État and the Cour d'honneur (palaisRoyal) |
| (unnamed) | sculpture |  | Paris | 48.89340, 2.38742 | node/11109098014 | Parc de la Villette: the Dragon (villetteDragon) |
| (unnamed) | sculpture |  | Paris | 48.85464, 2.36390 | node/11112969013 | Hôtel de Sully (parisCivic) |
| (unnamed) | sculpture |  | Paris | 48.85466, 2.36384 | node/11112969014 | Hôtel de Sully (parisCivic) |
| (unnamed) | sculpture |  | Paris | 48.83737, 2.33178 | node/11119949549 | Fondation Cartier (fondationCartier) |
| (unnamed) | sculpture |  | Paris | 48.86248, 2.34338 | node/11132738240 | Jardin Nelson-Mandela — the beds, hedges and pools (hallesGarden) |
| (unnamed) | sculpture |  | Paris | 48.85966, 2.33704 | node/11208914182 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.85975, 2.33707 | node/11208914183 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture | Olivier Carré | Paris | 48.86017, 2.33229 | node/11393900195 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture | Olivier Carré | Paris | 48.86017, 2.33230 | node/11393900196 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture | Olivier Carré | Paris | 48.86017, 2.33230 | node/11393900197 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture | Olivier Carré | Paris | 48.86016, 2.33233 | node/11393900198 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture | Olivier Carré | Paris | 48.86016, 2.33236 | node/11393900199 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture | Olivier Carré | Paris | 48.86016, 2.33237 | node/11393900200 | Palais du Louvre (louvrePalace) |
| (unnamed) | sculpture |  | Paris | 48.86490, 2.39849 | node/11538109969 | Fontaine de la place Gambetta (fontaineGambetta) |
| (unnamed) | sculpture |  | Paris | 48.85739, 2.33623 | node/12873974234 | Institut de France (institutWings) |
| (unnamed) | sculpture |  | Paris | 48.88288, 2.25108 | node/13042624211 | Île de Puteaux: la Roseraie (roseraiePuteaux) |
| (unnamed) | sculpture |  | Paris | 48.84996, 2.30565 | node/13759139402 | UNESCO: the Y and the Conference hall (unescoSiege) |
| (unnamed) | sculpture | Pol Bury | Paris | 48.86397, 2.33698 | way/440281436 | Les Sphérades (ouest) (spheradesWest) |
| (unnamed) | sculpture | Pol Bury | Paris | 48.86386, 2.33747 | way/440281437 | Les Sphérades (est) (spheradesEast) |
| (unnamed) | sculpture | Louis Dejean | Paris | 48.86379, 2.29709 | way/1214526934 | Palais de Tokyo: the west wing (palaisTokyoWest) |
| (unnamed) | sculpture | Léon Drivier | Paris | 48.86381, 2.29717 | way/1214526935 | Palais de Tokyo: the west wing (palaisTokyoWest) |
| (unnamed) | bust |  | Paris | 48.83988, 2.36308 | node/3802301771 | La Salpêtrière — the main front (salpetriere) |
| (unnamed) | bust | André Greck | Paris | 48.83128, 2.30121 | node/11697425774 | Parc Georges-Brassens: the market halls (brassensHalls) |
| (unnamed) | bust |  | Paris | 48.84007, 2.36368 | node/11770239544 | La Salpêtrière — the main front (salpetriere) |
| (unnamed) | bust |  | Paris | 48.88169, 2.35869 | node/11787222807 | Hôpital Fernand-Widal |
| (unnamed) | bust |  | Paris | 48.84857, 2.34563 | node/11957192019 | Collège de France (collegeDeFrance) |

## Paris: on a landmark builder's spot, with a GLB (21)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Fontaine Louvois | statue | Louis Visconti | Paris | 48.86797, 2.33760 | node/2130849733 | Q3076038; Fontaine Louvois (fontaineLouvois); GLBs on it: louvois-group, louvois-triton-1, louvois-triton-2, louvois-triton-3, louvois-triton-4 |
| L'Agriculture et l'Industrie | statue | Charles Gumery | Paris | 48.86728, 2.35389 | node/2392409661 | Fontaine des Arts-et-Métiers (fontaineArtsMetiers); GLBs on it: arts-metiers-travail, arts-metiers-agriculture, arts-metiers-euterpe, arts-metiers-mercure |
| Mercure et la Musique | statue | Auguste Ottin | Paris | 48.86705, 2.35375 | node/2392409647 | Fontaine des Arts-et-Métiers (fontaineArtsMetiers); GLBs on it: arts-metiers-travail, arts-metiers-agriculture, arts-metiers-euterpe, arts-metiers-mercure |
| Monument à la République | statue | Léopold Morice | Paris | 48.86750, 2.36382 | way/227150549 | Q15057808; Monument à la République (monumentRepublique); GLBs on it: marianne, marianne-lion |
| Statue équestre de Jeanne D'Arc | statue |  | Paris | 48.87545, 2.31945 | way/67501479 | Q3497614; Jeanne d'Arc équestre (place Saint-Augustin) (monumentJeanneArcSaintAugustin); GLBs on it: jeanne-augustin-equestre |
| Baleine Bleue | sculpture |  | Paris | 48.84472, 2.38751 | node/1091707505 | Q23321581; Fontaine de la Baleine Bleue (square Saint-Eloi) (fontaineBaleineBleue); GLBs on it: baleine-bleue-whale |
| Cénotaphe de Charles Baudelaire | sculpture |  | Paris | 48.83742, 2.32850 | node/5351430694 | Cénotaphe de Baudelaire (tombeCenotapheBaudelaire); GLBs on it: baudelaire-poete, baudelaire-gisant |
| Jeanne d'Arc 1412-1431 | sculpture | Charles-Auguste Lebourg | Paris | 48.83832, 2.35703 | node/6414628699 | Jeanne d'Arc 1412-1431 (boulevard Saint-Marcel) (monumentJeanneArcSaintMarcel); GLBs on it: jeanne-marcel-statue |
| Monument aux Morts de Port-Vendres | sculpture | Aristide Maillol | Paris | 48.86181, 2.33072 | node/11112211154 | Q18701383; Monument aux morts de Port-Vendres (Maillol, Carrousel) (monumentPortVendresMaillol); GLBs on it: port-vendres-maillol-figure |
| Octave Gréard | sculpture |  | Paris | 48.85003, 2.34427 | node/9426205207 | Monument à Octave Gréard (fontaineOctaveGreard); GLBs on it: greard-buste |
| Fontaine du Marché-aux-Carmes | bust | Alexandre-Évariste Fragonard | Paris | 48.85689, 2.33681 | way/1200620877 | Q3076266; Fontaine du Marché-aux-Carmes (fontaineMarcheCarmes); GLBs on it: carmes-head |
| (unnamed) | statue | Stéphane Vigny | Paris | 48.83813, 2.27693 | node/7088999948 | Monument aux morts pour la France en opérations extérieures (monumentOpex); GLBs on it: opex-soldats |
| (unnamed) | sculpture | Georges Jeanclos | Paris | 48.88412, 2.36925 | node/2534657344 | Fontaine Ephrésienne (fontaineEphresienne); GLBs on it: ephresienne-figure |
| (unnamed) | sculpture |  | Paris | 48.88958, 2.39221 | node/11208996900 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |
| (unnamed) | sculpture |  | Paris | 48.88957, 2.39221 | node/11208996901 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |
| (unnamed) | sculpture |  | Paris | 48.88953, 2.39225 | node/11208996902 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |
| (unnamed) | sculpture |  | Paris | 48.88953, 2.39227 | node/11208996903 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |
| (unnamed) | sculpture |  | Paris | 48.88955, 2.39234 | node/11208996904 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |
| (unnamed) | sculpture |  | Paris | 48.88957, 2.39234 | node/11208996905 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |
| (unnamed) | sculpture |  | Paris | 48.88961, 2.39230 | node/11208996906 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |
| (unnamed) | sculpture |  | Paris | 48.88961, 2.39227 | node/11208996907 | Fontaine aux Lions de Nubie (fontaineLionsNubie); GLBs on it: nubie-lion-1, nubie-lion-2, nubie-lion-3, nubie-lion-4, nubie-lion-5, nubie-lion-6, nubie-lion-7, nubie-lion-8 |

## Paris: replaced by a roundabout monument (6)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| La Moisson | statue |  | Paris | 48.88203, 2.39306 | node/3007509895 | Q23638034 |
| Léon Serpollet | statue | Jean Boucher | Paris | 48.87796, 2.28808 | node/4352845169 | Q28559 |
| Monument au Maréchal Juin | statue | André Greck | Paris | 48.83118, 2.35574 | node/4718119342 | Q23383642 |
| Souvenir | sculpture |  | Paris | 48.83821, 2.32613 | node/10086459948 |  |
| Statue équestre de Louis XIV | sculpture | François-Joseph Bosio | Paris | 48.86575, 2.34116 | way/368793311 | Q3497623 |
| (unnamed) | statue |  | Paris | 48.88482, 2.29759 | node/11880019597 | Q424348 |

## Paris: inside a building (indoor) (110)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Au grand Saint-Antoine | statue |  | Paris | 48.86994, 2.35288 | node/13089034045 | apartments |
| Blaise Pascal | statue | Jules Cavelier | Paris | 48.85800, 2.34892 | node/11019625882 | Q111656636; Tour Saint-Jacques |
| Eurydice mordue par un serpent | statue | Charles-François Leboeuf | Paris | 48.86691, 2.33944 | node/687994258 | Hôtel Bautru ou Colbert |
| Faune au Chevreau | statue | Pierre Lepautre | Paris | 48.86375, 2.32771 | node/5341809806 | Q18147626; yes |
| Fontaine du Palmier | statue | Louis BOIZOT;Henri-Alfred JACQUEMART | Paris | 48.85750, 2.34729 | node/2667068593 | Q3076281; Fontaine du Palmier |
| Fronton du Palais de L'Industrie - La France couronnant de lauriers, l'Art et l'Industrie | statue | Elias Robert & Georges Diebold | Paris | 48.83508, 2.21988 | node/5741425140 | yes |
| Galerie des Rois | statue |  | Paris | 48.85328, 2.34911 | node/6419399963 | Cathédrale Notre-Dame de Paris |
| Jean-Marie Vianney, curé d'Ars | statue |  | Paris | 48.85115, 2.33440 | node/9743378903 | Église Saint-Sulpice |
| Jeanne d'Arc | statue |  | Paris | 48.86333, 2.34464 | node/10727767745 | Église Saint-Eustache |
| L'Éspérance | statue | Joseph-Silvestre Brun | Paris | 48.84668, 2.34784 | node/12768494203 | Église Saint-Étienne-du-Mont |
| L'ordre public | statue | Raymond Gaispard | Paris | 48.86166, 2.31850 | node/6061322149 | Palais Bourbon |
| La Charité | statue | Charles-René Laitié | Paris | 48.84666, 2.34782 | node/12768493820 | Église Saint-Étienne-du-Mont |
| La Résistance de 1814 | statue | Antoine Étex | Paris | 48.87370, 2.29479 | node/3462009690 | Q207162; Arc de Triomphe |
| Le Départ des volontaires de 1792 | statue | François Rude | Paris | 48.87386, 2.29529 | node/3462009691 | Q28061748; Arc de Triomphe |
| Le Génie de la Liberté | statue | Auguste Dumont | Paris | 48.85317, 2.36914 | node/4679772364 | Q15726563; Colonne de Juillet |
| Le prophète | statue | Léopold Kretz | Paris | 48.83960, 2.32656 | node/11117108501 | Leopold Kretz |
| Le Suffrage Universel | statue | Raymond Gaispard | Paris | 48.86164, 2.31864 | node/6061322148 | Palais Bourbon |
| Le Triomphe de 1810 | statue | Jean-Pierre Cortot | Paris | 48.87360, 2.29511 | node/3462009692 | Arc de Triomphe |
| Les enfants du monde | statue | Rachid Khimoune | Paris | 48.83597, 2.37977 | node/5238608968 | Q3232366; Paris Bercy Seine |
| Les enfants du monde | statue | Rachid Khimoune | Paris | 48.83589, 2.37984 | node/9238331709 | Q3232366; Paris Bercy Seine |
| Les enfants du monde | statue | Rachid Khimoune | Paris | 48.83583, 2.37995 | node/9238331711 | Q3232366; Paris Bercy Seine |
| Les enfants du monde | statue | Rachid Khimoune | Paris | 48.83570, 2.38012 | node/9238331715 | Q3232366; Paris Bercy Seine |
| Les enfants du monde | statue | Rachid Khimoune | Paris | 48.83624, 2.37943 | node/9238354918 | Q3232366; Paris Bercy Seine |
| Les enfants du monde | statue | Rachid Khimoune | Paris | 48.83633, 2.37929 | node/9238354921 | Q3232366; Paris Bercy Seine |
| Les enfants du monde | statue | Rachid Khimoune | Paris | 48.83651, 2.37908 | node/9238354926 | Q3232366; Paris Bercy Seine |
| Philippe Auguste | statue | Augustin Dumont | Paris | 48.84798, 2.39843 | node/13943940791 | Barrière du Trône - Philippe Auguste |
| Saint Antoine de Padoue | statue |  | Paris | 48.85123, 2.33536 | node/9732455410 | Église Saint-Sulpice |
| Saint Benoît | statue | Séraphin Denécheau | Paris | 48.84661, 2.34837 | node/12768487692 | Église Saint-Étienne-du-Mont |
| Saint Jean-Baptiste | statue |  | Paris | 48.85081, 2.33484 | node/9732447513 | Église Saint-Sulpice |
| Saint Jean-Baptiste de la Salle avec deux enfants | statue |  | Paris | 48.85077, 2.33456 | node/9732447511 | Église Saint-Sulpice |
| Saint Louis | statue | Antoine Étex | Paris | 48.84834, 2.39850 | node/13941658830 | Barrière du Trône - Saint-Louis |
| Saint Paul | statue | Jean-Baptiste Révillon | Paris | 48.85118, 2.33448 | node/9743378905 | Église Saint-Sulpice |
| Saint Vincent de Paul assis, tenant des petits enfants | statue | Émilien Cabuchet | Paris | 48.85118, 2.33462 | node/9743378906 | Église Saint-Sulpice |
| Saint-Paul | statue |  | Paris | 48.85989, 2.36478 | node/13202130203 | Église Saint-Denis du Saint-Sacrement |
| Saint-Pierre | statue |  | Paris | 48.86005, 2.36479 | node/13202130204 | Église Saint-Denis du Saint-Sacrement |
| Sainte Jeanne d'Arc | statue | André Besqueut | Paris | 48.84644, 2.34767 | node/12768418025 | Église Saint-Étienne-du-Mont |
| Sainte Thérèse de l'enfant Jésus | statue | A.Roché | Paris | 48.84641, 2.34791 | node/12768427626 | Église Saint-Étienne-du-Mont |
| Sainte Thérèse de l'Enfant Jésus | statue |  | Paris | 48.85117, 2.33550 | node/9732447514 | Église Saint-Sulpice |
| Statue de Gribeauval | statue |  | Paris | 48.85679, 2.31173 | way/64955010 | Cour d'Angoulême |
| Statue de l'archange saint-Michel terrassant le dragon | statue |  | Paris | 48.85085, 2.35048 | node/13754922086 | apartments |
| Venus Callipyge | statue | Francois Barois | Paris | 48.86314, 2.32727 | node/5341809808 | Q18147661; yes |
| Victoire de la fontaine du Palmier | statue | Louis-Simon Boizot | Paris | 48.85753, 2.36242 | node/10314657321 | Cour de la Victoire |
| Au Planteur | sculpture |  | Paris | 48.86667, 2.34729 | node/5659090133 | Q2870264; apartments |
| Aurdierne | sculpture |  | Paris | 48.85020, 2.26186 | node/5313931670 | Atelier du Sculpteur Quillivic |
| Fresque de Gischia | sculpture | Léon Gischia | Paris | 48.84661, 2.35489 | node/6552677301 | university |
| L'accueillant | sculpture | Jean Dubuffet | Paris | 48.87986, 2.40277 | node/1733123540 | Q18913612; hospital |
| L'amour | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85957, 2.35164 | node/2104261984 | Fontaine Stravinsky |
| L'éléphant | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85946, 2.35154 | node/2104261985 | Fontaine Stravinsky |
| L'Oiseau de feu | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85957, 2.35155 | node/2104261983 | Fontaine Stravinsky |
| La clef de sol | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85953, 2.35161 | node/2104261986 | Fontaine Stravinsky |
| La diagonale | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85939, 2.35150 | node/2104261987 | Fontaine Stravinsky |
| La Fontaine de la Charité | sculpture | Augustin Félix Fortin | Paris | 48.85775, 2.36350 | node/9123101146 | Q16636583; yes |
| La grenouille | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85962, 2.35151 | node/2104261988 | Fontaine Stravinsky |
| La mort | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85959, 2.35148 | node/2104261989 | Fontaine Stravinsky |
| La sirène | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85935, 2.35146 | node/2104261990 | Fontaine Stravinsky |
| La spirale | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85959, 2.35160 | node/2104261991 | Fontaine Stravinsky |
| La vie | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85945, 2.35148 | node/2104261992 | Fontaine Stravinsky |
| Le chapeau de clown | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85940, 2.35134 | node/2104261993 | Fontaine Stravinsky |
| Le Chat | sculpture | Niki de Saint Phalle | Paris | 48.83962, 2.32605 | node/11117108502 | Ricardo Menon |
| Le cœur | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85943, 2.35143 | node/2104261994 | Fontaine Stravinsky |
| Le Labyrinthe de Stahly | sculpture | François Stahly | Paris | 48.84797, 2.35525 | node/6552432278 | Q3209185; Bibliothèque Biologie-Chimie-Physique recherche |
| Le petit théâtre de Jean Arp | sculpture | Jean Arp | Paris | 48.84760, 2.35490 | node/6552432281 | roof |
| Le renard | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85945, 2.35136 | node/2104261995 | Fontaine Stravinsky |
| Le rossignol | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85948, 2.35140 | node/2104261996 | Fontaine Stravinsky |
| Le serpent | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85953, 2.35150 | node/2104261997 | Fontaine Stravinsky |
| Les chasseurs d'aigles | sculpture | Jules Coutan | Paris | 48.84296, 2.36244 | node/5514207597 | Galeries de Paléontologie et d'Anatomie comparée |
| Les Métamètres | sculpture | Évariste Richer | Paris | 48.85965, 2.35922 | node/14290292728 | Hôtel de Rohan |
| Mise au tombeau | sculpture |  | Paris | 48.84643, 2.34787 | node/12768440943 | Église Saint-Étienne-du-Mont |
| Mobiles de Steiner | sculpture | Adam Steiner | Paris | 48.84604, 2.35628 | node/6552432282 | Bibliothèque des licences 1 |
| Paralum (Mosaïque) de Vasarely | sculpture | Viktor Vasarely | Paris | 48.84830, 2.35584 | node/6552432279 | Bâtiment des basses températures |
| Ploaré | sculpture |  | Paris | 48.85023, 2.26188 | node/5313931671 | Atelier du Sculpteur Quillivic |
| Ragtime | sculpture | Jean Tinguely; Niki de Saint Phalle | Paris | 48.85939, 2.35141 | node/2104261998 | Fontaine Stravinsky |
| Rik de Hop La Houppe | sculpture | Martial Raysse | Paris | 48.83271, 2.37515 | node/11434746162 | MK2 Bibliothèque |
| Thémis | sculpture | Jean-Antoine Houdon | Paris | 48.86239, 2.31856 | node/2387428445 | Palais Bourbon |
| Tour Eiffel | sculpture |  | Paris | 48.82738, 2.27984 | node/4964630760 | apartments |
| Wings | sculpture | Norman Wah Man Ko | Paris | 48.84643, 2.35663 | node/11807113700 | Centre International de Conférences Sorbonne Université |
| 1883 | bust | Léon Ruffat | Paris | 48.86643, 2.35118 | node/13428699627 | yes |
| Pascal | bust | J.Frère | Paris | 48.84667, 2.34796 | node/12768476486 | Église Saint-Étienne-du-Mont |
| Racine | bust | J.Frère | Paris | 48.84668, 2.34789 | node/12768483160 | Église Saint-Étienne-du-Mont |
| (unnamed) | statue |  | Paris | 48.85515, 2.36185 | node/703460756 | apartments |
| (unnamed) | statue |  | Paris | 48.85884, 2.36462 | node/721443342 | yes |
| (unnamed) | statue |  | Paris | 48.86602, 2.31658 | node/2702680127 | Pavillon Ledoyen |
| (unnamed) | statue |  | Paris | 48.86603, 2.31659 | node/2702680133 | Pavillon Ledoyen |
| (unnamed) | statue |  | Paris | 48.86605, 2.31660 | node/2702680138 | Pavillon Ledoyen |
| (unnamed) | statue |  | Paris | 48.86606, 2.31661 | node/2702680147 | Pavillon Ledoyen |
| (unnamed) | statue |  | Paris | 48.86613, 2.31436 | node/5311775946 | Petit Palais, Musée des beaux-arts de la Ville de Paris |
| (unnamed) | statue |  | Paris | 48.86598, 2.31434 | node/5311775947 | Petit Palais, Musée des beaux-arts de la Ville de Paris |
| (unnamed) | statue |  | Paris | 48.86629, 2.31050 | node/5311942255 | Q25915500; Palais de la découverte |
| (unnamed) | statue |  | Paris | 48.86702, 2.31317 | node/5312004084 | Grand Palais |
| (unnamed) | statue |  | Paris | 48.85784, 2.29670 | node/12646952005 | yes |
| (unnamed) | statue |  | Paris | 48.87691, 2.38909 | node/13095100497 | apartments |
| (unnamed) | statue |  | Paris | 48.85809, 2.35666 | node/13357701738 | apartments |
| (unnamed) | statue |  | Paris | 48.86348, 2.34505 | node/13742994663 | Église Saint-Eustache |
| (unnamed) | statue |  | Paris | 48.85782, 2.33261 | node/13848453260 | Maison de la Recherche - INaLCO |
| (unnamed) | sculpture |  | Paris | 48.83219, 2.32638 | node/6335442601 | yes |
| (unnamed) | sculpture |  | Paris | 48.85801, 2.37334 | node/7995599797 | EPSILON France |
| (unnamed) | sculpture |  | Paris | 48.86224, 2.28736 | node/8754464631 | Palais de Chaillot |
| (unnamed) | sculpture |  | Paris | 48.83199, 2.36346 | node/10010511485 | apartments |
| (unnamed) | sculpture | Etienne Pirot | Paris | 48.83794, 2.32609 | node/11117108499 | Antoine Haumont |
| (unnamed) | sculpture |  | Paris | 48.83481, 2.40078 | node/11167727927 | apartments |
| (unnamed) | sculpture |  | Paris | 48.89375, 2.31731 | node/11200427121 | yes |
| (unnamed) | sculpture |  | Paris | 48.86039, 2.39341 | node/11227563636 | La mémoire nécropolitaine |
| (unnamed) | sculpture |  | Paris | 48.83536, 2.36429 | node/12718442427 | Institut du Cerveau |
| (unnamed) | sculpture | Antoine Bourdelle | Paris | 48.84304, 2.31858 | node/13108549425 | yes |
| (unnamed) | sculpture |  | Paris | 48.85446, 2.37630 | node/13398682009 | apartments |
| (unnamed) | bust | Henri Joseph Rutxhiel | Paris | 48.86031, 2.39366 | node/11227571164 | roof |
| (unnamed) | bust |  | Paris | 48.86684, 2.35521 | node/11889706763 | Q81716; yes |
| (unnamed) | bust |  | Paris | 48.86677, 2.35516 | node/11889706764 | Q708011; yes |
| (unnamed) | bust |  | Paris | 48.85392, 2.33364 | node/12030036638 | Presbytère |
| (unnamed) | bust |  | Paris | 48.86335, 2.34549 | node/13743069424 | Église Saint-Eustache |

## La Défense: generic procedural figure (6)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| (unnamed) | statue |  | La Défense | 48.89348, 2.22380 | node/5531586768 |  |
| (unnamed) | statue |  | La Défense | 48.89348, 2.22388 | node/5531586769 |  |
| (unnamed) | statue |  | La Défense | 48.89357, 2.22393 | node/5531586772 |  |
| (unnamed) | sculpture |  | La Défense | 48.88416, 2.23694 | node/10172273438 |  |
| (unnamed) | sculpture |  | La Défense | 48.89473, 2.24107 | node/12726552729 |  |
| (unnamed) | sculpture |  | La Défense | 48.89132, 2.22958 | way/712259121 |  |

## La Défense: on a landmark builder's spot, no GLB (25)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| La Terre | statue | Derbé | La Défense | 48.89006, 2.24698 | node/3102964592 | La Défense: La Terre (defenseTerreDerbre) |
| BC1 | sculpture |  | La Défense | 48.88797, 2.24602 | node/13346241461 | La Défense: BC1 (Ben Jakober) (bc1Jakober) |
| Bronze | sculpture |  | La Défense | 48.89567, 2.23754 | node/9723755716 | La Défense: Le Téléphone (defenseTelephone) |
| Couple d'amoureux jouant avec des fleurs d'amandier | sculpture | Joan Miró | La Défense | 48.89059, 2.24044 | way/186981682 | Q3024992; La Défense: Deux personnages fantastiques (defenseMiro) |
| L'Araignée Rouge | sculpture | Alexander Calder | La Défense | 48.89131, 2.24163 | way/186981704 | L'Araignée Rouge (araigneeRouge) |
| L’Envol | sculpture | Étienne Pirot | La Défense | 48.89504, 2.22519 | way/300835189 | La Défense: L'Envol (defenseEnvol) |
| La Défense de Paris | sculpture | Louis-Ernest Barrias | La Défense | 48.89026, 2.24331 | way/68853175 | Q3208455; La Défense: La Défense de Paris (d3s1W68853175) |
| La Grenouille | sculpture | Claude Torricini | La Défense | 48.88882, 2.24715 | way/186981691 | Q3209593; La Défense: La Grenouille (defenseGrenouille) |
| Le Beau Temps Pourchassant la Tempête | sculpture | Apel·les Fenosa | La Défense | 48.89567, 2.22088 | way/292301720 | La Défense: Le Beau Temps Pourchassant la Tempête (defenseBeauTemps) |
| Le grand Toscano | sculpture | Igos Mitoraj | La Défense | 48.89215, 2.24175 | way/186981695 | Q2383203; La Défense: Le Grand Toscano (defenseToscano) |
| Le Moretti | sculpture | Raymond Moretti | La Défense | 48.88906, 2.24786 | way/82467008 | Q3224771; La Défense: Le Moretti (d3Moretti) |
| Le Pouce | sculpture | César | La Défense | 48.89355, 2.23875 | way/186981693 | Q3225836; Le Pouce (lePouce) |
| Les Cheminées | sculpture | Philolaos Tloupas | La Défense | 48.88898, 2.23873 | node/5705436105 | La Défense: Les Cheminées (Philolaos) (cheminees) |
| Point - Croissance | sculpture | Lim Dong Lak | La Défense | 48.89013, 2.24255 | way/186981700 | La Défense: Point – Croissance (Lim Dong-lak) (pointCroissance) |
| Poire | sculpture | Laurence Rieti | La Défense | 48.88810, 2.22678 | way/300815336 | La Défense: Poire (defensePoire) |
| Sculpture de Bernar Venet | sculpture |  | La Défense | 48.88807, 2.24689 | way/644867658 | La Défense: Sculpture de Bernar Venet (Doubles lignes indéterminées) (venetLignes) |
| Signaux Lumineux | sculpture | Takis | La Défense | 48.89314, 2.23515 | way/186981679 | Q2859812; La Défense: Signaux Lumineux (Takis) (signauxLumineux) |
| Slat | sculpture | Richard Serra | La Défense | 48.89370, 2.23557 | node/7437390233 | La Défense: Slat (Serra) (slatSerra) |
| Totem | sculpture | Jean-Charles de Castelbajac | La Défense | 48.89194, 2.22144 | node/2958486146 | La Défense: Totem (Castelbajac) (totemCastelbajac) |
| Utsurohi - Dessin au ciel | sculpture | Aiko Miyawaki | La Défense | 48.89303, 2.23749 | way/186981705 | La Défense: Utsurohi (Miyawaki) (utsurohiMiyawaki) |
| Lucien Lechevallier | bust |  | La Défense | 48.88477, 2.22727 | node/12163125514 | Puteaux: Lucien Lechevallier (lechevallierBust) |
| (unnamed) | statue |  | La Défense | 48.89352, 2.22375 | node/5531586767 | La Défense: Perspective Karavan (perspectiveKaravan) |
| (unnamed) | statue |  | La Défense | 48.89360, 2.22381 | node/5531586770 | La Défense: Perspective Karavan (perspectiveKaravan) |
| (unnamed) | statue |  | La Défense | 48.89360, 2.22389 | node/5531586771 | La Défense: Perspective Karavan (perspectiveKaravan) |
| (unnamed) | sculpture |  | La Défense | 48.88961, 2.23927 | way/637882910 | Les 4 Temps (quatreTemps) |

## La Défense: replaced by a roundabout monument (1)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| (unnamed) | sculpture |  | La Défense | 48.88691, 2.24511 | node/11418357017 |  |

## La Défense: inside a building (indoor) (2)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Serpent | sculpture | Laurence Rieti | La Défense | 48.88930, 2.22838 | node/2347599757 | Parking Serpent |
| (unnamed) | statue |  | La Défense | 48.88494, 2.22975 | node/13106116793 | yes |

## Versailles: generic procedural figure (187)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Achille à Scyros | statue | Vigier | Parc de Versailles | 48.80681, 2.11200 | node/1385957819 |  |
| Acis | statue | Jean-Baptiste Tuby | Parc de Versailles | 48.80744, 2.11322 | node/1385958180 | Q419156 |
| Amazone | statue | Buirette | Parc de Versailles | 48.80672, 2.11236 | node/1385957749 |  |
| Amphitrite | statue | Jacques Bourdet;Nicolas Massé;Michel Anguier | Parc de Versailles | 48.80768, 2.11354 | node/1385958812 | Q180222 |
| Apollon | statue |  | Parc de Versailles | 48.80401, 2.11324 | node/1385955389 | Q37340 |
| Apollon à la Lyre | statue |  | Parc de Versailles | 48.80826, 2.11024 | node/5158712524 |  |
| Arion | statue | Jean Raon | Parc de Versailles | 48.80757, 2.11372 | node/1385958650 |  |
| Aristée et Protée | statue | Sébastien Slodtz | Parc de Versailles | 48.80733, 2.11164 | node/1385958093 |  |
| Artemise | statue | Armand Lefebvre;Desjardins | Parc de Versailles | 48.80714, 2.11221 | node/1385957999 |  |
| Bacchus | statue |  | Parc de Versailles | 48.80656, 2.11054 | node/10955686455 | Q645312 |
| Callisto | statue | Anselme Flamen | Parc de Versailles | 48.80750, 2.11374 | node/1385958608 | Q203673 |
| Cérès Mattei, dite aussi Faustine | statue | François Lespingola | Parc de Versailles | 48.80939, 2.12172 | node/12847273676 |  |
| Cléopâtre Mourant | statue | Jean-Baptiste Goy | Parc de Versailles | 48.80853, 2.10932 | node/5158726721 |  |
| Cyparisse | statue | Flamen | Parc de Versailles | 48.80704, 2.11256 | node/1385957965 |  |
| Didon | statue | Jean-Baptiste Poultier | Parc de Versailles | 48.80644, 2.11339 | node/1385957298 |  |
| Faune au Chevreau | statue |  | Parc de Versailles | 48.80634, 2.11377 | node/1385957215 |  |
| Femme drapée | statue |  | Parc de Versailles | 48.80359, 2.11269 | node/1385955060 |  |
| Ferdinand de Lesseps | statue |  | Versailles-Montreuil, by the forest | 48.80731, 2.14722 | node/9833696185 |  |
| Flore Farnèse | statue | Jean Raon | Parc de Versailles | 48.80422, 2.10987 | node/1385955521 | Q18147625 |
| Galatée | statue | Jean-Baptiste Tuby | Parc de Versailles | 48.80769, 2.11343 | node/1385958815 | Q18822234 |
| Gladiateur combattant | statue | Nicolas Coustou | Parc de Versailles | 48.80315, 2.11685 | node/1385954928 |  |
| Hercule et Télèphe | statue |  | Parc de Versailles | 48.80667, 2.11397 | node/1385957717 |  |
| Hercule Farnèse | statue | Jean Cornu | Parc de Versailles | 48.80511, 2.11042 | node/1385956014 | Q374591 |
| Ino et Mélicerte | statue | Pierre Granier | Parc de Versailles | 48.80693, 2.11139 | node/1385957902 | Q209644;Q738007 |
| Junon | statue |  | Parc de Versailles | 48.80644, 2.11486 | node/1385957295 |  |
| Junon Cesi, dite aussi Bérénice | statue | François Lespingola | Parc de Versailles | 48.80888, 2.12369 | node/12847273675 |  |
| L'Amérique | statue | Gilles Guérin | Parc de Versailles | 48.80674, 2.12029 | node/1385957751 |  |
| L'Aurore | statue | Philippe Magnier | Parc de Versailles | 48.80751, 2.11320 | node/1385958619 |  |
| L'Automne | statue | Thomas Regnaudin | Parc de Versailles | 48.80680, 2.12005 | node/1385957801 |  |
| L'été | statue | Hutinot | Parc de Versailles | 48.80667, 2.12052 | node/1385957721 |  |
| L'hiver | statue | François Girardon | Parc de Versailles | 48.80661, 2.12074 | node/1385957677 |  |
| La Fidélité | statue | Armand Lefebvre | Parc de Versailles | 48.80600, 2.11506 | node/1385956926 |  |
| La Fourberie | statue | Le Conte | Parc de Versailles | 48.80633, 2.11524 | node/1385957203 |  |
| La Renommée du Roi | statue | Domenico Guidi | Parc de Versailles | 48.80959, 2.12296 | node/6920741880 | Q3212245 |
| Laocoon | statue |  | Parc de Versailles | 48.81633, 2.10520 | node/3660683598 |  |
| Lazare Hoche | statue |  | Versailles, the old town | 48.80606, 2.12785 | way/48854324 | Q367042 |
| Le Mélancolique | statue | Michel de la Perdrix | Parc de Versailles | 48.80587, 2.11873 | node/1385956538 |  |
| Le Point du Jour | statue | Legros | Parc de Versailles | 48.80733, 2.11341 | node/1385958089 | Q18822308 |
| Leucothée | statue | Rayol | Parc de Versailles | 48.80733, 2.11351 | node/1385958086 |  |
| Louis Pasteur | statue |  | Route to Versailles | 48.83090, 2.17742 | node/1786694885 |  |
| Milon de Crotone | statue | Pierre Puget | Parc de Versailles | 48.80580, 2.11571 | node/1385956494 | Q338948 |
| Molière | statue | Xavier Veilhan | Versailles, the old town | 48.80009, 2.12800 | node/9789880345 |  |
| Nymphe à la coquille Borghèse | statue | Antoine Coysevox;Auguste Suchetet | Parc de Versailles | 48.80657, 2.11693 | node/1385957363 | Q18710360 |
| Paetus et Arria Ludovisi | statue | François Lespingola | Parc de Versailles | 48.80625, 2.11636 | node/1385957027 | Q20108648 |
| Persée et Andromède | statue | Pierre Puget | Parc de Versailles | 48.80619, 2.11593 | node/1385957010 | Q130832;Q161582 |
| Personnage romain | statue |  | Parc de Versailles | 48.80841, 2.10970 | node/5158726621 |  |
| Silène portant Bacchus | statue |  | Parc de Versailles | 48.80797, 2.11144 | node/1385958956 | Q464091 |
| Silène portant Bacchus | statue | Simon Mazière | Parc de Versailles | 48.80466, 2.11698 | node/4267057848 | Q464091 |
| Statue de Jean-Baptiste de la Quintinie | statue |  | Versailles, the old town | 48.79909, 2.12137 | node/366702541 |  |
| Statue de Jules Hardouin-Mansart | statue |  | Route to Versailles | 48.80589, 2.14119 | way/74625218 |  |
| statue de l'Abbé de l'Epée | statue |  | Versailles, the old town | 48.79863, 2.12400 | node/2456601097 |  |
| Statue de Le Nôtre | statue |  | Route to Versailles | 48.80548, 2.14118 | way/127612020 |  |
| Statue équestre de Louis XIV | statue | Pierre Cartellier;Louis Petitot | Versailles, the old town | 48.80329, 2.12598 | way/124861532 | Q3497621 |
| Statue équestre de Louis XIV sous les traits de Marcus Curtius | statue | Bernin et Girardon | Parc de Versailles | 48.79391, 2.11330 | node/13250002211 | Q18156071 |
| Vénus | statue |  | Parc de Versailles | 48.80372, 2.11306 | node/1385955147 | Q47652 |
| Vénus Médicis | statue |  | Parc de Versailles | 48.80677, 2.11359 | node/1385957790 |  |
| Vénus Richelieu | statue | Pierre Legros | Parc de Versailles | 48.80611, 2.11466 | node/1385956979 |  |
| Achéloüs | sculpture | Simon Mazière | Parc de Versailles | 48.80547, 2.11594 | node/1385956126 |  |
| Adrastée | sculpture |  | Parc de Versailles | 48.80692, 2.11590 | node/1386900288 |  |
| Afonso Henrique Le Conquérent | sculpture | Jano Aão Gutileiro | Versailles, the old town | 48.80082, 2.12985 | node/3825613302 |  |
| ANCHIMOLE, DIT AUSSI MORPHÉE | sculpture | Nicolas Poussin | Parc de Versailles | 48.80555, 2.11480 | node/11150667053 |  |
| Antinoüs | sculpture | Pierre Le Gros | Parc de Versailles | 48.80474, 2.11671 | node/1385955866 |  |
| Antinoüs | sculpture | Pierre Le Gros | Parc de Versailles | 48.80606, 2.11862 | node/1385956945 |  |
| Antinoüs du Belvédère | sculpture |  | Parc de Versailles | 48.80554, 2.11159 | node/1385956150 |  |
| Apollon du Belvédère | sculpture | Pierre Mazeline | Parc de Versailles | 48.80495, 2.11594 | node/2040723418 |  |
| Aruncus | sculpture |  | Parc de Versailles | 48.80503, 2.11422 | node/12604031678 |  |
| BACCHANTE, DITE AUSSI POMONE | sculpture | Pierre Laviron | Parc de Versailles | 48.80559, 2.11495 | node/11150667054 |  |
| Bacchus | sculpture | Granier | Parc de Versailles | 48.80642, 2.11805 | node/2334432681 |  |
| Bacchus | sculpture | Louis-Aimé Lejeune | Parc de Versailles | 48.80819, 2.11054 | node/5158712523 |  |
| Bacchus | sculpture | Robert Le Lorrain | Parc de Versailles | 48.80682, 2.10970 | node/12604127527 |  |
| Castor et Pollux | sculpture | Antoine Coysevox | Parc de Versailles | 48.80557, 2.11594 | node/1385956159 |  |
| Circlè | sculpture | Laurent Magnier | Parc de Versailles | 48.80499, 2.11576 | node/11150667048 |  |
| Empereur romain | sculpture |  | Parc de Versailles | 48.80812, 2.11086 | node/10151369327 |  |
| Faune | sculpture | Domenico Guidi | Parc de Versailles | 48.80687, 2.11592 | node/12598283731 |  |
| Faune à la Flûte | sculpture | Simon Hurtrelle | Parc de Versailles | 48.80634, 2.11830 | node/2334432669 |  |
| Faustine | sculpture | Regnaudin | Parc de Versailles | 48.80649, 2.11778 | node/1385957323 |  |
| Femme à l’enfant | sculpture |  | Parc de Versailles | 48.80697, 2.10909 | node/12604127529 |  |
| Feu | sculpture | Nicolas Dossier | Parc de Versailles | 48.80467, 2.11778 | node/4267057849 |  |
| Flore | sculpture | Lacroix | Parc de Versailles | 48.80719, 2.11578 | node/1386900307 |  |
| Ganymède et Zeus | sculpture |  | Parc de Versailles | 48.80669, 2.11702 | node/1385957733 |  |
| Génie conduisant un dragon marin | sculpture | Edmé Bouchardon | Parc de Versailles | 48.80830, 2.12341 | node/6283632485 |  |
| Génocide de Arméniens de 1915 | sculpture |  | Versailles, the old town | 48.80086, 2.12954 | node/3825613305 |  |
| Hercule | sculpture | René Grégoire | Parc de Versailles | 48.80704, 2.10878 | node/12604127530 |  |
| Hercule au serpent | sculpture | Poussin | Parc de Versailles | 48.80523, 2.11490 | node/9827823217 |  |
| Hercule Commode | sculpture | Coustou | Parc de Versailles | 48.80655, 2.11753 | node/1385957353 |  |
| Hercule Mazarin | sculpture |  | Parc de Versailles | 48.80690, 2.10938 | node/12604127528 |  |
| HERCULE, DIT AUSSI VERTUMNE | sculpture | Nicolas Poussin | Parc de Versailles | 48.80549, 2.11501 | node/11150667055 |  |
| Junon | sculpture |  | Parc de Versailles | 48.80711, 2.10849 | node/12604127531 |  |
| L'abondance | sculpture |  | Parc de Versailles | 48.80712, 2.11604 | node/1386900305 |  |
| L'Afrique | sculpture | Jean Cornu;Sibrayque | Parc de Versailles | 48.80621, 2.11925 | node/1385957016 |  |
| L'Europe | sculpture | Pierre Mazeline | Parc de Versailles | 48.80607, 2.11916 | node/1385956953 |  |
| L’Hiver | sculpture | Jean-Baptiste Théodon | Parc de Versailles | 48.80577, 2.11468 | node/12604031677 |  |
| La Clarté | sculpture | Lazzaro Baldi | Parc de Versailles | 48.80833, 2.10994 | node/5829770985 |  |
| La Nuit | sculpture | Jean Raon | Parc de Versailles | 48.80636, 2.11933 | node/1385957225 |  |
| La Terre | sculpture | Benoît Massou | Parc de Versailles | 48.80650, 2.11942 | node/1385957325 |  |
| Le colérique | sculpture |  | Parc de Versailles | 48.80684, 2.12108 | node/1385957840 | Q387112 |
| Le Couple | sculpture | Jano Ayrel | Versailles, the old town | 48.80089, 2.12974 | node/3825613306 |  |
| Le Gladiateur mourant Ludovisi | sculpture | Monier | Parc de Versailles | 48.80507, 2.11600 | node/1385955995 |  |
| Le Poème Lyrique | sculpture | Tuby | Parc de Versailles | 48.80476, 2.11804 | node/1385955876 |  |
| Le Poéme pastoral | sculpture | Pierre Granier | Parc de Versailles | 48.80665, 2.11951 | node/1385957703 |  |
| Le sanguin | sculpture | Jouvenet | Parc de Versailles | 48.80674, 2.12142 | node/1385957756 |  |
| Méléagre | sculpture |  | Parc de Versailles | 48.80568, 2.11188 | node/1385956384 |  |
| Mercure | sculpture | Mélo | Parc de Versailles | 48.80481, 2.11645 | node/1385955899 |  |
| Mercure | sculpture |  | Parc de Versailles | 48.80911, 2.11701 | node/1410096037 |  |
| Mercure | sculpture | Corneille Van Clève | Parc de Versailles | 48.80512, 2.11573 | node/10948895425 | Q1150 |
| Minerve | sculpture | Guidi | Parc de Versailles | 48.80528, 2.11489 | node/6943751406 |  |
| Pan | sculpture | Domenico Guidi | Parc de Versailles | 48.80695, 2.11597 | node/12598283732 |  |
| Pandore | sculpture | Pierre Legros | Parc de Versailles | 48.80530, 2.11584 | node/1385956100 |  |
| Personnage romain | sculpture |  | Parc de Versailles | 48.80676, 2.11000 | node/12604127526 |  |
| Platon | sculpture | Joseph Rayol | Parc de Versailles | 48.80503, 2.11567 | node/11150667047 |  |
| Podalire | sculpture |  | Parc de Versailles | 48.80740, 2.11568 | node/12604000123 |  |
| Pomone | sculpture | Nicolas Poussin | Parc de Versailles | 48.80545, 2.11487 | node/11150667052 |  |
| Taridate | sculpture | Antoine André | Parc de Versailles | 48.80464, 2.11752 | node/4267057847 |  |
| Tigrane | sculpture | Mathieu Lespagnandelle | Parc de Versailles | 48.80620, 2.11847 | node/1385957013 |  |
| Uranie | sculpture | Martin Cartier | Parc de Versailles | 48.80488, 2.11620 | node/1385955934 |  |
| Uranie | sculpture |  | Parc de Versailles | 48.80662, 2.11727 | node/1385957680 |  |
| Vénus Callipyge | sculpture | Jean-Jacques Clérion | Parc de Versailles | 48.80461, 2.11725 | node/4267057846 |  |
| Agrippine | bust |  | Parc de Versailles | 48.81698, 2.10462 | node/6920526585 |  |
| Alexandre le Grand | bust |  | Parc de Versailles | 48.80569, 2.11147 | node/1385956399 |  |
| Alexandre le Grand | bust |  | Parc de Versailles | 48.81699, 2.10479 | node/2053327521 |  |
| Antonin | bust |  | Parc de Versailles | 48.81665, 2.10487 | node/6920515040 |  |
| Apollon | bust |  | Parc de Versailles | 48.80575, 2.11141 | node/1385956447 |  |
| Appolonius | bust | Barthélémy de Mélo | Parc de Versailles | 48.80678, 2.11950 | node/1385957908 | Q3441667 |
| Bacchante | bust | Jean Dedieu | Parc de Versailles | 48.80648, 2.11657 | node/1385957307 | Q2878203 |
| Bacchus | bust | Jean Degoullons;Jean Raon | Parc de Versailles | 48.80666, 2.11090 | node/1385957712 | Q645312 |
| Caracalla | bust |  | Parc de Versailles | 48.81696, 2.10452 | node/6920526587 |  |
| Cérès | bust | Jean-Baptiste Poultier | Parc de Versailles | 48.80673, 2.11683 | node/6920741881 | Q32102 |
| Claude | bust |  | Parc de Versailles | 48.81684, 2.10488 | node/6920526592 |  |
| Cléopatre/Lucrèce | bust |  | Parc de Versailles | 48.81683, 2.10418 | node/6920515043 |  |
| Démostène | bust |  | Parc de Versailles | 48.81693, 2.10483 | node/6920526589 |  |
| Didon | bust |  | Parc de Versailles | 48.81651, 2.10485 | node/6920515037 |  |
| Diogène | bust | Matthieu Lespagnandelle | Parc de Versailles | 48.80676, 2.11673 | node/1385957815 | Q59180 |
| Esculape | bust |  | Parc de Versailles | 48.81644, 2.10483 | node/6920515034 |  |
| Faune | bust | Jacques Houzeau | Parc de Versailles | 48.80666, 2.11666 | node/1385957675 |  |
| Faune | bust |  | Parc de Versailles | 48.81932, 2.11230 | node/7107780600 |  |
| Femme romaine | bust |  | Parc de Versailles | 48.81661, 2.10487 | node/6920515039 |  |
| Femme Romaine | bust |  | Parc de Versailles | 48.81645, 2.10482 | node/6920515035 |  |
| Femme Romaine | bust |  | Parc de Versailles | 48.81675, 2.10403 | node/6920515047 |  |
| Femme, dite à tort l'Europe | bust |  | Parc de Versailles | 48.81694, 2.10448 | node/6920526588 |  |
| Flore | bust | Marc Arcis;Simon Mazière | Parc de Versailles | 48.80672, 2.11110 | node/1385957743 | Q209644 |
| Hadrien | bust |  | Parc de Versailles | 48.81680, 2.10412 | node/6920515044 |  |
| Hadrien, dit à tort Antonin le Pieux | bust |  | Parc de Versailles | 48.80586, 2.11164 | node/1385956535 |  |
| Hannibal, dit à tort Octavien | bust |  | Parc de Versailles | 48.80553, 2.11199 | node/1385956148 |  |
| Hercule | bust | Louis Le Conte | Parc de Versailles | 48.80631, 2.11646 | node/1385957195 | Q122248 |
| Isocrate | bust | Pierre Granier | Parc de Versailles | 48.80687, 2.11946 | node/1385957869 | Q3441667 |
| Jeune Romain | bust |  | Parc de Versailles | 48.81676, 2.10405 | node/6920515046 |  |
| Junon | bust | Jean-Jacques Clérion | Parc de Versailles | 48.80775, 2.11159 | node/2334433157 | Q125046 |
| Jupiter | bust | Jean-Jacques Clérion | Parc de Versailles | 48.80762, 2.11165 | node/1385958700 | Q4649 |
| L'Afrique | bust |  | Parc de Versailles | 48.81697, 2.10457 | node/6920526586 |  |
| L'Afrique | bust |  | Parc de Versailles | 48.81680, 2.10488 | node/6920526593 |  |
| L'Amérique | bust |  | Parc de Versailles | 48.81677, 2.10409 | node/6920515045 |  |
| L'Asie | bust |  | Parc de Versailles | 48.81690, 2.10485 | node/6920526590 |  |
| L'Europe | bust |  | Parc de Versailles | 48.81647, 2.10483 | node/6920515036 |  |
| Lysias | bust | Jean Dedieu | Parc de Versailles | 48.80700, 2.11965 | node/1385957936 | Q3441667 |
| Marc Aurèle | bust |  | Parc de Versailles | 48.80536, 2.11182 | node/1385956106 |  |
| Mithridate | bust |  | Parc de Versailles | 48.81656, 2.10486 | node/6920515038 |  |
| Néron jeune, dit à tort Géta | bust |  | Parc de Versailles | 48.81687, 2.10428 | node/6920515041 |  |
| Pan | bust | Simon Mazière | Parc de Versailles | 48.80681, 2.11126 | node/1385957816 | Q132582 |
| Personnage antique, dit à tort Hannibal | bust |  | Parc de Versailles | 48.80547, 2.11205 | node/1385956127 |  |
| Personnage romain, dit à tort Septime Sévère | bust |  | Parc de Versailles | 48.80580, 2.11171 | node/1385956491 |  |
| Pomone | bust | Étienne Le Hongre | Parc de Versailles | 48.80663, 2.11068 | node/10955350308 | Q171239 |
| Scipion | bust |  | Parc de Versailles | 48.81698, 2.10467 | node/6920515084 |  |
| Syrinx | bust | Simon Mazière | Parc de Versailles | 48.80748, 2.11169 | node/1385958592 | Q846129 |
| Théophraste | bust | Simon Hurtrelle | Parc de Versailles | 48.80695, 2.11952 | node/1385957911 | Q3441667 |
| Ulysse | bust | Philippe_Magnier | Parc de Versailles | 48.80695, 2.11986 | node/1388348794 | Q3441667 |
| Vertumne | bust | Étienne Le Hongre | Parc de Versailles | 48.80786, 2.11147 | node/2334433158 | Q374311 |
| Vitellius | bust |  | Parc de Versailles | 48.81685, 2.10423 | node/6920515042 |  |
| Vitellius | bust |  | Parc de Versailles | 48.81687, 2.10487 | node/6920526591 |  |
| (unnamed) | statue |  | Parc de Versailles | 48.80501, 2.11696 | node/1385955973 |  |
| (unnamed) | statue |  | Parc de Versailles | 48.80506, 2.11731 | node/1385955989 |  |
| (unnamed) | statue |  | Parc de Versailles | 48.80601, 2.11789 | node/1385956922 |  |
| (unnamed) | statue |  | Parc de Versailles | 48.80620, 2.11772 | node/1385957009 |  |
| (unnamed) | statue |  | Parc de Versailles | 48.81764, 2.09864 | node/6920526624 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80463, 2.11028 | node/1385955809 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80804, 2.11687 | node/1410095735 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80811, 2.11639 | node/1410095764 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80837, 2.11551 | node/1410095860 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80846, 2.11723 | node/1410095897 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80855, 2.11561 | node/1410095924 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80887, 2.11744 | node/1410096000 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80918, 2.11601 | node/1410096092 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80927, 2.11592 | node/1410096116 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80929, 2.11334 | node/1410096125 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80956, 2.11411 | node/1410096174 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80531, 2.11495 | node/11150667051 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.81482, 2.10775 | node/11151248189 |  |
| (unnamed) | sculpture |  | Parc de Versailles | 48.81479, 2.10763 | node/11151248190 |  |

## Versailles: on a landmark builder's spot, no GLB (66)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Antinoüs du Belvédère | statue | Jean-Balthazar Keller | Parc de Versailles | 48.80468, 2.12013 | node/6283591540 | Q171876; Château de Versailles (versaillesChateau) |
| Apollon du Belvédère | statue | Jean-Balthazar Keller | Parc de Versailles | 48.80500, 2.12033 | node/6283591541 | Q619135; Château de Versailles (versaillesChateau) |
| Bacchus au repos | statue | Jean-Balthazar Keller | Parc de Versailles | 48.80524, 2.12047 | node/6283591538 | Q645312; Château de Versailles (versaillesChateau) |
| Cléopâtre du Belvédère | statue | Corneille Van Clève | Parc de Versailles | 48.80450, 2.11839 | node/6137468682 | Q635; Château de Versailles (versaillesChateau) |
| Deux Amours et un enfant soufflant dans une conque | statue | Corneille Van Clève | Parc de Versailles | 48.80543, 2.11980 | node/2486144619 | Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Deux Amours et une fillette tenant un miroir | statue | Jean-Baptiste Poultier | Parc de Versailles | 48.80491, 2.11948 | node/6468279367 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Deux Amours, un enfant et deux dauphins | statue | François Lespingola;Michel Monier | Parc de Versailles | 48.80460, 2.11929 | node/6468279370 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Femme drapée | statue |  | Parc de Versailles | 48.80429, 2.11310 | node/1385955572 | Versailles: Bassin du Miroir (versaillesBassinMiroir) |
| Flegmatique | statue | Lespagnandelle | Parc de Versailles | 48.80631, 2.12189 | node/1385957193 | Château de Versailles (versaillesChateau) |
| L'Asie | statue | Roger | Parc de Versailles | 48.80637, 2.12166 | node/1385957240 | Château de Versailles (versaillesChateau) |
| L'Enlèvement de Proserpine par Pluton | statue | François Girardon | Parc de Versailles | 48.80616, 2.11240 | node/1385957002 | Q3054428; Versailles: the Bosquet de la Colonnade (versaillesColonnade) |
| La Dordogne | statue | Antoine Coysevox | Parc de Versailles | 48.80514, 2.11982 | node/1188901074 | Q208174; Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| La Garonne | statue | Antoine Coysevox | Parc de Versailles | 48.80531, 2.11993 | node/1188900637 | Q5077; Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| La Loire | statue | Thomas Regnaudin | Parc de Versailles | 48.80508, 2.11854 | node/6468279369 | Q1469; Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| La Marne | statue | Étienne Le Hongre | Parc de Versailles | 48.80542, 2.11876 | node/1432532113 | Q41983; Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| La Saône | statue | Jean-Baptiste Tuby | Parc de Versailles | 48.80462, 2.11950 | node/6468279375 | Q187834; Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| La Seine | statue | Étienne Le Hongre | Parc de Versailles | 48.80559, 2.11886 | node/1432532115 | Q1471; Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Le Loiret | statue | Thomas Regnaudin | Parc de Versailles | 48.80556, 2.11930 | node/6468279368 | Q1245601; Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Le Poème Héroïque | statue | Drouilly | Parc de Versailles | 48.80625, 2.12212 | node/1385957029 | Château de Versailles (versaillesChateau) |
| Le Rémouleur | statue | François Girardon | Parc de Versailles | 48.80557, 2.12068 | node/6289228618 | Q4990607; Château de Versailles (versaillesChateau) |
| Le Rhône | statue | Jean-Baptiste Tuby | Parc de Versailles | 48.80480, 2.11960 | node/6468279374 | Q602; Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Limier terrassant un cerf | statue | Jacques Houzeau | Parc de Versailles | 48.80467, 2.11827 | node/10948560263 | Versailles: Fontaine du Point du Jour (versaillesPointDuJour) |
| Nymphe et Amour | statue | Étienne Le Hongre | Parc de Versailles | 48.80466, 2.11905 | node/6468279372 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Nymphe et Amour tenant un carquois | statue | Jean Raon | Parc de Versailles | 48.80504, 2.11899 | node/6468279378 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Nymphe et Amour tenant une guirlande de fleurs | statue | Jean Raon | Parc de Versailles | 48.80524, 2.11912 | node/6468279377 | Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Nymphe et enfant à la conque | statue | Philippe Magnier | Parc de Versailles | 48.80549, 2.11956 | node/2486144620 | Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Nymphe et enfant au trident | statue | Philippe Magnier | Parc de Versailles | 48.80490, 2.11843 | node/2486144621 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Nymphe et enfant tenant des oiseaux | statue | Pierre Legros | Parc de Versailles | 48.80518, 2.11937 | node/2486144617 | Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Nymphe et jeune triton | statue | Pierre Legros | Parc de Versailles | 48.80498, 2.11924 | node/2486144616 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Nymphe et Zéphyr | statue | Étienne Le Hongre | Parc de Versailles | 48.80473, 2.11880 | node/6468279371 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Poème satyrique | statue | Buyster | Parc de Versailles | 48.80643, 2.12144 | node/1385957288 | Château de Versailles (versaillesChateau) |
| Silène portant Bacchus | statue | Jean-Balthazar Keller | Parc de Versailles | 48.80443, 2.11998 | node/6283591539 | Q464091; Château de Versailles (versaillesChateau) |
| Sphinx chevauché par un Amour | statue | Jacques Houzeau;Louis Lerambert | Parc de Versailles | 48.80409, 2.11977 | node/5572028365 | Château de Versailles (versaillesChateau) |
| Sphinx chevauché par un Amour | statue | Jacques Houzeau;Louis Lerambert | Parc de Versailles | 48.80417, 2.11947 | node/5572028370 | Château de Versailles (versaillesChateau) |
| Tigre terrassant un ours | statue | Jacques Houzeau | Parc de Versailles | 48.80461, 2.11824 | node/10941763980 | Versailles: Fontaine du Point du Jour (versaillesPointDuJour) |
| Trois enfants tenant une guirlande | statue | Pierre Laviron;Pierre Legros | Parc de Versailles | 48.80511, 2.11875 | node/6468279376 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Un Amour tenant un flambeau et deux enfants | statue | Pierre Granier | Parc de Versailles | 48.80531, 2.11887 | node/2486144618 | Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Un Amour tenant un oiseau et deux enfants | statue | Jean Degoullons | Parc de Versailles | 48.80511, 2.11961 | node/2457051282 | Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Un Amour tenant un oiseau et deux enfants, dont un assis | statue | Simon Mazière | Parc de Versailles | 48.80479, 2.11856 | node/6468279373 | Versailles: Parterre d'Eau, bassin du Midi (versaillesParterreMidi) |
| Un Amour, deux enfants et un cygne | statue | Jacques Buirette;François Lespingola | Parc de Versailles | 48.80562, 2.11907 | node/2486144622 | Versailles: Parterre d'Eau, bassin du Nord (versaillesParterreNord) |
| Vénus accroupie | statue | Antoine Coysevox | Parc de Versailles | 48.80565, 2.12039 | node/6289228619 | Q18782752; Château de Versailles (versaillesChateau) |
| Amours | sculpture | François Girardon | Parc de Versailles | 48.81649, 2.10154 | node/4265105178 | Bassin de la Petite Gerbe (rebord) (versaillesRimPetiteGerbe) |
| Amours | sculpture | François Girardon | Parc de Versailles | 48.81623, 2.10028 | node/4265122871 | Bassin du Plat-Fond (rebord) (versaillesRimPlatFond) |
| Buffet d'eau | sculpture | Jules-Hardouin Mansart;Louis Garnier;Jean Hardy;Jean de Lapierre;Robert Le Lorrain;Jean-Louis Lemoyne;Simon Mazière;Corneille Van Clève | Parc de Versailles | 48.81693, 2.10188 | relation/9087524 | Buffet d'eau (Grand Trianon) (versaillesBuffetEau) |
| Dragon | sculpture | Jean Hardy | Parc de Versailles | 48.81608, 2.10034 | node/4265122873 | Bassin du Plat-Fond (rebord) (versaillesRimPlatFond) |
| Dragon | sculpture | Jean Hardy | Parc de Versailles | 48.81628, 2.10050 | node/4265122874 | Bassin du Plat-Fond (rebord) (versaillesRimPlatFond) |
| Grotte | sculpture |  | Parc de Versailles | 48.80664, 2.11853 | way/224643670 | Versailles: the grotto of the Bains d'Apollon (versaillesBainsApollon) |
| L'Abondance | sculpture | L’Abondance | Versailles, the old town | 48.80416, 2.12220 | node/6283507604 | Château de Versailles (versaillesChateau) |
| L'Air | sculpture | Le Hongre | Parc de Versailles | 48.80581, 2.11885 | node/1385956497 | Versailles: Fontaine du Soir (versaillesFontaineDuSoir) |
| L'amour se taillant un arc dans la massue d'Hercule | sculpture |  | Parc de Versailles | 48.81609, 2.11212 | node/5613562059 | Temple de l'Amour (versaillesTempleAmour) |
| L'Eau | sculpture | Legros | Parc de Versailles | 48.80457, 2.11825 | node/1385955758 | Château de Versailles (versaillesChateau) |
| La Paix | sculpture | Jean-Baptiste Tuby | Versailles, the old town | 48.80441, 2.12235 | node/6283507605 | Château de Versailles (versaillesChateau) |
| Le Midi ou Vénus | sculpture | Marsy | Parc de Versailles | 48.80592, 2.11907 | node/1385956591 | Versailles: Fontaine du Soir (versaillesFontaineDuSoir) |
| Le Point du Jour | sculpture | Marsy | Parc de Versailles | 48.80476, 2.11821 | node/1385955875 | Versailles: Fontaine du Point du Jour (versaillesPointDuJour) |
| Le Printemps | sculpture | Laurent Magnier | Parc de Versailles | 48.80469, 2.11833 | node/1385955852 | Versailles: Fontaine du Point du Jour (versaillesPointDuJour) |
| Le Soir | sculpture | Desjardins | Parc de Versailles | 48.80580, 2.11899 | node/6289228617 | Versailles: Fontaine du Soir (versaillesFontaineDuSoir) |
| Marsyas et Olympe | sculpture | Jean-Baptiste Goy | Parc de Versailles | 48.80423, 2.11669 | node/1385955522 | Versailles: the Bosquet de la Salle de Bal (versaillesSalleDeBal) |
| Neptune et Amphitrite | sculpture | Lambert-Sigisbert Adam & Nicolas Sébastien Adam | Parc de Versailles | 48.80856, 2.12235 | node/12618409699 | Versailles: the Bassin de Neptune (versaillesNeptune) |
| Océan | sculpture | Jean-Baptiste Lemoyne | Parc de Versailles | 48.80864, 2.12153 | node/12618409698 | Versailles: the Bassin de Neptune (versaillesNeptune) |
| Protée | sculpture | Edmé Bouchardon | Parc de Versailles | 48.80824, 2.12301 | node/12618409700 | Versailles: the Bassin de Neptune (versaillesNeptune) |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80534, 2.11674 | node/6289228620 | Versailles: Bassin des Lézards (south) (bassinDesLezards) |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80585, 2.11899 | node/11150142449 | Versailles: Fontaine du Soir (versaillesFontaineDuSoir) |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80590, 2.11901 | node/11150142450 | Versailles: Fontaine du Soir (versaillesFontaineDuSoir) |
| (unnamed) | sculpture |  | Parc de Versailles | 48.80550, 2.11770 | node/11150142474 | Versailles: Bassin de Latone (bassinDeLatone) |
| (unnamed) | sculpture |  | Parc de Versailles | 48.81613, 2.10080 | node/11150960118 | Bassin du Plat-Fond (rebord) (versaillesRimPlatFond) |
| (unnamed) | sculpture |  | Parc de Versailles | 48.81598, 2.10067 | node/11150960119 | Bassin du Plat-Fond (rebord) (versaillesRimPlatFond) |

## Versailles: on a landmark builder's spot, with a GLB (1)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Apollon sur son char | statue | Jean-Baptiste Tuby | Parc de Versailles | 48.80735, 2.11070 | way/224643672 | Q1113875; Versailles: Bassin d'Apollon (versaillesBassinApollon); GLBs on it: apollon-god, apollon-horse-1, apollon-horse-2, apollon-horse-3, apollon-horse-4, apollon-triton-1, apollon-triton-2, apollon-triton-3, apollon-triton-4 |

## Versailles: inside a building (indoor) (3)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Apollon servi par les nymphes | statue | François Girardon;Thomas Regnaudin | Parc de Versailles | 48.80664, 2.11857 | node/5743357112 | Q2858462; Grotte |
| Les Chevaux du soleil | sculpture | Gilles Guérin | Parc de Versailles | 48.80659, 2.11846 | node/5743357125 | Grotte |
| Les Chevaux du soleil | sculpture | Gaspard et Balthazar Marsy | Parc de Versailles | 48.80666, 2.11869 | node/5743357126 | Grotte |

## Other regions: generic procedural figure (77)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Apollon | statue |  | Domaine national de Saint-Cloud | 48.83800, 2.21147 | node/5457941560 |  |
| Astrid, Reine des Belges (1905 - 1935) | statue | R. Couveirgnes | Cité Internationale Universitaire | 48.81932, 2.34066 | node/10034843816 |  |
| Aux athlètes du Stade Français morts pour la Patri | statue |  | Domaine national de Saint-Cloud | 48.83503, 2.19409 | node/12812458597 |  |
| Bacchus | statue |  | Domaine national de Saint-Cloud | 48.83671, 2.21212 | node/5457941562 |  |
| Cérès | statue |  | Domaine national de Saint-Cloud | 48.83674, 2.21133 | node/5457946538 |  |
| Chasseur à pied | statue | Auguste Arnaud | Bois de Vincennes | 48.81815, 2.45547 | node/8671121169 | Q16303545 |
| Flore | statue |  | Domaine national de Saint-Cloud | 48.83792, 2.21113 | node/5457941559 |  |
| Fontaine Corot | statue | Adolphe Geoffroy Dechaume | Forêt de Fausses-Reposes | 48.82193, 2.18406 | node/7570544886 |  |
| Hercule | statue |  | Domaine national de Saint-Cloud | 48.83668, 2.21169 | node/5457941561 |  |
| Hippomène et Atalante | statue |  | Domaine national de Saint-Cloud | 48.83771, 2.21557 | node/5457933338 |  |
| Jules Bastien-Lepage | statue | Auguste Rodin | The old N10: Sèvres, Chaville, Viroflay | 48.82563, 2.21718 | node/1415194162 |  |
| Jupiter | statue |  | Domaine national de Saint-Cloud | 48.83708, 2.21062 | node/5457933337 |  |
| Le Défi du soleil | statue | Gérard Garouste | Domaine national de Saint-Cloud | 48.83609, 2.21603 | node/5928368775 |  |
| Le Second Versant de la Vie | statue | Henri-Edouard Vernhes | Domaine national de Saint-Cloud | 48.83915, 2.21745 | node/13045893665 |  |
| Le Soir | statue |  | Domaine national de Saint-Cloud | 48.83920, 2.21713 | node/13045893664 |  |
| Lion de Médicis | statue |  | Domaine national de Saint-Cloud | 48.83695, 2.21222 | node/5457933340 |  |
| Lion de Médicis | statue |  | Domaine national de Saint-Cloud | 48.83784, 2.21208 | node/5457933341 |  |
| Lion de Médicis | statue |  | Domaine national de Saint-Cloud | 48.83739, 2.21100 | node/5457933342 |  |
| Lion de Médicis | statue |  | Domaine national de Saint-Cloud | 48.83724, 2.21102 | node/5457933343 |  |
| Neptune | statue |  | Domaine national de Saint-Cloud | 48.83751, 2.21055 | node/5457935333 |  |
| Ourasi 1980-2013 | statue | Arnaud Kasper | Bois de Vincennes | 48.82092, 2.44986 | node/3995352206 | Q3274562 |
| Pèlerins des nuages et de l’eau | statue | Torao Yazaki | Bois de Vincennes | 48.82902, 2.41374 | way/62820150 | Q3411747 |
| Saint-Louis | statue |  | Château de Vincennes | 48.84475, 2.43471 | node/1244401779 |  |
| Socle de la statue de Beethoven | statue | José de Charmoy | Bois de Vincennes | 48.84261, 2.45554 | way/1049293259 |  |
| Statue d'Eugène Étienne | statue |  | Bois de Vincennes | 48.83367, 2.46756 | node/9592834017 | Q2612305 |
| Statue équestre de Lafayette | statue |  | Forêt de Fausses-Reposes | 48.81333, 2.15564 | way/74627563 |  |
| Statue équestre de Pershing | statue |  | Forêt de Fausses-Reposes | 48.81368, 2.15520 | way/74631099 |  |
| Swami Vivekananda | statue |  | Cité Internationale Universitaire | 48.81830, 2.34312 | node/3139015548 |  |
| Vénus | statue |  | Domaine national de Saint-Cloud | 48.83777, 2.21075 | node/5457935334 |  |
| André Honnorat | sculpture |  | Cité Internationale Universitaire | 48.81966, 2.33858 | node/3122813121 |  |
| Arbre Sculpté | sculpture |  | Bois de Vincennes | 48.82749, 2.42496 | node/6617879412 |  |
| Arcal | sculpture | Claude Viseux | Cité Internationale Universitaire | 48.81952, 2.33314 | node/7264803001 |  |
| Azimutage II | sculpture | Marcel Van Thiene | Bois de Vincennes | 48.83790, 2.44146 | node/9107956722 | Q23312883 |
| Borne du Segment de Koufra | sculpture |  | The old N10: Sèvres, Chaville, Viroflay | 48.80423, 2.17656 | node/12526854892 |  |
| Fontana 1971 | sculpture | Baltasar lobo | Cité Internationale Universitaire | 48.81853, 2.34153 | node/8097793845 |  |
| Goen | sculpture |  | Bois de Vincennes | 48.83957, 2.43787 | node/10587565316 |  |
| Grande lave | sculpture | Marcel Petit | Bois de Vincennes | 48.83937, 2.44603 | node/9124646502 | Q23313113 |
| Instantanea melancolica 1971 | sculpture | Oscar Estruga | Cité Internationale Universitaire | 48.81838, 2.34131 | node/3588040150 |  |
| Le Crisalide | sculpture | Johann Le Guillerm | Bois de Vincennes | 48.83379, 2.46672 | node/9592931114 |  |
| Le Faune dansant | sculpture | Georges Chauvel | Domaine national de Saint-Cloud | 48.83718, 2.21417 | node/11161919258 | Q122173304 |
| Le Grand Dialogue | sculpture | Alicia Penalba | Bois de Vincennes | 48.83880, 2.44233 | node/9107956721 | Q23313221 |
| Ligne Volume | sculpture | Yaacov Agam | Bois de Vincennes | 48.83847, 2.44308 | node/3925536327 | Q23313249 |
| PAJARO XIII | sculpture | Jouan Soriano | Cité Internationale Universitaire | 48.81858, 2.34083 | node/3588040158 | Q23448538 |
| Totem | sculpture |  | Bois de Vincennes | 48.83347, 2.46074 | node/9144673951 |  |
| Wingfly | sculpture | Claude Viseux | Cité Internationale Universitaire | 48.81962, 2.33319 | node/7264803002 |  |
| Albert-Ernest Carrier-Belleuse | bust |  | The N10's squares | 48.82484, 2.21654 | node/11152771614 |  |
| Charles de Gaulle | bust |  | The old N10: Sèvres, Chaville, Viroflay | 48.82408, 2.21262 | node/8443392051 |  |
| Charles V | bust |  | Château de Vincennes | 48.84557, 2.43780 | node/8379029120 |  |
| Marianne | bust |  | The N10's squares | 48.81046, 2.18723 | node/10676888234 |  |
| (unnamed) | statue |  | Château de Vincennes | 48.84504, 2.43922 | node/2452863266 |  |
| (unnamed) | statue |  | Domaine national de Saint-Cloud | 48.83759, 2.21559 | node/5457933339 |  |
| (unnamed) | statue |  | Domaine national de Saint-Cloud | 48.83611, 2.21777 | node/8443617635 |  |
| (unnamed) | statue |  | Domaine national de Saint-Cloud | 48.83609, 2.21767 | node/8443617636 |  |
| (unnamed) | statue |  | Domaine national de Saint-Cloud | 48.83591, 2.21761 | node/8443617637 |  |
| (unnamed) | statue |  | Domaine national de Saint-Cloud | 48.83587, 2.21769 | node/8443617638 |  |
| (unnamed) | statue |  | Domaine national de Saint-Cloud | 48.83579, 2.21768 | node/8443617639 |  |
| (unnamed) | statue |  | The old N10: Sèvres, Chaville, Viroflay | 48.82515, 2.21631 | node/12730448816 |  |
| (unnamed) | statue |  | The old N10: Sèvres, Chaville, Viroflay | 48.81666, 2.19524 | node/12873973004 |  |
| (unnamed) | statue | Henri-Edouard Vernhes | Domaine national de Saint-Cloud | 48.83955, 2.21753 | node/13045893666 |  |
| (unnamed) | statue | Henri-Edouard Vernhes | Domaine national de Saint-Cloud | 48.83958, 2.21720 | node/13045893667 |  |
| (unnamed) | statue |  | Cité Internationale Universitaire | 48.81919, 2.34163 | node/14183738693 |  |
| (unnamed) | sculpture |  | Domaine national de Saint-Cloud | 48.83030, 2.19263 | node/1803864711 |  |
| (unnamed) | sculpture |  | Cité Internationale Universitaire | 48.81803, 2.33568 | node/3588040136 | Q23448524 |
| (unnamed) | sculpture |  | The old N10: Sèvres, Chaville, Viroflay | 48.81323, 2.19240 | node/4983797769 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83334, 2.45364 | node/9122096846 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83640, 2.45567 | node/11146983896 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83618, 2.45577 | node/11146983897 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83936, 2.44180 | node/11146993655 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.82950, 2.42380 | node/12244660151 |  |
| (unnamed) | sculpture |  | The N10's squares | 48.80944, 2.18833 | node/13980824784 |  |
| (unnamed) | sculpture |  | The N10's squares | 48.80963, 2.18818 | node/13980824785 |  |
| (unnamed) | sculpture |  | The N10's squares | 48.80974, 2.18875 | node/13980848776 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83727, 2.44184 | node/14246353133 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83960, 2.44295 | node/14246385176 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83956, 2.44287 | node/14246388708 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.82564, 2.41462 | way/1202404674 |  |
| (unnamed) | sculpture |  | Bois de Vincennes | 48.83714, 2.44177 | way/1202384922 |  |

## Other regions: on a landmark builder's spot, no GLB (3)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| Le discobole | sculpture |  | Domaine national de Saint-Cloud | 48.83696, 2.21303 | node/9347339420 | Saint-Cloud: l'Allée des Statues (cloudStatues) |
| (unnamed) | statue |  | Cité Internationale Universitaire | 48.81757, 2.33634 | node/14196651383 | Cité universitaire: la Maison du Cambodge (maisonCambodge) |
| (unnamed) | statue |  | Cité Internationale Universitaire | 48.81753, 2.33650 | node/14196651384 | Cité universitaire: la Maison du Cambodge (maisonCambodge) |

## Other regions: on a landmark builder's spot, with a GLB (5)

| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |
|---|---|---|---|---|---|---|
| (unnamed) | statue |  | Bois de Vincennes | 48.83472, 2.46878 | node/9592931081 | Monument à la Gloire de l'expansion coloniale française (fragments) (monumentExpansionColoniale); GLBs on it: coloniale-republique, coloniale-couchee, coloniale-femme, coloniale-coq |
| (unnamed) | statue |  | Bois de Vincennes | 48.83469, 2.46880 | node/9592931082 | Monument à la Gloire de l'expansion coloniale française (fragments) (monumentExpansionColoniale); GLBs on it: coloniale-republique, coloniale-couchee, coloniale-femme, coloniale-coq |
| (unnamed) | statue |  | Bois de Vincennes | 48.83466, 2.46878 | node/9592931083 | Monument à la Gloire de l'expansion coloniale française (fragments) (monumentExpansionColoniale); GLBs on it: coloniale-republique, coloniale-couchee, coloniale-femme, coloniale-coq |
| (unnamed) | statue |  | Bois de Vincennes | 48.83475, 2.46873 | node/9592931084 | Monument à la Gloire de l'expansion coloniale française (fragments) (monumentExpansionColoniale); GLBs on it: coloniale-republique, coloniale-couchee, coloniale-femme, coloniale-coq |
| (unnamed) | statue |  | Bois de Vincennes | 48.83474, 2.46869 | node/9592962449 | Monument à la Gloire de l'expansion coloniale française (fragments) (monumentExpansionColoniale); GLBs on it: coloniale-republique, coloniale-couchee, coloniale-femme, coloniale-coq |

## Hand-built statue builders (33; 20 with no GLB)

Landmark entries whose builder tools/nonbuildings.ts calls a statue, or whose name says statue / bust / equestrian / monument à…, found from the manifests rather than OSM. 'none' = the figure is procedural.

| Entry | Builder | lat, lon | GLB on it |
|---|---|---|---|
| Foch — Place du Trocadéro | fochTrocadero | 48.86290, 2.28740 | none |
| Le Lion de Belfort | lionDeBelfort | 48.83433, 2.33247 | none |
| Louis XIV — Place des Victoires | louisXIV | 48.86565, 2.34124 | none |
| Monument à Pasteur | monumentPasteur | 48.84727, 2.31162 | none |
| Monument aux combattants de la campagne de Tunisie | monumentCampagneTunisie | 48.86250, 2.30450 | none |
| Monument aux fusillés de la Cascade | fusillesCascade | 48.86175, 2.24430 | none |
| Monument aux morts parisiens de la Première Guerre mondiale | monumentMortsParisiensWw1 | 48.86133, 2.38849 | none |
| Monument aux morts pour la France en Afrique du Nord (Père-Lachaise) | monumentMortsAfriqueDuNord | 48.86281, 2.39761 | none |
| Monument aux soldats morts pendant le siège de Paris 1870-1871 (Père-Lachaise) | monumentSiegeParis1870 | 48.86339, 2.39082 | none |
| Monument aux victimes de Juin (Père-Lachaise) | monumentVictimesJuin | 48.85908, 2.39373 | none |
| Monument aux victimes de l'Opéra-Comique | monumentVictimesOperaComique | 48.85922, 2.39846 | none |
| Monument aux victimes non reconnues de l'incendie du Bazar de la Charité | monumentBazarCharite | 48.86098, 2.39676 | none |
| Monument de l'Assistance publique (Père-Lachaise) | monumentAssistancePublique | 48.85984, 2.39060 | none |
| Monument de Solidarność (esplanade des Invalides) | monumentSolidarnosc | 48.85887, 2.31446 | none |
| Monument du Maréchal Moncey | monumentMoncey | 48.88352, 2.32743 | none |
| Parc Georges-Brassens: the bull on the east | brassensBullEast | 48.83258, 2.30082 | none |
| Parc Georges-Brassens: the bull on the west | brassensBullWest | 48.83266, 2.30059 | none |
| Saint-Cloud: l'Allée des Statues | cloudStatues | 48.83747, 2.21319 | none |
| Square d'Ajaccio: La Défense du foyer | ajaccioGroup | 48.85730, 2.31460 | none |
| Statue de la Liberté — Île aux Cygnes | statueLiberte | 48.85002, 2.27970 | none |
| Jeanne d'Arc équestre (place Saint-Augustin) | monumentJeanneArcSaintAugustin | 48.87545, 2.31945 | jeanne-augustin-equestre |
| Monument aux défenseurs de Belfort 1870-1871 (Père-Lachaise) | monumentDefenseursBelfort | 48.86182, 2.39229 | belfort-figure, belfort-buste |
| Monument aux morts de Port-Vendres (Maillol, Carrousel) | monumentPortVendresMaillol | 48.86181, 2.33072 | port-vendres-maillol-figure |
| Monument aux morts du Père-Lachaise | monumentMortsPereLachaise | 48.86090, 2.39189 | pere-couple, pere-gauche, pere-droite |
| Monument aux morts pour la France en opérations extérieures | monumentOpex | 48.83814, 2.27695 | opex-soldats |
| Monument aux soldats noirs morts pour la France | monumentSoldatsNoirs | 48.83330, 2.46611 | soldatsnoirs-femme |
| Monument aux soldats tchécoslovaques (Père-Lachaise) | monumentSoldatsTchecoslovaques | 48.86334, 2.39687 | monument-soldats-tchecoslovaques-groupe |
| Monument aux travailleurs municipaux (Père-Lachaise) | monumentTravailleursMunicipaux | 48.86271, 2.39276 | travailleurs-figure |
| Monument aux Volontaires américains | monumentVolontairesAmericains | 48.86775, 2.29503 | volontaires-groupe, volontaires-soldat |
| Monument de la rafle du Vél' d'Hiv' (Spitzer) | monumentVelDHiv | 48.85358, 2.28718 | vel-dhiv-spitzer-groupe |
| Monument du corps expéditionnaire russe | monumentCorpsExpeditionnaireRusse | 48.86440, 2.31080 | russe-soldat-cheval |
| Monument du Général Henrion-Bertier (cimetière ancien de Neuilly) | monumentHenrionBertier | 48.88110, 2.26522 | henrion-bertier-mourner, henrion-bertier-bust |
| Square d'Ajaccio: Gouraud | ajaccioBust | 48.85780, 2.31478 | buste-general-henri-gouraud |

## Models with a position that matched no OSM figure (45)

Usually a work OSM tags otherwise (fountain, monument, untagged) — fine. Listed so a misplaced model or a missed doubled figure can be spotted.

| Model | Name | lat, lon | nearest generic figure |
|---|---|---|---|
| trocadero-jeunesse-poisson-dos | Jardins du Trocadéro: La Jeunesse (Pierre Poisson), garden face | 48.86102, 2.29067 |  |
| alphonse-daudet | Alphonse Daudet | 48.86807, 2.31617 | (unnamed) node/12281784023, 44 m |
| casimir-perier | Casimir Périer | 48.86003, 2.39363 | (unnamed) node/11218161916, 51 m |
| chevre-et-enfants | Chèvre et Enfants | 48.82820, 2.34010 | (unnamed) node/12547517080, 32 m |
| consigne-a-vie | Consigne à vie | 48.87557, 2.32423 |  |
| dieu-pan-et-un-tigre | Dieu Pan et un tigre | 48.86561, 2.29721 |  |
| flore-maillol | Flore | 48.86191, 2.33222 |  |
| fontaine-de-la-cour-du-15-rue-du-louvre | Fontaine de la cour du 15 rue du Louvre | 48.86360, 2.34158 |  |
| fontaine-de-la-porte-d-auteuil | Fontaine de la Porte d'Auteuil | 48.84833, 2.25770 |  |
| fontaine-de-neptune | Fontaine de Neptune | 48.84855, 2.32203 |  |
| fontaine-des-mers | Fontaine des Mers | 48.86496, 2.32075 |  |
| fontaine-des-mers-488657-23211 | Fontaine des Mers | 48.86570, 2.32110 |  |
| groupe-de-baigneuses | Groupe de baigneuses | 48.82250, 2.33880 |  |
| jeanne-d-arc | Jeanne d'Arc | 48.89150, 2.36002 |  |
| juan-montalvo | Juan Montalvo | 48.88611, 2.29000 |  |
| justo-sierra | Justo Sierra | 48.88606, 2.29026 |  |
| l-amerique-du-sud | L'Amérique du Sud | 48.86005, 2.32493 |  |
| l-enfance-de-bacchus-perraud | L'enfance de Bacchus | 48.86556, 2.29616 |  |
| l-europe | L'Europe | 48.86001, 2.32507 |  |
| l-oceanie | L'Océanie | 48.86006, 2.32489 |  |
| la-douleur | La Douleur | 48.86142, 2.33185 |  |
| la-force-488595-23266 | La Force | 48.85950, 2.32660 |  |
| la-grande-ombre-l-ombre | La Grande Ombre (L'Ombre) | 48.86401, 2.32278 | Grand Commandement Blanc node/5342242205, 40 m |
| la-mort-allouard | La Mort | 48.85097, 2.34009 | (unnamed) node/4225805594, 34 m |
| la-navigation | La Navigation | 48.84680, 2.27490 |  |
| la-reconciliation | La Réconciliation | 48.87460, 2.35840 |  |
| la-renommee-de-la-guerre | La Renommée de la guerre | 48.86306, 2.31314 | 1897 PONT ALEXANDRE III 1900 node/11112345645, 48 m |
| la-ville-de-paris-injalbert | La Ville de Paris | 48.84700, 2.27510 |  |
| le-charmeur-de-serpent-bourgeois | Le Charmeur de serpent | 48.84534, 2.35911 |  |
| le-chasseur-de-crocodiles | Le chasseur de crocodiles | 48.84388, 2.35966 |  |
| le-commerce | Le Commerce | 48.84630, 2.27610 |  |
| le-guet | Le Guet | 48.82930, 2.34090 |  |
| lion-couche | Lion couché | 48.82940, 2.34060 |  |
| monument-a-charles-garnier | monument à Charles Garnier | 48.87186, 2.33099 |  |
| monument-a-debussy | Monument à Debussy | 48.86720, 2.27050 |  |
| monument-aux-fusilles-de-la-cascade-du-bois-de-boulogne | Monument aux fusillés de la cascade du bois de Boulogne | 48.86170, 2.24470 |  |
| otarie | Otarie | 48.82930, 2.34050 |  |
| pomone-drapee | Pomone drapée | 48.86133, 2.33179 |  |
| ricardo-palma | Ricardo Palma | 48.88614, 2.29020 |  |
| ruben-dario | Rubén Darío | 48.88614, 2.29004 |  |
| samuel-champlain | Samuel Champlain | 48.86503, 2.31057 |  |
| statue-de-jean-jaures-courbevoie | Statue de Jean Jaurès, Courbevoie | 48.89531, 2.25703 |  |
| statue-equestre-de-jeanne-d-arc-lefebvre | statue équestre de Jeanne d'Arc | 48.88630, 2.34318 |  |
| statue-equestre-de-louis-ix | statue équestre de Louis IX | 48.88630, 2.34300 |  |
| tigre-et-enfant | Tigre et Enfant | 48.82880, 2.34030 | (unnamed) node/12547517080, 37 m |
