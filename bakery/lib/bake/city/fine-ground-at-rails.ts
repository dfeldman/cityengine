/**
 * Makes the tiles ship the fine ground where a railway or a lower quay runs through them.
 *
 * Takes: rails, sunkRails, shelfPosts, blockTiles, fineTiles.
 */
import { TILE } from '../../city-model/tiles/tiles.ts'
import type { Given, State } from './state.ts'
import { railFineTiles } from '../rail-levels.ts'

export function pass(s: State, _given: Given): void {
  /*
   * A RAILWAY'S TILES SHIP THE 4 M GROUND (the river city; 2026-10-31, the audit of every line; owner: "all train tracks from OSM are in bad shape vertically"). The lidar along a
   * track is the smoothest thing in the survey (the Saint-Germain line out of Saint-Lazare: 4.5, 4.3, 3.9, 4.3, 4.7 m over 1.3 km), and its trench is there too, from a 40 m floor to a
   * wall of 10-15 m in 8 m. Read at 20 m posts the wall's foot and top came through as noise: the track rode 1-2 m up and down its own floor (drawn − lidar: 18% of all track over 1 m,
   * 7% over 2 m), the yard's ground chords stood over the sleepers in patches, and the trench was a slope. It was already the rule for a street's cut ("so the cutting keeps its sides").
   * The tiles: 575 of 5,074.
   */
  const blocks = new Set(s.blockTiles.map(([tx, tz]) => `${tx},${tz}`))
  let n = 0
  for (const k of railFineTiles([...s.rails, ...s.sunkRails], TILE)) if (blocks.has(k) && !s.fineTiles.has(k)) { s.fineTiles.add(k); n++ }
  console.log(`  ${n} tiles ship fine ground for the railway through them`)
  let nq = 0
  for (let i = 0; i < s.shelfPosts.length; i += 2) {
    const k = `${Math.floor(s.shelfPosts[i] / TILE)},${Math.floor(s.shelfPosts[i + 1] / TILE)}`
    if (blocks.has(k) && !s.fineTiles.has(k)) { s.fineTiles.add(k); nq++ }
  }
  console.log(`  ${nq} tiles ship fine ground for the lower quays in them`)
}
