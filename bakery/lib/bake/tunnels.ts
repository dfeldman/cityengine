/** Bored tunnels of streets: the line under the ground, the trench at the mouths. */
import { StreetGrade } from '../../../src/city/grade.ts'
import { unpackPoints } from '../../../src/city/package.ts'

export interface TunnelEdge {
  id: number
  a: number
  b: number
  points: number[]
  heights?: number[]
  tunnel?: boolean
  layer?: number
  foot?: boolean
  kind?: string
  bore?: boolean
  /** a lid tunnel's clearance, road to the street over it (`lidTunnels`) */
  lid?: number
  bridge?: boolean
  cut?: boolean
  name?: string
  width?: number
  walk?: number
}

/** street classes a bore may be (never motorway, trunk or service: a highway tunnel, a garage ramp) */
const STREET = new Set(['primary', 'primary_link', 'secondary', 'secondary_link', 'tertiary', 'tertiary_link',
  'unclassified', 'residential', 'living_street',
  // the old city's bike tunnels under its great squares (Tunnel de l'Étoile, Tunnel Concorde) are cycleways
  'cycleway'])
/** bike tunnels whatever OSM's class: the Tunnel des Tuileries is `service` (owner, 2026-11-05: "reserved for pedestrians and bicycles") */
const BIKE_TUNNELS = new Set(['Tunnel des Tuileries', 'Tunnel Concorde', "Tunnel de l'Étoile"])
/**
 * Under a hill: the ground never below the bore (this much over it, everywhere but near its mouths) and well above
 * it somewhere. A cover of 4 m throughout failed the Broadway Tunnel, whose east end runs in under a slope rising
 * 1 m in 20 m on the coarse ground — and under the Geary Boulevard underpasses the ground is 2 m over at most.
 */
const COVER = 0.5
const PEAK = 8
/** …but for a street under a great building and not a hill: the Avenue du Maine under the Gare Montparnasse (owner, 2026-10-31: "it doesn't go into the terrain"), 5.9 m of cover */
const UNDER_A_BUILDING = new Set(['Avenue du Maine'])
const SHALLOW_PEAK = 5
/**
 * A bore stays BORE_COVER under the ground over it all the way — the tube and its crown, the same 6 m the fill over a bore
 * (the bake OVER) raises the ground to — dipping under its straight mouth-to-mouth line where the ground is not that far over
 * it, the dip's own grade at most BORE_GRADE, the ground read every BORE_STEP m at the line and BORE_HALF_PAD m past the road's
 * edges either side (the fill's full-height corridor). Not within BORE_INSET of a mouth: the fill starts there too (owner,
 * 2026-11-18, the Avenue du Maine under Place Raoul Dautry: the straight line ran 3.6–4.5 m under the lidar ground and the fill stood
 * a 2–3 m ridge over it — "the tunnel is under the earth, not just a hill in the earth").
 */
const BORE_COVER = 6, BORE_GRADE = 0.06, BORE_STEP = 5, BORE_INSET = 7, BORE_HALF_PAD = 1
/** …and within reach of a mouth the dip grows from it at no more than this (a steeper ramp down than BORE_GRADE, as into a car park) */
const BORE_MOUTH_GRADE = 0.12
/** …where "near" is this far in from either mouth */
const MOUTH = 20
/** a mouth with a street crossing right over it is at least this far below that street (the tube is 5.4 m high) */
export const CLEAR = 6.5
/** longer than this is not a street tunnel a rider zooms through */
const LONGEST = 2000
/** a footway carrying a tunnel's pavement out of a mouth eases from the pavement's level to its own over this far */
const PAVEMENT_EASE = 40
/** how far out from a mouth a street into it may follow a trench in the ground (`fine`) */
const TRENCH_RUN = 80
/** a pavement belongs to a bore if every point of it is this close to the bore's line */
const BESIDE = 10

export type P = { x: number; z: number }

export function lengths(p: P[]): number[] {
  const c = [0]
  for (let i = 1; i < p.length; i++) c.push(c[i - 1] + Math.hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z))
  return c
}

