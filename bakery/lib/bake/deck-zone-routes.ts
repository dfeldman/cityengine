/** Streets through the zones with authored levels (deck-zones.ts): cut at the edges, laid on the levels, smoothed. */
import type { PackedEdge } from '../../../src/city/package.ts'
import { DZ_BAND_BT_DECKS, DZ_BAND_FREE_DECKS, DZ_BAND_NO_BIKE, DZ_BAND_NO_BIKE_TUNNEL_OK, DZ_BAND_OWN_LEVELS, DZ_BAND_STEPS_LINEAR, DZ_DECK_TAIL, DZ_DECK_TAIL_GRADE, DZ_DECK_TAIL_MIN, DZ_DROP_FRAC, DZ_FOOT_MONO, DZ_FOOT_REV, DZ_FOOT_REV_DH, DZ_ID0, DZ_LAY_STEP, DZ_NODE0, DZ_NODE_EASE, DZ_NODE_GRADE, DZ_NODE_ROAD_FIRST, DZ_RAMP_ABOVE, DeckZone, type DeckZoneSpec, FOOT_KIND, type LL, type LLp, REF_COVER, REF_DECK_GRADE, REF_OFF_MAX, REF_R, REF_RAMPS, REF_REACH, REF_SMOOTH, matcher, nearOnRing, r2, usable } from './deck-zones.ts'
import { applyLevelPlans } from './level-plans.ts'
import { ownLevels } from './river-bridges.ts'

/** split `e` at vertex i (0 < i < n−1): `e` keeps 0..i, a new edge i..n−1; a new node between them. Per-vertex arrays follow. */
function splitAt(edges: PackedEdge[], e: PackedEdge, i: number, edgeId: number, nodeId: number): PackedEdge {
  const n = e.points.length / 2, tail = { ...e, id: edgeId, a: nodeId } as PackedEdge
  for (const [k, v] of Object.entries(e)) {
    if (!Array.isArray(v)) continue
    if (v.length === n) { (tail as any)[k] = v.slice(i); (e as any)[k] = v.slice(0, i + 1) }
    else if (v.length === 2 * n) { (tail as any)[k] = v.slice(2 * i); (e as any)[k] = v.slice(0, 2 * i + 2) }
  }
  e.b = nodeId
  edges.push(tail)
  return tail
}

/** a profile reversing (> 0.2 m) DZ_FOOT_REV or more times replaced by its monotone least-squares fit (pool-adjacent-violators) in the
 *  direction of its ends, the ends held; true if changed */
