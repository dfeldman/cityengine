/**
 * Lays the bike ramps if the river's band did not, takes out the pieces of quay wall that a road crosses, and flattens the known
 * mistakes of the survey in the detail of the ground. Changes the package and the ground model.
 *
 * Takes: proj, tx0, tz0, cols, rows, fx0, fz0, fcols, frows, ground, fineGround, terrain, terrainFine, blockTiles, fineTiles,
 *   quayDetail, shipped, earlyRamps, pkg.
 */
import { layBikeRamps } from '../../../../src/city/bike-ramps.ts'
import { Projection } from '../../../../src/city/geo.ts'
import { onSurface } from '../../../../src/city/package.ts'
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
  // NO WALL ACROSS A ROAD (2026-11-15, owner at 48.862035, 2.293575: "the routes go through retaining walls several times"): a wall
  //  piece a drawn way crosses at more than WALL_CROSS_DEG is an opening — a ramp down to a port through the quay wall — and goes
  if (s.pkg.quayWalls?.length) {
    const WALL_CROSS_DEG = 25, C = 20, cell = new Map<string, number[][]>()
    for (const e of s.pkg.edges) {
      if (!e.heights || e.bridge || e.tunnel || !onSurface(e)) continue
      const p = e.points
      for (let i = 2; i < p.length; i += 2) {
        const sg = [p[i - 2], p[i - 1], p[i], p[i + 1]]
        for (let gx = Math.floor(Math.min(sg[0], sg[2]) / C); gx <= Math.floor(Math.max(sg[0], sg[2]) / C); gx++) for (let gz = Math.floor(Math.min(sg[1], sg[3]) / C); gz <= Math.floor(Math.max(sg[1], sg[3]) / C); gz++) { const k = `${gx},${gz}`; (cell.get(k) ?? cell.set(k, []).get(k)!).push(sg) }
      }
    }
    const sinMin = Math.sin(WALL_CROSS_DEG * Math.PI / 180), n0 = s.pkg.quayWalls.length
    s.pkg.quayWalls = s.pkg.quayWalls.filter((q) => {
      const rx = q.bx - q.ax, rz = q.bz - q.az, rl = Math.hypot(rx, rz) || 1
      const cands = new Set<number[]>()
      for (const [x, z] of [[q.ax, q.az], [q.bx, q.bz]]) for (const sg of cell.get(`${Math.floor(x / C)},${Math.floor(z / C)}`) ?? []) cands.add(sg)
      for (const sg of cands) {
        const sx = sg[2] - sg[0], sz = sg[3] - sg[1], sl = Math.hypot(sx, sz) || 1, den = rx * sz - rz * sx
        if (Math.abs(den) / (rl * sl) < sinMin) continue
        const t = ((sg[0] - q.ax) * sz - (sg[1] - q.az) * sx) / den, u = ((sg[0] - q.ax) * rz - (sg[1] - q.az) * rx) / den
        if (t >= 0 && t <= 1 && u >= 0 && u <= 1) return false
      }
      return true
    })
    if (s.pkg.quayWalls.length < n0) console.log(`  quay walls: ${n0 - s.pkg.quayWalls.length} pieces a road crosses taken out (openings)`)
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
