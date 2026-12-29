/**
 * Puts the grids together to the ground as the game will see it. Funicular rails take their heights from it.
 *
 * Takes: rails, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, ground, fineGround, terrain, terrainFine, zones, blockTiles, fineTiles,
 *   quayDetail.
 * Leaves: shipped, groundFine.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { TILE } from '../../../../src/city/tiles.ts'
import { GroundModel } from '../../../../src/map/ground.ts'
import { straightDeck } from '../../../../tools/rail-levels.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  s.shipped = new GroundModel({
    coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
    fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
    fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
  })
  for (const [k, b] of s.shipped.blocks) {
    if (s.shipped.fineTiles.has(k)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
  }
  console.log(`  terrain model: ${s.zones.length} zone(s); ${s.fineTiles.size} of ${s.blockTiles.length} tiles ship fine ground `
    + `(${FINE_STEP} m), the rest coarse (${STEP} m)`)
  s.groundFine = (x: number, z: number): number => s.shipped.heightAt(x, z)
  // a funicular climbs the ground it is laid on: its heights from the same grid the streets take theirs from
  // (a straight incline, from station to station: 108 m of the same grade, where the butte's own ground has a stair of retaining walls in it, 7 m up and down: rail-audit.ts, 2026-10-31)
  for (const r of s.rails) if (r.funicular) { if (spec.region === 'paris') straightDeck(r, s.groundFine); else r.heights = unpackPoints(r.points).map((q) => Math.round(s.groundFine(q.x, q.z) * 100) / 100) }
}
