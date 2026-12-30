/**
 * Room for a street tunnel under what lies over it, asked once all heights are final. `boreTunnels` (tunnels.ts) keeps a bore
 * under the ground the fill makes, and asks nothing where a street at grade runs over it or a later pass lays the ground: those
 * levels are not final there. Without this the Tunnel des Tuileries lay 1.5 to 2.5 m under the quay above it for 560 m, and its
 * vault and its cars stood out of that street (2026-12-30).
 */
import { StreetGrade } from '../city-model/ground/grade.ts'
import { unpackPoints } from '../city-model/package.ts'
import { lengths, nearest, nearestPoint, type P, type TunnelEdge } from './tunnels.ts'

/** from a tunnel's road to the surface over it: the vault's crown (4.5 m) and the slab and earth on it (COVER in runtime/geo/tunnels.hpp, 0.8 m) */
export const ROOM = 5.3
/** how fast the road may be lowered along the way, and near a mouth, whose level stays (as BORE_GRADE and BORE_MOUTH_GRADE in tunnels.ts) */
const GRADE = 0.06, MOUTH_GRADE = 0.12
const STEP = 2
/** this near a mouth nothing is asked: the portal stands there */
const INSET = 7
/** this near a mouth a street counts as over the tunnel only if it lies this far over the mouth: one beside it is level with the way in
 *  (the frontage road at Broadway's east mouth in San Francisco pressed the tunnel's road down at 21 %, 2026-12-30) */
const NEAR_MOUTH = 60, OVER_MOUTH = 3
/** a pavement belongs to a bore if every point of it is this close to its line */
const BESIDE = 10

/** The smallest lowering that meets every `need` (at `ds`, along a way of length L), within the grades, 0 at both ends. */
export function lowering(ds: number[], need: number[], L: number): number[] {
  const dip = [...need], n = ds.length
  for (let i = 1; i < n; i++) dip[i] = Math.max(dip[i], dip[i - 1] - GRADE * (ds[i] - ds[i - 1]))
  for (let i = n - 2; i >= 0; i--) dip[i] = Math.max(dip[i], dip[i + 1] - GRADE * (ds[i + 1] - ds[i]))
  return dip.map((v, i) => Math.min(v, MOUTH_GRADE * Math.min(ds[i], L - ds[i])))
}

/** `now`, raised where it is steeper than MOUTH_GRADE and steeper than `was` was there: the road itself, not only what is taken off it. */
export function noSteeper(ds: number[], was: number[], now: number[]): number[] {
  const out = [...now], most = (i: number): number => Math.max(MOUTH_GRADE * (ds[i] - ds[i - 1]), Math.abs(was[i] - was[i - 1]))
  for (let i = 1; i < ds.length; i++) out[i] = Math.max(out[i], out[i - 1] - most(i))
  for (let i = ds.length - 1; i > 0; i--) out[i - 1] = Math.max(out[i - 1], out[i] - most(i))
  return out
}

/**
 * Lowers the bores among `edges` where less than ROOM lies between their road and the street at grade over it, or the ground where
 * `laid` says that a pass after boreTunnels made it. Only down; the mouths stay. A bore under a slab of its own (`lid`) has its level
 * from that slab. Returns how many ways were lowered.
 */
