/** Where railways and streets cross: spans over streets, and footways over tracks. */
import { type PackedRail, packPoints, unpackPoints } from '../../../src/city/package.ts'

export type Pt = { x: number; z: number }
export interface StreetLine { points: number[]; heights?: number[]; foot?: boolean; tunnel?: boolean; bridge?: boolean; layer?: number; kind?: string; width?: number; walk?: number }

/** how far either side of a street to look for the top of the embankment */
const SHOULDER = 35
/** the nearest the shoulder is taken to be: half a street and its pavements */
const NEAREST = 6
/** the shoulders' least height over the street, for a train to clear it */
const CLEAR = 3.5

/** the longest street made a bridge for crossing a cutting: a longer way would wear parapets for blocks */
const MAX_BRIDGE = 150
const lengthOf = (e: StreetLine): number => {
  const q = unpackPoints(e.points)
  let L = 0
  for (let i = 1; i < q.length; i++) L += Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z)
  return L
}

/**
 * Surface tracks joined where two ways, and only two, meet: OSM cuts a line every few dozen metres, and a street is often just past
 * a way's end, so the top of the bank beyond it lay on the next way and the crossing was judged with one shoulder.
 */
function joinTracks(rails: PackedRail[]): PackedRail[] {
  const open = (r: PackedRail): boolean => r.kind === 'rail' && !r.bridge && !r.funicular && !r.heights
  const key = (x: number, z: number): string => `${Math.round(x * 2)},${Math.round(z * 2)}`
  const ends = (r: PackedRail): [string, string] => [key(r.points[0], r.points[1]), key(r.points[r.points.length - 2], r.points[r.points.length - 1])]
  const at = new Map<string, PackedRail[]>()
  // (any rail at a node counts: a junction, or a tagged bridge's end, is where a chain stops)
  for (const r of rails) for (const k of ends(r)) (at.get(k) ?? at.set(k, []).get(k)!).push(r)
  const used = new Set<PackedRail>()
  const out: PackedRail[] = []
  const step = (from: PackedRail, k: string): PackedRail | null => {
    const here = at.get(k) ?? []
    if (here.length !== 2) return null
    const next = here[0] === from ? here[1] : here[0]
    return open(next) && !used.has(next) && next !== from && !!next.disused === !!from.disused ? next : null
  }
  for (const r of rails) {
    if (used.has(r)) continue
    if (!open(r)) { out.push(r); continue }
    used.add(r)
    let pts = [...r.points]
    // forwards, then backwards
    for (let n = step(r, ends(r)[1]), last = r, k = ends(r)[1]; n; ) {
      used.add(n)
      const [a, b] = ends(n)
      const q = a === k ? n.points : reversed(n.points)
      pts = [...pts, ...q.slice(2)]
      k = a === k ? b : a
      last = n
      n = step(last, k)
    }
    for (let n = step(r, ends(r)[0]), last = r, k = ends(r)[0]; n; ) {
      used.add(n)
      const [a, b] = ends(n)
      const q = b === k ? n.points : reversed(n.points)
      pts = [...q.slice(0, -2), ...pts]
      k = b === k ? a : b
      last = n
      n = step(last, k)
    }
    out.push({ ...r, points: pts })
  }
  return out
}
const reversed = (p: number[]): number[] => {
  const o: number[] = []
  for (let i = p.length - 2; i >= 0; i -= 2) o.push(p[i], p[i + 1])
  return o
}

const cross = (a: Pt, b: Pt, c: Pt, d: Pt): { t: number; u: number } | null => {
  const rx = b.x - a.x, rz = b.z - a.z, sx = d.x - c.x, sz = d.z - c.z
  const den = rx * sz - rz * sx
  if (Math.abs(den) < 1e-9) return null
  const t = ((c.x - a.x) * sz - (c.z - a.z) * sx) / den
  const u = ((c.x - a.x) * rz - (c.z - a.z) * rx) / den
  return t >= 0 && t <= 1 && u >= 0 && u <= 1 ? { t, u } : null
}

/** A tagged bridge's deck runs straight between its ends, where the track either side of it comes out of the ground it lies on. */
export function straightDeck(r: PackedRail, ground: (x: number, z: number) => number): void {
  const ps = unpackPoints(r.points)
  const a = ground(ps[0].x, ps[0].z), b = ground(ps[ps.length - 1].x, ps[ps.length - 1].z)
  let L = 0
  const cum = [0]
  for (let i = 1; i < ps.length; i++) cum.push(L += Math.hypot(ps[i].x - ps[i - 1].x, ps[i].z - ps[i - 1].z))
  r.heights = cum.map((c) => Math.round((a + ((b - a) * c) / (L || 1)) * 100) / 100)
}