function monotone(h: number[], minRev = DZ_FOOT_REV, humpOk = false): boolean {
  const dh = humpOk ? DZ_FOOT_REV_DH : 0.2
  let rev = 0, dir = 0, hi = h[0], lo0 = h[0], maxima = 0
  for (let i = 1; i < h.length; i++) {
    hi = Math.max(hi, h[i]); lo0 = Math.min(lo0, h[i])
    if (dir !== -1 && hi - h[i] > dh) { if (dir) { rev++; maxima++ } dir = -1; lo0 = h[i] } else if (dir !== 1 && h[i] - lo0 > dh) { if (dir) rev++; dir = 1; hi = h[i] }
  }
  // (a generic arched footbridge: ONE hump is its arch, kept; a lone dip, or two reversals or more, is flattened)
  if (humpOk && rev === 1 && maxima === 1) return false
  if (rev < (humpOk ? 1 : minRev) || h.length < 3) return false
  const up = h[h.length - 1] >= h[0], v = up ? h.slice(1, -1) : h.slice(1, -1).map((x) => -x)
  const blocks: { s: number; n: number }[] = []
  for (const x of v) { blocks.push({ s: x, n: 1 }); while (blocks.length > 1 && blocks[blocks.length - 2].s / blocks[blocks.length - 2].n > blocks[blocks.length - 1].s / blocks[blocks.length - 1].n) { const b = blocks.pop()!; blocks[blocks.length - 1].s += b.s; blocks[blocks.length - 1].n += b.n } }
  const e0 = Math.min(h[0], h[h.length - 1]), e1 = Math.max(h[0], h[h.length - 1])
  let i = 1
  for (const b of blocks) for (let k = 0; k < b.n; k++) { const y = up ? b.s / b.n : -b.s / b.n; h[i++] = r2(Math.max(e0, Math.min(e1, y))) }
  return true
}
/** arc length along a way's vertices */
const arcOf = (e: PackedEdge): number[] => { const L = [0]; for (let i = 2; i < e.points.length; i += 2) L.push(L[L.length - 1] + Math.hypot(e.points[i] - e.points[i - 2], e.points[i + 1] - e.points[i - 1])); return L }
/** nulls interpolated along the way between known values, held past the ends; null if none is known */
const fillAlong = (L: number[], f: (number | null)[]): number[] | null => {
  if (!f.some((v) => v !== null)) return null
  return f.map((v, i) => {
    if (v !== null) return v
    let a = i - 1; while (a >= 0 && f[a] === null) a--
    let b = i + 1; while (b < f.length && f[b] === null) b++
    return a >= 0 && b < f.length ? f[a]! + (f[b]! - f[a]!) * (L[i] - L[a]) / (L[b] - L[a] || 1) : a >= 0 ? f[a]! : f[b]!
  })
}
/** a triangular low-pass along the way, `win` m wide */
const smoothAlong = (L: number[], f: number[], win: number): number[] => f.map((_, i) => {
  let sw = 0, sz = 0
  for (let j = 0; j < f.length; j++) { const w = 1 - Math.abs(L[j] - L[i]) / (win / 2); if (w > 0) { sw += w; sz += w * f[j] } }
  return sz / sw
})
const segCross = (ax: number, az: number, bx: number, bz: number, cx: number, cz: number, dx: number, dz: number): boolean => {
  const o = (px: number, pz: number, qx: number, qz: number, rx: number, rz: number) => Math.sign((qx - px) * (rz - pz) - (qz - pz) * (rx - px))
  return o(ax, az, bx, bz, cx, cz) * o(ax, az, bx, bz, dx, dz) < 0 && o(cx, cz, dx, dz, ax, az) * o(cx, cz, dx, dz, bx, bz) < 0
}
/** THE BAND'S UNMATCHED AT-GRADE WAYS (REF_*): one reference per way, one offset, smoothed along it; else the MNT along it */
function bandUnmatched(zn: DeckZone, pend: PackedEdge[], matched: Set<PackedEdge>, edges: PackedEdge[]): { moved: PackedEdge[]; pts: number; ref: number; mnt: number; none: number } {
  type Sg = { e: PackedEdge | null; i: number; ax: number; az: number; bx: number; bz: number }
  const B = 32, K = (i: number, j: number) => `${i},${j}`
  const grid = (segs: Sg[]) => {
    const g = new Map<string, Sg[]>()
    for (const q of segs) for (let j = Math.floor(Math.min(q.az, q.bz) / B); j <= Math.floor(Math.max(q.az, q.bz) / B); j++)
      for (let i = Math.floor(Math.min(q.ax, q.bx) / B); i <= Math.floor(Math.max(q.ax, q.bx) / B); i++) (g.get(K(i, j)) ?? g.set(K(i, j), []).get(K(i, j))!).push(q)
    return (x0: number, z0: number, x1: number, z1: number): Set<Sg> => {
      const out = new Set<Sg>()
      for (let j = Math.floor(z0 / B); j <= Math.floor(z1 / B); j++) for (let i = Math.floor(x0 / B); i <= Math.floor(x1 / B); i++) for (const q of g.get(K(i, j)) ?? []) out.add(q)
      return out
    }
  }
  const refs: Sg[] = [], walls: Sg[] = []
  for (const r of matched) {
    if (r.bridge || r.tunnel || (r.layer ?? 0) < 0 || r.ramp || r.kind === 'steps' || !usable(r)) continue
    for (let i = 0; i + 3 < r.points.length; i += 2) refs.push({ e: r, i: i / 2, ax: r.points[i], az: r.points[i + 1], bx: r.points[i + 2], bz: r.points[i + 3] })
  }
  for (const l of zn.lines) for (let i = 0; i + 3 < l.length; i += 2) walls.push({ e: null, i, ax: l[i], az: l[i + 1], bx: l[i + 2], bz: l[i + 3] })
  const rI = grid(refs), wI = grid(walls)
  const keyOf = (r: PackedEdge): string => r.name ?? `#${r.id}`
  // the nearest reference point within R in sight (no wall line between), of the named reference if given
  const near = (x: number, z: number, R: number, want?: string): { k: string; d: number; y: number; px: number; pz: number } | null => {
    let best: { k: string; d: number; y: number; px: number; pz: number } | null = null
    for (const q of rI(x - R, z - R, x + R, z + R)) {
      const k = keyOf(q.e!); if (want !== undefined && k !== want) continue
      const dx = q.bx - q.ax, dz = q.bz - q.az, t = Math.max(0, Math.min(1, ((x - q.ax) * dx + (z - q.az) * dz) / (dx * dx + dz * dz || 1)))
      const px = q.ax + dx * t, pz = q.az + dz * t, d = Math.hypot(px - x, pz - z)
      if (d > R || (best && best.d <= d)) continue
      if ([...wI(Math.min(x, px), Math.min(z, pz), Math.max(x, px), Math.max(z, pz))].some((w) => segCross(x, z, px, pz, w.ax, w.az, w.bx, w.bz))) continue
      const h = q.e!.heights!
      best = { k, d, y: h[q.i] + (h[q.i + 1] - h[q.i]) * t, px, pz }
    }
    return best
  }
  const meas = (x: number, z: number): number | null => { const v = zn.mOf ? zn.mOf(x, z) : null; return v !== null ? v - zn.datum : null }
  // the decks' end heights at their nodes (the highest where several meet)
  const deckAt = new Map<number, number>()
  for (const b of edges) if (b.bridge && !b.tunnel && usable(b) && b.kind !== 'steps') for (const [v, y] of [[b.a, b.heights![0]], [b.b, b.heights![b.heights!.length - 1]]] as const) deckAt.set(v, Math.max(deckAt.get(v) ?? -Infinity, y))
  const moved: PackedEdge[] = []
  let pts = 0, nRef = 0, nMnt = 0, nNone = 0
  for (const e of pend) {
    const h = e.heights!, n = h.length, L = arcOf(e), P = e.points
    const wt = (i: number) => ((L[Math.min(i + 1, n - 1)] - L[Math.max(i - 1, 0)]) / 2) || 1, tot = L[n - 1] || 1
    const vote = new Map<string, number>()
    for (let i = 0; i < n; i++) { const q = near(P[2 * i], P[2 * i + 1], REF_R); if (q) vote.set(q.k, (vote.get(q.k) ?? 0) + wt(i)) }
    const [k, v] = [...vote.entries()].sort((a, b) => b[1] - a[1])[0] ?? ['', 0]
    let prof: number[] | null = null
    if (v >= REF_COVER * (n > 1 ? tot : 1)) {
      const hr: (number | null)[] = [], diff: number[] = []
      for (let i = 0; i < n; i++) {
        const x = P[2 * i], z = P[2 * i + 1], q = near(x, z, REF_REACH, k)
        hr.push(q ? q.y : null); if (!q) continue
        const a = meas(x, z), b = meas(q.px, q.pz), g = zn.gOf ? zn.gOf(x, z) : null
        if (a !== null && b !== null) diff.push(a - b); else if (g !== null) diff.push(g - zn.datum - q.y)
      }
      diff.sort((a, b) => a - b)
      const off = diff.length ? diff[diff.length >> 1] : 0, f = fillAlong(L, hr)
      if (f && Math.abs(off) <= REF_OFF_MAX) { prof = f.map((y) => y + off); nRef++ }
    }
    if (!prof) {
      const f = fillAlong(L, P.filter((_, i) => i % 2 === 0).map((x, i) => { const m = meas(x, P[2 * i + 1]); if (m !== null) return m; const g = zn.gOf ? zn.gOf(x, P[2 * i + 1]) : null; return g !== null ? g - zn.datum : null }))
      if (f) { prof = f; nMnt++ } else { nNone++; continue }
    }
    prof = smoothAlong(L, prof, REF_SMOOTH)
    // an end on a bridge's node climbs to the deck's end (the junction pass would only ease 15 m, and not to an unmatched deck)
    for (const end of [0, 1] as const) {
      const v = end ? e.b : e.a, dk = deckAt.get(v); if (dk === undefined) continue
      const j0 = end ? n - 1 : 0, dh = dk - prof[j0], reach = Math.max(DZ_NODE_EASE, Math.abs(dh) / REF_DECK_GRADE)
      for (let k = 0; k < n; k++) { const i = end ? n - 1 - k : k, s = Math.abs(L[i] - L[j0]), w = 1 - s / reach; if (w <= 0) break; prof[i] += dh * w }
    }
    let any = false
    for (let i = 0; i < n; i++) {
      const w = zn.bandW(P[2 * i], P[2 * i + 1]); if (w <= 0) continue
      const y = r2(h[i] + (prof[i] - h[i]) * w)
      if (Math.abs(y - h[i]) > 0.01) { h[i] = y; any = true; pts++ }
    }
    if (any) moved.push(e)
    if (e.ramp) { let above = 0; for (let i = 0; i < n; i++) { const g = zn.gOf ? zn.gOf(P[2 * i], P[2 * i + 1]) : null; if (g !== null) above = Math.max(above, h[i] - (g - zn.datum)) } if (above <= DZ_RAMP_ABOVE) delete e.ramp }
  }
  return { moved, pts, ref: nRef, mnt: nMnt, none: nNone }
}

