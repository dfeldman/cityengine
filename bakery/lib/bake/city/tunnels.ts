/**
 * Bores the street tunnels, and sinks short road tunnels as open underpasses.
 *
 * Takes: proj, bandAt, streetRegion, kept, fx0, fz0, fcols, frows, fineGround, zones, groundAt.
 * Leaves: lidSlabsOut.
 */
import { type PackedEdge, unpackPoints } from '../../../../src/city/package.ts'
import { inRing as inRingTT } from '../../../../src/city/terrain-tweaks.ts'
import { zonesAt } from '../../../../src/map/zones.ts'
import { boreTunnels } from '../../../../tools/tunnels.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'
import { deckZoneRings } from '../deck-zone-rings.ts'

export function pass(s: State, _given: Given): void {
  s.lidSlabsOut = []
  const { rings: dzRings } = deckZoneRings(s.streetRegion.deckZones ?? [], s.bandAt, (q) => s.proj.toLocal(q))
  // street tunnels under a hill: their own mouth-to-mouth profile, and `bore` — ridden and drawn (tools/tunnels.ts)
  const bores = boreTunnels(s.kept, s.groundAt,
    (name, why) => console.log(why.startsWith('the street') ? `  ${name}: ${why}` : `  tunnel not ridden: ${name} — ${why}`),
    // (the fine ground, where a trench into a mouth shows — tools/tunnels.ts TRENCH_RUN — and only the LIDAR's: the
    //  zoom-15 ground has blurred hollows by every underpass that are no trench, and lowered Geary's and Stockton's)
    (() => {
      const lidar = s.zones.filter((zn) => zn.props.lidar)
      return (x: number, z: number): number => zonesAt(lidar, x, z).length ? sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z) : NaN
    })(),
    // (and the fine ground everywhere, for the cover a bore keeps under it: the fill over it reads the fine grid too)
    (x, z) => sampleGridF(s.fineGround, s.fcols, s.frows, s.fx0, s.fz0, FINE_STEP, x, z),
    // (…but not where a later pass lays the ground over the fill — the river's band's multi-level pass, a deck zone: no hill shows
    //  there, and a dip only buried the Tunnel des Tuileries under the river's level)
    (x, z) => s.bandAt(x, z) || dzRings.some((r: number[]) => r.length > 0 && inRingTT(r, x, z)))
  if (bores.size > 0) console.log(`  ${bores.size} street-tunnel ways made rideable bores (their pavements included)`)
  /*
   * A SHORT UNDERPASS is a street, not a tunnel (owner, 2026-10-16, Geary under the Fillmore overpass: "hard to go
   * straight under, most paths go in the air to the overpass above"). OSM maps the 26 m of Geary's main lanes beneath
   * the Fillmore deck as tunnel=yes; no bore takes it (no hill), so it was neither drawn nor ridden, and the main
   * lanes dead-ended at both mouths. A road tunnel under 60 m that no bore took is ridden in the open at its cut's
   * level, its heights run straight between the streets that meet its two ends.
   */
  {
    const endsAt = new Map<number, number[]>()
    for (const e of s.kept) {
      if (e.tunnel || !e.heights?.length) continue
      ;(endsAt.get(e.a) ?? endsAt.set(e.a, []).get(e.a)!).push(e.heights[0])
      ;(endsAt.get(e.b) ?? endsAt.set(e.b, []).get(e.b)!).push(e.heights[e.heights.length - 1])
    }
    let n = 0
    for (const e of s.kept) {
      if (!e.tunnel || e.bore || e.foot || /^(footway|path|cycleway|pedestrian|steps|service)$/.test(e.kind ?? '')) continue
      const pts = unpackPoints(e.points)
      let L = 0
      for (let i = 1; i < pts.length; i++) L += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
      const ha = endsAt.get(e.a), hb = endsAt.get(e.b)
      if (L >= 60 || !ha?.length || !hb?.length) continue
      const y0 = Math.min(...ha), y1 = Math.min(...hb)
      let c = 0
      e.heights = pts.map((p, i) => { if (i) c += Math.hypot(p.x - pts[i - 1].x, p.z - pts[i - 1].z); return Math.round((y0 + (y1 - y0) * (L ? c / L : 0)) * 100) / 100 })
      delete e.tunnel
      if ((e.layer ?? 0) < 0) delete e.layer
      n++
    }
    if (n) console.log(`  short road underpasses ridden in the open: ${n}`)
  }
  /*
   * …and a ROAD that ends at a node only footways use, metres above or below it, is a false link between levels:
   * Geary's main lanes, in their cut, each ran a few metres on to a node of the Fillmore overpass's sidewalks
   * overhead, and the ride graph sent the rider up them into the air (owner, 2026-10-16). Dropped.
   */
  {
    const footY = new Map<number, number[]>(), roadAt = new Map<number, number>()
    const isFootKind = (e: PackedEdge): boolean => !!e.foot || /^(footway|path|cycleway|pedestrian|steps)$/.test(e.kind ?? '')
    for (const e of s.kept) {
      if (!e.heights?.length) continue
      for (const [nd, y] of [[e.a, e.heights[0]], [e.b, e.heights[e.heights.length - 1]]] as const) {
        // (the footway on a BRIDGE at that node: the crossings down to it from the street take the stub's own level)
        if (isFootKind(e) && e.bridge) (footY.get(nd) ?? footY.set(nd, []).get(nd)!).push(y)
        else if (isFootKind(e)) continue
        else roadAt.set(nd, (roadAt.get(nd) ?? 0) + 1)
      }
    }
    const drop = new Set<number>()
    for (const e of s.kept) {
      if (isFootKind(e) || !e.heights?.length) continue
      for (const [nd, y] of [[e.a, e.heights[0]], [e.b, e.heights[e.heights.length - 1]]] as const) {
        const f = footY.get(nd)
        if (f?.length && (roadAt.get(nd) ?? 0) === 1 && Math.min(...f.map((fy) => Math.abs(fy - y))) > 2) drop.add(e.id)
      }
    }
    if (drop.size) {
      for (let i = s.kept.length - 1; i >= 0; i--) if (drop.has(s.kept[i].id)) s.kept.splice(i, 1)
      console.log(`  roads ending on a footway at another level, dropped: ${drop.size}`)
    }
  }
}
