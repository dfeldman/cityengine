/** The bed of a railway: its line, its slope, the holes in it, and the posts of the ground that it sets. */
import { type PackedRail, packPoints, unpackPoints } from '../../../src/city/package.ts'
import { STRAIGHT, nodeKey } from './rail-viaducts.ts'
import type { Pt } from './rails-over-streets.ts'

/*
 * ---- THE TRACK'S OWN LEVEL
 *
 * A railway does not dip 7 m in 30 m. Where its line does, that is the hole in bare earth under a bridge, and OSM's `bridge=yes` stops where the mapper stopped: at Pantin (48.8979, 2.3832) the way
 * after the Est's bridge starts in the middle of the hole, 19.4 m on the bank and 12.1 m at its end. Nor does it hump: that is a deck over it the survey kept. So each line's level is its ground's,
 * through a wide median and limited to a railway's grade; a run standing well clear of the ground with a rim both sides is a deck, tagged or not; and the ground under the rest is laid to the level.
 */

/** how far along a line its ground is read for its level, either way */
const BED_REACH = 60
/** a railway's steepest (the RER's ramps into their tunnels are about this; a street's hole is far past it) */
const BED_GRADE = 0.04
/**
 * …and a tram's, which climbs the street it runs in (2026-11-27, Boulevard Victor at the Porte de Versailles: the T3a comes down
 * from the Porte de Vanves 27 m in 800 m, steeper than 4 % for stretches, and held to a railway's grade its bed stood 5.8 m over the
 * boulevard at the foot of the slope, the ground heaped up to it in a ridge along the track). A street's hole is still far past it.
 */
const BED_GRADE_TRAM = 0.1
/** the line sampled this often */
const BED_STEP = 4
/** a run this far under the level, with a rim both sides, is a deck: the ground has the hole under a bridge */
const HOLE_DEEP = 2.5
/** …from where the ground comes back to within this of the level */
const HOLE_RIM = 0.7
/**
 * …and no longer than this: longer is a valley. (Was 150; 2026-11-27, the Petite Ceinture by the Porte de Versailles crosses ~180 m of
 * flat streets on a viaduct OSM tags only `layer=1`, and taken for a valley its bed heaped an 8 m bank along it over the streets.)
 */
const HOLE_LONG = 300
/** …and at least this long, or it is a culvert's dimple */
const HOLE_SHORT = 8
/** a line this short takes its level from the longer line beside it (a crossover's window is all hole) */
const BED_SHORT = 150
const BED_BESIDE = 20
/** a track within this of another's deck (metres), its level within DECK_LEVEL of the deck's, is on that deck (two tracks over one viaduct) */
const DECK_BESIDE = 10
const DECK_LEVEL = 3
/** the ground's posts within this of a line go to its level */
const BED_WIDE = 6

export interface Line { ways: { r: PackedRail; flip: boolean; s0: number; s1: number }[]; pts: Pt[]; cum: number[] }

/**
 * The lines through the yards: ways joined end to end, at a junction the two that run straightest through it. The rest of a junction are branches of their own.
 */
