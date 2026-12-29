/**
 * Loads the zones and decides which tiles ship the fine ground.
 *
 * Takes: proj, rails, sunkRails, fx0, fz0, fcols, frows, shelfPosts.
 * Leaves: zones, blockTiles, fineTiles.
 */
import { TILE } from '../../../../src/city/tiles.ts'
import { zoneTouchesRect } from '../../../../src/map/zones.ts'
import { railFineTiles } from '../../../../tools/rail-levels.ts'
import { loadZones } from '../hand-files.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  /**
   * The ground the way the GAME will see it: the fine grid where it reaches, the coarse one beyond.
   *
   * This must be the same rule as `Terrain.rawHeightAt` (city/terrain.ts), or the street the rider follows
   * and the ground it is drawn on would come from different surfaces — which is the one thing BUGS.md #38
   * was written to prevent ("two samplings of one noisy source disagree by exactly the amount of noise").
   *
   * Note what does NOT use it: `groundAt` below, which the bridges read. A bridge's clearance is tuned
   * against the water level (#31, #37), it spans water where the fine and coarse grids are both the
   * flattened sea bed and agree by construction, and it is not worth disturbing for no gain.
   */
  /*
   * ---- THE TERRAIN MODEL (docs/MAP-FORMAT.md §5.7, owner 2026-09-28).
   *
   * Fine ground only where a ZONE asks for it — the big parks, the coast — and the coarse grid everywhere else,
   * so the streets and the buildings stand on smooth ground rather than on every kerb and mound the 4 m
   * samples carry. The fine grid above is still sampled over the whole detail box, because the coarse grid is
   * averaged down from it; what changes is only which of the two each tile SHIPS.
   *
   * Everything baked from here on — the streets' levels below, and every height map format v3 writes — reads
   * `shipped`, which is the renderer's own sampler over exactly the blocks the tiles carry. Zones decide the
   * model; nothing that samples it knows zones exist.
   */
  s.zones = loadZones(spec, (lat, lon) => s.proj.toLocal({ lat, lon }))
  s.blockTiles = []
  s.fineTiles = new Set<string>()
  {
    // the tiles fully inside the fine grid, as `splitPackage` has always cut them
    const ta = Math.ceil(s.fx0 / TILE)
    const tb = Math.ceil(s.fz0 / TILE)
    const tc = Math.floor((s.fx0 + (s.fcols - 1) * FINE_STEP) / TILE) - 1
    const td = Math.floor((s.fz0 + (s.frows - 1) * FINE_STEP) / TILE) - 1
    const fineZones = s.zones.filter((zn) => zn.props.terrain === 'fine')
    for (let tx = ta; tx <= tc; tx++) for (let tz = tb; tz <= td; tz++) {
      s.blockTiles.push([tx, tz])
      const r = [tx * TILE, tz * TILE, (tx + 1) * TILE, (tz + 1) * TILE] as const
      if (fineZones.some((zn) => zoneTouchesRect(zn, ...r))) s.fineTiles.add(`${tx},${tz}`)
    }
  }
  /*
   * A RAILWAY'S TILES SHIP THE 4 M GROUND (Paris; 2026-10-31, the audit of every line; owner: "all train tracks from OSM are in bad shape vertically"). The lidar along a
   * track is the smoothest thing in the survey (the Saint-Germain line out of Saint-Lazare: 4.5, 4.3, 3.9, 4.3, 4.7 m over 1.3 km), and its trench is there too, from a 40 m floor to a
   * wall of 10-15 m in 8 m. Read at 20 m posts the wall's foot and top came through as noise: the track rode 1-2 m up and down its own floor (drawn − lidar: 18% of all track over 1 m,
   * 7% over 2 m), the yard's ground chords stood over the sleepers in patches, and the trench was a slope. It was already the rule for a street's cut ("so the cutting keeps its sides").
   * The tiles: 575 of 5,074.
   */
  if (spec.region === 'paris') {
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
}
