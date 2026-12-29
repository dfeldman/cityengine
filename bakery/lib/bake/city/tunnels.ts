/**
 * Bores the street tunnels, puts lids over short underpasses, sinks the roads at their mouths, opens short tunnels to the sky, and
 * drops roads that end on a footway at another level. Changes the streets, their list too.
 *
 * Takes: proj, river, bandAt, bandAny, streetRegion, kept, fx0, fz0, fcols, frows, fineGround, zones, groundFine, groundAt.
 * Leaves: lidSlabsOut.
 */
import { type PackedEdge, unpackPoints } from '../../../../src/city/package.ts'
import { inRing as inRingTT } from '../../../../src/city/terrain-tweaks.ts'
import { zonesAt } from '../../../../src/map/zones.ts'
import { btMatchEdge, btSegs, btSol, edgeIndex, fetchBdTopo, fillNoZ, segIndex } from '../../../../tools/bdtopo-zones.ts'
import { DZ_SINK_MARGIN } from '../../../../tools/deck-zones.ts'
import { LID_MAX, boreTunnels, lidTunnels, sinkRoadMouths } from '../../../../tools/tunnels.ts'
import { sampleGridF } from '../relief.ts'
import { FINE_STEP } from '../sizes.ts'
import type { Given, State } from './state.ts'

/** the band (BDTOPO_BAND=1): an untagged OSM road matched to BD TOPO sol −1 over this share of its vertices is an underpass (BAND_BT_UNDERPASS) */
const BAND_BT_UNDER_FRAC = 0.7

export async function pass(s: State, given: Given): Promise<void> {
  const { spec } = given
  s.lidSlabsOut = []
  const dzRings = (s.streetRegion.deckZones ?? []).map((z: { ring: [number, number][] }) => z.ring.flatMap(([lat, lon]) => { const q = s.proj.toLocal({ lat, lon }); return [q.x, q.z] }))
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
    // (…but not where a later pass lays the ground over the fill — the Seine band's multi-level pass, a deck zone: no hill shows
    //  there, and a dip only buried the Tunnel des Tuileries under the Seine's level)
    (x, z) => s.bandAt(x, z) || dzRings.some((r: number[]) => r.length > 0 && inRingTT(r, x, z)))
  if (bores.size > 0) console.log(`  ${bores.size} street-tunnel ways made rideable bores (their pavements included)`)
  // a mouth inside a deck zone, or within DZ_SINK_MARGIN of its ring, is left to the zone (tools/deck-zones.ts)
  const nearDz = (x: number, z: number): boolean => s.bandAt(x, z) || dzRings.filter((r: number[]) => r.length).some((r: number[]) => {
    if (inRingTT(r, x, z)) return true
    for (let i = 0; i < r.length; i += 2) {
      const j = (i + 2) % r.length, dx = r[j] - r[i], dz = r[j + 1] - r[i + 1]
      const t = Math.max(0, Math.min(1, ((x - r[i]) * dx + (z - r[i + 1]) * dz) / (dx * dx + dz * dz || 1)))
      if (Math.hypot(r[i] + dx * t - x, r[i + 1] + dz * t - z) < DZ_SINK_MARGIN) return true
    }
    return false
  })
  // short covered trenches under a street: ridden through as low bores, the ground filled to the street (tools/tunnels.ts `lidTunnels`)
  {
    /*
     * THE BAND'S UNDERPASSES (2026-11-10, owner at 48.8305, 2.3863: the Quai de Bercy under the Avenue des Terroirs de France
     * "no deck, and the lower level has a steep rise and drop"). In the band a lid's mouths were "left to the zone", which has no
     * lids: the 60 m short-underpass rule below opened the road, the zone gave it BD TOPO's −4.6 and its ground (sol 0 only)
     * stayed at the street's +2, and the road was draped up over it. BAND_LIDS (default on): in the band only hand rings skip a
     * lid; the zone's ground is cut back over the lid roads after it is laid (LID_RECUT, below). BAND_BT_UNDERPASS: an OSM road
     * no tunnel tag marks, at most LID_MAX long, matched over BAND_BT_UNDER_FRAC of its vertices to BD TOPO sol −1, is a
     * tunnel for `lidTunnels` (and back to an open road if no lid took it).
     */
    const bandLids = !!s.river
    const lidSkip = bandLids ? (x: number, z: number): boolean => dzRings.filter((r: number[]) => r.length).some((r: number[]) => inRingTT(r, x, z)) : nearDz
    const btTagged: PackedEdge[] = []
    if (bandLids) {
      const [S, W, N, E] = s.river!.band.boxLL
      const fs = (await fetchBdTopo('troncon_de_route', S, W, N, E)).filter((f) => btSol(f) === '-1'); fillNoZ(fs)
      const segs = segIndex(btSegs(fs, (lat, lon) => s.proj.toLocal({ lat, lon }))), others = edgeIndex(s.kept.filter((o) => !o.bridge))
      for (const e of s.kept) {
        if (e.tunnel || e.bridge || e.foot || !e.heights?.length || !/^(motorway|trunk|primary|secondary|tertiary|unclassified|residential)(_link)?$/.test(e.kind ?? '') || !s.bandAny(e)) continue
        const p = unpackPoints(e.points); let L = 0; for (let i = 1; i < p.length; i++) L += Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z)
        if (L > LID_MAX) continue
        const m = btMatchEdge(e, segs, undefined, others)
        if (m.filter((v) => v).length < BAND_BT_UNDER_FRAC * m.length) continue
        e.tunnel = true; btTagged.push(e)
      }
      console.log(`  band underpasses: ${btTagged.length} OSM roads BD TOPO has under ground (sol −1) made tunnels for the lids${btTagged.length ? ` (${[...new Set(btTagged.map((e) => e.name ?? e.id))].join(', ')})` : ''}`)
    }
    const drop = spec.region !== 'paris' ? new Set<number>() : lidTunnels(s.kept, (name, why) => console.log(`  ${name}: ${why}`), lidSkip, s.lidSlabsOut, s.groundFine)
    for (const e of btTagged) if (e.tunnel && !e.bore) delete e.tunnel
    if (drop.size) { const k = s.kept.filter((e) => !drop.has(e.id)); s.kept.length = 0; for (const e of k) s.kept.push(e); console.log(`  ${drop.size} near-miss joins at lid mouths dropped`) }
  }
  // road tunnels no bore takes, with a street over the mouth: the mouth sunk under it, the road ramped down (tools/tunnels.ts)
  {
    const drop = sinkRoadMouths(s.kept, (name, why) => console.log(`  ${name}: ${why}`), nearDz)
    if (drop.size) { const k = s.kept.filter((e) => !drop.has(e.id)); s.kept.length = 0; for (const e of k) s.kept.push(e); console.log(`  ${drop.size} near-miss joins at sunk mouths dropped`) }
  }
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
