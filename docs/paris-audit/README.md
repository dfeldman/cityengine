# Paris coverage audit (2026-12-07)

Five Sonnet agents went through Paris arrondissement by arrondissement, plus the suburbs inside the box. They compared
every named OSM feature that has a wikipedia, wikidata or heritage tag (7,515 in the box) with our ~5,560
landmark entries, and listed further landmarks from their own knowledge. The audit is code and data only: no shots
were taken. `parisCivic`, `restyle:` entries, recipes and the portals count as **generic**, not custom
(owner, 2026-12-07).

Per-area tables: [arr-01-04-08](arr-01-04-08.md) · [arr-05-07-15](arr-05-07-15.md) ·
[arr-09-10-16-19](arr-09-10-16-19.md) · [arr-11-14-20](arr-11-14-20.md) · [suburbs](suburbs.md)

**Verification pass.** Each NEEDS-CUSTOM row (94 in all) was checked against the inventory and the source. These
agent claims were **wrong**, because the things already exist:
- Comédie-Française: inside `palais-royal.ts`.
- Tribunal de commerce: `tribunalCommerce`.
- Jardin des Plantes Grandes Serres: `grandesSerres`.
- Parc André-Citroën greenhouses: `citroenSerreNord` and `citroenSerreSud`.
- Hôtel Concorde-Lafayette: `hyattEtoile`.
- Danse de la Fontaine émergente: `danseFontaineEmergente`.

Treat the remaining per-area rows the same way: grep before you build.

## Coverage overall
Strong across central Paris:
- the Seine bridges (`PARIS_BRIDGES` has bespoke styles for Pont Neuf, Alexandre III, Pont des Arts and the Bercy bridges)
- Garnier, the grands magasins, the main stations, Sacré-Cœur
- the Villette folies, Buttes-Chaumont, Chaillot
- the covered passages Vivienne and Panoramas
- most fountains, through `paris-fountains.json`, `wall-fountains` and `fountains.ts`
- La Défense, which is close to complete (about 1,000 entries)

The gaps cluster into four kinds:

1. **Famous churches still on `parisCivic:eglise`.** This is the biggest systematic gap.
2. **Canal and viaduct infrastructure**, which has no bespoke structures at all.
3. **Landscape set-pieces**: gardens, squares and parks that have their buildings but not their design.
4. **Notable buildings with no entry**: modernist icons, market halls, theatres, cafés.

## Ranked gaps (verified)

### Tier 1: high visibility, on routes, or world-famous
| # | name | arr | state | why |
|---|---|---|---|---|
| 1 | Canal Saint-Martin and Canal de l'Ourcq structures: iron footbridges, swing bridges, locks, Bassin de la Villette, Pont levant de Crimée | 10/19 | NONE (no PARIS_BRIDGES style) | a whole famous landscape built from bespoke ironwork |
| 2 | Métro elevated viaducts: line 2 (Bd de la Chapelle, Stalingrad) and line 6 (Bd Vincent-Auriol, Bercy) | 10/18/19/13 | rail code not checked | long, unmissable iron viaducts on Doric columns; check what the rail layer draws |
| 3 | Champs-Élysées gardens: Rond-Point fountains, Carré Marigny, Pavillons Ledoyen, Gabriel and Élysée | 8 | NONE | on every rider's route |
| 4 | Hôtel de Soubise / Archives nationales main block | 3 | court shell only | a famous Marais palace |
| 5 | Square du Vert-Galant and Place Dauphine | 1 | NONE | the tip of the Cité; landscape |
| 6 | Le Corbusier set: Cité-refuge de l'Armée du Salut (`parisCivic:hopital`), Immeuble Molitor (Boulogne, NONE; not the Piscine), Maison Planeix, Maison de Verre (Chareau) | 13/7/Boulogne | generic or NONE | guidebook modernism |
| 7 | Manufacture des Gobelins | 13 | NONE | large historic works and rotunda |
| 8 | Montmartre: Bateau-Lavoir, Clos Montmartre vineyard, Musée de Montmartre | 18 | NONE | core sights on the hill |
| 9 | BnF esplanade and its sunken pine garden (`bnfTower` is a thin shared builder) | 13 | NONE / CHECK | the towers read as unfinished without the deck |
| 10 | Tour Horizons (Boulogne, 110 m cylinder by the Seine) | Boulogne | NONE | visible from Paris |

