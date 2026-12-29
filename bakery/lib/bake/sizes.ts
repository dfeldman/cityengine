/** Sizes that more than one pass uses. */

/*
 * TWO grids, from TWO zooms, and the pairing is the whole of BUGS.md #206.
 *
 * **The coarse grid**, zoom 12 at `STEP` 20 m, over the whole footprint — out past the box to the
 * skyline objects twenty kilometres away. It goes in the index. It is what answers for everywhere the
 * rider is not, and it is what `distantGround` and `groundOccluder` walk cell by cell at load; making it
 * finer would multiply their quad counts by 25 and undo the load-time fix of #179.
 *
 * **The fine grid**, zoom 15 at `FINE_STEP` 4 m, over the rideable box and a ring's margin — cut up into
 * the tiles, so the client only ever holds the ~225 of them round the rider (#206c: 19 KB a tile, 4.3 MB
 * resident, against 511 MB if this went in the index, which no browser would parse).
 *
 * Both numbers or neither (#206). `terrarium.ts`'s header used to claim zoom 12 is native and more zoom
 * "only interpolates" — true for SRTM, WRONG over the United States, where the model is USGS 3DEP at 1/3
 * arc-second, lidar-derived. Measured on a transect across Golden Gate Park, roughness triples from zoom
 * 12 to 15 while total relief is unchanged, which is the signature of real detail arriving.
 *
 * And zoom 15 is the FLOOR: zoom 16 is a 404 on this pyramid, so 3.78 m per pixel here is the finest the
 * source has and a grid finer than 4 m would store interpolation, not data (#206e). 3DEP's 1 m lidar over
 * San Francisco exists but is not in these tiles; `TileTerrain.step` is per tile so it can be taken where
 * it exists later without re-architecting (#206f).
 */
export const COARSE_ZOOM = 12
export const FINE_ZOOM = 15
export const STEP = 20
export const FINE_STEP = 4
/** the old bake's notes on single passes */
export const DEBUG = false

/** how far round a road bridge's end its junction reaches, and the most a point of it is brought up (bake: bridgeheads) */
export const JUNCTION_R = 45

/** a plate needs this many road points in JUNCTION_R; a motorway/trunk way or slip road neither founds a plate nor counts in its level
 *  (Pont Amont's trunk_link end founded its own plate on Quai de Bercy, beside Pont National's, and lifted the quay to 8.2) */
export const PLATE_MIN_ROADS = 8, PLATE_FREEWAY = /^(motorway|trunk)(_link)?$/

/** (the lower-quay roads by name — Port, Voie, Berges: never of a plate, always cleared under a road deck; DECK_LOW_NAME env) */
export const DECK_LOW_NAME = new RegExp('^(Port|Voie|Berges?) ')
