/**
 * Lays the bike ramps if the river's band did not, and flattens the known
 * mistakes of the survey in the detail of the ground. Changes the package and the ground model.
 *
 * Takes: proj, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, ground, fineGround, terrain, terrainFine, blockTiles, fineTiles,
 *   quayDetail, shipped, earlyRamps, pkg.
 */
import { layBikeRamps } from '../../../../src/city/bike-ramps.ts'
import { Projection } from '../../../../src/city/geo.ts'
import { TILE } from '../../../../src/city/tiles.ts'
import { GroundModel } from '../../../../src/map/ground.ts'
import { FINE_STEP, STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec, fixes } = given
  // places where the lidar took something with no big footprint for ground: within r metres it goes back to what is round it
  const surveyMistakes = fixes<{ lat: number; lon: number; r: number }[]>('survey-mistakes') ?? []
  if (!s.earlyRamps) {
    // the declared bike ramps beside bridgeheads' stairs (src/city/bike-ramps.ts; `--rides` lays them again without a bake)
    const pj = new Projection(s.pkg.origin), r = layBikeRamps(s.pkg.edges, spec.region ?? spec.id, (lat, lon) => pj.toLocal({ lat, lon }))
    for (const t of r.log) console.log(`  bike ramp: ${t}`)
  }
  /*
   * SURVEY MISTAKES, last (owner, 2026-11-18, a moored balloon): the fine grid was flattened there with the lidar's relief, but the
   * 1 m detail over it (the Garigliano deck zone's MNT, then the multi-level pass) read the balloon back in. Inside a mistake's ring the
   * detail answers the fine grid.
   */
  if (surveyMistakes.length) {
    // (the level: the median of the ground on a rim just outside the ring — the multi-level pass relaid the fine posts from the detail
    //  too, so the grid inside is no longer the flattened one)
    const ms = surveyMistakes.map((m) => {
      const c = s.proj.toLocal({ lat: m.lat, lon: m.lon }), rim: number[] = []
      for (let a = 0; a < 32; a++) rim.push(s.shipped.heightAt(c.x + Math.cos(a / 32 * Math.PI * 2) * (m.r + 3), c.z + Math.sin(a / 32 * Math.PI * 2) * (m.r + 3)))
      rim.sort((p, q) => p - q)
      return { ...c, r: m.r, y: rim[16] }
    })
    for (const m of ms) {
      for (let r = Math.max(0, Math.floor((m.z - m.r - s.fz0) / FINE_STEP)); r <= Math.min(s.frows - 1, Math.ceil((m.z + m.r - s.fz0) / FINE_STEP)); r++) {
        for (let c = Math.max(0, Math.floor((m.x - m.r - s.fx0) / FINE_STEP)); c <= Math.min(s.fcols - 1, Math.ceil((m.x + m.r - s.fx0) / FINE_STEP)); c++) {
          if (Math.hypot(s.fx0 + c * FINE_STEP - m.x, s.fz0 + r * FINE_STEP - m.z) < m.r) s.fineGround[r * s.fcols + c] = Math.round(m.y * 100) / 100
        }
      }
    }
    // (a city with no quay band has no detail to answer: the fine grid alone carries the level — the Étoile's mini, 2026-12-10)
    if (s.quayDetail) {
      const atM = s.quayDetail.at
      s.quayDetail.at = (x, z) => { const m = ms.find((q) => Math.hypot(x - q.x, z - q.z) < q.r); return m ? m.y : atM(x, z) }
    }
    s.shipped = new GroundModel({
      coarse: { x0: s.tx0, z0: s.tz0, step: STEP, cols: s.cols, rows: s.rows, h: s.ground },
      fine: { x0: s.fx0, z0: s.fz0, step: FINE_STEP, cols: s.fcols, rows: s.frows, h: s.fineGround },
      fineTiles: s.fineTiles, tiles: s.blockTiles, fineStep: FINE_STEP, tile: TILE, detail: s.quayDetail,
    })
    for (const [k2, b] of s.shipped.blocks) {
      if (s.shipped.fineTiles.has(k2)) { b.src = s.terrainFine.src; b.resM = s.terrainFine.resM } else { b.src = s.terrain.src; b.resM = s.terrain.resM }
    }
  }
}