/**
 * The untagged bridges: each surface track cut at the shoulders round every street it stands over, the piece between them a deck.
 * `levelled` collects the decks made, which the caller leaves alone. New pieces take ids from `nextId`.
 */
export function bridgesOverStreets(railWays: PackedRail[], streets: StreetLine[], ground: (x: number, z: number) => number,
  levelled: Set<PackedRail>, nextId: () => number): { rails: PackedRail[]; spans: number; flat: number; over: number } {
  const rails = joinTracks(railWays)
  const CELL = 100
  const grid = new Map<string, { a: Pt; b: Pt; ha: number; hb: number; e: StreetLine }[]>()
  for (const e of streets) {
    if (e.foot || e.tunnel || e.bridge || !e.heights) continue
    const q = unpackPoints(e.points)
    for (let i = 1; i < q.length; i++) {
      const seg = { a: q[i - 1], b: q[i], ha: e.heights[i - 1], hb: e.heights[i], e }
      const keys = new Set([q[i - 1], q[i], { x: (q[i - 1].x + q[i].x) / 2, z: (q[i - 1].z + q[i].z) / 2 }].map((p) => `${Math.floor(p.x / CELL)},${Math.floor(p.z / CELL)}`))
      for (const k of keys) (grid.get(k) ?? grid.set(k, []).get(k)!).push(seg)
    }
  }
  const out: PackedRail[] = []
  let spans = 0, flat = 0, over = 0
  for (const r of rails) {
    if (r.kind !== 'rail' || r.bridge || r.funicular || r.heights) { out.push(r); continue }
    const ps = unpackPoints(r.points)
    const cum = [0]
    for (let i = 1; i < ps.length; i++) cum.push(cum[i - 1] + Math.hypot(ps[i].x - ps[i - 1].x, ps[i].z - ps[i - 1].z))
    const L = cum[cum.length - 1]
    const at = (s: number): Pt => {
      let i = 1
      while (i < cum.length - 1 && cum[i] < s) i++
      const t = (s - cum[i - 1]) / ((cum[i] - cum[i - 1]) || 1)
      return { x: ps[i - 1].x + (ps[i].x - ps[i - 1].x) * t, z: ps[i - 1].z + (ps[i].z - ps[i - 1].z) * t }
    }
    const g = (s: number): number => { const q = at(s); return ground(q.x, q.z) }
    const cuts: { s0: number; s1: number; h0: number; h1: number }[] = []
    for (let i = 1; i < ps.length; i++) {
      const cx0 = Math.floor(Math.min(ps[i - 1].x, ps[i].x) / CELL), cx1 = Math.floor(Math.max(ps[i - 1].x, ps[i].x) / CELL)
      const cz0 = Math.floor(Math.min(ps[i - 1].z, ps[i].z) / CELL), cz1 = Math.floor(Math.max(ps[i - 1].z, ps[i].z) / CELL)
      const seen = new Set<unknown>()
      for (let cx = cx0; cx <= cx1; cx++) for (let cz = cz0; cz <= cz1; cz++) for (const seg of grid.get(`${cx},${cz}`) ?? []) {
        if (seen.has(seg)) continue
        seen.add(seg)
        const hit = cross(ps[i - 1], ps[i], seg.a, seg.b)
        if (!hit) continue
        const s = cum[i - 1] + (cum[i] - cum[i - 1]) * hit.t
        const street = seg.ha + (seg.hb - seg.ha) * hit.u
        // the top of the bank on each side, within reach and on this way
        let s0 = Math.max(0, s - NEAREST), s1 = Math.min(L, s + NEAREST)
        for (let d = NEAREST; d <= SHOULDER; d += 2) {
          if (s - d >= 0 && g(s - d) > g(s0)) s0 = s - d
          if (s + d <= L && g(s + d) > g(s1)) s1 = s + d
        }
        const h0 = g(s0), h1 = g(s1)
        if (Math.min(h0, h1) - street < CLEAR) {
          /*
           * …or the other way up: the track either side lies well under the street, in its cutting, and the street is a bridge nobody
           * tagged (bare earth has a dip where the deck is, so the track follows the ground under it once the street stops lifting it).
           */
          let side = -Infinity
          for (const d of [12, 20]) { if (s - d >= 0) side = Math.max(side, g(s - d)); if (s + d <= L) side = Math.max(side, g(s + d)) }
          if (side > -Infinity && street - side >= CLEAR && lengthOf(seg.e) < MAX_BRIDGE) { if (!seg.e.bridge) over++; seg.e.bridge = true; seg.e.layer ??= 1 } else flat++
          continue
        }
        cuts.push({ s0, s1, h0, h1 })
      }
    }
    if (!cuts.length) { out.push(r); continue }
    cuts.sort((a, b) => a.s0 - b.s0)
    const merged: typeof cuts = []
    for (const c of cuts) {
      const m = merged[merged.length - 1]
      if (m && c.s0 <= m.s1) { if (c.s1 > m.s1) { m.s1 = c.s1; m.h1 = c.h1 } } else merged.push({ ...c })
    }
    // the way in pieces, the deck between each pair of shoulders
    const between = (s0: number, s1: number): Pt[] => {
      const q: Pt[] = [at(s0)]
      for (let i = 0; i < ps.length; i++) if (cum[i] > s0 + 0.01 && cum[i] < s1 - 0.01) q.push(ps[i])
      q.push(at(s1))
      return q
    }
    let from = 0
    let first = true
    const piece = (pts: Pt[], extra: Partial<PackedRail>): PackedRail => {
      const p: PackedRail = { ...r, id: first ? r.id : nextId(), points: packPoints(pts), ...extra }
      first = false
      return p
    }
    for (const c of merged) {
      if (c.s0 - from > 1) out.push(piece(between(from, c.s0), {}))
      const q = between(c.s0, c.s1)
      let run = 0
      const hs = q.map((p, i) => { if (i) run += Math.hypot(p.x - q[i - 1].x, p.z - q[i - 1].z); return run })
      const deck = piece(q, { bridge: true, layer: 1, heights: hs.map((d) => Math.round((c.h0 + ((c.h1 - c.h0) * d) / (run || 1)) * 100) / 100) })
      levelled.add(deck)
      out.push(deck)
      spans++
      from = c.s1
    }
    if (L - from > 1) out.push(piece(between(from, L), {}))
  }
  over += overTheBed(out, streets, ground)
  return { rails: out, spans, flat, over }
}

