/**
 * Hand-made corrections to the ride graph, per city, where OSM's ways are a tangle no rule untangles.
 * Positions are lat/lon so they survive a re-bake; the rider graph builder turns them into local metres.
 */
import type { Roundabout } from './ridegraph.ts'

export interface RoundaboutSpec extends Omit<Roundabout, 'x' | 'z'> { lat: number; lon: number }
/** a street ridden as one straight path between two points (ridegraph.ts `straightCorridor`) */
export interface CorridorSpec { street: string; from: { lat: number; lon: number }; to: { lat: number; lon: number }; lane?: number }
/**
 * A landmark drawn solid over OSM's interior passages: no footway or pedestrian way inside its box is ridden
 * (ridefile.ts `rideFor`). The box is the landmark entry's own — centre, `rotateDeg`, half its `size` — so the two
 * can be read against each other.
 */
export interface ClosedSpec { name: string; lat: number; lon: number; rotateDeg: number; hx: number; hz: number
  /** only these named walks are closed, every one that touches the box (the box's other walks stay; no end rule) */
  names?: string[] }
/**
 * Hand-laid ride walks in a landmark's own frame (the entry's centre and `rotateDeg`; x, z in metres as its builder
 * draws them): ridden, not drawn. Path ends at the same point are one junction; any other end joins the nearest way's
 * end within `snap` m (ridefile.ts `handWalks`).
 */
export interface WalkSpec { name: string; lat: number; lon: number; rotateDeg: number; paths: [number, number][][]; snap?: number }

/**
 * A box the ride keeps out of (a statue's pylon on a bridge's pavement): any way through it is bent round it, KEEP_OUT_CLEAR
 * m clear (ridefile.ts `keepOut`). Centre, `rotateDeg` (bearing of local +z) and half-sizes as a `ClosedSpec`'s.
 */
export interface KeepOutSpec { name: string; lat: number; lon: number; rotateDeg: number; hx: number; hz: number }