function railLines(rails: PackedRail[]): Line[] {
  type End = { r: PackedRail; end: 0 | 1; dx: number; dz: number; mate?: End }
  const at = new Map<string, End[]>()
  const endsOf = new Map<PackedRail, [End, End]>()
  for (const r of rails) {
    const p = r.points, n = p.length
    const out = (x0: number, z0: number, x1: number, z1: number): [number, number] => { const L = Math.hypot(x1 - x0, z1 - z0) || 1; return [(x1 - x0) / L, (z1 - z0) / L] }
    const [ax, az] = out(p[0], p[1], p[2], p[3]), [bx, bz] = out(p[n - 2], p[n - 1], p[n - 4], p[n - 3])
    const a: End = { r, end: 0, dx: ax, dz: az }, b: End = { r, end: 1, dx: bx, dz: bz }
    endsOf.set(r, [a, b])
    for (const [e, x, z] of [[a, p[0], p[1]], [b, p[n - 2], p[n - 1]]] as const) (at.get(nodeKey(x, z)) ?? at.set(nodeKey(x, z), []).get(nodeKey(x, z))!).push(e)
  }
  for (const list of at.values()) {
    const pairs: { a: End; b: End; dot: number }[] = []
    for (let i = 0; i < list.length; i++) for (let j = i + 1; j < list.length; j++) {
      if (list[i].r === list[j].r || !!list[i].r.disused !== !!list[j].r.disused || list[i].r.kind !== list[j].r.kind) continue
      const dot = list[i].dx * list[j].dx + list[i].dz * list[j].dz
      if (dot < -0.8) pairs.push({ a: list[i], b: list[j], dot })
    }
    pairs.sort((p, q) => p.dot - q.dot)
    for (const { a, b } of pairs) if (!a.mate && !b.mate) { a.mate = b; b.mate = a }
  }
  const used = new Set<PackedRail>()
  const lines: Line[] = []
  for (const r of rails) {
    if (used.has(r)) continue
    used.add(r)
    const order: { r: PackedRail; flip: boolean }[] = [{ r, flip: false }]
    const [a0, b0] = endsOf.get(r)!
    for (let e = b0.mate; e && !used.has(e.r); ) {
      used.add(e.r)
      order.push({ r: e.r, flip: e.end === 1 })
      e = endsOf.get(e.r)![e.end === 1 ? 0 : 1].mate
    }
    for (let e = a0.mate; e && !used.has(e.r); ) {
      used.add(e.r)
      order.unshift({ r: e.r, flip: e.end === 0 })
      e = endsOf.get(e.r)![e.end === 1 ? 0 : 1].mate
    }
    const pts: Pt[] = []
    const ways: Line['ways'] = []
    const cum: number[] = []
    let run = 0
    for (const w of order) {
      const q = unpackPoints(w.r.points)
      if (w.flip) q.reverse()
      const s0 = run
      q.forEach((p, i) => {
        if (i === 0 && pts.length) return
        if (pts.length) run += Math.hypot(p.x - pts[pts.length - 1].x, p.z - pts[pts.length - 1].z)
        pts.push(p)
        cum.push(run)
      })
      ways.push({ ...w, s0, s1: run })
    }
    lines.push({ ways, pts, cum })
  }
  return lines
}

export const sampleLine = (l: Line, s: number): Pt => {
  let lo = 0, hi = l.cum.length - 1
  while (hi - lo > 1) { const m = (lo + hi) >> 1; if (l.cum[m] <= s) lo = m; else hi = m }
  const t = (s - l.cum[lo]) / ((l.cum[hi] - l.cum[lo]) || 1)
  return { x: l.pts[lo].x + (l.pts[hi].x - l.pts[lo].x) * t, z: l.pts[lo].z + (l.pts[hi].z - l.pts[lo].z) * t }
}

/** the level at each sample, given the ground at each and which samples the way itself calls a bridge */
function bedProfile(g: number[], tagged: boolean[], step = BED_STEP, grade = BED_GRADE): number[] {
  const n = g.length
  const reach = Math.round(BED_REACH / step)
  const b = new Array<number>(n).fill(NaN)
  for (let i = 0; i < n; i++) {
    const w: number[] = []
    for (let k = Math.max(0, i - reach); k <= Math.min(n - 1, i + reach); k++) if (!tagged[k]) w.push(g[k])
    if (w.length >= 3) { w.sort((p, q) => p - q); b[i] = w[w.length >> 1] }
  }
  // (a long run of bridge has no ground of its own in the window: between the levels either side)
  let last = -1
  for (let i = 0; i <= n; i++) {
    if (i < n && Number.isNaN(b[i])) continue
    if (i - last > 1) for (let k = last + 1; k < i; k++) {
      if (last < 0 && i >= n) b[k] = g[k]
      else if (last < 0) b[k] = b[i]
      else if (i >= n) b[k] = b[last]
      else b[k] = b[last] + ((b[i] - b[last]) * (k - last)) / (i - last)
    }
    last = i
  }
  // the grade: a level can only fall so fast either way, so a hole wider than the window fills from its rims
  for (let i = 1; i < n; i++) b[i] = Math.max(b[i], b[i - 1] - grade * step)
  for (let i = n - 2; i >= 0; i--) b[i] = Math.max(b[i], b[i + 1] - grade * step)
  return b
}

/** which samples are a deck: `tagged`, and each run standing clear of the ground with a rim either side, from rim to rim */
function holeRuns(g: number[], b: number[], step = BED_STEP, long = HOLE_LONG): boolean[] {
  const n = g.length
  const deck = new Array<boolean>(n).fill(false)
  for (let i = 0; i < n; i++) {
    if (deck[i] || b[i] - g[i] < HOLE_DEEP) continue
    let a = i, e = i
    while (a > 0 && b[a] - g[a] >= HOLE_RIM) a--
    while (e < n - 1 && b[e] - g[e] >= HOLE_RIM) e++
    const rims = b[a] - g[a] < HOLE_RIM && b[e] - g[e] < HOLE_RIM
    const L = (e - a) * step
    if (rims && L <= long && L >= HOLE_SHORT) for (let k = a; k <= e; k++) deck[k] = true
    i = e
  }
  return deck
}

