/** Closes the pieces of coastline to the polygons of the sea. */
import type { Projection } from '../../../src/city/geo.ts'
import { packPoints, unpackPoints } from '../../../src/city/package.ts'
import type { Bbox, LatLon, OsmWay } from '../../../tools/overpass.ts'
import { DEBUG } from './sizes.ts'

/**
 * The ocean and the bay (BUGS.md #159). OSM never maps a coastline as a closed polygon the way a pond is
 * mapped: `natural=coastline` is a pile of open ways, split arbitrarily, each carrying land on its LEFT and
 * water on its RIGHT in the direction it was drawn — the standard OSM convention, maintained by editors, so a
 * way is never flipped here (flipping would swap which side is water). `areaKind`/the water loop above only
 * ever look at closed rings, so the coast was fetched (tools/overpass.ts's wide query) and never used.
 *
 * Three steps:
 *  1. **Stitch** the ways end-to-end into chains, by matching endpoints — exactly San Francisco's coastline
 *     turned out to be almost entirely ONE chain (the bay shore, the Golden Gate, and Ocean Beach are one
 *     continuous OSM way sequence), plus a handful of separate closed rings.
 *  2. **Clip** each chain to the city box. `Projection.toLocal` is linear in lat (z) and lon (x), so the box
 *     is an exact axis-aligned rectangle in local metres — clipping is plain segment-vs-rectangle, no
 *     projection distortion to worry about at this scale.
 *  3. **Close** each clipped run into a polygon by tracing the box boundary from where it leaves the box to
 *     where the next run enters. The direction matters: naively following the SHORT way round encloses the
 *     LAND (verified against San Francisco's own data — that ring contains the Ferry Building and the
 *     Presidio); the correct closure is the LONG way round, which is what "water is on the right" actually
 *     means once the coastline hits an artificial box edge instead of more coastline.
 *
 * A CLOSED coastline ring is an island (Alcatraz, Treasure Island, Yerba Buena Island here) — the opposite
 * winding from a lake, since the sea is on the outside of it rather than the inside — and becomes a hole in
 * the sea, never water of its own. One entirely inside the box is used as a hole outright (fixing its winding
 * to be opposite the outer ring's, the usual hole convention); one that straddles the box edge is left alone
 * (not subtracted) and logged, since properly clipping a hole is a different problem from clipping the
 * outer ring and none of San Francisco's islands need it. A box corner sitting entirely at sea, or a chain
 * that crosses the box more than once, both fall out of the same general algorithm — nothing here treats the
 * single-crossing case specially — but they are exercised for San Francisco: `natural=coastline` clips into
 * one run entering and leaving near the Golden Gate/Lands End corner and a second run of two pieces where it
 * crosses the box's east edge twice, near Alcatraz/Angel Island.
 */