/**
 * The zones' routes: drop, split and lay (full bake: `full`), then pin and grade (always). Last edge-height writer for the zone:
 * run after the survey pins and the level plans.
 */
export function applyDeckZoneRoutes(edges: PackedEdge[], zones: DeckZone[], toLocal: LL, full: boolean): { moved: Set<PackedEdge>; log: string[] } {
  const moved = new Set<PackedEdge>(), log: string[] = []
  let eid = DZ_ID0, nid = DZ_NODE0
  for (const e of edges) { if (e.id >= DZ_ID0 && e.id < DZ_NODE0) eid = Math.max(eid, e.id + 1); for (const v of [e.a, e.b]) if (v >= DZ_NODE0) nid = Math.max(nid, v + 1) }
  for (const zn of zones) {
    const S = zn.spec, inside = (e: PackedEdge) => { let k = 0; for (let i = 0; i < e.points.length; i += 2) if (zn.inside(e.points[i], e.points[i + 1])) k++; return k }
    if (full) {
      const drop = matcher(S.drop)
      let dropped = 0
      for (let i = edges.length - 1; i >= 0; i--) {
        const e = edges[i]
        if (e.bridge || !drop(e)) continue
        if (inside(e) >= DZ_DROP_FRAC * e.points.length / 2) { edges.splice(i, 1); dropped++ }
      }
      log.push(`deck zone ${S.name}: ${dropped} ways dropped (deck↔quai stubs)`)
      for (const lay of S.lay ?? []) {
        const end = (q: { at: LLp; way: string }): { x: number; z: number; h: number; n: number } | null => {
          const at = toLocal(q.at[0], q.at[1])
          let best: { e: PackedEdge; i: number; d: number } | null = null
          for (const e of edges) {
            if (!usable(e) || e.bridge || (e.name ?? e.kind) !== q.way) continue
            for (let i = 0; i < e.points.length / 2; i++) { const d = Math.hypot(e.points[2 * i] - at.x, e.points[2 * i + 1] - at.z); if (!best || d < best.d) best = { e, i, d } }
          }
          if (!best || best.d > 25) return null
          const { e, i } = best, n = e.points.length / 2
          const node = i === 0 ? e.a : i === n - 1 ? e.b : (splitAt(edges, e, i, eid++, nid), nid++)
          return { x: e.points[2 * Math.min(i, e.points.length / 2 - 1)], z: e.points[2 * Math.min(i, e.points.length / 2 - 1) + 1], h: 0, n: node }
        }
        const a = end(lay.from), b = lay.to ? end(lay.to) : null
        if (!a) { log.push(`deck zone ${S.name}, ${lay.name}: no ${lay.from.way} within 25 m of its start`); continue }
        const line = [{ x: a.x, z: a.z }, ...lay.via.map(([lat, lon]) => toLocal(lat, lon)), ...(b ? [{ x: b.x, z: b.z }] : [])]
        const pts: number[] = [line[0].x, line[0].z]
        for (let i = 1; i < line.length; i++) {
          const p = line[i - 1], q = line[i], m = Math.max(1, Math.round(Math.hypot(q.x - p.x, q.z - p.z) / DZ_LAY_STEP))
          for (let k = 1; k <= m; k++) pts.push(r2(p.x + (q.x - p.x) * k / m), r2(p.z + (q.z - p.z) * k / m))
        }
        const y = zn.level(lay.level), tpl = edges.find((e) => e.name === lay.from.way && usable(e))!
        const e: PackedEdge = { ...tpl, id: eid++, a: a.n, b: b ? b.n : nid++, points: pts, heights: pts.filter((_, i) => i % 2 === 0).map(() => r2(y)), name: lay.name, kind: lay.kind as PackedEdge['kind'], ...(lay.width ? { width: lay.width } : {}) }
        for (const k of ['bridge', 'tunnel', 'layer', 'ramp', 'bikeRamp'] as const) delete (e as any)[k]
        for (const [k, v] of Object.entries(e)) if (Array.isArray(v) && k !== 'points' && k !== 'heights') delete (e as any)[k]
        edges.push(e); moved.add(e)
        log.push(`deck zone ${S.name}: laid ${lay.name} (${lay.kind}) on ${lay.level}, ${pts.length / 2} points, ${b ? 'joined both ends' : 'a dead end'}`)
      }
    }
    // pin: every way inside to a level (the pinned ones to theirs, the free ones left, the rest to the ground's level there)
    // (DZ_BAND_FREE_DECKS: in the band every bridge is free, the ways meeting its ends ease to it; off, a deck's end eases to the
    //  BD TOPO junction like any other way: Garigliano's right-bank end stood 2.4 m over its quai in 22 m with it on, 2026-11-08)
    const free0 = matcher(S.free), free = (e: PackedEdge): boolean => free0(e) || (!!zn.shape && !!e.bridge && (DZ_BAND_FREE_DECKS || (DZ_BAND_OWN_LEVELS && ownLevels(e.name)))), pins = (S.pin ?? []).map((p) => ({ hit: matcher([p]), level: (zn.level(p.level), p.level) }))
    let n = 0, pts = 0, nbt = 0, nramp = 0
    const btHit = new Set<PackedEdge>(), btDeck = new Set<PackedEdge>()
    // (the band: its unmatched at-grade ways, graded after the matched ones from ONE reference each (REF_*); its stairs, after the
    //  junctions (DZ_BAND_STEPS_LINEAR); its highway-type ways off the bike graph)
    const pend: PackedEdge[] = [], stairs: PackedEdge[] = []
    const pendSet = new Set<PackedEdge>()
    let nNoBike = 0
    if (zn.shape) for (const e of edges) {
      if (e.noBike || !(DZ_BAND_NO_BIKE.test(e.kind ?? '') || (e.tunnel && !DZ_BAND_NO_BIKE_TUNNEL_OK.test(e.kind ?? '')))) continue
      let inb = false; for (let i = 0; i < e.points.length && !inb; i += 2) inb = zn.inside(e.points[i], e.points[i + 1])
      if (inb) { e.noBike = true; nNoBike++ }
    }
    for (const e of edges) {
      // (bridges stay out of a ring zone: matching them to BD TOPO's sol-1 decks was tried in round 2 and broke the Périphérique slip
      //  at the ring; in the band, DZ_BAND_BT_DECKS, a matched deck takes BD TOPO's z: the band eases out over 40 m, not at a ring)
      // (a held own-levels foot bridge in the band is still made monotone, from ONE reversal (ownLevelDecks lays flat or ramped arms): the Passerelle's arm 544 humped 1.6 m on its flat run)
      if (zn.shape && free(e) && e.bridge && usable(e) && DZ_FOOT_MONO && FOOT_KIND.test(e.kind ?? '') && zn.bandW(e.points[0], e.points[1]) > 0 && monotone(e.heights!, 1)) { n++; moved.add(e) }
      if (!usable(e) || (e.bridge && !(zn.shape && DZ_BAND_BT_DECKS)) || free(e) || (e.id >= DZ_ID0 && e.id < DZ_NODE0)) continue
      if (zn.shape) {
        // THE BAND: a matched way takes BD TOPO's z, any other at-grade way the BD TOPO ground (the nearest roads in sight, no
        // levels), both weighted by the band (1 inside, easing out); steps, tunnels, layered and ramped ways only meet junctions
        const [x0, z0, x1, z1] = zn.box()
        if (!e.points.some((_, i) => i % 2 === 0 && e.points[i] >= x0 && e.points[i] <= x1 && e.points[i + 1] >= z0 && e.points[i + 1] <= z1 && zn.bandW(e.points[i], e.points[i + 1]) > 0)) continue
        const bz = zn.zOf!(e, edges) as ((number | null)[] & { span?: [number, number] }) | null
        if (e.bridge) {
          // a deck: BD TOPO's sol-1 z over its matched run, weighted by the band; unmatched decks are left to bridgeHeights, but an
          // unmatched FOOT bridge that reverses DZ_FOOT_REV times is made monotone between its ends (pool-adjacent-violators)
          if (!bz) { if (DZ_FOOT_MONO && FOOT_KIND.test(e.kind ?? '') && monotone(e.heights!, DZ_FOOT_REV, true)) { n++; moved.add(e) } continue }
          let any = false
          const orig = e.heights!.slice()
          for (let i = bz.span![0]; i <= bz.span![1]; i++) {
            const w = zn.bandW(e.points[2 * i], e.points[2 * i + 1]); if (w <= 0 || bz[i] === null) continue
            const y = r2(e.heights![i] + (bz[i]! - zn.datum - e.heights![i]) * w)
            if (Math.abs(y - e.heights![i]) > 0.01) { e.heights![i] = y; any = true; pts++ }
          }
          // (DZ_DECK_TAIL) the way's vertices past BD TOPO's matched run keep bridgeHeights' guess: carry the shift at the run's
          //  end out along them, tapered over max(DZ_DECK_TAIL_MIN, shift / DZ_DECK_TAIL_GRADE) m (Pont de Sèvres: the deck at
          //  BD TOPO's 5.4 for 17 m, then its OSM-guessed 3.2 at the next vertex: a 2.2 m drop in 4 m)
          if (DZ_DECK_TAIL) for (const side of [0, 1] as const) {
            const m = e.heights!.length, i0 = side ? bz.span![1] : bz.span![0]
            if (side ? i0 >= m - 1 : i0 <= 0) continue
            const d = bz[i0] === null ? 0 : e.heights![i0] - orig[i0]; if (Math.abs(d) < 0.05) continue
            // (never past the way's end: a shifted end vertex stepped against the ways meeting it, 8.3 m at a Sèvres footbridge)
            let rest = 0
            for (let i = side ? i0 + 1 : i0 - 1; side ? i < m : i >= 0; i += side ? 1 : -1) { const j = side ? i - 1 : i + 1; rest += Math.hypot(e.points[2 * i] - e.points[2 * j], e.points[2 * i + 1] - e.points[2 * j + 1]) }
            const T = Math.min(rest, Math.max(DZ_DECK_TAIL_MIN, Math.abs(d) / DZ_DECK_TAIL_GRADE))
            let sAcc = 0
            for (let i = side ? i0 + 1 : i0 - 1; side ? i < m : i >= 0; i += side ? 1 : -1) {
              const j = side ? i - 1 : i + 1
              sAcc += Math.hypot(e.points[2 * i] - e.points[2 * j], e.points[2 * i + 1] - e.points[2 * j + 1])
              const w = 1 - sAcc / T; if (w <= 0) break
              e.heights![i] = r2(e.heights![i] + d * w); any = true; pts++
            }
          }
          btHit.add(e); btDeck.add(e); nbt++
          if (any) { n++; moved.add(e) }
          continue
        }
        if (bz) { btHit.add(e); nbt++ }
        const lift = !bz && (e.kind === 'steps' || e.tunnel || (e.layer ?? 0) !== 0 || (e.ramp && !REF_RAMPS) || e.bikeRamp)
        if (!bz && e.kind === 'steps' && DZ_BAND_STEPS_LINEAR) stairs.push(e)
        if (!bz && !lift) { pend.push(e); pendSet.add(e); continue }
        let any = false
        if (!lift) for (let i = 0; i < e.heights!.length; i++) {
          const x = e.points[2 * i], z = e.points[2 * i + 1], w = zn.bandW(x, z); if (w <= 0) continue
          const g = bz && bz[i] !== null ? bz[i]! : zn.gOf!(x, z); if (g === null) continue
          const y = r2(e.heights![i] + (g - zn.datum - e.heights![i]) * w)
          if (Math.abs(y - e.heights![i]) > 0.01) { e.heights![i] = y; any = true; pts++ }
        }
        if (any) {
          n++; moved.add(e)
          let above = 0
          if (bz) for (let i = 0; i < e.heights!.length; i++) { const g = zn.gOf!(e.points[2 * i], e.points[2 * i + 1], true); if (g !== null) above = Math.max(above, e.heights![i] - (g - zn.datum)) }
          if (above > DZ_RAMP_ABOVE) { e.ramp = true; nramp++ } else if (bz) delete e.ramp
        }
        continue
      }
      const pin = pins.find((p) => p.hit(e))
      const inBand = zn.zOf && zn.band[0] + zn.band[1] > 0 && !inside(e) && e.points.some((_, i) => i % 2 === 0 && zn.bandW(e.points[i], e.points[i + 1]) > 0)
      const bz = zn.zOf && (inside(e) || inBand) ? zn.zOf(e, edges) as ((number | null)[] & { span?: [number, number] }) | null : null
      if (bz) { btHit.add(e); nbt++ }
      let any = false
      for (let i = 0; i < e.heights!.length; i++) {
        const x = e.points[2 * i], z = e.points[2 * i + 1]
        const nr = nearOnRing(zn.ring, x, z), ins = zn.inside(x, z)
        if (!ins) {
          // the band: a matched vertex takes BD TOPO's z in full out to band[0], eased back to its own over band[1]
          const w = bz && bz.span && i >= bz.span[0] && i <= bz.span[1] && bz[i] !== null ? zn.bandW(x, z) : 0
          if (w > 0) { const y = r2(e.heights![i] + (bz![i]! - zn.datum - e.heights![i]) * w); if (Math.abs(y - e.heights![i]) > 0.01) { e.heights![i] = y; any = true; pts++ } }
          continue
        }
        // (with a band, a matched vertex is BD TOPO's in full inside: the easing is out in the band)
        const L = bz && bz[i] !== null ? bz[i]! - zn.datum : pin ? zn.levelYAt(pin.level, x, z) : zn.levelAt(x, z), k = bz && bz[i] !== null && zn.band[0] > 0 ? 1 : Math.min(1, nr.d / zn.fade)
        // eased from the way's own height at the ring (no kerb where it crosses at grade) to the level inside
        const y = r2(e.heights![i] + (L - e.heights![i]) * k)
        if (Math.abs(y - e.heights![i]) > 0.01) { e.heights![i] = y; any = true; pts++ }
      }
      if (any) {
        n++; moved.add(e)
        // a matched way standing over the ground (a viaduct BD TOPO and the MNS agree on) is drawn as a structure, not buried in a bank
        let above = 0
        if (bz && zn.gOf) for (let i = 0; i < e.heights!.length; i++) { const g = zn.gOf(e.points[2 * i], e.points[2 * i + 1], true); if (g !== null) above = Math.max(above, e.heights![i] - (g - zn.datum)) }
        if (above > DZ_RAMP_ABOVE) { e.ramp = true; nramp++ } else delete e.ramp
      }
    }
    if (zn.shape && pend.length) {
      const r = bandUnmatched(zn, pend, btHit, edges)
      for (const e of r.moved) { moved.add(e); n++ }
      pts += r.pts
      log.push(`deck zone ${S.name}: ${pend.length} unmatched at-grade ways graded from one reference each: ${r.ref} by a matched road, ${r.mnt} by the MNT along them, ${r.none} left; ${nNoBike} highway-type ways off the bike graph`)
    }
    log.push(`deck zone ${S.name}: ${n} ways pinned to their levels (${pts} points)${zn.zOf ? `, ${nbt} of them to BD TOPO heights (${btDeck.size} decks) (${nramp} standing over the ground drawn as structures)` : ''}`)
    // BD TOPO mode: every node where a BD TOPO way ends takes that height (a free way's, the deck's, first); the other ways' ends
    // there move to it, eased back along them over DZ_NODE_EASE m (crossovers, bridges onto a slip: no step at a junction)
    if (zn.zOf) {
      const at = new Map<number, { e: PackedEdge; end: 0 | 1 }[]>()
      for (const e of edges) if (usable(e)) for (const end of [0, 1] as const) { const v = end ? e.b : e.a; (at.get(v) ?? at.set(v, []).get(v)!).push({ e, end }) }
      let nn = 0
      for (const list of at.values()) {
        const hEnd = (q: { e: PackedEdge; end: 0 | 1 }) => q.end ? q.e.heights![q.e.heights!.length - 1] : q.e.heights![0]
        const held = (e: PackedEdge): boolean => free(e) || btDeck.has(e)
        const fr = list.filter((q) => held(q.e)), bt0 = list.filter((q) => btHit.has(q.e)), btRoad = bt0.filter((q) => !q.e.foot), bt = DZ_NODE_ROAD_FIRST && zn.shape && btRoad.length ? btRoad : bt0
        // (the band: where only unmatched ways meet, each graded from its own reference, they meet at their mean: a footway split
        //  at its junctions otherwise stepped from piece to piece)
        const pe = zn.shape ? list.filter((q) => pendSet.has(q.e)) : [], src = fr.length ? fr : bt.length ? bt : pe.length > 1 ? pe : []
        if (!src.length || src.length === list.length && !fr.length && src.every((q) => Math.abs(hEnd(q) - hEnd(src[0])) < 0.05)) continue
        const q0 = src[0], x = q0.end ? q0.e.points[q0.e.points.length - 2] : q0.e.points[0], z = q0.end ? q0.e.points[q0.e.points.length - 1] : q0.e.points[1]
        if (!zn.inside(x, z) && zn.bandW(x, z) <= 0) continue
        const t = src.reduce((s, q) => s + hEnd(q), 0) / src.length
        for (const q of list) {
          if (held(q.e)) continue
          const h = q.e.heights!, m = h.length, d0 = t - hEnd(q); if (Math.abs(d0) < 0.01) continue
          let s = 0
          // (the longer ease never reaches past the way's far end: on short footways it moved the far end off ITS junction)
          let Lw = 0; for (let i = 2; i < q.e.points.length; i += 2) Lw += Math.hypot(q.e.points[i] - q.e.points[i - 2], q.e.points[i + 1] - q.e.points[i - 1])
          const ease = zn.shape ? Math.max(DZ_NODE_EASE, Math.min(Lw, Math.abs(d0) / DZ_NODE_GRADE)) : DZ_NODE_EASE
          for (let k = 0; k < m; k++) {
            const i = q.end ? m - 1 - k : k
            if (k) { const j = q.end ? i + 1 : i - 1; s += Math.hypot(q.e.points[2 * i] - q.e.points[2 * j], q.e.points[2 * i + 1] - q.e.points[2 * j + 1]) }
            const w = 1 - s / ease; if (w <= 0) break
            h[i] = r2(h[i] + d0 * w)
          }
          moved.add(q.e); nn++
        }
      }
      log.push(`deck zone ${S.name}: ${nn} way ends met at BD TOPO junction heights`)
      // the band's stairs connect two levels: each end at the ways it meets there (not stairs), linear along it between
      let ns = 0
      for (const e of stairs) {
        const h = e.heights!, m = h.length; if (m < 2) continue
        const endAt = (v: number, me: PackedEdge): number | null => {
          const o = (at.get(v) ?? []).filter((q) => q.e !== me && q.e.kind !== 'steps')
          return o.length ? o.reduce((s, q) => s + (q.end ? q.e.heights![q.e.heights!.length - 1] : q.e.heights![0]), 0) / o.length : null
        }
        const ya = endAt(e.a, e) ?? h[0], yb = endAt(e.b, e) ?? h[m - 1]
        const L = [0]; for (let i = 1; i < m; i++) L.push(L[i - 1] + Math.hypot(e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]))
        let w = 0; for (let i = 0; i < m; i++) w = Math.max(w, zn.bandW(e.points[2 * i], e.points[2 * i + 1]))
        for (let i = 0; i < m; i++) h[i] = r2(h[i] + (ya + (yb - ya) * L[i] / (L[m - 1] || 1) - h[i]) * w)
        moved.add(e); ns++
      }
      if (stairs.length) log.push(`deck zone ${S.name}: ${ns} band stairs graded linearly between the ways at their ends`)
    }
    const keepRamp = (r: NonNullable<DeckZoneSpec['ramps']>[number]): boolean => {
      if (!zn.zOf) return true
      const hit = matcher([{ ways: r.ways, kinds: r.kinds }]), named = edges.filter((e) => hit(e) && inside(e))
      const ok = named.some((e) => !btHit.has(e))
      if (!ok) log.push(`deck zone ${S.name}: hand ramp "${r.name}" skipped (its ways take BD TOPO heights)`)
      return ok
    }
    const kept = (S.ramps ?? []).filter(keepRamp)
    if (kept.length) {
      const ramps = kept.map((r) => ({ ...r, from: [r.from[0], r.from[1], ...(r.from[2] !== undefined ? [r.from[2] - zn.datum] : [])], to: [r.to[0], r.to[1], ...(r.to[2] !== undefined ? [r.to[2] - zn.datum] : [])] }))
      // BD TOPO mode: a hand ramp never re-grades a way that took BD TOPO heights (only the unmatched ways are offered to it)
      const lp = applyLevelPlans(zn.zOf ? edges.filter((e) => !btHit.has(e)) : edges, [{ name: S.name, ramps } as any], toLocal)
      for (const e of lp.moved) moved.add(e)
      log.push(...lp.log)
    }
  }
  return { moved, log }
}