/** the nearest point of a polyline: its distance along it and how far off it */
export function nearest(line: P[], cum: number[], q: P): { along: number; off: number } {
  let best = { along: 0, off: Infinity }
  for (let i = 1; i < line.length; i++) {
    const a = line[i - 1]
    const dx = line[i].x - a.x
    const dz = line[i].z - a.z
    const l2 = dx * dx + dz * dz || 1e-9
    const t = Math.max(0, Math.min(1, ((q.x - a.x) * dx + (q.z - a.z) * dz) / l2))
    const off = Math.hypot(a.x + dx * t - q.x, a.z + dz * t - q.z)
    if (off < best.off) best = { along: cum[i - 1] + (cum[i] - cum[i - 1]) * t, off }
  }
  return best
}

/**
 * Find the bores among `edges`, give them (and their pavements) mouth-to-mouth heights and `bore: true`. Mutates
 * `edges`; returns the ids made bores. `ground` is the terrain.
 */
export function boreTunnels(edges: TunnelEdge[], ground: (x: number, z: number) => number,
  report?: (name: string, why: string) => void, fine?: (x: number, z: number) => number,
  /** the ground the fill over a bore will see (BORE_COVER), where it is finer than `ground`; NaN where it has none */
  cover?: (x: number, z: number) => number,
  /** where a later pass lays the ground over the fill's (a river band, a deck zone): no cover is asked for there */
  laidLater?: (x: number, z: number) => boolean): Set<number> {
  const done = new Set<number>()
  const isBore = (e: TunnelEdge): boolean => !!e.tunnel && !e.foot && (STREET.has(e.kind ?? '') || BIKE_TUNNELS.has(e.name ?? ''))
  const candidates = edges.filter(isBore)
  const byNode = new Map<number, TunnelEdge[]>()
  for (const e of edges) for (const n of [e.a, e.b]) (byNode.get(n) ?? byNode.set(n, []).get(n)!).push(e)
  const seen = new Set<number>()
  /** the streets at grade the fill over a bore stops at (the bake `streetsAtGrade`, the same ways), built when first asked */
  let over: StreetGrade | null = null
  const streetsOver = (): StreetGrade => {
    if (!over) { over = new StreetGrade(); for (const o of edges) if (!o.cut && !o.bore && !o.tunnel && !o.bridge && !o.foot && o.heights?.length) over.add(o as Parameters<StreetGrade['add']>[0]) }
    return over
  }
  /** the streets into a lowered mouth, sloped down to it: straight from their far end, over at most 60 m */
  const approach = (node: number, y: number): void => {
    for (const o of byNode.get(node) ?? []) {
      if (o.tunnel || (o.layer ?? 0) < 0 || !o.heights?.length) continue
      const p = unpackPoints(o.points)
      const c = lengths(p)
      const Lo = c[c.length - 1]
      const fromA = o.a === node
      const far = fromA ? o.heights[o.heights.length - 1] : o.heights[0]
      const run = Math.min(60, Lo)
      // a scrap of street at the mouth (Stockton's is 2 m) is simply lowered whole
      if (Lo < 15) { o.heights = o.heights.map((h) => Math.round(Math.min(h, y) * 100) / 100); continue }
      o.heights = o.heights.map((h, i) => {
        const d = fromA ? c[i] : Lo - c[i]
        if (d > run) return h
        const target = y + (far - y) * (d / run)
        return Math.round(Math.min(h, target) * 100) / 100
      })
    }
  }

  for (const start of candidates) {
    if (seen.has(start.id)) continue
    // the chain: every bore candidate joined to this one end to end
    const chain: TunnelEdge[] = []
    const todo = [start]
    seen.add(start.id)
    while (todo.length) {
      const e = todo.pop()!
      chain.push(e)
      for (const n of [e.a, e.b]) for (const o of byNode.get(n) ?? []) if (isBore(o) && !seen.has(o.id)) { seen.add(o.id); todo.push(o) }
    }
    // its mouths: the nodes only one of its edges reaches
    const count = new Map<number, number>()
    for (const e of chain) for (const n of [e.a, e.b]) count.set(n, (count.get(n) ?? 0) + 1)
    const mouths = [...count].filter(([, c]) => c === 1).map(([n]) => n)
    const name = (start as { name?: string }).name ?? `tunnel ${start.id}`
    if (mouths.length !== 2) { report?.(name, `${mouths.length} mouths`); continue }
    // walked from one mouth to the other, as one polyline
    const line: P[] = []
    const order: { e: TunnelEdge; reversed: boolean; from: number }[] = []
    let node = mouths[0]
    const used = new Set<number>()
    for (let guard = 0; guard < chain.length; guard++) {
      const e = chain.find((c) => !used.has(c.id) && (c.a === node || c.b === node))
      if (!e) break
      used.add(e.id)
      const reversed = e.b === node
      const p = unpackPoints(e.points)
      const pts = reversed ? [...p].reverse() : p
      order.push({ e, reversed, from: line.length === 0 ? 0 : line.length - 1 })
      line.push(...(line.length === 0 ? pts : pts.slice(1)))
      node = reversed ? e.a : e.b
    }
    if (used.size !== chain.length || node !== mouths[1]) { report?.(name, 'not one chain end to end'); continue }
    const cum = lengths(line)
    const L = cum[cum.length - 1]
    if (L > LONGEST || L < 30) { report?.(name, `${Math.round(L)} m long`); continue }
    // the mouths' heights: where the streets outside meet them (their own profile at that node), else the ground
    const at = (n: number, p: P): number => {
      for (const o of byNode.get(n) ?? []) {
        if (o.tunnel || !o.heights?.length) continue
        return o.a === n ? o.heights[0] : o.heights[o.heights.length - 1]
      }
      return ground(p.x, p.z)
    }
    /*
     * A STREET IN A TRENCH (2026-10-14, Broadway's west approach): a street's level is the highest ground across its
     * corridor, which in a walled trench is the BANK, so the road into the mouth floated 4 m over the trench floor,
     * the mouth was set at the bank's level, and the bridge over the trench (Hyde Street) was lifted to clear a road
     * that was not there. Where the fine ground along a street into a mouth (the lidar's, in a lidar zone) lies well
     * below its profile, the street follows it down — over its last TRENCH_RUN metres to the mouth only.
     */
    if (fine) for (const n of mouths) {
      for (const o of byNode.get(n) ?? []) {
        if (o.tunnel || (o.layer ?? 0) < 0 || !o.heights?.length) continue
        const p = unpackPoints(o.points)
        const c = lengths(p)
        const Lo = c[c.length - 1]
        const fromA = o.a === n
        const floor = p.map((q, i) => ({ i, d: fromA ? c[i] : Lo - c[i], g: fine(q.x, q.z) }))
        // (NaN: no trustworthy ground there — outside the lidar, the bake says)
        const deep = floor.filter((f) => f.d <= TRENCH_RUN && Number.isFinite(f.g) && f.g < o.heights![f.i] - 1.5)
        if (deep.length < 2) continue
        const before = o.heights.slice()
        o.heights = o.heights.map((h, i) => (floor[i].d <= TRENCH_RUN && Number.isFinite(floor[i].g) ? Math.round(Math.min(h, floor[i].g + 0.2) * 100) / 100 : h))
        // (under a bridge the lidar has no ground — the street over it, not the trench, or nothing: there the floor is
        //  the line between the lowered points either side, else the road humped 2 m under Hyde Street)
        const low = floor.filter((f) => f.d <= TRENCH_RUN && o.heights![f.i] < before[f.i] - 0.5).sort((a, b) => a.d - b.d)
        for (const f of floor) {
          if (f.d > TRENCH_RUN) continue
          const lo = [...low].reverse().find((q) => q.d < f.d), hi = low.find((q) => q.d > f.d)
          if (!lo || !hi) continue
          const t = (f.d - lo.d) / (hi.d - lo.d || 1)
          const line = o.heights[lo.i] + (o.heights[hi.i] - o.heights[lo.i]) * t
          if (o.heights[f.i] > line + 0.3) o.heights[f.i] = Math.round(line * 100) / 100
        }
        // (no step where the run ends: eased back up over the next 20 m)
        for (const f of floor) if (f.d > TRENCH_RUN && f.d < TRENCH_RUN + 20) {
          const edge = floor.filter((q) => q.d <= TRENCH_RUN).sort((a, b) => b.d - a.d)[0]
          if (edge) { const t = (f.d - TRENCH_RUN) / 20; o.heights[f.i] = Math.round((o.heights[edge.i] + (before[f.i] - o.heights[edge.i]) * t) * 100) / 100 }
        }
        report?.(name, `the street into a mouth follows its trench: ${deep.length} points lowered up to ${Math.max(...deep.map((f) => before[f.i] - f.g)).toFixed(1)} m`)
      }
    }
    let y0 = at(mouths[0], line[0])
    let y1 = at(mouths[1], line[line.length - 1])
    /*
     * A STREET OVER THE MOUTH (the Stockton Tunnel's south portal is right under Bush Street, 2026-09-29): the mouth
     * is at least CLEAR below it, whatever the ground data says — at 3.8 m under Bush the tube's crown came up
     * through the street and the trees on it. The street leading in is sloped down to meet it (`approach`).
     */
    const over = (i: number, dir: 1 | -1): number => {
      let top = -Infinity
      for (const o of edges) {
        if (o.tunnel || o.foot || (o.layer ?? 0) < 0 || !o.heights?.length || o.a === mouths[0] || o.b === mouths[0]
          || o.a === mouths[1] || o.b === mouths[1]) continue
        const op = unpackPoints(o.points)
        const ocum = lengths(op)
        // where it crosses the first 20 m of the bore, from this mouth
        for (let d = 0; d <= 20; d += 2) {
          const q = nearestPoint(line, cum, dir > 0 ? d : L - d)
          const n = nearest(op, ocum, q)
          if (n.off > 3) continue
          const k = Math.min(o.heights.length - 1, Math.round((n.along / (ocum[ocum.length - 1] || 1)) * (o.heights.length - 1)))
          top = Math.max(top, o.heights[k])
        }
      }
      return top
    }
    const low0 = over(0, 1) - CLEAR
    const low1 = over(line.length - 1, -1) - CLEAR
    const lowered: [number, number][] = []
    if (Number.isFinite(low0) && y0 > low0) { y0 = low0; lowered.push([mouths[0], y0]) }
    if (Number.isFinite(low1) && y1 > low1) { y1 = low1; lowered.push([mouths[1], y1]) }
    const y = (d: number): number => y0 + (y1 - y0) * (L > 0 ? d / L : 0)
    // under a hill: the ground over the line all the way along, away from the mouths, and well over it somewhere
    let covered = true
    let peak = -Infinity
    for (let d = 0; d <= L; d += 10) { const q = nearestPoint(line, cum, d); peak = Math.max(peak, ground(q.x, q.z) - y(d)) }
    // (a known bike tunnel is a tunnel whatever the ground says: the Tuileries' quay is low on the coarse ground, and
    //  the fill in the bake raises the ground over its crown)
    const known = BIKE_TUNNELS.has(name)
    if (known) report?.(name, `the street is a known bike tunnel, ridden with at most ${peak.toFixed(1)} m of ground over it`)
    else if (peak < (UNDER_A_BUILDING.has(name) ? SHALLOW_PEAK : PEAK)) { report?.(name, `not under a hill: at most ${peak.toFixed(1)} m of ground over it`); continue }
    for (let i = 0; i < line.length && covered && !known; i++) {
      if (cum[i] < MOUTH || cum[i] > L - MOUTH) continue
      if (ground(line[i].x, line[i].z) - y(cum[i]) < COVER) { covered = false; report?.(name, `only ${(ground(line[i].x, line[i].z) - y(cum[i])).toFixed(1)} m of ground over it ${Math.round(cum[i])} m in`) }
    }
    // (and between the vertices, every 10 m)
    for (let d = MOUTH; d <= L - MOUTH && covered && !known; d += 10) {
      const q = nearestPoint(line, cum, d)
      if (ground(q.x, q.z) - y(d) < COVER) { covered = false; report?.(name, `only ${(ground(q.x, q.z) - y(d)).toFixed(1)} m of ground over it ${Math.round(d)} m in`) }
    }
    if (!covered) continue
    /*
     * DEEP ENOUGH (BORE_COVER): the dip under the straight line that keeps the cover, as the smallest dip over every sample's need
     * whose grade stays within BORE_GRADE — a forward and a backward pass — and none at the mouths themselves.
     */
    const coverAt = (x: number, z: number): number => { const a = ground(x, z), b = cover ? cover(x, z) : NaN; return Number.isFinite(b) ? Math.max(a, b) : a }
    const half = Math.max(...order.map(({ e }) => (e.width ?? 6) / 2 + Math.max(e.walk ?? 0, 0.6))) + BORE_HALF_PAD
    const ns = Math.max(1, Math.ceil(L / BORE_STEP)), ds = Array.from({ length: ns + 1 }, (_, i) => (i * L) / ns)
    const dip = ds.map((d) => {
      if (d < BORE_INSET || d > L - BORE_INSET) return 0
      const q = nearestPoint(line, cum, d), q2 = nearestPoint(line, cum, Math.min(L, d + 1)), q1 = nearestPoint(line, cum, Math.max(0, d - 1))
      const tl = Math.hypot(q2.x - q1.x, q2.z - q1.z) || 1, nx = -(q2.z - q1.z) / tl, nz = (q2.x - q1.x) / tl
      // (the lowest ground the fill would raise: not where a street at grade runs over the bore, where the fill stops at the street
      //  and the tube is only drawn from inside — the Tunnel des Tuileries under the upper quay, less than 6 m over its lower one)
      let g = Infinity
      for (const s of [0, half, -half]) {
        const x = q.x + nx * s, z = q.z + nz * s
        if (laidLater?.(x, z) || streetsOver().at(x, z) !== null) continue
        const v = coverAt(x, z); if (Number.isFinite(v)) g = Math.min(g, v)
      }
      return Number.isFinite(g) ? Math.max(0, y(d) + BORE_COVER - g) : 0
    })
    const need = [...dip]
    for (let i = 1; i <= ns; i++) dip[i] = Math.max(dip[i], dip[i - 1] - BORE_GRADE * (ds[i] - ds[i - 1]))
    for (let i = ns - 1; i >= 0; i--) dip[i] = Math.max(dip[i], dip[i + 1] - BORE_GRADE * (ds[i + 1] - ds[i]))
    // (none at the mouths, and near one no more than BORE_MOUTH_GRADE of it: what the ground asks for beyond that is the portal's
    //  face, the fill's to make — the ground just inside a mouth is never 6 m over the road)
    for (let i = 0; i <= ns; i++) dip[i] = Math.min(dip[i], BORE_MOUTH_GRADE * Math.min(ds[i], L - ds[i]))
    const deepest = Math.max(...dip)
    let short = 0, shortAt = 0
    for (let i = 0; i <= ns; i++) if (need[i] - dip[i] > short) { short = need[i] - dip[i]; shortAt = ds[i] }
    const straight = y
    const yd = (d: number): number => {
      const f = Math.max(0, Math.min(ns, (d / (L || 1)) * ns)), i = Math.min(ns - 1, Math.floor(f))
      return straight(d) - (dip[i] + (dip[i + 1] - dip[i]) * (f - i))
    }
    if (deepest > 0.05) report?.(name, `the street is a bore dipped up to ${deepest.toFixed(1)} m under its straight line to keep ${BORE_COVER} m of ground over it${short > 0.3 ? ` (still ${short.toFixed(1)} m short ${Math.round(Math.min(shortAt, L - shortAt))} m from a mouth: the fill's)` : ''}`)
    // (only now, a bore for certain, are the streets into a lowered mouth sloped down to it)
    for (const [n, y] of lowered) approach(n, y)
    /*
     * A STUB OF CARRIAGEWAY from a mouth to where only footways go is a footway (2026-10-15, Broadway's west mouth:
     * OSM's 6 m of "Broadway, primary" from the mouth north to the node where the tunnel's pavement meets the sidewalk
     * outside, drawn 9.2 m wide across the mouth — a dark slab slicing the left arch).
     */
    for (const n of mouths) for (const o of byNode.get(n) ?? []) {
      if (o.tunnel || o.foot || (o.layer ?? 0) < 0) continue
      const far = o.a === n ? o.b : o.a
      const p = unpackPoints(o.points)
      const len = lengths(p)[p.length - 1]
      if (len >= 12 || !(byNode.get(far) ?? []).every((x) => x === o || x.foot)) continue
      o.foot = true
      o.kind = 'footway'
      o.width = 3
      o.walk = 0
      report?.(name, `the street into a mouth: a ${len.toFixed(0)} m stub of carriageway to the pavements only, made a footway`)
    }
    // and every street into either mouth is in a CUT: drawn at its own level, below the ground beside it
    for (const n of mouths) for (const o of byNode.get(n) ?? []) if (!o.tunnel && (o.layer ?? 0) >= 0) o.cut = true

    // (each edge's heights in its own point order: `nearest` measures along from mouth 0 whichever way it runs)
    for (const { e } of order) {
      const p = unpackPoints(e.points)
      e.heights = p.map((q) => Math.round(yd(nearest(line, cum, q).along) * 100) / 100)
      e.bore = true
      done.add(e.id)
    }
    // its pavements: tunnel footways lying along it
    for (const f of edges) {
      if (!f.tunnel || !f.foot || f.bore) continue
      const p = unpackPoints(f.points)
      const near = p.map((q) => nearest(line, cum, q))
      // (its two ends a little further: at a mouth a pavement turns to meet the sidewalk outside — Broadway's south one
      //  ends 11 m off the line, and left out it was a footway over the top of the hill, 15 m above the tunnel)
      if (near.some((n, i) => n.off > (i === 0 || i === near.length - 1 ? BESIDE + 6 : BESIDE))) continue
      f.heights = near.map((n) => Math.round(yd(n.along) * 100) / 100)
      f.bore = true
      done.add(f.id)
      /*
       * …and the footway carrying a pavement on OUT of the mouth starts where the pavement ends (2026-10-15, Broadway's
       * west mouth: the pavement inside ended at the mouth's level, the sidewalk outside began 4 m higher, at its own,
       * and its first metres stood in the air across the portal), easing back to its own over PAVEMENT_EASE metres.
       */
      for (const end of [f.a, f.b]) {
        const hEnd = end === f.a ? f.heights[0] : f.heights[f.heights.length - 1]
        for (const o of byNode.get(end) ?? []) {
          if (o === f || o.tunnel || !o.foot || !o.heights?.length) continue
          const op = unpackPoints(o.points)
          const oc = lengths(op)
          const OL = oc[oc.length - 1]
          const fromA = o.a === end
          // (in a trench it is the trench's sidewalk: down to the floor first, as the street beside it is)
          if (fine) o.heights = o.heights.map((h, i) => {
            const d = fromA ? oc[i] : OL - oc[i]
            const g = fine(op[i].x, op[i].z)
            return d <= TRENCH_RUN && Number.isFinite(g) && g < h - 1.5 ? Math.round((g + 0.2) * 100) / 100 : h
          })
          const start = fromA ? o.heights[0] : o.heights[o.heights.length - 1]
          if (Math.abs(start - hEnd) < 0.3) continue
          o.heights = o.heights.map((h, i) => {
            const d = fromA ? oc[i] : OL - oc[i]
            if (d >= PAVEMENT_EASE) return h
            const t = d / PAVEMENT_EASE
            return Math.round((hEnd + (h - hEnd) * t) * 100) / 100
          })
        }
      }
    }
  }
  return done
}

export function nearestPoint(line: P[], cum: number[], d: number): P {
  let i = 1
  while (i < line.length - 1 && cum[i] < d) i++
  const t = Math.max(0, Math.min(1, (d - cum[i - 1]) / (cum[i] - cum[i - 1] || 1)))
  return { x: line[i - 1].x + (line[i].x - line[i - 1].x) * t, z: line[i - 1].z + (line[i].z - line[i - 1].z) * t }
}
