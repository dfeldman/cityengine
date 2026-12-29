/**
 * Marks the roads that get a trench wall beside a lid, and lowers plain buildings that stand up through a deck. Changes the streets
 * and the buildings.
 *
 * Takes: kept, buildings, groundAt, layerCaps, lidSlabsOut.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import { capUnderDecks } from '../../../../tools/defense-decks.ts'
import { lidRoadIds } from '../../../../tools/tunnels.ts'
import { landmarkClaims } from '../hand-files.ts'
import type { Given, State } from './state.ts'

/** how far along a lid road from its slab the trench is walled (m; render/city.ts TRENCH_*): the ramps are tunnels.ts LID_RAMP */
const LID_WALL_REACH = 70

export function pass(s: State, given: Given): void {
  const { spec } = given
  /*
   * TRENCH WALLS, by distance from the slab along the lid roads: a node inside a slab is 0, and a lid road is walled out to
   * LID_WALL_REACH m from it (render/city.ts). A ramp's chain walks on along the quay at its own grade, where the ground
   * rising beside it is a hillside, not a bank (the Quai de Bercy's, 60 m of 4 m walls along the park). Neither a height
   * rule (under the way's higher end: a side street meets the ramp halfway down) nor what the lid pass lowered (the ways
   * stood on the old tunnel's and embankment's profiles before it) told the two apart.
   */
  if (s.lidSlabsOut.length) {
    const inRing = (r: { x: number; z: number }[], x: number, z: number): boolean => {
      let o = false
      for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o
      return o
    }
    const roads = s.kept.filter((e) => lidRoadIds.has(e.id) && e.cut && e.heights)
    const lenOf = new Map(roads.map((e) => { const p = unpackPoints(e.points); let l = 0; for (let i = 1; i < p.length; i++) l += Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); return [e.id, l] as const }))
    const dist = new Map<number, number>()
    for (const e of roads) {
      const p = unpackPoints(e.points)
      for (const [n, q] of [[e.a, p[0]], [e.b, p[p.length - 1]]] as const) if (s.lidSlabsOut.some((s) => inRing(s.ring, q.x, q.z))) dist.set(n, 0)
    }
    for (let changed = true; changed;) {
      changed = false
      for (const e of roads) {
        const l = lenOf.get(e.id)!, da = dist.get(e.a) ?? Infinity, db = dist.get(e.b) ?? Infinity
        if (da + l < db) { dist.set(e.b, da + l); changed = true }
        if (db + l < da) { dist.set(e.a, db + l); changed = true }
      }
    }
    let walled = 0
    for (const e of roads) {
      const l = lenOf.get(e.id)!, da = dist.get(e.a) ?? Infinity, db = dist.get(e.b) ?? Infinity
      if (Math.min(da, db) >= LID_WALL_REACH) continue
      e.trench = true
      walled++
      if (Math.max(da, db) > LID_WALL_REACH) e.trenchTo = da <= db ? Math.min(l, LID_WALL_REACH - da) : -Math.min(l, LID_WALL_REACH - db)
    }
    console.log(`  lid tunnels: ${walled} trench ways walled, to ${LID_WALL_REACH} m from the slab`)
  }
  // generic buildings a raised deck runs through, capped under it, in the footBridgeLayers zones (tools/defense-decks.ts)
  if (spec.region === 'paris' && s.layerCaps.length) {
    const capped = capUnderDecks(s.buildings, s.kept, s.groundAt, landmarkClaims(spec.region ?? spec.id), (x, z) => s.layerCaps.some((c) => Math.hypot(x - c.x, z - c.z) < c.radius))
    if (capped.length) console.log(`  ${capped.length} generic buildings capped under a deck (${capped.slice(0, 8).join(', ')})`)
  }
}
