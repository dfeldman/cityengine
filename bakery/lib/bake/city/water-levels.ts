/**
 * Finds the level of each river, lake and basin. Rivers with a level of the region keep that. Changes the level of these areas.
 *
 * Takes: streetRegion, areas, tx0, tz0, cols, rows, ground, datumRaw, seaLevel.
 * Leaves: wetAreas, waterBodies, groundAt.
 */
import { unpackPoints, waterLevels } from '../../../../src/city/package.ts'
import { sampleGrid } from '../relief.ts'
import { area } from '../rings.ts'
import { STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * ---- bridges: their own heights, and ramps onto them (lib/bake/bridges.ts). Before anything reads the
   * heights — the ride graph's grade, the renderer's decks.
   */
  s.groundAt = (x: number, z: number): number => sampleGrid(s.ground, s.cols, s.rows, s.tx0, s.tz0, STEP, x, z)
  // the water's own surface, as the renderer draws it: one level per river, its lowest bank less the region's
  // drop (city/package.ts waterLevels). Taken at bank level, every bridge over the river — and the Pont
  // Morland over the Arsenal's mouth — was lifted the full clearance above its own quays (BUGS.md #31, #37)
  s.wetAreas = s.areas.filter((a) => a.kind === 'water')
  // (a river of real size, where the region knows its level: the channels and the basins that touch it take it from there. A RIVER: until Batch 4, 2026-10-31, every water over 8000 m² took the river's
  //  surface, so the Bois's lakes, Daumesnil, the Buttes-Chaumont and Montsouris all lay at −6 m in pits of pale bank, Lac Inférieur's a cream strip 40 m wide. They keep their own lowest bank)
  if (s.streetRegion.riverLevel !== undefined) {
    for (const a of s.wetAreas) if (a.river && Math.abs(area(unpackPoints(a.ring))) >= 8000) a.level = Math.round((s.streetRegion.riverLevel - s.datumRaw) * 100) / 100
  }
  const wetLevels = waterLevels(s.wetAreas, s.groundAt, s.streetRegion.riverDrop ?? 0, s.seaLevel)
  s.waterBodies = s.wetAreas.map((a, k) => ({ ring: unpackPoints(a.ring), level: wetLevels[k] }))
  /*
   * Where the SEA ends up, against where #58 put the sea bed (the "sea bed flattened" line above) and against
   * true mean sea level, which in this datum frame is −datumRaw. All three should agree within a metre or two.
   * If the sea comes out tens of metres low, a ring vertex on the BOX EDGE is sampling unflattened bathymetry
   * — the terrain grid extends past the box, and `inRing` on a vertex exactly on the edge is ambiguous — and
   * the union-find's minimum then sinks the whole bay. This line is how we find that out from a bake log
   * instead of from a render, which cannot tell "water too low" from "water missing" (BUGS.md #161).
   */
  {
    const seas = s.wetAreas.map((a, k) => [a, wetLevels[k]] as const).filter(([a]) => a.sea)
    if (seas.length > 0) {
      console.log(`  sea level: ${seas.map(([, lv]) => lv.toFixed(1)).join(', ')} m`
        + ` (true MSL in this frame is ${(-s.datumRaw).toFixed(1)} m)`)
    }
  }
}
