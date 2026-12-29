/**
 * Takes out the pieces of quay wall that a road crosses.
 *
 * Takes: kept, quayWalls.
 */
import { onSurface } from '../../../../src/city/package.ts'
import type { Given, State } from '../city/state.ts'

export function pass(s: State, _given: Given): void {
  // NO WALL ACROSS A ROAD (2026-11-15, owner at 48.862035, 2.293575: "the routes go through retaining walls several times"): a wall
  //  piece a drawn way crosses at more than WALL_CROSS_DEG is an opening — a ramp down to a port through the quay wall — and goes
  if (s.quayWalls?.length) {
    const WALL_CROSS_DEG = 25, C = 20, cell = new Map<string, number[][]>()
    for (const e of s.kept) {
      if (!e.heights || e.bridge || e.tunnel || !onSurface(e)) continue
      const p = e.points
      for (let i = 2; i < p.length; i += 2) {
        const sg = [p[i - 2], p[i - 1], p[i], p[i + 1]]
        for (let gx = Math.floor(Math.min(sg[0], sg[2]) / C); gx <= Math.floor(Math.max(sg[0], sg[2]) / C); gx++) for (let gz = Math.floor(Math.min(sg[1], sg[3]) / C); gz <= Math.floor(Math.max(sg[1], sg[3]) / C); gz++) { const k = `${gx},${gz}`; (cell.get(k) ?? cell.set(k, []).get(k)!).push(sg) }
      }
    }
    const sinMin = Math.sin(WALL_CROSS_DEG * Math.PI / 180), n0 = s.quayWalls.length
    s.quayWalls = s.quayWalls.filter((q) => {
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
    if (s.quayWalls.length < n0) console.log(`  quay walls: ${n0 - s.quayWalls.length} pieces a road crosses taken out (openings)`)
  }
}