export function roomUnderStreets(edges: TunnelEdge[], ground: (x: number, z: number) => number, laid: (x: number, z: number) => boolean,
  report?: (name: string, why: string) => void): number {
  const bores = edges.filter((e) => e.bore && !e.foot && !(e as { lid?: number }).lid && e.heights && e.heights.length > 1)
  if (!bores.length) return 0
  const streets = new StreetGrade()
  for (const o of edges) if (!o.cut && !o.bore && !o.tunnel && !o.bridge && !o.foot && o.heights?.length) streets.add(o as Parameters<StreetGrade['add']>[0])
  const byNode = new Map<number, TunnelEdge[]>()
  for (const e of bores) for (const n of [e.a, e.b]) (byNode.get(n) ?? byNode.set(n, []).get(n)!).push(e)
  // (a node ends a chain where the tunnel comes out, forks, or another way at a level of its own meets it)
  const others = new Set<number>()
  for (const e of edges) if (!e.bore && e.heights?.length) { others.add(e.a); others.add(e.b) }
  const ends = (n: number): boolean => byNode.get(n)!.length !== 2 || others.has(n)
  const seen = new Set<number>()
  let lowered = 0
  for (const first of bores) {
    if (seen.has(first.id)) continue
    // from one end of the chain to the other
    let node = first.a, e = first
    for (const back = new Set([first.id]); !ends(node);) {
      const o = byNode.get(node)!.find((x) => !back.has(x.id))
      if (!o) break
      back.add(o.id); e = o; node = o.a === node ? o.b : o.a
    }
    const line: P[] = [], hs: number[] = [], chain: TunnelEdge[] = []
    for (let at: TunnelEdge | undefined = e; at && !seen.has(at.id);) {
      seen.add(at.id); chain.push(at)
      const p = unpackPoints(at.points), h = [...at.heights!], back = at.b === node
      if (back) { p.reverse(); h.reverse() }
      line.push(...(line.length ? p.slice(1) : p)); hs.push(...(hs.length ? h.slice(1) : h))
      node = back ? at.a : at.b
      at = ends(node) ? undefined : byNode.get(node)!.find((x) => !seen.has(x.id))
    }
    const cum = lengths(line), L = cum[cum.length - 1], n = Math.max(1, Math.ceil(L / STEP)), ds = Array.from({ length: n + 1 }, (_, i) => (i * L) / n)
    let v = 0
    const road = (d: number): number => {
      while (v < cum.length - 2 && cum[v + 1] < d) v++
      const t = (d - cum[v]) / (cum[v + 1] - cum[v] || 1)
      return hs[v] + (hs[v + 1] - hs[v]) * Math.max(0, Math.min(1, t))
    }
    const half = Math.max(...chain.map((c) => (c.width ?? 6) / 2 + Math.max(c.walk ?? 0, 0.6)))
    const ys = ds.map(road), over = (d: number): number => Math.max(d < NEAR_MOUTH ? ys[0] + OVER_MOUTH : -Infinity, L - d < NEAR_MOUTH ? ys[n] + OVER_MOUTH : -Infinity)
    const need = ds.map((d, i) => {
      const y = ys[i], least = over(d)
      if (d < INSET || d > L - INSET) return 0
      const q = nearestPoint(line, cum, d), q1 = nearestPoint(line, cum, Math.max(0, d - 1)), q2 = nearestPoint(line, cum, Math.min(L, d + 1))
      const l = Math.hypot(q2.x - q1.x, q2.z - q1.z) || 1, nx = -(q2.z - q1.z) / l, nz = (q2.x - q1.x) / l
      let top = Infinity
      for (const s of [0, half, -half]) {
        const x = q.x + nx * s, z = q.z + nz * s, street = streets.at(x, z)
        const g = street !== null ? street : laid(x, z) ? ground(x, z) : NaN
        if (g >= least) top = Math.min(top, g)
      }
      return Number.isFinite(top) ? Math.max(0, y + ROOM - top) : 0
    })
    if (Math.max(...need) < 0.05) continue
    const low = lowering(ds, need, L), dip = noSteeper(ds, ys, ys.map((y, i) => y - low[i])).map((y, i) => ys[i] - y), at = (d: number): number => { const f = Math.max(0, Math.min(n, (d / (L || 1)) * n)), i = Math.min(n - 1, Math.floor(f)); return dip[i] + (dip[i + 1] - dip[i]) * (f - i) }
    if (Math.max(...dip) < 0.05) continue
    const down = (e: TunnelEdge): void => {
      const p = unpackPoints(e.points)
      e.heights = e.heights!.map((h, i) => Math.round((h - at(nearest(line, cum, p[i]).along)) * 100) / 100)
      lowered++
    }
    chain.forEach(down)
    for (const f of edges) if (f.bore && f.foot && f.heights?.length && unpackPoints(f.points).every((q) => nearest(line, cum, q).off <= BESIDE)) down(f)
    const short = need.map((v, i) => v - dip[i]), worst = Math.max(...short), where = ds[short.indexOf(worst)]
    report?.((chain[0] as { name?: string }).name ?? `tunnel ${chain[0].id}`, `lowered up to ${Math.max(...dip).toFixed(1)} m for ${ROOM} m under what lies over it`
      + (worst > 0.3 ? `; still ${worst.toFixed(1)} m short ${Math.round(Math.min(where, L - where))} m from a mouth` : ''))
  }
  return lowered
}

/** a street this far over the floor of its trench stands in the air */
const FLOATS = 0.7

/**
 * Lowers open streets marked below the ground (layer < 0) that end at a tunnel and stand over the final ground of their trench: to that
 * ground, never under it, and the tunnel's mouth with them. Their first heights were the highest ground across them (a trench's wall) and
 * the hill over the mouth, before the trench was made (Boulevard Patrick Devedjian, 2026-12-30: up to 4 m, and its cars in the air).
 * Where such a street meets another open one its level stays. Returns how many streets were lowered.
 */