export function coastlineWater(ways: OsmWay[], box: Bbox, proj: Projection): { areas: { ring: number[]; holes?: number[][] }[]; islandsSkipped: number } {
  const coast = ways.filter((w) => w.tags.natural === 'coastline' && w.geometry && w.geometry.length >= 2)
  if (coast.length === 0) return { areas: [], islandsSkipped: 0 }
  const same = (a: LatLon, b: LatLon): boolean => Math.abs(a.lat - b.lat) < 1e-7 && Math.abs(a.lon - b.lon) < 1e-7

  // stitch, direction-preserving: never flip a way, since flipping would swap land and water
  const parts = coast.map((w) => w.geometry!.filter(Boolean))
  const used = new Array(parts.length).fill(false)
  const chains: LatLon[][] = []
  for (let i = 0; i < parts.length; i++) {
    if (used[i]) continue
    used[i] = true
    let chain = [...parts[i]]
    let grew = true
    while (grew) {
      grew = false
      const tail = chain[chain.length - 1]
      if (same(tail, chain[0]) && chain.length > 3) break
      for (let j = 0; j < parts.length; j++) {
        if (used[j]) continue
        if (same(tail, parts[j][0])) { chain.push(...parts[j].slice(1)); used[j] = true; grew = true; break }
      }
    }
    grew = true
    while (grew) {
      grew = false
      const head = chain[0]
      if (same(head, chain[chain.length - 1]) && chain.length > 3) break
      for (let j = 0; j < parts.length; j++) {
        if (used[j]) continue
        const p = parts[j]
        if (same(p[p.length - 1], head)) { chain = [...p.slice(0, -1), ...chain]; used[j] = true; grew = true; break }
      }
    }
    chains.push(chain)
  }
  const closedChains = chains.filter((c) => same(c[0], c[c.length - 1]))
  const openChains = chains.filter((c) => !same(c[0], c[c.length - 1]))
  if (openChains.length === 0) return { areas: [], islandsSkipped: 0 }

  type Pt = { x: number; z: number }
  const local = (p: LatLon): Pt => proj.toLocal(p)
  // the box as an exact axis-aligned rectangle in local metres (toLocal is linear in lon/lat separately)
  const x0 = proj.toLocal({ lat: proj.origin.lat, lon: box.west }).x
  const x1 = proj.toLocal({ lat: proj.origin.lat, lon: box.east }).x
  const z0 = proj.toLocal({ lat: box.south, lon: proj.origin.lon }).z
  const z1 = proj.toLocal({ lat: box.north, lon: proj.origin.lon }).z
  const inside = (p: Pt): boolean => p.x >= x0 && p.x <= x1 && p.z >= z0 && p.z <= z1

  // clip a polyline (local coords) to the box, one crossing at a time; every maximal inside run comes out as
  // its own arc, so a chain that dips in and out of the box more than once yields more than one arc
  function boundaryHit(a: Pt, b: Pt): Pt {
    const ts: number[] = []
    if (b.x !== a.x) { ts.push((x0 - a.x) / (b.x - a.x)); ts.push((x1 - a.x) / (b.x - a.x)) }
    if (b.z !== a.z) { ts.push((z0 - a.z) / (b.z - a.z)); ts.push((z1 - a.z) / (b.z - a.z)) }
    let best = -1
    for (const t of ts) {
      if (t < -1e-9 || t > 1 + 1e-9) continue
      const q = { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }
      if (q.x >= x0 - 1e-6 && q.x <= x1 + 1e-6 && q.z >= z0 - 1e-6 && q.z <= z1 + 1e-6) {
        if (best < 0 || Math.abs(t - 0.5) < Math.abs(best - 0.5)) best = t
      }
    }
    const t = best < 0 ? 0.5 : best
    return { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }
  }
  function clipChain(chain: Pt[]): Pt[][] {
    const segs: Pt[][] = []
    let cur: Pt[] = []
    for (let i = 0; i < chain.length; i++) {
      const p = chain[i]
      const pin = inside(p)
      if (i === 0) { if (pin) cur.push(p); continue }
      const prev = chain[i - 1]
      const prevIn = inside(prev)
      if (prevIn && pin) cur.push(p)
      else if (prevIn && !pin) { cur.push(boundaryHit(prev, p)); segs.push(cur); cur = [] }
      else if (!prevIn && pin) cur = [boundaryHit(prev, p), p]
      // both outside: at this scale no coastline segment clips a corner without an intervening inside point
    }
    if (cur.length >= 2) segs.push(cur)
    return segs
  }

  const arcs: Pt[][] = []
  for (const chain of openChains) for (const seg of clipChain(chain.map(local))) if (seg.length >= 2) arcs.push(seg)
  if (arcs.length === 0) return { areas: [], islandsSkipped: 0 }

  // the box perimeter, walked counter-clockwise (NW -> SW -> SE -> NE -> NW) as a single 0..perim parameter
  const W = x1 - x0, H = z1 - z0, perim = 2 * W + 2 * H
  const clampV = (v: number, lo: number, hi: number): number => Math.max(lo, Math.min(hi, v))
  const tOf = (p: Pt): number => {
    const dTop = Math.abs(p.z - z1), dBot = Math.abs(p.z - z0), dRight = Math.abs(p.x - x1), dLeft = Math.abs(p.x - x0)
    const m = Math.min(dTop, dBot, dRight, dLeft)
    if (m === dLeft) return clampV(z1 - p.z, 0, H)
    if (m === dBot) return H + clampV(p.x - x0, 0, W)
    if (m === dRight) return H + W + clampV(p.z - z0, 0, H)
    return H + W + H + clampV(x1 - p.x, 0, W)
  }
  const CORNERS: { t: number; p: Pt }[] = [
    { t: 0, p: { x: x0, z: z1 } }, { t: H, p: { x: x0, z: z0 } },
    { t: H + W, p: { x: x1, z: z0 } }, { t: H + W + H, p: { x: x1, z: z1 } },
  ]
  // the corners crossed walking FORWARD (increasing t) from tFrom to tTo (tTo > tFrom, already unwrapped)
  function cornersForward(tFrom: number, tTo: number): Pt[] {
    return CORNERS
      .map((c) => { let ct = c.t; while (ct <= tFrom) ct += perim; return { ct, p: c.p } })
      .filter((c) => c.ct < tTo)
      .sort((a, b) => a.ct - b.ct)
      .map((c) => c.p)
  }

  if (DEBUG) console.error('box', { x0, x1, z0, z1, W, H, perim })
  const withT = arcs.map((a) => ({ arc: a, tIn: tOf(a[0]), tOut: tOf(a[a.length - 1]) }))
  type Break = { t: number; kind: 'in' | 'out'; arc: number }
  const breaks: Break[] = []
  withT.forEach((w, i) => { breaks.push({ t: w.tIn, kind: 'in', arc: i }); breaks.push({ t: w.tOut, kind: 'out', arc: i }) })
  breaks.sort((a, b) => a.t - b.t)
  const posOfOut = new Map<number, number>()
  breaks.forEach((b, k) => { if (b.kind === 'out') posOfOut.set(b.arc, k) })

  /*
   * Merge every arc's entry and exit into one sequence sorted around the perimeter: an entry and an exit
   * alternate around it (each crossing flips inside/outside), so from an arc's exit, the box connector runs
   * to the ENTRY that is its immediate neighbour in this merged order — not the entry that happens to belong
   * to the "next" arc by its own tIn, which is a different (and wrong) pairing when arcs' own tIn/tOut are not
   * in perimeter order. And the connector goes the LONG way round (backward in this parameterization) — see
   * the function comment for why the short way encloses land instead of water.
   */
  const visited = new Array(withT.length).fill(false)
  const rings: Pt[][] = []
  let skipped = 0
  for (let s = 0; s < withT.length; s++) {
    if (visited[s]) continue
    const ring: Pt[] = []
    let cur = s
    do {
      visited[cur] = true
      const w = withT[cur]
      ring.push(...w.arc)
      const pos = posOfOut.get(cur)!
      const next = breaks[(pos - 1 + breaks.length) % breaks.length]
      if (next.kind !== 'in') {
        /*
         * BUGS.md #159. One malformed chain must not cost us the whole ocean.
         *
         * The alternation invariant above is correct, and REAL DATA still breaks it: a way digitised
         * backwards (land-left/water-right reversed), a chain whose end the extract cut so it dangles
         * inside the box, or an arc whose entry and exit coincide at a corner. Each is a single-chain
         * problem, so abandoning that one ring is safe.
         *
         * This was a `throw`, which aborted the entire bake — and the state it aborted into is the one San
         * Francisco is in today: NO bay and NO ocean at all, because `natural=coastline` was never consumed.
         * Nine chains of water beat zero. Skip the bad one, say so loudly enough that it is not forgotten,
         * and keep the rest.
         */
        if (DEBUG) {
          console.error('breaks:', breaks.map((b) => `${b.kind}${b.arc}@${b.t.toFixed(0)}`).join(' '))
          console.error('arcs:', withT.map((a, i) => `#${i} len=${a.arc.length} tIn=${a.tIn.toFixed(0)} tOut=${a.tOut.toFixed(0)} start=${JSON.stringify(proj.toLatLon(a.arc[0]))} end=${JSON.stringify(proj.toLatLon(a.arc[a.arc.length - 1]))}`).join('\n'))
        }
        const at = proj.toLatLon(w.arc[w.arc.length - 1])
        console.warn(`  coastline: SKIPPED a chain — no entry precedes arc ${cur}'s exit near `
          + `${at.lat.toFixed(5)},${at.lon.toFixed(5)} (non-alternating crossings). `
          + `Set COASTLINE_DEBUG=1 for the crossing list.`)
        skipped++
        ring.length = 0
        break
      }
      const fwd = cornersForward(next.t, next.t <= w.tOut ? w.tOut : w.tOut + perim)
      ring.push(...[...fwd].reverse())
      cur = next.arc
    } while (cur !== s)
    if (ring.length >= 3) rings.push(ring)
  }
  if (skipped > 0) console.warn(`  coastline: ${skipped} chain(s) skipped; the rest of the water is built`)

  const pointInRing = (pt: Pt, poly: Pt[]): boolean => {
    let inRing = false
    for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
      const xi = poly[i].x, zi = poly[i].z, xj = poly[j].x, zj = poly[j].z
      if (((zi > pt.z) !== (zj > pt.z)) && (pt.x < ((xj - xi) * (pt.z - zi)) / (zj - zi) + xi)) inRing = !inRing
    }
    return inRing
  }
  const ringArea = (poly: Pt[]): number => {
    let a = 0
    for (let i = 0; i < poly.length; i++) { const p = poly[i], q = poly[(i + 1) % poly.length]; a += p.x * q.z - q.x * p.z }
    return a / 2
  }

  // islands: a closed ring entirely inside the box becomes a hole (opposite winding from the outer ring, the
  // usual convention); one straddling the box edge is left un-subtracted and counted, rather than clipped as
  // if it were open coastline -- none of San Francisco's islands need it, and clipping a hole ring correctly
  // is a different problem from clipping the outer ring
  let islandsSkipped = 0
  const holesByRing: number[][][] = rings.map(() => [])
  for (const isl of closedChains) {
    const pts = isl.map(local)
    const allIn = pts.every(inside)
    const anyIn = pts.some(inside)
    if (!anyIn) continue
    if (!allIn) { islandsSkipped++; continue }
    for (let r = 0; r < rings.length; r++) {
      if (!pointInRing(pts[0], rings[r])) continue
      const outerCCW = ringArea(rings[r]) > 0
      const holeCCW = ringArea(pts) > 0
      const hole = outerCCW === holeCCW ? [...pts].reverse() : pts
      holesByRing[r].push(packPoints(hole))
      break
    }
  }

  // outward-facing CCW, like every other area (ccw() above) -- flip both the ring and its holes together if not
  const areas = rings.map((ring, r) => {
    const ccwOut = ringArea(ring) > 0
    const outRing = ccwOut ? ring : [...ring].reverse()
    const holes = holesByRing[r].map((h) => ccwOut ? h : [...unpackPoints(h)].reverse().flatMap((p) => [p.x, p.z]))
    return { ring: packPoints(outRing), ...(holes.length ? { holes } : {}) }
  })
  return { areas, islandsSkipped }
}