/** by city id, else by region: Paris's places are Paris's whichever box they are in */
export const RIDE_OVERRIDES: Record<string, { roundabouts: RoundaboutSpec[]; corridors?: CorridorSpec[]; closed?: ClosedSpec[]; walks?: WalkSpec[]; keepOut?: KeepOutSpec[] }> = {
  'san-francisco': {
    roundabouts: [],
    corridors: [
      // Market Street from 8th to Castro: two carriageways parting round boarding islands, crossed on the skew by two
      // grids, so it rode as 28 junctions in 2.6 km with an 81° turn at Dolores just to stay on Market (owner,
      // 2026-10-25: "it should be possible to easily ride straight down market street in a straight line in either
      // direction and easily turn onto any intersecting street with a simple, obvious decision")
      { street: 'Market Street', from: { lat: 37.7785, lon: -122.4150 }, to: { lat: 37.7626, lon: -122.4352 } },
      // …and on past Castro, where it bends, to Diamond, where its carriageways meet again (one corridor is one straight line)
      { street: 'Market Street', from: { lat: 37.7626, lon: -122.4352 }, to: { lat: 37.76189, lon: -122.43733 } },
    ],
  },
  paris: {
    roundabouts: [
      // the Place de la Bastille: a circle round the Colonne de Juillet on the ring road's own radius, and a
      // spoke to every street that leaves the place — cut beyond the outermost of its junctions (118 m: the
      // Boulevard Bourdon's last junction is 106 m out, and at 105 it was orphaned — BUGS.md #2)
      { name: 'Place de la Bastille', lat: 48.853166, lon: 2.369139, r: 55, R: 118 },
      // central Paris (PARIS_EXPAND §3; user reports BUGS.md #27, #33): places whose lanes, islands, tracks and
      // slip roads no rule untangles, drawn as what a rider understands (centres and ring radii fitted to OSM's
      // own roadway round each place)
      { name: 'Place Charles-de-Gaulle', lat: 48.873760, lon: 2.295004, r: 69, R: 115 },
      { name: 'Place du Trocadéro', lat: 48.863010, lon: 2.287150, r: 52, R: 90 },
      { name: 'Place de Varsovie', lat: 48.860491, lon: 2.290961, r: 24, R: 55 },
      { name: "Place de l'Alma", lat: 48.864463, lon: 2.301802, r: 30, R: 62 },
      { name: 'Carrefour du Pont de Sully', lat: 48.849354, lon: 2.356970, r: 16, R: 48 },
      // the Place Vendôme is pedestrian in the middle, and its way ran straight through the column (BUGS.md #20)
      { name: 'Place Vendôme', lat: 48.867492, lon: 2.329414, r: 9, R: 26 },
      // the Place des Pyramides: Frémiet's Jeanne d'Arc stands on her island in the middle, and the way ran through her
      // plinth (paris-statues.json, 5 m square); the ring stays short of the Rue de Rivoli (owner, 2026-12-08)
      { name: 'Place des Pyramides', lat: 48.863879, lon: 2.332187, r: 6, R: 18 },
    ],
    closed: [
      // the Hôtel des Invalides (public/landmarks/paris/palaces.json, palaces/invalides.ts): OSM's arcade walks round
      // the cour d'honneur and the Corridors de Valenciennes, Metz and Nîmes are inside its ranges, which the model
      // draws solid — the ride went through the walls and along the Dôme (owner, 2026-11-20)
      { name: 'Hôtel des Invalides', lat: 48.855967, lon: 2.312616, rotateDeg: 184, hx: 136.8, hz: 128.2 },
      // the Salle Richelieu (palaces/palais-royal.ts `salleRichelieu`, x −71.8…−28.4, z −44.6…5.1 in the Palais-Royal's
      // frame): OSM's Galerie du Théâtre Français runs 1.7 m inside its fronts, which the model draws solid to the line —
      // the ride went 20 m through the Comédie-Française (owner, 2026-12-08). The pavements outside it are kept.
      // the Grands Guichets du Louvre: OSM's footway from the Carrousel (way 205473) enters the Grande Galerie between two
      // arches and runs 8 m along inside its front to the Pavillon de La Trémoille's passage (202486); the model has no
      // corridor there, only piers (palaces: louvre-palace.ts `guichets`). The road through the arches is ridden instead.
      { name: 'Guichets du Carrousel', lat: 48.860465, lon: 2.333243, rotateDeg: 19.6, hx: 5.5, hz: 2.2 },
      { name: 'Salle Richelieu', lat: 48.863537, lon: 2.336113, rotateDeg: 19.5, hx: 21.7, hz: 24.85 },
      // the Palais-Royal's galleries: OSM's footways under the arcades of the Montpensier, Valois and Beaujolais wings and
      // round the garden's south end run inside the buildings (passages.ts vaults them), so the ride went 250 m through
      // houses with a turn inside the Galerie des Proues (owner, 2026-12-09). Only these named walks go: the garden's
      // allées and the streets round it stay, and are what the rider takes (in by the two north passages laid in
      // `walks`). The Galerie de Chartres, its péristyle and the Passage de Montpensier go too: they ran through the
      // palace model's west wall (tools/.louvre-ray.mjs); reopen them here if the model gets that passage cut.
      // Box: the garden, its wings and the Place Colette's end, turned to them.
      { name: 'Palais-Royal galleries', lat: 48.864920, lon: 2.337817, rotateDeg: 19.5, hx: 80, hz: 165,
        names: ['Galerie de Montpensier', 'Galerie de Valois', 'Galerie de Beaujolais', 'Galerie du Jardin', 'Galerie des Proues', "Galerie de la Cour d'Honneur",
          'Galerie de Chartres', 'Péristyle de Chartres', 'Passage de Montpensier'] },
      // the Cour Napoléon's walks between the basins: all four meet here, so a box round the crossing closes them (see `walks`)
      { name: 'Cour Napoléon diagonals', lat: 48.8608953, lon: 2.3363421, rotateDeg: 0, hx: 2, hz: 2 },
    ],
    keepOut: [
      // the Pont du Carrousel's pylons (paris-statues.json `carr-*`, 4.4 m square, turned 20.5°): the right bank's west
      // pavement swings round the corner to the quay and cut through L'Abondance's (owner, 2026-12-08)
      { name: "Pont du Carrousel: L'Abondance", lat: 48.8599294, lon: 2.3329848, rotateDeg: 20.5, hx: 2.2, hz: 2.2 },
    ],
    walks: [
      // …and the ride into its cour d'honneur, through the gate cut under the frontispiece (palaces/invalides.ts
      // GATE, x −3): from the forecourt's middle walk over the moat's bridge, then round the court inside its cannon
      { name: "Cour d'honneur", lat: 48.855967, lon: 2.312616, rotateDeg: 184, paths: [
        [[-3, -146], [-3, -128], [-3, -110], [-3, -103]],
        [[-3, -103], [23, -103], [23, -14], [-3, -14]],
        [[-3, -103], [-28, -103], [-28, -14], [-3, -14]],
      ] },
      // the Palais-Royal garden from the Rue de Beaujolais, straight through the north wing (the galleries are closed
      // above, and in bike mode these short passages were only ever reached along them): the Passage du Perron, and
      // the unnamed passage west of it (ways 205823–205825 as baked). Metres from the garden's middle, x east, z north.
      { name: 'Palais-Royal passages', lat: 48.864920, lon: 2.337817, rotateDeg: 0, snap: 2, paths: [
        [[56, 134], [55, 130], [49, 113], [47, 107]],
        [[4, 153], [3, 149], [-3, 132], [-5, 126]],
      ] },
      // the Cour Napoléon: the bike graph only went round the court's rim (owner, 2026-12-09: "no ride path into the
      // Cour Napoléon"). OSM's walks between the basins (ways 205563–205567 as baked) meet the rim only by steps down into
      // the Hall Napoléon, and run over the small pyramids' aprons and through the north one's glass, so they are closed
      // (`closed`, 'Cour Napoléon diagonals') and this walk is laid instead: from the Carrousel corner of the rim across
      // the open west of the court, past the pyramid's west face (6.6 m clear of its apron and of every basin), and back
      // to the rim's north-west corner. Metres from the pyramid (x east, z north); both ends sit on baked rim nodes.
      { name: 'Cour Napoléon', lat: 48.860976, lon: 2.335851, rotateDeg: 0, snap: 1.5, paths: [
        [[-83, -18], [-52, -8], [-32, -1], [-20, 33], [-27, 47], [-45, 78]],
      ] },
    ],
  },
}
