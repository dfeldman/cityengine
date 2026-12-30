# Statues, zoo, Saint-Michel fountain: note for the next helper (23 Dec, 23:00 UTC)
Goal: every known statue near a ride has a real model; until then a stone or bronze stand-in. P = runtime/. R = P/build/statues-recipe (not in git).

## Batch of 42 photo models: DONE (23 Dec, 23:00 UTC)
Fitted (28, all Trellis's front at y180; rows in public/landmarks/paris-statues.json, 12,000 + 4,000 triangles, about 400 + 140 KB, own pedestal, credit in docs/credits/paris-img2glb-statues.md):
Montaigne (gilt shoe), Edouard VII, Steinlen, Papin and Leblanc and Coulomb and Chaptal (Arts et Metiers), Santos-Dumont, Vulpian, Godard, Gladiateur, Ronsard, Chevtchenko, Moliere and Boileau and Papin (Montrouge), Gill, Pasteur (Marnes), Marianne (Chaville), La Danse (Reuilly), Silvestre de Sacy, Verhaeren, Montmartroise, Patre et Chevre, Balzac (Falguiere), abbe de l'Epee, Carpeaux au travail, Dierx.
Weak but kept: Montaigne, Balzac and Sacy are hollow behind; Montmartroise has a plank-like piece at the shoulder; Papin (Arts et Metiers) is coarse. Heights and several bearings still "~" (judged from photos).
Rejected, stand-ins stay: Briand (hole like a door in the relief, loose bars), Fontaine de la Charite (stepped slabs, ragged edges), Gramme (a leg missing). Second tries: Edouard VII -7 and Montaigne -7 no better than the first.
Saint-Michel and the rhinoceros, judged only, NOT fitted, hand-built figures stay: dragon sm-dr good; Virtues v1, v3b, v4b good from the front, flat behind (fine in a niche); v2 came out empty (0 vertices): needs a new run before the four can go in; archangel sm-mi2 and -7: arms and sword broken, rejected; rhinoceros: -7 better than the first, hind end still stepped. Raw: ml1 /scratch/bh/raw, closed skins NAME-solid.glb there.

## How (R/finish.py, processor only now)
solid-all.sh (all raws -> closed skins + previews, 4 at a time), feet.py on ml1 -> feet.txt/feet.json (the footprint stands over the pedestal's middle, pedestal grows if a foot would hang over), then `finish.py make [NAMES]`, `finish.py place`, tools/statue-index.py, tools/statue-credits.py (reads tools/statue-credits-extra.json, which `place` fills). BAD = rejected with reason.
Material: the picture carries colour and dark crevices; METAL = metallicFactor in the GLB, which godot/src/statues_port.cpp hands to the renderer (old bronze .3, brown .35, green patina .12, stone 0). own-models.json must say "textured", else the picture is thrown away. The renderer brightens pictures by 1.6: colours in finish.py are chosen darker for that.
Pictures: `python3 tools/ml1-live.py start paris-centre --at=statues --on=rent --view=1`, then build/live/statue-shots.py, 3 ids a call.

## The next 60
All 492 stand-ins, best known and nearest first: build/live/statues-without-model.tsv ("state" column). San Francisco has none.
28 of the 31 cut-outs have models now (state column). The other 29 of 60 do not exist yet: most of the rest are modern works in copyright, have no free photo, or have no name. Not finished: matching Commons categories to unnamed stand-ins by position (R/second-photos/tools/catpos.py; arrondissement lists were about half done). It paid best. Commons answers 429 quickly: 1280 px renderings, 8 s apart; its position search is overloaded.
Seen but not cut: Camoes bust (n3066566738), Quatre-Saisons centre group (n12478044900), Sellier in Suresnes (sculptor unknown).

## Rights, for the owner
Montaigne and Edouard VII are by Paul Landowski (d. 1961): probably in copyright in France to the end of 2031 (Edouard VII's sculptor from memory, not checked). Both stand in the game and are marked under "review" in tools/not-free-models.json. Not checked: the sculptors of Chevtchenko, Verhaeren, Santos-Dumont, Sacy, Marianne, Steinlen (Vannier) and Pasteur (Marnes). Briand (Landowski and Bouchard) too, rejected anyway. La Barre (2001, living sculptor) was taken out.
Who made which model: build/live/statue-makers.tsv. Non-free photos: tools/not-free-models.json.

## Seen in a picture (build/live/statues-2.jpg: six of the batch, 23:20 UTC)
Montaigne, Edouard VII, Vulpian, Papin (Arts et Metiers), Balzac, Dierx: on their pedestals, facing right way out, no doubles. Green and white were too bright; darkened and seen again for Edouard VII, Vulpian, Balzac (Papin and Dierx on the sheet still have the old colour). The other 22 are placed but NOT seen in the game.
Earlier: Bronze stand-in on stone; doubles gone at the Russian monument; fountain; Marseille; Vincennes giraffes and lions (they move, inside the paddock); Thinker; McKinley.
## Written, compiles, NOT seen
- San Francisco zoo pens skipped (geo/zoo.hpp skipOffMap): the zoo is 2.2 km outside the baked map, its lions stood on water.
- Trees cleared 5 m round landmarks that carry a statue (godot/src/ground_port.h, statues.hosts): trunks stood in El Cid's and Joan of Arc's steps.
- Giraffes and lions less orange (godot/src/zoo_port.cpp GIRAFFE_SAT, LION_SAT).
- Briand's old library model removed again (melted); the new one was rejected too.
## Next three steps
1. Build and take build/live/statues-sf5.sh (El Cid, Joan, Dewey from above, zoo gone), then statues-paris11.sh (giraffe colour, elephant, night). 2. A new run of sm-v2, sm-mi2, Briand, Gramme, Charite with other photos when the card is free. 3. catpos.py to the end, more cut-outs.
Also open: Balzac's tilted plinth (musee d'Orsay), zoo_test has no golden file, Dewey never seen well, Moliere's double cleared but not seen.

## Fit and check, batch 2 (24 Dec, about 00:45 UTC): queued on ml1, NOT made, NOT fitted
Runs inside the props helper's card run (it owns gpu-busy and mlmode; do not switch either). Queue: ml1 /scratch/bh/statue-queue.txt (30 lines, NAME:trellis2:SEED; more can be added any time while it runs). Raw: /scratch/bh/raw/NAME-trel-SEED.glb. Log: /scratch/bh/props/models.txt. Cut-outs /scratch/bh/cut/k-*.png, here build/statues-batch3/cut (same names) and in/ (photos).
Only 11 subjects, not 40 to 60: of the 492 stand-ins these are what has a free, whole-figure photo and a sculptor dead by 1955. Every NAME below has seed 1234; those with * also seed 7. Pick the better one. Credits (author, licence, page): build/statues-batch3/credits.json, keys without "k-". Heights are guesses (~), of the figure as cut out.
| names (k-...) | subject, sculptor (died) | place | height m |
|---|---|---|---|
| palissy*, palissy-b | Bernard Palissy, Sevres, Barrias (1905) | n11360508206, 48.844691 2.233798 | ~2.3 |
| bastien-b*, bastien-c | Bastien-Lepage, Rodin (1917); photos are of other casts | n1415194162, 48.82563 2.217163 | 1.8~ |
| wissant* | Pierre de Wissant, Rodin, draped small version; look whether the garden's cast is the nude one first | n6796052295, 48.85491 2.316271 | ~2.1 |
| offenbach* | Offenbach's grave bust; sculptor from memory Franceschi (1893), not checked | n6019004746, 48.889757 2.328971 | ~0.9 |
| bartholdi, bartholdi-b | winged figure on Bartholdi's grave; sculptor not checked; cut-out includes the top of the obelisk: cut it off | n7835202686, 48.837238 2.32999 | ~2 |
| barriere | bust on Theodore Barriere's grave, Pere-Lachaise. The stand-in is 14 m from the grave: check it is this one. Wikidata names Magne (1885) | n11215729570, 48.862672 2.392525 | ~0.7 |
| becque | Henry Becque, Rodin (1917), stone block belongs to it | n7722291295, 48.881426 2.315714 | ~1.4 |
| daphne-b*, daphne-c | Daphne turned into a laurel, Sainte-Anne, Dercheu (1908); 16 m from the stand-in | n12785250595, 48.828605 2.339143 | ~2 |
| charite* | Fontaine de la Charite, Fortin (1832), relief: flat back against the wall; new photo, whole group | n9123101146, 48.857753 2.363503 | ~1.6 |
| gramme*, gramme-b | Zenobe Gramme, Moreau (1912); both legs visible now | n1202457766, 48.865965 2.355606 | ~2.2 |
| mi-a*, mi-b, mi-c | Saint-Michel fountain, archangel, Duret (1865); sword and arms free of the wall | fountain, as sm-mi2 | ~5.5 with dragon and rock |
| v2-b*, sm-v2 (seeds 7 and 42, old cut-out) | Saint-Michel fountain, a Virtue; v2-b comes from another photo (upper corner of the fountain, right foot partly cut off): NOT checked that it is the same Virtue as v2 | fountain | as v1 |
Left out: Briand (Landowski 1961, Bouchard 1960: the 1955 rule, though the job named him); Saint Denis, square Suzanne-Buisson (sculptor died later, from memory Guignier 1972, good free photo and cut-out k-stdenis exist); Gounod at Saint-Cloud (sculptor unknown, good cut-out k-gounod exists; both in /scratch/bh/k-cut, not queued); Courbevoie soldier (only from behind); victims of the Revolutions (cut-out failed); second Danse n2361728739 (10 m from the Malfray that has a model: probably a double); no usable photo: Lavoisier Montrouge, Kardec (Commons category holds portraits, not the bust), Turenne, Santander (relief), Rabelais Meudon, Loyau's swans, Boizot's Victory, Lesseps, Clet, Bayard, Bastie, JB-Say (relief), the 40-odd busts of the Ecole normale (one distant photo).
How the photos were found: Commons text search answered "too busy" all evening; went by Wikidata box query (build/statues-batch3/wd.py, wd.json: 2622 works with image, sculptor, death year) and category listings (c.py). Photos at 1280 px renditions, 9 s apart; originals get blocked.
Then: solid-all.sh, feet.py, finish.py as in "How" (its JOBS table needs the k- names).
State 01:00 UTC: no statue of batch 2 had come out yet, so NONE has been judged. The props run was still on its proof models (Trellis out of card memory in remeshing, then slow on the processor). First look at sm-v2-trel-7 and k-palissy-trel-1234. Reckoned end of the 30 lines: about 1 h 45 min after the first starts (200 s each).

# Generic library (invented statues, steles, modern forms, minor fountains), 25 Dec
Files: tools/generic-statues.py (all rules; 30 s; rerun after any change of pieces) writes ../public/landmarks/{paris,san-francisco}-statues-generic.json and -fountains-generic.json. Pieces: assets/statue-models-generic.json, GLBs ~/assetkit/public/img2glb/webp/gs-*. Work folder build/live/genstat: count.py (OSM -> all.json), genfit.py (skin -> grey GLB), list.txt (FLUX prompts), places.json (what stands where), own-model.tsv ("needs its own model", no generic there), osm/ (extracts).
Code: geo/statues.hpp (looks gs-green, gs-bronze, gs-marble, gs-stone, gs-steel in shaderFor; "text" cut on the front with letters3d "engraved"; "rim"/"deep" = open basin), godot/src/statue_lit.h (uniform patina), statues_port.cpp (reads the lists; GP_NOGENSTAT=1 = the picture before), geo/fountain_pieces.hpp (Piece::Pool), extras_port.cpp (the water).
How it is chosen: kind from tags and name, look from material, year >= 1950 or west of 2.253 E = modern; piece by hash of the OSM id; not twice within 400 m while the pool lasts, else the farthest one in another look. Free spot at most 2.5 m from the mapped one, off roads, paths and walls; faces the nearest path. Pedestals (six): column, square with cornice, stele, rock, low, fountain centre. A rider's "stand-in" disappears by itself (6 m round every entry).
Pieces: 38 models (19 figures and animals from the props run, 19 new ones from the 25 Dec run; 3,000 to 6,500 triangles near, three levels; 8.7 MB in all, lists 0.7 MB) and 7 kinds built in code (6 modern forms, stele, obelisk counted as one). Out: the bear (looks like a toy). All seen from four sides in genstat.jpg; man-seated recalls a well-known seated president a little, look again. Fountains, 7 kinds in code: jet, tiers, wall, column, figure, modern, trough. Models that look sideways carry "front" in the index and in genfit.py.
Counts (OSM, both city boxes; full table by kind: build/live/genstat/table.txt): works without a model 1,722: Paris 449 with a stand-in, 1,084 with nothing; San Francisco 189 with nothing. Placed: Paris 290 in place of a stand-in, 673 where nothing stood, San Francisco 110. Not placed: 282 mapped inside a house, 58 on a path, road or wall, 168 beside a landmark that may carry them, 62 famous ones, 17 with a form in the code, 33 nameless ones crowded together, 11 reliefs, 9 animals without a piece. 33 stand nearer than 400 m to the same piece.
Fountains: 960 mapped, 178 drinking or small, 201 with a model; 581 left (408 without an outline). Nothing stood there. Built 268 (Paris 244, San Francisco 24); 25 over 18 m wide, 158 beside a landmark, 132 part of a neighbour, 23 others not. own-model.tsv (OSM works by any sculptor, 900 odd, best known and nearest first) also holds some that a landmark already draws (reliefs of the Arc, Guimard entrances): check before making one.
New figure: a line in list.txt, picture with tools/flux.py (flux.jsonl), pictures.py on ml1, `bash turn.sh models` (yields to foch-run.sh and any game), genfit.py, tools/generic-statues.py. Hunyuan took 50 s a model. `ml1-live.py start` WITHOUT --no-build, else the new lists are not sent.
Credits: invented, FLUX.2 klein + Hunyuan3D 2.1; prompts in list.txt and /scratch/bh/props/list.txt. assetmgr entries: later.
Sound: geo/sound_scene.hpp hears only baked furniture of kind "fountain" (drinking taps), so the new fountains are silent; it would have to read -fountains-generic.json too (other session's file, not touched).
Danger points: rows without a stand-in before are placed too, unless within 50 m of a landmark (it may carry them); fountains without an outline get 2.6 m.

## Foch
State 25 Dec: stone and bronze stand in the tree. Model foch-equestre: Trellis run foch-a seed 1234 (from lionel_allorge's photo no. 11, right side, CC BY-SA 2.0). Three runs judged from eight sides (foch-b 1234, foch-a 1234, foch-a 7; build/live/foch/cs.jpg): all had four legs and one piece; foch-a 1234 has the truest stride. foch-b 7 and foch-c were stopped to free the card. No free photo shows the horse's left side, so the sabre there was missing: build/live/foch/sabre.py hangs one at the left hip (place judged from photographs). 4.55 m, 16,000 + 4,000 triangles, 500 + 149 KB. Attached to the landmark at height 7.9.
Seen in the full game (build/live/foch.jpg, day, rented machine): bronze on the stone, facing south-east, no double, no float. After that picture the stairs were switched off (STAIRS 0: the game's ground has no terrace, they led to nothing): syntax checked on the builder, not built or seen since; the benches of the builder went with them, the map has its own.
Open: the green is darker and more even than the real patina (finish.py GREEN; try .40 .48 .44); solidity for the bike NOT tested; the browser list takes the model through assets/statue-models-paris.json (read in the code, index not run); the second level (4,000 triangles) not looked at; night not looked at.
Photos: build/live/foch/photos (ov.json has author, licence, page); cut-outs build/live/foch/cut. foch-a: o20, lionel_allorge, CC BY-SA 2.0, flickr 17388216292. foch-c: o21, the same, 17390257625. foch-b: big17, Hayden Soloviev, CC BY 4.0, Commons curid 165418607. foch-d (not run): o31, olive.titus, public domain mark, flickr 21894200676.
**The stone** (geo/landmarks/paris_foch.hpp, called by paris_lmt12_g.hpp's table as before; TUNE numbers): what stood there was a pedestal in code with a horseman of beams, 7 m from the true place. Middle 48.86287, 2.28731, long axis 137.5 degrees, front to the south-east (Eiffel Tower): from IGN's lidar surface model at 0.5 m (build/live/foch/ign.py). Height 12.4 m from the pavement to the head in the lidar; split by photo (front view, 740 px) into 7.9 m stone and 4.55 m bronze; French Wikipedia's 8 m for the pedestal agrees. Sure to about 5 %: shaft 1.42 m wide in front, 2.0 m with the side panels, 5.0 m long, side shoulders 1 m below the top. Platform 0.86 m, level with the terrace behind it (lidar). Less sure: platform and step widths (+-10 %), stairs (lidar edge, five steps), benches (seen in photos, place +-1 m). The years 1851-1929 read from lionel_allorge's photo no. 08.
**Left or right**: the raised foreleg is the horse's RIGHT one (all photos, the owner's too), not the left. The marshal's right hand holds his baton before his chest.
**Rights**: Wlerick died 1944, but Raymond Martin as I remember 1992 (not checked): the work itself is probably in copyright in France for decades. The owner asked for it by name; to be entered under "review" in tools/not-free-models.json with the model. Photo licences are free (below).
### Still without a model of their own (list only; from build/live/statues-without-model.tsv, the model index and the landmark builders; what stands there is by the tables, not looked at)
Paris, 25, best known first. "stand-in" = the general figure of stone or bronze.
| | who | place | now |
|---|---|---|---|
| 1 | Louis XIV on a rearing horse (Bosio) | place des Victoires | horseman of beams in code (louisXIV), while three Louis XIV models lie in the index: look whether one fits |
| 2 | Saint Michael and the dragon (Duret) | place Saint-Michel | hand-built figures |
| 3 | Statue of Saint Louis | n676907609 | stand-in |
| 4 | Pierre de Wissant (Rodin) | n6796052295, Varenne | stand-in |
| 5 | Le Passe-Muraille (Jean Marais) | Montmartre | stand-in, copyright |
| 6 | Aristide Briand | quai d'Orsay | stand-in, model rejected |
| 7 | Charles de Gaulle, bust | see tsv rank 81 | stand-in |
| 8 | Beranger (Lagriffoul) | square du Temple quarter | stand-in |
| 9 | Zenobe Gramme | Arts et Metiers | stand-in, model rejected |
| 10 | Victory of the Palmier fountain (Boizot) | place du Chatelet | stand-in |
| 11 | Gounod, bust | tsv rank 6 | stand-in |
| 12 | Harmonie (Volti) | tsv rank 30 | stand-in |
| 13 | Venus des Arts (Arman) | tsv rank 23 | stand-in |
| 14 | Saint George and the dragon (Fenosa) | tsv rank 38 | stand-in |
| 15 | Four Seasons fountain, figure (Maillol) | tsv rank 47 | stand-in |
| 16 | Dora Maar (Picasso) | Saint-Germain-des-Pres | stand-in |
| 17 | Lavoisier (Zadkine) | tsv rank 56 | stand-in |
| 18 | Rene Goscinny | tsv rank 58 | stand-in |
| 19 | Chevalier de La Barre | Montmartre | stand-in, living sculptor |
| 20 | Louis Pasteur | tsv rank 90 | stand-in |
| 21 | Chevalier Bayard | tsv rank 112 | stand-in |
| 22 | General Leclerc | tsv rank 222 | stand-in |
| 23 | Louise Michel | tsv rank 279 | stand-in |
| 24 | Bernard Palissy | Sevres | stand-in |
| 25 | Fontaine de la Charite (Fortin) | tsv rank 42 | stand-in, model rejected |
San Francisco: the map has no stand-ins, so a missing one is simply absent. Searched by name in our landmark lists; places from memory, not checked:
1 Juan Bautista de Anza on horseback, Lake Merced; 2 Charles III of Spain, Lake Merced; 3 Phillip Burton, Fort Mason Great Meadow; 4 Willie McCovey, China Basin Park; 5 Orlando Cepeda, Oracle Park; 6 Gaylord Perry, Oracle Park; 7 Comfort Women "Column of Strength", St Mary's Square; 8 Tony Bennett, Fairmont hotel; 9 Korean War Memorial, Presidio (a wall, hardly a statue); a tenth of that rank was not found.

## After the rule (25 Dec, 05:30 UTC): files build/live/ownstat/
The 1955 rule is gone. Works whose sculptor died later or is unknown go under "review" in tools/not-free-models.json (fin.py place and code.py do it), so they can be taken out again.
**Photos**: Commons' search has been "too busy" for two evenings. What works: categorymembers (cats.py; lists are called "Sculptures in Paris 3e arrondissement"; one process, 6 s apart; cats.json, catmatch.json hold what was walked, "Outdoor sculptures" from the 3e on and the suburbs are left), Wikidata (wd2.json: 12 boxes, any type with an author), Openverse (ov.py, q1.txt; only 10 searches a day without a key; brings free Flickr photos). Flickr's own search is closed to robots. ph.json: licence, author, page of 59 photos looked at.
**Fitted from batch 2, seen in the game** (g1.jpg): Palissy, Bastien-Lepage, Pierre de Wissant, Offenbach, Bartholdi's angel, Becque, Gramme. Daphne too, but a generic piece stood in her; generic-statues.py was run again, not seen since. Rejected: Charité (both). Good, not placed: Barrière (other grave). Archangel k-mi-* and Virtue k-v2-b-*: raw on ml1, not looked at.
**In code** (code.py): Briand's wall (rows briand-mur, briand-panneau: a shallow panel, 6 to 10 cm, with the photo as its skin; no holes possible) and the star of "Aux oubliées et oubliés". This panel way suits every relief on a wall.
**Waiting for the card**: 10 cut-outs, two seeds: Follereau, Pompidou, Saint Denis, Gounod, Passe-Muraille (bust; leg), Bourguiba, La Barre, Amazone, Briand's group. ml1 /scratch/bh/own/turn.sh is running and waits by itself, last in the queue (10 h, turns of 26 min, mlmode off after each; log.txt ends with RUNSDONE, then closed skins, ALLDONE). Start again: `cd /scratch/bh/own && setsid nohup bash turn.sh > log.txt 2>&1 < /dev/null &`.
Then: on ml1 `~/assetkit/tools/img2glb/.venv/bin/python looks.py own/o.jpg o-follereau o-follereau-7 ...` in /scratch/bh (front = second picture); keep the better seed: rename its key in works.py and credits.json (NAME-7); here `python3 build/live/ownstat/fin.py feet NAMES`, `make NAMES`, `place NAMES`, tools/statue-index.py, statue-credits.py, generic-statues.py; `zsh build/live/ownstat/shoot.sh OUT.jpg IDS`. Passe-Muraille needs its wall and no pedestal; Briand's group stands on the block already in briand-mur.
Guessed: every height (by eye from the photos), headings (towards the nearest path); Palissy in Boulogne is taken for the Barrias cast; Wissant from the small draped bronze; the star stands upright, in truth it leans.
What comes next: next.tsv.
Seen (g2.jpg): Briand's wall from the front and 40 degrees aside: reads right, closed; the star. count.py, then generic-statues.py takes a generic piece away where a model came (Daphne, star: done, Daphne not seen since).
Seen in the game: 9 statue places and 3 fountains (genstat-places.jpg), soldier, moustache bust, girl, Pershing, Eminescu (genstat-new.jpg); the seated man stood behind a trunk (trees are not kept off the pieces). Not seen: San Francisco, wall, column, trough and modern fountains with the last water, night, browser.