/**
 * A street whose corridor reaches over a track in its bed, its centre line never crossing it (2026-10-31, the place over the station's tracks, 48.8794, 2.3235: the Rue de Vienne, the Rue de Constantinople and the Rue de
 * Saint-Pétersbourg stand on the bridge over the Saint-Lazare tracks, their own centre lines stopping at the place's edge, and the track rose 7 m to their level inside their corridors). A short way
 * that stands clear of a surface track under its corridor is a deck: a corridor has nothing under it but fill.
 */
function overTheBed(rails: PackedRail[], streets: StreetLine[], ground: (x: number, z: number) => number): number {
  const CELL = 40
  const grid = new Map<string, { a: Pt; b: Pt; ha: number; hb: number; half: number; e: StreetLine }[]>()
  for (const e of streets) {
    if (e.tunnel || e.bridge || !e.heights || e.width === undefined || lengthOf(e) >= MAX_BRIDGE) continue
    // (and the pavements OSM maps as foot ways of their own, which are most of what stood over the tracks there)
    const q = unpackPoints(e.points), half = e.foot ? e.width / 2 + 0.3 : e.width / 2 + Math.max(e.walk ?? 0, 0.6) + 0.3
    for (let i = 1; i < q.length; i++) {
      const seg = { a: q[i - 1], b: q[i], ha: e.heights[i - 1], hb: e.heights[i], half, e }
      const n = Math.ceil(Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z) / CELL) || 1
      const keys = new Set<string>()
      for (let k = 0; k <= n; k++) keys.add(`${Math.floor((q[i - 1].x + ((q[i].x - q[i - 1].x) * k) / n) / CELL)},${Math.floor((q[i - 1].z + ((q[i].z - q[i - 1].z) * k) / n) / CELL)}`)
      for (const k of keys) (grid.get(k) ?? grid.set(k, []).get(k)!).push(seg)
    }
  }
  let n = 0
  for (const r of rails) {
    if (r.kind !== 'rail' || r.heights || r.funicular) continue
    const p = unpackPoints(r.points)
    for (let i = 1; i < p.length; i++) {
      const L = Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z), m = Math.ceil(L / 4) || 1
      for (let k = 0; k <= m; k++) {
        const x = p[i - 1].x + ((p[i].x - p[i - 1].x) * k) / m, z = p[i - 1].z + ((p[i].z - p[i - 1].z) * k) / m
        const cx = Math.floor(x / CELL), cz = Math.floor(z / CELL)
        for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) for (const s of grid.get(`${cx + a},${cz + b}`) ?? []) {
          if (s.e.bridge) continue
          const dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, t = Math.max(0, Math.min(1, ((x - s.a.x) * dx + (z - s.a.z) * dz) / (dx * dx + dz * dz || 1)))
          if (Math.hypot(s.a.x + dx * t - x, s.a.z + dz * t - z) >= s.half) continue
          if (s.ha + (s.hb - s.ha) * t - ground(x, z) < CLEAR) continue
          s.e.bridge = true
          s.e.layer ??= 1
          n++
        }
      }
    }
  }
  return n
}

