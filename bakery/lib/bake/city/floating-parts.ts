/**
 * Gives parts that hang in the air to the building they hang inside, and puts down raised buildings with nothing under them.
 *
 * Takes: buildings, raisedOutlines.
 */
import { type PackedBuilding, unpackPoints } from '../../../../src/city/package.ts'
import { pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * A SLAB IN THE AIR inside an outline that has parts is one of them, whatever OSM's relation says: four of the Panthéon's parapets
   * (1459134825…) are in no relation, so when its model took the outline away they stayed, hanging over the roof (owner, 2026-10-30:
   * "some random floating stuff near the roof").
   */
  {
    // (the outline itself is gone by now: what stands for it is its parts on the ground, within a metre or two of the slab)
    const CELL = 50
    const grounded = new Map<string, PackedBuilding[]>()
    for (const b of s.buildings) {
      if (b.partOf === undefined || (b.minHeight ?? 0) > 2) continue
      const keys = new Set<string>()
      for (let i = 0; i < b.ring.length; i += 2) keys.add(`${Math.floor(b.ring[i] / CELL)},${Math.floor(b.ring[i + 1] / CELL)}`)
      for (const k of keys) (grounded.get(k) ?? grounded.set(k, []).get(k)!).push(b)
    }
    let adopted = 0
    for (const b of s.buildings) {
      if (b.partOf !== undefined || (b.minHeight ?? 0) <= 2) continue
      let cx = 0, cz = 0
      for (let i = 0; i < b.ring.length; i += 2) { cx += b.ring[i]; cz += b.ring[i + 1] }
      cx /= b.ring.length / 2; cz /= b.ring.length / 2
      const inside = (r: number[], x: number, z: number): boolean => {
        let o = false
        for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) {
          if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
        }
        return o
      }
      const near = new Set<PackedBuilding>()
      const gx = Math.floor(cx / CELL), gz = Math.floor(cz / CELL)
      for (let dx = -2; dx <= 2; dx++) for (let dz = -2; dz <= 2; dz++) for (const o of grounded.get(`${gx + dx},${gz + dz}`) ?? []) near.add(o)
      // a slab is thin and may ring a court: inside a part at its middle, or at any of its own corners
      const host = [...near].find((o) => inside(o.ring, cx, cz) || (() => { for (let i = 0; i < b.ring.length; i += 2) if (inside(o.ring, b.ring[i], b.ring[i + 1])) return true; return false })())
      if (host) { b.partOf = host.partOf; adopted++ }
    }
    if (adopted) console.log(`  ${adopted} floating slabs adopted by the outline they hang inside`)
  }
  /*
   * A BUILDING IN THE AIR with nothing under it (BUGS.md #279, 2026-10-16): OSM raises a whole building by
   * `building:min_level` where its shop floor is a separate way — or is not mapped at all, and then the apartments over
   * Mission & 18th hung 4 m over the sidewalk. A raised OUTLINE (not a part: a part is raised on purpose, over its own
   * podium) with no building under its centre that reaches its base comes down to the ground.
   */
  {
    const rings = s.buildings.map((b) => {
      const r = unpackPoints(b.ring)
      let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
      for (const q of r) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
      return { b, r, x0, x1, z0, z1 }
    })
    let grounded = 0
    for (const R of rings) {
      const mh = R.b.minHeight ?? 0
      if (mh < 2 || !s.raisedOutlines.has(R.b.id)) continue
      let cx = 0, cz = 0
      for (const q of R.r) { cx += q.x; cz += q.z }
      cx /= R.r.length; cz /= R.r.length
      const held = rings.some((o) => o.b.id !== R.b.id && cx >= o.x0 && cx <= o.x1 && cz >= o.z0 && cz <= o.z1
        && (o.b.minHeight ?? 0) < mh && o.b.height !== undefined && o.b.height >= mh - 1.5 && pointInRing(o.r, cx, cz))
      if (!held) { delete R.b.minHeight; grounded++ }
    }
    if (grounded) console.log(`  raised buildings with nothing under them, grounded: ${grounded}`)
  }
}
