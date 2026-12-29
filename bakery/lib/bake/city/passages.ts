/**
 * Marks the streets that run under a building without saying so. Changes the streets.
 *
 * Takes: kept, buildings.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * And the streets that run under a building without saying so: OSM draws a porte cochère or an arcade
   * through a block and often leaves off tunnel=building_passage (Passage Saint-Paul). A way at grade with 6 m
   * or more of its length inside a ground-standing building is a passage too — drawn as an arch, not as a
   * street through a wall.
   */
  {
    const CELL = 50
    const grid = new Map<string, { ring: { x: number; z: number }[]; x0: number; x1: number; z0: number; z1: number }[]>()
    for (const b of s.buildings) {
      if ((b.minHeight ?? 0) > 2) continue
      const ring = unpackPoints(b.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      const item = { ring, x0, x1, z0, z1 }
      for (let gx = Math.floor(x0 / CELL); gx <= Math.floor(x1 / CELL); gx++) {
        for (let gz = Math.floor(z0 / CELL); gz <= Math.floor(z1 / CELL); gz++) {
          const k = `${gx},${gz}`
          ;(grid.get(k) ?? grid.set(k, []).get(k)!).push(item)
        }
      }
    }
    let found = 0
    for (const e of s.kept) {
      if (e.passage || e.tunnel || e.bridge || (e.layer ?? 0) !== 0) continue
      const pts = unpackPoints(e.points)
      let run = 0
      let worst = 0
      for (let i = 1; i < pts.length; i++) {
        const a = pts[i - 1], b = pts[i]
        const len = Math.hypot(b.x - a.x, b.z - a.z)
        for (let t = 0; t < len; t += 1) {
          const x = a.x + ((b.x - a.x) * t) / len
          const z = a.z + ((b.z - a.z) * t) / len
          const hit = (grid.get(`${Math.floor(x / CELL)},${Math.floor(z / CELL)}`) ?? [])
            .some((q) => x >= q.x0 && x <= q.x1 && z >= q.z0 && z <= q.z1 && pointInRing(q.ring, x, z))
          run = hit ? run + 1 : 0
          worst = Math.max(worst, run)
        }
      }
      if (worst >= 6) { e.passage = true; found++ }
    }
    console.log(`  ${found} untagged passages under buildings found`)
  }
}
