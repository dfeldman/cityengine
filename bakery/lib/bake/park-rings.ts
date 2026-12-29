/** Which parks count as open country. */

/*
 * How big a `park`/`wood` polygon has to be before the bake treats it as open country: four hectares, a
 * 200 m square. Deliberately far above the per-TILE threshold the renderer uses (10 000 m², `default.park.
 * minPieceM2`), and for a different reason — a tile holds a clipped fragment and asks "how much of me is
 * park", while the bake holds whole polygons and asks "is this thing a park at all". Golden Gate Park is
 * 4.1 km², the Presidio 6 km², and a residential square is a few hundred square metres, so nothing lives
 * anywhere near this line.
 */
export const PARK_RING_M2 = 40000