### Tier 2: big churches on the generic church kit
- 1e–8e: Saint-Philippe-du-Roule (8), Notre-Dame-des-Victoires and Notre-Dame-de-Bonne-Nouvelle (2).
- 5e and 7e: Saint-Nicolas-du-Chardonnet (5), Saint-Médard (5), Saint-Pierre-du-Gros-Caillou (7).
- 9e and 16e–18e: Saint-Eugène-Sainte-Cécile (9, cast iron), Saint-Pierre-de-Chaillot (16), Notre-Dame-d'Auteuil (16), Sainte-Odile (17), Chapelle Notre-Dame-de-Compassion (17), Basilique Sainte-Jeanne-d'Arc (18).
- 11e–20e: Sainte-Marguerite (11), Sainte-Anne de la Butte-aux-Cailles (13), Saint-Pierre de Montrouge (14), Saint-Germain-de-Charonne (20), Notre-Dame de Bercy (12), Saint-Esprit (12).
- Boulogne: Basilique Notre-Dame de Boulogne.

Recommendation: a richer church kit (tower, spire, portico and dome options) would lift most of these at once,
rather than 20 one-off builders.

### Tier 3: buildings with no entry or only a generic look
- **Civic and palaces:** Hôtel de Matignon (7, restyle only), Hôtel Lambert and Hôtel de Lauzun (4), Hôtel de la Païva (8), Hôtel de Lamoignon (3), Mairie du 15e (kit), Hôtel de ville de Boulogne (Tony Garnier).
- **Halls and markets:** Grande Galerie de l'Évolution (5, restyle only), Marché Saint-Quentin and Marché Saint-Martin (10), Halle Secrétan (19), Chais de Bercy / Cour Saint-Émilion (12), Marché aux Fleurs (4).
- **Theatres and nightlife:** Bouffes du Nord, Théâtre Édouard VII, Théâtre de Paris, Porte-Saint-Martin (kit), Le Lido.
- **Cafés and hotels:** Café de la Paix / Grand Hôtel (9), Café de Flore and Les Deux Magots (6), Hôtel Méridien Étoile (17).
- **Modern:** Adidas Arena (18), Entrepôt Macdonald and the Niemeyer PCF headquarters (19), Maison des Métallos (11), Piscine de la Butte-aux-Cailles (13).
- **Historic:** Collège des Bernardins (5), Institut Pasteur original building (15, restyle only), Gare de Denfert-Rochereau (14), Pavillon de l'Ermitage (20), Folie Saint-James (Neuilly), Séminaire Saint-Sulpice (Issy), Manufacture de Sèvres (civic kit).

### Tier 4: landscape and park features
- Parc Clichy-Batignolles Martin Luther King (17).
- Luxembourg garden extras: Pavillon Davioud, the orangery serre, the bandstand.
- Saint-Cloud park follies: Lanterne de Diogène, Pavillon de Valois.
- Hippodrome de Saint-Cloud (NONE) and the Vincennes grandstand (thin builder).
- Champ de Mars and Esplanade des Invalides lawns.
- Guimard métro entrances: about 15 tagged, none with an entry. Check whether a generic métro-entrance module covers them.

## Thin custom builders worth a look (CHECK)
These are flagged by line count only:
- Brongniart (80 lines), Hôtel de Ville (130 lines), Saint-Lazare (88 lines)
- Hôtel de Sully court (21 lines), Saint-Denys-du-Saint-Sacrement portico (23 lines)
- Saint-Louis-en-l'Île spire (58 lines)
- Pagode de Vincennes (34 lines), Les Frigos (37 lines), Accor Arena (73 lines)
- Eiffel Tower (161 lines)
- five boulevard theatres that share one marquee front

A shot of each (tinyres, then lowres) would settle which ones are actually weak.

## Not rendered
Several communes are outside the detail box: Ivry (which has custom towers that are not drawn), Gentilly,
Montrouge, Clichy (Maison du Peuple, Prouvé), Pantin and Montreuil.