/** how far along a street, either way from a railway under it, its own level may be found again */
const OVER_REACH = 45
/** how far a street must drop to the railway, on both sides, to be taken for the hole in the ground under a deck */
const OVER_DIP = 2
/** …no more than this (a street that falls further over a railway has a reason), and at this grade at least: a valley is gentler */
const OVER_MOST = 8
/** …or this, over tracks on the surface: the 4 m ground has the whole of a main line's trench under it now, 10 m and more at the Batignolles */
const OVER_MOST_TRENCH = 16
const OVER_GRADE = 0.07
/** a tunnel counts this far in from its mouth: a street over the middle of the RER is on its own hill */
const OVER_MOUTH = 90

export type OverLine = StreetLine & { a?: number; b?: number; name?: string; ramp?: boolean }

/**
 * THE DIP WHERE A DECK WAS (owner, 2026-10-30, the Boulevard des Batignolles, 48.882230, 2.320778: "the overpass has a steep dip to train
 * track level - it should be an overpass"). The trains go under the boulevard in a tunnel from one mouth to the other, 30 m apart, and
 * nobody tagged a bridge. Bare earth has no deck in it, so the street followed the lidar 5 m down to the tracks' level and up again. A
 * street crossing a railway it does not stand under (`under`: tracks in a tunnel, near its mouth; `over`: tracks on the surface, unless
 * they are on a bank there, which is `bridgesOverStreets`'s) that falls to it steeply from both sides runs straight between the two tops:
 * the way over the railway is a bridge, the rest of what is lifted a ramp. Returns how many crossings it spanned.
 */
