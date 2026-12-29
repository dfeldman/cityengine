# Audit build results (2026-12-07, about 17:20 to 21:20)

Agents worked from [BUILD-BRIEF.md](BUILD-BRIEF.md), up to five at a time. The new builders are in
`src/render/landmarks/paris/audit/` and the entries in `public/landmarks/paris/audit.json`. `audit.json` is included first
in `paris.json`, so its entries win their OSM ways. Superseded generic entries were removed from civic.json, palaces.json,
museums.json, bugs.json and extras.json.

**Not committed.** tsc shows no errors, only unused-variable warnings. Every audit builder passes `vitest --dir tests landmarks`.
The 11 failures left in that suite are in builders this run did not touch.

## Built
"Seen" means at least one in-city lowres shot looked right.

| item | builder file | seen? | open issues |
|---|---|---|---|
| Pagode de Vincennes (rebuilt in place) | vincennes/pagode.ts | yes | verandas beside the bow |
| Champs-Élysées pavilions: Gabriel, Ledoyen, Laurent, Lenôtre, Théâtre de la Concorde | champs-pavilions.ts | Gabriel only | window rhythm guessed |
| Rond-Point fountains ×6 | champs-fountains.ts | yes | jets thickened after the shot |
| Carré Marigny stamp market | champs-fountains.ts | no | **position guessed**; a permanent market there is debatable |
| Tour Horizons, Méridien Étoile | towers.ts | yes | skins not checked against photos |
| Grande Galerie de l'Évolution | evolution.ts | yes | back and sides repeat the front |
| Gobelins front (Galerie des Gobelins) | gobelins.ts | yes | workshops are only a `restyle` |
| Hôtel de Soubise main block | soubise.ts, hotel-kit.ts | aerial | plain street fronts |
| Hôtel de Matignon | matignon.ts | yes | **wings read as a flat slab**: needs a roof per wing (ringMass) |
| Halle Secrétan, Marché Saint-Quentin, Marché Saint-Martin | iron-halls.ts | 2 of 3 | colours guessed |
| Canal Saint-Martin: 6 footbridges, 4 road and swing bridge styles, quays, lock gates, bed tweaks | canal-saint-martin*.ts, bridge-structures.ts, regions.json | yes | **water about 3 m below the quays: needs a rebake**; no Pont de Crimée or lock houses |
| Métro viaducts (generic, all lines) | src/render/bridges.ts, city.ts | partly | columns and stations not yet seen; line 2 trusses; Pont de Bercy arcade |
| Saint-Philippe-du-Roule | saint-philippe-du-roule.ts | yes (verified) | |
| Notre-Dame-des-Victoires, Saint-Eugène, Bonne-Nouvelle, Saint-Pierre-de-Chaillot | own files | yes (verified) | Chaillot's tower cap change not re-shot |
| Saint-Nicolas-du-Chardonnet, Saint-Médard, Saint-Pierre-du-Gros-Caillou | churches-c.ts | 2 of 3 | Gros-Caillou portico not seen |
| Sainte-Jeanne-d'Arc, Notre-Dame d'Auteuil, Sainte-Odile, Notre-Dame-de-Compassion | churches-d.ts | aerials | Jeanne-d'Arc front least checked |
| Saint-Pierre de Montrouge, Sainte-Marguerite, Sainte-Anne, Saint-Germain-de-Charonne | churches-e.ts | Sainte-Anne | Sainte-Anne's stone too yellow (A_STONE) |
| Notre-Dame de Boulogne, Hôtel de ville de Boulogne, Immeuble Molitor | boulogne.ts | aerials | fronts not seen |
| Cité-refuge, Mairie du 15e | refuge.ts, mairie-15e.ts | rear aerials | fronts not seen |
| Square du Vert-Galant | landscape.ts | yes | |
| BnF esplanade deck and sunken garden | landscape.ts | **broken** | a flat surface at deck level hides the garden (terrain or a generic block over the hole) |
| Place Dauphine pavilions (vosges restyle) | audit.json | no | |
| Clos Montmartre, Musée de Montmartre, Bateau-Lavoir | montmartre-sites.ts | aerials | its Wallace fountain may duplicate a baked one |

## Skipped
- **Adidas Arena:** outside the detail box (north of z 4175).
- **Already modelled, so false gaps:** Hittorff's four garden fountains, the Théâtre Marigny, the Kagyu-Dzong, Au Lapin Agile.

## Not reached (BUILD-QUEUE.md items 13–16)
- Hôtel Lambert and Hôtel de Lauzun.
- The cafés and theatres: Café de la Paix, Flore, Deux Magots, Lido, Bouffes du Nord, Édouard VII.
- Re-shooting the thin builders: Brongniart, Saint-Lazare, Accor Arena.
- Notre-Dame de Bercy, Saint-Esprit, the Païva, the Bernardins.

## Lessons for the next run
- **The shot lock is the bottleneck.** Each shot waited 30–60 minutes behind about 15–20 others, shared with other sessions. Plan on 2–3 shots per building, using the HEIGHT/PITCH aerial form at about 60 m. Close shots landed inside porticos.
- **Whole-project tsc runs from five agents at once filled swap** (21.4 of 22.5 GB). Use esbuild per edit and tsc once at the end.
- **The landmark test calls builders with a bare fit** (no toLocal or groundAt). Builders anchored to the world need a fallback.

## Second run (5 buildings, evening of 2026-12-07)
| Building | Builder | Shot | Still wrong |
|---|---|---|---|
| Église du Saint-Esprit (12e) | saint-esprit.ts `saintEspritDaumesnil` | aerials | pale roofs darkened after the shots; windows guessed |
| Grand Hôtel + Café de la Paix (9e) | grand-hotel.ts `grandHotel` | street view by the Opéra | bay width, dormers, café reach guessed |
| Hôtel de la Païva (8e) | hotels-2.ts `hotelPaiva` | aerial | roof deck added after the shots |
| Hôtel Lambert (4e) | hotels-2.ts `hotelLambert` | from the river | street wing should be 11–13 m; roofs pale |
| Collège des Bernardins (5e) | bernardins.ts `collegeDesBernardins` | street view on rue de Poissy | windows read round-headed; window, dormer counts and the north block guessed |

**Claims tool incident:** one agent ran `tools/paris-claims.ts` without `--dry`, which rewrote every Paris manifest. The coordinator put back the format-only files byte for byte and reverted the claim additions. Suggested claims to review: Place des Fêtes towers in batch10 (way/289089996, 300570069, 291753320, 291753325, 295159797, 325764355, 325764356); Fraternité in defense2 (way/58255260); Résidence Bellini in defense3 (way/1392213936); Perspective Karavan in monuments (way/68254444); Place Vendôme in paris.json (way/1196823188–90).

Checks: esbuild clean, tsc has no TS2 errors (one fixed in hotels-2.ts), every new builder passes the landmark test (the same 11 older failures remain), every new building has exactly one claim.
