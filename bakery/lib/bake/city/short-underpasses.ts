/**
 * Opens the short road tunnels that no bore took: a street in its cut. After the passes that lay lids over tunnels and sink their
 * mouths, which look for these ways as tunnels; before `false-links`, which reads the heights given here.
 *
 * Takes: kept.
 */
import { unpackPoints } from '../../../../src/city/package.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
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
}
