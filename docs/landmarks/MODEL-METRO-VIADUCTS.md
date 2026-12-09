# Métro viaducts: Lines 2 and 6 (generic, render/bridges.ts `metroViaduct`)

madeBy: claude-opus-5-5 (2026-12-07)

## What was there
`railDeck` → `parisViaduct` drew every elevated rail in Paris the same way: a 4.6 m single-track iron trough with an
arched lower edge, a pair of thin columns every 20 m, a stone pier every 4th bent, and a glass barrel at the
`viaductStations`. OSM maps the métro's two tracks as **two ways about 3.4 m apart** (Line 6 w680571161/162, Line 2
w117884564, w860778571/3…). So each track drew its own trough, columns and canopy, side by side and out of step.

## What it is now (subway only; main-line bridges keep `parisViaduct` unchanged)
- **One deck ~8 m wide.** Each track draws the half on its outer side, out to the middle between itself and its twin.
  The twin is the nearest parallel subway viaduct in the tile, 2–6 m off. A lone track draws both sides.
- **Plate girder each side.** It is 1.05 m deep, with an iron lattice railing (handrail plus an X per 1.25 m panel)
  standing 1.15 m above the rail. This matches the Garibaldi photo.
- **Bents every 20 m.** Each bent has one fluted cast-iron Doric column under each girder: plinth, 16-sided shaft,
  flared capital and abacus. A cross girder joins each pair. The bents follow the twin with the lower OSM id, so the
  columns pair across the deck.
- **Masonry piers.** Every 6th bent, and the bents at each end of a station, get a dressed-stone pier with a plinth
  course and a cornice.
- **Stations.** The platform is outside each track. The side wall has an iron dado and glazing up to 3.4 m, with a
  shallow glass roof meeting over the middle.
- **Line keying is by z.** `METRO.line2Z = 1500` (Line 2 runs near z ≈ +2600). Line 6 has light grey girders and pale
  columns, as in the Vincent-Auriol photos. Line 2 is grey-green throughout, as at Barbès.
- **Tunables.** `METRO` and `METRO_LOOK` at the end of render/bridges.ts.

## Sources
Commons thumbs, 2022: Viaduc Métro Ligne 6 Bd Vincent-Auriol 1 and "Viaduc métro ligne 6 bd Vincent-Auriol.JPG"
(columns and soffit); Ligne 6 Bd Garibaldi 1 (lattice railings, two tracks); Ligne 2 Bd Chapelle 2022-01-29 1 and
"Boulevard Chapelle Paris 2" (crossing truss); Ligne-2-Barbès-Rochechouart (Doric columns, stone piers).
Track spacing measured from the local pbf.

## Guessed / not done
- **Pier placement.** The real masonry piers stand at street crossings and stations. Here they are every 6th bent.
- **Line 2 crossing spans.** The long curved-top Pratt trusses over the cross streets (Chapelle photo) are not drawn,
  because there is no crossing data on the rail. Every span is a plate girder.
- **Pont de Bercy.** It carries Line 6 on a stone arcade on top of the bridge. Bridge outlines suppress the bents, so
  over the bridge the deck rides without the arcade. It needs a `metroArcade` style in bridge-structures.ts.
- **Bir-Hakeim.** Its own colonnade and arch (bridge-structures `metroDeck`) still carry the deck on the bridge.
  The bd de Grenelle side uses this generic.
- **Station halls.** These are generic. Barbès's and La Chapelle's stone end pavilions are not modelled.