/**
 * Each track's level, and its bridges from it. Returns the ways cut into pieces (a deck with its heights; the open pieces lying on the ground; a long tagged viaduct left for `liftViaducts`) and
 * the level to lay the ground's posts to.
 */
/** Whether a point is under one of these buildings' roofs (standing on the ground): a 50 m grid of their rings. */
export function roofedBy(buildings: { ring: number[]; minHeight?: number }[], cell = 50): (x: number, z: number) => boolean {
  const grid = new Map<string, number[][]>()
  for (const b of buildings) {
    if ((b.minHeight ?? 0) > 3 || b.ring.length < 6) continue
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (let i = 0; i < b.ring.length; i += 2) { x0 = Math.min(x0, b.ring[i]); x1 = Math.max(x1, b.ring[i]); z0 = Math.min(z0, b.ring[i + 1]); z1 = Math.max(z1, b.ring[i + 1]) }
    for (let cx = Math.floor(x0 / cell); cx <= Math.floor(x1 / cell); cx++) for (let cz = Math.floor(z0 / cell); cz <= Math.floor(z1 / cell); cz++) {
      const k = `${cx},${cz}`; (grid.get(k) ?? grid.set(k, []).get(k)!).push(b.ring)
    }
  }
  return (x, z) => (grid.get(`${Math.floor(x / cell)},${Math.floor(z / cell)}`) ?? []).some((r) => {
    let o = false
    for (let i = 0, j = r.length - 2; i < r.length; j = i, i += 2) if ((r[i + 1] > z) !== (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o
    return o
  })
}

interface BedOptions {
  /** a railway's and a tram's steepest */
  grades?: { rail: number; tram: number }
  /** the longest run standing clear of the ground that is a deck rather than a valley */
  holeLong?: number
  /** under a roof: the lidar never saw the ground there, so its samples are not a level (a station hall's) */
  roofed?: (x: number, z: number) => boolean
}
export function bedLines(rails: PackedRail[], ground: (x: number, z: number) => number, nextId: () => number, opts: BedOptions = {}): { rails: PackedRail[]; beds: { x: number; z: number; y: number }[]; holes: number; decks: number; levelled: Set<PackedRail> } {
  // (a tram's own way too: the T2 runs on the old Moulineaux line's banks, with the same holes in them, and it had every one of these faults)
  const on = (r: PackedRail): boolean => (r.kind === 'rail' || r.kind === 'tram') && !r.funicular
  const mine = rails.filter(on)
  const out: PackedRail[] = rails.filter((r) => !on(r))
  const lines = railLines(mine)
  const levelled = new Set<PackedRail>()
  const beds: { x: number; z: number; y: number }[] = []
  const grades = opts.grades ?? { rail: BED_GRADE, tram: BED_GRADE_TRAM }, holeLong = opts.holeLong ?? HOLE_LONG
  type S = { ss: number[]; pts: Pt[]; g: number[]; tagged: boolean[]; blind: boolean[]; b: number[]; grade: number }
  const data = new Map<Line, S>()
  // the long lines first
  for (const l of lines) {
    const L = l.cum[l.cum.length - 1]
    const n = Math.max(2, Math.round(L / BED_STEP) + 1)
    const ss: number[] = [], pts: Pt[] = [], g: number[] = [], tagged: boolean[] = [], blind: boolean[] = []
    for (let i = 0; i < n; i++) {
      const s = (L * i) / (n - 1), q = sampleLine(l, s)
      ss.push(s); pts.push(q); g.push(ground(q.x, q.z))
      tagged.push(l.ways.some((w) => w.r.bridge && s >= w.s0 && s <= w.s1))
      // (a sample with no ground of its own, a bridge's or a roof's, is left out of the level's median)
      blind.push(tagged[i] || !!opts.roofed?.(q.x, q.z))
    }
    const big = L >= BED_SHORT
    // (a line all of tram track climbs as its street does)
    const grade = l.ways.every((w) => w.r.kind === 'tram') ? grades.tram : grades.rail
    data.set(l, { ss, pts, g, tagged, blind, grade, b: big ? bedProfile(g, blind, L / (n - 1), grade) : [] })
  }
  const CELL = 30
  const grid = new Map<string, { x: number; z: number; y: number }[]>()
  for (const [l, d] of data) {
    if (!d.b.length) continue
    void l
    d.pts.forEach((p, i) => { const k = `${Math.floor(p.x / CELL)},${Math.floor(p.z / CELL)}`; (grid.get(k) ?? grid.set(k, []).get(k)!).push({ x: p.x, z: p.z, y: d.b[i] }) })
  }
  const besideLevel = (x: number, z: number): number | null => {
    const cx = Math.floor(x / CELL), cz = Math.floor(z / CELL)
    let best: number | null = null, bd = BED_BESIDE
    for (let a = -1; a <= 1; a++) for (let c = -1; c <= 1; c++) for (const q of grid.get(`${cx + a},${cz + c}`) ?? []) {
      const d = Math.hypot(q.x - x, q.z - z)
      if (d < bd) { bd = d; best = q.y }
    }
    return best
  }
  let holes = 0, decks = 0
  // each line's level and its decks first, so a track beside another's deck can be one too
  const runs = new Map<Line, boolean[]>()
  for (const l of lines) {
    const d = data.get(l)!
    const L = l.cum[l.cum.length - 1]
    if (!d.b.length) {
      const near = d.pts.map((p) => besideLevel(p.x, p.z))
      const known = near.filter((v) => v !== null).length
      // (a short line alone is its own: its ground, straightened between its ends only by the same rule)
      d.b = known >= near.length / 2 ? near.map((v, i) => v ?? d.g[i]) : bedProfile(d.g, d.blind, L / Math.max(1, d.g.length - 1), d.grade)
    }
    runs.set(l, holeRuns(d.g, d.b, L / Math.max(1, d.g.length - 1), holeLong))
  }
  /*
   * A TRACK BESIDE A DECK (2026-11-27, the Petite Ceinture's viaduct by the Porte de Versailles): two tracks cross it side by side, and OSM
   * starts the second in the middle of the span, so it has no bank at that end and `holeRuns` never called it a deck; its bed heaped an 8 m
   * bank under the viaduct. A sample clear of the ground beside another line's deck, at its level, is on that deck.
   */
  {
    const deckGrid = new Map<string, { x: number; z: number; y: number }[]>()
    for (const l of lines) {
      const d = data.get(l)!, run = runs.get(l)!
      d.pts.forEach((p, i) => { if (run[i] || d.tagged[i]) { const k = `${Math.floor(p.x / CELL)},${Math.floor(p.z / CELL)}`; (deckGrid.get(k) ?? deckGrid.set(k, []).get(k)!).push({ x: p.x, z: p.z, y: d.b[i] }) } })
    }
    for (const l of lines) {
      const d = data.get(l)!, run = runs.get(l)!
      d.pts.forEach((p, i) => {
        if (run[i] || d.tagged[i] || d.b[i] - d.g[i] < HOLE_RIM) return
        const cx = Math.floor(p.x / CELL), cz = Math.floor(p.z / CELL)
        for (let a = -1; a <= 1 && !run[i]; a++) for (let c = -1; c <= 1 && !run[i]; c++) for (const q of deckGrid.get(`${cx + a},${cz + c}`) ?? []) {
          if (Math.hypot(q.x - p.x, q.z - p.z) <= DECK_BESIDE && Math.abs(q.y - d.b[i]) <= DECK_LEVEL) { run[i] = true; break }
        }
      })
    }
  }
  for (const l of lines) {
    const d = data.get(l)!
    const L = l.cum[l.cum.length - 1]
    const run = runs.get(l)!
    const deckAt = (i: number): boolean => run[i] || d.tagged[i]
    // a tagged run too long to be a bank-to-bank deck goes on as a viaduct, its way whole
    const longTagged = new Set<PackedRail>()
    {
      let i = 0
      while (i < d.ss.length) {
        if (!d.tagged[i]) { i++; continue }
        let e = i
        while (e + 1 < d.ss.length && d.tagged[e + 1]) e++
        if (d.ss[e] - d.ss[i] >= STRAIGHT) for (const w of l.ways) if (w.r.bridge && w.s1 >= d.ss[i] && w.s0 <= d.ss[e]) longTagged.add(w.r)
        i = e + 1
      }
    }
    const levelAt = (s: number): number => {
      const u = (s / (L || 1)) * (d.ss.length - 1), i = Math.min(d.ss.length - 2, Math.floor(u))
      return d.b[i] + (d.b[i + 1] - d.b[i]) * (u - i)
    }
    // the ground's posts go to the level: every sample not on a deck
    const viaductAt = (s: number): boolean => l.ways.some((w) => longTagged.has(w.r) && s >= w.s0 && s <= w.s1)
    d.ss.forEach((s, i) => { if (!deckAt(i) && !viaductAt(s)) beds.push({ x: d.pts[i].x, z: d.pts[i].z, y: d.b[i] }) })
    // each way, cut wherever deck and open change along it
    for (const w of l.ways) {
      if (longTagged.has(w.r)) { out.push(w.r); continue }
      const ptsOf = unpackPoints(w.r.points)
      if (w.flip) ptsOf.reverse()
      const local = [0]
      for (let i = 1; i < ptsOf.length; i++) local.push(local[i - 1] + Math.hypot(ptsOf[i].x - ptsOf[i - 1].x, ptsOf[i].z - ptsOf[i - 1].z))
      const Lw = local[local.length - 1]
      const cuts: { from: number; to: number; deck: boolean }[] = []
      for (let i = 0; i < d.ss.length - 1; i++) {
        const a = Math.max(d.ss[i], w.s0) - w.s0, e = Math.min(d.ss[i + 1], w.s1) - w.s0
        if (e <= a) continue
        const dk = deckAt(i) && deckAt(i + 1)
        const last = cuts[cuts.length - 1]
        if (last && last.deck === dk) last.to = e
        else cuts.push({ from: a, to: e, deck: dk })
      }
      if (!cuts.length) cuts.push({ from: 0, to: Lw, deck: !!w.r.bridge })
      // (a sliver of a piece goes to its neighbour)
      for (let i = cuts.length - 1; i > 0; i--) if (cuts[i].to - cuts[i].from < 2) { cuts[i - 1].to = cuts[i].to; cuts.splice(i, 1) }
      if (cuts.length > 1 && cuts[0].to - cuts[0].from < 2) { cuts[1].from = cuts[0].from; cuts.shift() }
      let first = true
      for (const c of cuts) {
        const at = (u: number): Pt => {
          let i = 1
          while (i < local.length - 1 && local[i] < u) i++
          const t = (u - local[i - 1]) / ((local[i] - local[i - 1]) || 1)
          return { x: ptsOf[i - 1].x + (ptsOf[i].x - ptsOf[i - 1].x) * t, z: ptsOf[i - 1].z + (ptsOf[i].z - ptsOf[i - 1].z) * t }
        }
        const q: Pt[] = [at(c.from)]
        const us = [c.from]
        for (let i = 0; i < ptsOf.length; i++) if (local[i] > c.from + 0.01 && local[i] < c.to - 0.01) { q.push(ptsOf[i]); us.push(local[i]) }
        q.push(at(c.to)); us.push(c.to)
        if (w.flip) { q.reverse(); us.reverse() }
        const { bridge: _b, heights: _h, ...base } = w.r
        const piece: PackedRail = { ...base, id: first ? w.r.id : nextId(), points: packPoints(q) }
        first = false
        if (c.deck) {
          piece.bridge = true
          piece.layer ??= 1
          piece.heights = us.map((u) => Math.round(levelAt(w.s0 + u) * 100) / 100)
          levelled.add(piece)
          decks++
          if (!w.r.bridge) holes++
        }
        out.push(piece)
      }
    }
  }
  return { rails: out, beds, holes, decks, levelled }
}

/** The ground's posts on a lattice (`x0 + c * step`) that a track's bed lays flat: nearest track's level within `reach`. */
export function bedPosts(beds: { x: number; z: number; y: number }[], x0: number, z0: number, step: number, reach = BED_WIDE): Map<string, number> {
  const best = new Map<string, { d: number; y: number }>()
  for (const q of beds) {
    const c0 = Math.ceil((q.x - reach - x0) / step), c1 = Math.floor((q.x + reach - x0) / step)
    const r0 = Math.ceil((q.z - reach - z0) / step), r1 = Math.floor((q.z + reach - z0) / step)
    for (let r = r0; r <= r1; r++) for (let c = c0; c <= c1; c++) {
      const d = Math.hypot(x0 + c * step - q.x, z0 + r * step - q.z)
      if (d > reach) continue
      const k = `${c},${r}`, o = best.get(k)
      if (!o || d < o.d) best.set(k, { d, y: q.y })
    }
  }
  const out = new Map<string, number>()
  for (const [k, v] of best) out.set(k, v.y)
  return out
}
