/**
 * Takes the railways to their level by the ground's own shape: which run in a cutting, which are on top at a crossing, decks
 * straight from bank to bank, streets made bridges over cuttings. Needs rails-any-level.
 *
 * Takes: proj, streetRegion, kept, buildings, rails, sunkRails, buriedRails, tx0, tz0, cols, rows, fx0, fz0, fcols, frows,
 *   ground, fineGround, terrain, terrainFine, blockTiles, fineTiles, quayDetail, shipped, groundFine, decks.
 */
import { TILE } from '../../city-model/tiles/tiles.ts'
import { GroundModel } from '../../city-model/ground/ground.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'
import { bedPosts, roofedBy } from '../rail-beds.ts'
import { levelRailsByGround, stationShells } from '../rail-levels.ts'

export function pass(s: State, _given: Given): void {
  /*
   * Elevated railways (the Loop's L) by a direct rule rather than the street chains: an L structure runs at
   * a steady 6–7 m, and chained through a whole loop of track the street rule took the worst crossing
   * anywhere and put the entire L 24 m up. The ground under it is taken as the highest within 40 m along the
   * track, so the deck does not dip into the river bed where it crosses the river, then smoothed.
   */
  /*
   * the river city: lib/bake/rail-levels.ts `levelRailsByGround`, the whole stage: which sunk ways the ground has, which is on top at a crossing, decks straight from bank to bank or lifted as a viaduct,
   * and a viaduct's true ends down to the ground, all on the 4 m ground its tiles ship. tools/rail-audit.ts dry-runs the same code.
   */
  let railDecks = 0
  let nextRail = 900_000_000_000
  const got = levelRailsByGround(s.rails, s.sunkRails, s.buriedRails, s.kept, s.groundFine, (beds) => {
    const posts = bedPosts(beds, s.fx0, s.fz0, FINE_STEP)
    let moved = 0
    for (const [k, y] of posts) {
      const [c, r] = k.split(',').map(Number)
      if (c < 0 || r < 0 || c >= s.fcols || r >= s.frows) continue
      s.fineGround[r * s.fcols + c] = y
      moved++
    }
    s.shipped = new GroundModel({
      coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
      fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
      fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
    })
    for (const [k2, b] of s.shipped.blocks) {
      if (s.shipped.fineTiles.has(k2)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
    }
    return moved
  }, () => nextRail++,
  // (the lidar under a station hall's roof is the streets round it, not the tracks' floor: Saint-Lazare's throat rode 7 m up for 1.4 km)
  roofedBy(s.buildings))
  s.rails.length = 0
  s.rails.push(...got.rails)
  for (const r of got.roofed) s.buriedRails.push({ points: r.points })
  railDecks = got.viaducts
  const shells = stationShells(s.buildings, s.rails, (s.streetRegion.viaductStations ?? []).map((q) => s.proj.toLocal(q)))
  if (shells.size) {
    const stay = s.buildings.filter((b) => !shells.has(b.id) && !(b.partOf !== undefined && shells.has(b.partOf)))
    console.log(`  ${s.buildings.length - stay.length} station shells over the viaducts left to the viaducts' own canopies`)
    s.buildings.length = 0
    for (const b of stay) s.buildings.push(b)
  }
  console.log(`  rail crossings: ${got.lying} of ${s.sunkRails.length} sunk railways in a cutting or beside tracks in the open, ${got.holes} decks over holes in the ground, ${got.posts} ground posts laid to a track's level, ${got.spans} untagged bridges over streets, ${got.over} streets made bridges over cuttings, ${got.straight} decks on their track's level, ${got.flat} crossings with no bank to stand on`)
  console.log(`  streets dipping over a railway run straight: ${got.dips}; ${got.eased} viaducts eased down at their true ends`)
  console.log(`  bridges: ${s.decks.bridges} deck edges, ${s.decks.ramps} ramps; ${railDecks} elevated rail ways`)
}
