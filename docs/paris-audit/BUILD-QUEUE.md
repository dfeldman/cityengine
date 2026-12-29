# Build queue (2026-12-07, coordinator). Run five at a time, in this order. Brief: BUILD-BRIEF.md

## Wave 1 (launched)
- [x] Pagode de Vincennes: rebuild the existing builder in place (opus)
- [ ] Champs-Élysées pavilions: Ledoyen, Gabriel, Élysée, Cardin, Marigny (opus)
- [x] Champs-Élysées fountains (Carré Marigny stamp market position guessed): Rond-Point, Hittorff fountains, Carré Marigny (sonnet)
- [x] Tour Horizons (Boulogne) and Hôtel Méridien Étoile (sonnet)
- [x] Saint-Philippe-du-Roule: done, but built WITHOUT photos; revisit (Notre-Dame-des-Victoires moved to Churches B)

## Next, in order
1. [x] Grande Galerie de l'Évolution (5e) and Manufacture des Gobelins (13e): large.
2. (running) Hôtel de Soubise main block (3e) and Hôtel de Matignon (7e).
3. (running) Adidas Arena (18e), Halle Secrétan (19e), Marché Saint-Quentin and Marché Saint-Martin (10e).
4. [x, NOT YET SHOT] Churches B: Notre-Dame-des-Victoires (2e), Saint-Eugène-Sainte-Cécile (9e), Notre-Dame-de-Bonne-Nouvelle (2e), Saint-Pierre-de-Chaillot (16e).
5. (running) Canal Saint-Martin and Ourcq: footbridges, swing bridges, locks, Pont levant de Crimée (opus).
6. Churches C: Saint-Nicolas-du-Chardonnet, Saint-Médard (5e), Saint-Pierre-du-Gros-Caillou (7e).
7. Métro elevated viaducts, lines 2 and 6: check the rail layer first (opus).
8. Churches D: Notre-Dame-d'Auteuil (16e), Sainte-Odile and Notre-Dame-de-Compassion (17e), Sainte-Jeanne-d'Arc (18e).
9. Churches E: Sainte-Marguerite (11e), Sainte-Anne de la Butte-aux-Cailles (13e), Saint-Pierre de Montrouge (14e), Saint-Germain-de-Charonne (20e).
10. Boulogne: Basilique Notre-Dame de Boulogne, the Tony Garnier Hôtel de ville, Immeuble Molitor.
11. Landscape: Square du Vert-Galant and Place Dauphine; the BnF esplanade and sunken garden.
12. Montmartre: Bateau-Lavoir, Clos Montmartre vineyard, Musée de Montmartre.
13. Cité-refuge de l'Armée du Salut (13e) and Mairie du 15e; Hôtel Lambert and Hôtel de Lauzun (4e).
14. Cafés and theatres: Café de la Paix / Grand Hôtel, Flore, Deux Magots, Lido, Bouffes du Nord, Édouard VII.
15. Thin builders, shot and judged: Brongniart, Saint-Lazare, Accor Arena, Hôtel de Ville.
16. Churches F: Notre-Dame de Bercy, Saint-Esprit (12e), Hôtel de la Païva (8e), Collège des Bernardins.
17. Saint-Philippe-du-Roule: check against photos (portico order, nave height).

Note: the machine hit 21/22 GB swap and load 37 at about 18:35, from parallel tsc runs and 18 queued shots. The brief now uses esbuild for syntax checks. Launch no new agents until the shot queue drains.

## Verification pass (priority, once the shot queue drains)
One agent shoots each new model with an aerial three-quarter view (HEIGHT/PITCH form, about 60 m out) and fixes what is plainly wrong:
- Churches B: Notre-Dame-des-Victoires (its n1 shot was inside the portico), Saint-Eugène, Bonne-Nouvelle, Saint-Pierre-de-Chaillot. None has been seen in a shot.
- Saint-Philippe-du-Roule: built without photos.
- Matignon and Soubise fronts.
- Méridien Étoile and Tour Horizons skins, against photos.
- Rond-Point jets after they were thickened; the Carré Marigny market position.