export function streetsOnTrenchFloor(edges: TunnelEdge[], ground: (x: number, z: number) => number, report?: (name: string, why: string) => void): number {
  const ends = new Set<number>(), fixed = new Set<number>()
  for (const e of edges) if (e.tunnel) { ends.add(e.a); ends.add(e.b) }
  const open = edges.filter((e) => !e.tunnel && !e.bridge && !e.foot && (e.layer ?? 0) < 0 && (e.heights?.length ?? 0) > 1 && (ends.has(e.a) || ends.has(e.b)))
  const ours = new Set(open)
  for (const e of edges) if (!e.tunnel && !e.foot && e.heights?.length && !ours.has(e)) { fixed.add(e.a); fixed.add(e.b) }
  // the lowest line over the ground that is nowhere steeper than MOUTH_GRADE, and leaves the fixed ends where they are
  const ways = open.map((e) => {
    const p = unpackPoints(e.points), cum = lengths(p), h = e.heights!, floor = p.map((q, i) => Math.min(h[i], ground(q.x, q.z)))
    if (fixed.has(e.a)) floor[0] = h[0]
    if (fixed.has(e.b)) floor[h.length - 1] = h[h.length - 1]
    return { e, cum, floor, over: Math.max(...h.map((v, i) => v - floor[i])) }
  })
  // (ways that meet move together: all of them, if one stands in the air)
  const move = new Set(ways.filter((w) => w.over > FLOATS)), nodes = new Set<number>()
  for (let n = -1; n !== move.size;) {
    n = move.size
    for (const w of move) for (const k of [w.e.a, w.e.b]) if (!fixed.has(k)) nodes.add(k)
    for (const w of ways) if (nodes.has(w.e.a) || nodes.has(w.e.b)) move.add(w)
  }
  const level = new Map<number, number>()
  for (let round = 0; round < 8; round++) {
    let moved = false
    for (const { e, cum, floor } of move) {
      const n = floor.length
      floor[0] = Math.max(floor[0], level.get(e.a) ?? -Infinity); floor[n - 1] = Math.max(floor[n - 1], level.get(e.b) ?? -Infinity)
      for (let i = 1; i < n; i++) floor[i] = Math.max(floor[i], floor[i - 1] - MOUTH_GRADE * (cum[i] - cum[i - 1]))
      for (let i = n - 2; i >= 0; i--) floor[i] = Math.max(floor[i], floor[i + 1] - MOUTH_GRADE * (cum[i + 1] - cum[i]))
      for (const [k, v] of [[e.a, floor[0]], [e.b, floor[n - 1]]] as const) if (v > (level.get(k) ?? -Infinity)) { level.set(k, v); moved = true }
    }
    if (!moved) break
  }
  let lowered = 0
  for (const { e, floor, over } of move) {
    e.heights = e.heights!.map((h, i) => Math.round(Math.min(h, floor[i]) * 100) / 100)
    lowered++
    if (over > FLOATS) report?.((e as { name?: string }).name ?? `street ${e.id}`, `stood ${over.toFixed(1)} m over its trench before a tunnel; lowered`)
  }
  for (const e of edges) {
    if (!e.tunnel || !e.heights?.length || !(nodes.has(e.a) || nodes.has(e.b))) continue
    const cum = lengths(unpackPoints(e.points)), L = cum[cum.length - 1]
    // From a mouth that moved the road climbs back to where it was at MOUTH_GRADE, or as steeply as it did. Where the tunnel is too
    // short for that, the lowering fades along it: a far end that does not move keeps its level.
    const n = e.heights.length, a = nodes.has(e.a) ? Math.max(0, e.heights[0] - (level.get(e.a) ?? Infinity)) : 0, b = nodes.has(e.b) ? Math.max(0, e.heights[n - 1] - (level.get(e.b) ?? Infinity)) : 0
    const fade = (drop: number, d: number): number => drop * (1 - d / Math.min(L || 1, Math.max(30, drop / GRADE)))
    const was = e.heights, now = [...was], most = (i: number): number => Math.max(MOUTH_GRADE * (cum[i] - cum[i - 1]), Math.abs(was[i] - was[i - 1]))
    now[0] -= a; now[n - 1] -= b
    for (let i = 1; i < n; i++) now[i] = Math.min(now[i], now[i - 1] + most(i))
    const back = now[n - 1] > was[n - 1] - b - 0.01
    for (let i = n - 1; i > 0; i--) now[i - 1] = Math.min(now[i - 1], now[i] + most(i))
    if (!back || now[0] < was[0] - a - 0.01) was.forEach((h, i) => { now[i] = h - Math.max(0, fade(a, cum[i]), fade(b, L - cum[i])) })
    e.heights = now.map((h) => Math.round(h * 100) / 100)
    const steep = Math.max(...now.map((h, i) => i ? Math.abs(h - now[i - 1]) / Math.max(1, cum[i] - cum[i - 1]) - Math.max(MOUTH_GRADE, Math.abs(was[i] - was[i - 1]) / Math.max(1, cum[i] - cum[i - 1])) : 0))
    if (steep > 0.01) report?.((e as { name?: string }).name ?? `tunnel ${e.id}`, `its mouth was lowered by ${Math.max(a, b).toFixed(1)} m and the road in it is steeper now by ${(100 * steep).toFixed(0)} %`)
  }
  return lowered
}
