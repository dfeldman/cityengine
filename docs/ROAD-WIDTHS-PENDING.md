# Pending: Paris main-road widths (code changed 2026-12-04, NOT YET BAKED)

**Status (2026-12-05): paris-centre, the live Paris city, is rebaked with it (bake 20261206T0044-0hw2) and uploaded.**
The previous build is in `~/cityengine-bake-backups/paris-centre-20261205` (+ `-work`). The ten minis listed below were
rebaked earlier; the other Paris minis still have the old widths. Delete this file once they are rebaked too.

## paris-centre check (2026-12-05)
Main-road edges at the 2.8 m floor: 1 333 → 18 and 2 295 → 17 in the two main classes. 10 320 edges got wider and 52
narrower (fit between buildings or shared with a parallel road, by at most 5.4 m). The largest jumps are 2.8 → 13.4 m.
Shots from above: Avenue Roger Salengro (D910, Chaville) has two lanes, a bus with room to pass, and pavements clear of
the façades; the Montrouge junction near Rue Gabriel Péri looks right. Riding A892-3GGZ (to-do 4) is not yet done.

## The problem
Owner, 2026-12-04, riding to Versailles (geocode `A892-3GGZ`, Avenue Roger Salengro / D910, Chaville): stuck behind
cars and cyclists on a road that is actually wide. The bake gave that road a 2.8 m carriageway, a single lane.

The cause was in `tools/bake.ts`. `lanes=2` was read as a 6.4 m *corridor*, and two 1.8 m pavements came off it, leaving
the 2.8 m floor. At that width traffic (`sim/traffic.ts` `laneOf`, `passLane`, `leaderFor`) has no room to pass. In
paris-centre's bake, **~3 400 primary, ~2 300 secondary and ~1 300 tertiary edges** sat at that 2.8 m floor.

## The change
`mainCarriageway` (`src/city/pavement.ts`), called from the edge emitter in `tools/bake.ts`, applies on
primary/secondary/tertiary (and their `_link`s) with `lanes` tagged and NO `width` tag, outside the North American
regions, when the pavements aren't mapped separately:
- `lanes × 3.2` is the carriageway: no pavements come off it. Pavements are then `pavementFor(carriageway)`.
- It adds `CYCLE_LANE_W` (1.5 m) per painted cycle lane (`cycleway*=lane`).
- It adds `PARKING_W` (2 m) per parking strip in the road, or half of that for `half_on_kerb`.
- It is capped by `MAIN_MAX` per class (the cap bounds only what the tags add) and floored at `MAIN_MIN`.
- A `width`-tagged way keeps the old rule. French mappers often give the whole street there, and kept as carriageways
  Versailles's Rue de l'Orangerie (width=14) and Rue Robert de Cotte (width=8) put their pavements half in the façades.

The D910 at A892-3GGZ goes from 2.8 m to about 12.4 m. Residential and lesser streets keep the old rule, because a
lane-tagged Marais street would otherwise push its pavements into the façades.

## Mini experiments (2026-12-05)
etoile-mini, sevres-mini and versailles-mini were rebaked with the rule (each bake took 15–70 s). The old bakes are
backed up in the session scratchpad, which is not durable.
- **Roads at the 2.8 m floor:** Sèvres primaries 47→0. Versailles primaries 148→17, secondaries 73→0, tertiaries 40→3.
  The ones left are one-lane one-ways tagged width 3.5–4.5 m, which is right.
- **Changed roads:** e.g. Sèvres Grande Rue and Pont de Sèvres 2.8→6.4 m; Étoile Avenue de Friedland 8→12.8 m and
  Grande Armée 14.4→19.2 m; Versailles Rue Hoche 2.8→6.4 m.
- **Overlap check** (a scratch script sampling carriageway and pavement edges against building footprints): no
  carriageway newly runs into a building. Only Sèvres Grande Rue (lanes=4) now has 14% of its pavement edge inside
  buildings.
- **Shots:** Sèvres Grande Rue and Versailles Rue Hoche look right: two lanes, parked cars, pavements clear of the façades.
- **rider-traffic-soak on sevres-mini, 8 seeds × 300 s, before vs after:** held 6 s vs 10 s, valve 14 vs 10, no hits.
  This is noise: the soak's rider doesn't reproduce the in-game hold, so it proves nothing either way.

## Hard-area checks (2026-12-05, second round)
New code: `fitMainRoads` in `tools/bake.ts` runs after `parisParkingLanes`. A widened road beside a parallel road on the
same level (a dual carriageway, a contre-allée) shares the gap between them in proportion to the two widths, less
`MAIN_PAIR_GAP`, and is never narrower than the old rule gave. It then fits between buildings. `tools/bridges.ts` no
longer adds a merged slip lane's 2.8 m onto a carriageway when that would run over its fellow carriageway; this fixed
the Pont de Sèvres.

Ten minis were rebaked, all OK: etoile, sevres, versailles, marais, concorde, alma, bir-hakeim, maillot, perif-sud,
grenelle and seine-centre (215 s). Every main road at the 2.8 m floor was lifted except true one-lane one-ways. The
scratch checker (session scratchpad `check.ts`) flagged these spots, to look at in shots before the full bake:
- **Pavement newly in buildings:** perif-sud Rue Gabriel Péri, 2.8→11.6 m, 64% / 35%. That's the parking pass on top of
  lanes=2, so `fitMainRoads`' building fit didn't catch it, probably because `medianGap` found no walls.
- **Off the bridge deck:** alma Place de l'Alma [bridge] 14.4→19.2; bir-hakeim Place de Varsovie [bridge];
  perif-sud Avenue de la Porte d'Orléans [bridge] 8→14.3. Idea: don't widen main roads on bridges past the deck.
- **Onto another road, 40–50%:** concorde Champs-Élysées and Place de la Concorde edges (squares and junction areas);
  marais and seine-centre Quai de l'Hôtel de Ville; grenelle Quai de Grenelle; seine-centre Quai de la Rapée;
  perif-sud Boulevard Brune and Avenue de la Porte de Châtillon.
- **Across a quay wall, 7–8%:** bir-hakeim Avenue de New York; seine-centre Quai de la Rapée.

## To do
1. Back up the current bakes first (memory: paris-centre band rebake, local and not on R2).
2. Rebake a mini first and look at it: wide roads now take more room, so check pavements against façades, bridges and
   quay roads, plus the multi-level pass.
3. Rebake paris-centre and the other Paris minis, then re-run `devmaps:prep`.
4. Ride A892-3GGZ toward Versailles and confirm the rider passes cars.
5. Tune `MAIN_MAX`, `CYCLE_LANE_W` and `PARKING_W` if roads look too wide.