export function spanOverRailways(streets: OverLine[], under: { points: number[] }[], over: { points: number[]; bridge?: boolean; heights?: number[] }[],
  ground: (x: number, z: number) => number): number {
  const byNode = new Map<number, OverLine[]>()
  for (const e of streets) for (const n of [e.a, e.b]) if (n !== undefined) (byNode.get(n) ?? byNode.set(n, []).get(n)!).push(e)
  const usable = (e: OverLine): boolean => !e.tunnel && !e.bridge && !!e.heights && (e.layer ?? 0) >= 0
  // the way a street goes on past a node: the same name, or the only other way of its sort there
  const onward = (e: OverLine, n: number): OverLine | null => {
    const others = (byNode.get(n) ?? []).filter((o) => o !== e && usable(o) && !!o.foot === !!e.foot)
    if (e.name) return others.find((o) => o.name === e.name) ?? null
    return others.length === 1 && !others[0].name ? others[0] : null
  }
  const CELL = 100
  const lines = new Map<string, { a: Pt; b: Pt; surface: boolean }[]>()
  const file = (a: Pt, b: Pt, surface: boolean): void => {
    const n = Math.ceil(Math.hypot(b.x - a.x, b.z - a.z) / CELL) || 1
    const keys = new Set<string>()
    for (let k = 0; k <= n; k++) keys.add(`${Math.floor((a.x + ((b.x - a.x) * k) / n) / CELL)},${Math.floor((a.z + ((b.z - a.z) * k) / n) / CELL)}`)
    for (const k of keys) (lines.get(k) ?? lines.set(k, []).get(k)!).push({ a, b, surface })
  }
  for (const r of under) {
    const q = unpackPoints(r.points)
    const cum = [0]
    for (let i = 1; i < q.length; i++) cum.push(cum[i - 1] + Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z))
    const L = cum[cum.length - 1]
    for (let i = 1; i < q.length; i++) {
      // (in pieces: OSM's straight run through a long tunnel is one segment)
      const n = Math.ceil((cum[i] - cum[i - 1]) / 30) || 1
      const piece = (k: number): Pt => ({ x: q[i - 1].x + ((q[i].x - q[i - 1].x) * k) / n, z: q[i - 1].z + ((q[i].z - q[i - 1].z) * k) / n })
      for (let k = 0; k < n; k++) {
        const s0 = cum[i - 1] + ((cum[i] - cum[i - 1]) * k) / n, s1 = cum[i - 1] + ((cum[i] - cum[i - 1]) * (k + 1)) / n
        if (s0 < OVER_MOUTH || L - s1 < OVER_MOUTH) file(piece(k), piece(k + 1), false)
      }
    }
  }
  for (const r of over) {
    if (r.bridge || r.heights) continue
    const q = unpackPoints(r.points)
    for (let i = 1; i < q.length; i++) file(q[i - 1], q[i], true)
  }
  type Run = { e: OverLine; i: number; d: number; h: number }
  let spanned = 0
  for (const e of streets) {
    if (!usable(e)) continue
    const p = unpackPoints(e.points)
    // (the lowest of its crossings: a main line is eight tracks, and the first of them is up the side of the dip)
    let hit: { i: number; t: number; surface: boolean; at: Pt; y: number } | null = null
    for (let i = 1; i < p.length; i++) {
      const keys = new Set([p[i - 1], p[i]].map((q) => `${Math.floor(q.x / CELL)},${Math.floor(q.z / CELL)}`))
      for (const k of keys) for (const s of lines.get(k) ?? []) {
        const x = cross(p[i - 1], p[i], s.a, s.b)
        if (!x) continue
        const y = e.heights![i - 1] + (e.heights![i] - e.heights![i - 1]) * x.t
        if (!hit || y < hit.y) hit = { i, t: x.t, surface: s.surface, y, at: { x: p[i - 1].x + (p[i].x - p[i - 1].x) * x.t, z: p[i - 1].z + (p[i].z - p[i - 1].z) * x.t } }
      }
    }
    if (!hit) continue
    const { i: at, surface, at: cx, y: here } = hit
    // the street as one line away from the crossing, each point with its way and how far along
    const walk = (first: 1 | -1): Run[] => {
      const out: Run[] = []
      let cur = e, pts = p, step: number = first, idx = first > 0 ? at : at - 1
      let d = Math.hypot(pts[idx].x - cx.x, pts[idx].z - cx.z)
      const seen = new Set<OverLine>([e])
      while (d <= OVER_REACH) {
        out.push({ e: cur, i: idx, d, h: cur.heights![idx] })
        const next = idx + step
        if (next >= 0 && next < pts.length) {
          d += Math.hypot(pts[next].x - pts[idx].x, pts[next].z - pts[idx].z)
          idx = next
          continue
        }
        const node = step > 0 ? cur.b : cur.a
        const o = node === undefined ? null : onward(cur, node)
        if (!o || seen.has(o)) break
        seen.add(o)
        cur = o
        pts = unpackPoints(o.points)
        step = o.b === node ? -1 : 1
        idx = step > 0 ? 0 : pts.length - 1
      }
      return out
    }
    const fore = walk(1), aft = walk(-1)
    if (!fore.length || !aft.length) continue
    const top = (r: Run[]): Run => r.reduce((b, q) => (q.h > b.h ? q : b))
    const t0 = top(aft), t1 = top(fore)
    const rise = Math.min(t0.h, t1.h) - here
    if (rise < OVER_DIP || rise > (surface ? OVER_MOST_TRENCH : OVER_MOST)) continue
    if ((t0.h - here) / Math.max(t0.d, 1) < OVER_GRADE || (t1.h - here) / Math.max(t1.d, 1) < OVER_GRADE) continue
    // (a surface track standing clear of the street is over it, not under it)
    if (surface && ground(cx.x, cx.z) - here > 1) continue
    const span = t0.d + t1.d
    const lift = (r: Run[], sign: number, end: Run): void => {
      for (const q of r) {
        if (q.d > end.d) break
        const v = Math.round((t0.h + ((t1.h - t0.h) * (sign * q.d + t0.d)) / (span || 1)) * 100) / 100
        if (v > q.h) q.e.heights![q.i] = v
        if (q.e !== e && v > q.h) q.e.ramp = true
      }
    }
    lift(fore, 1, t1)
    lift(aft, -1, t0)
    e.bridge = true
    e.layer ??= 1
    spanned++
  }
  return spanned
}
