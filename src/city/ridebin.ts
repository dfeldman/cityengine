/**
 * THE RIDE GRAPH AS COLUMNS (docs/MAP-MEMORY.md): typed-array columns in `ride-<mode>.bin`, with a JSON
 * sidecar `ride-<mode>.side.json` for the column table, the dictionaries, and every field that is rare or not a scalar.
 * Paris's bike graph held as JSON objects was 121 MB of retained heap and a ~160 MB peak to load, on a phone whose tab
 * dies at ~384 MB; as columns it is ~46 MB and loads without a parse. Fields are not hard-coded: the encoder looks at
 * every edge key and files it by what it holds:
 *   - boolean everywhere it appears  → a bit in `flags` (presence = true, as in the JSON)
 *   - number on (nearly) every edge  → a Float32 / Int32 / Float64 column (NaN or a sentinel = absent)
 *   - string with few distinct values → a Uint16 dictionary column (0 = absent)
 *   - anything else (arrays, objects, rare fields) → sidecar `extra[edgeIndex][field]`
 * so a new field added to the bake ships with no change here, in the sidecar until it earns a column.
 *
 * points / heights / over are the bulk (FINDINGS.md: 82 of 95 MB) and are never held as objects: each edge's are
 * materialized on first read and dropped again behind a small LRU (`CACHE`).
 */
import type { Point } from './geo.ts'
import type { RideEdge, RideGraph } from './ridegraph.ts'
import type { PackedRideEdge, RideFile } from './ridefile.ts'
import type { Node } from './graph.ts'

/** materialized edges kept at once (the navigator and traffic touch a few hundred near the rider) */
export const CACHE = 4096
/** how many edges' bulk has been built from the columns, and by which getter (window.__rideBin, for tuning CACHE) */
export const RIDE_BIN_STATS = { points: 0, heights: 0, over: 0 }
;(globalThis as { __rideBin?: typeof RIDE_BIN_STATS }).__rideBin = RIDE_BIN_STATS
/** a numeric field on at least this share of edges gets a column; rarer goes to the sidecar */
const COLUMN_SHARE = 0.5
/** a string field with at most this many distinct values gets a dictionary column */
const DICT_MAX = 65535

type Kind = 'f32' | 'f64' | 'i32' | 'u8' | 'u16' | 'u32'
const CTOR = { f32: Float32Array, f64: Float64Array, i32: Int32Array, u8: Uint8Array, u16: Uint16Array, u32: Uint32Array }
interface Col { name: string; kind: Kind; off: number; len: number }
export interface RideSide {
  v: 1
  mode: RideFile['mode']
  edges: number
  cols: Col[]
  /** flag bit order */
  flags: string[]
  /** scalar numeric fields, by column name */
  nums: string[]
  /** dictionary fields: their values, index+1 in the column */
  dicts: Record<string, string[]>
  /** rare / non-scalar fields per edge index */
  extra: Record<number, Record<string, unknown>>
}

const BULK = new Set(['points', 'heights', 'over'])

export function encodeRide(f: RideFile): { bin: ArrayBuffer; side: RideSide } {
  const E = f.edges.length
  // survey the fields
  const seen = new Map<string, { n: number; bool: boolean; num: boolean; int: boolean; str: Set<string> | null }>()
  for (const e of f.edges) for (const [k, v] of Object.entries(e)) {
    if (BULK.has(k) || v === undefined) continue
    const s = seen.get(k) ?? { n: 0, bool: true, num: true, int: true, str: new Set<string>() }
    s.n++
    if (typeof v !== 'boolean') s.bool = false
    if (typeof v !== 'number') s.num = false
    else if (!Number.isInteger(v) || Math.abs(v) > 2 ** 31 - 2) s.int = false
    if (typeof v === 'string' && s.str) { s.str.add(v); if (s.str.size > DICT_MAX) s.str = null } else if (typeof v !== 'string') s.str = null
    seen.set(k, s)
  }
  const flags: string[] = [], nums: string[] = [], dicts: Record<string, string[]> = {}
  for (const [k, s] of seen) {
    if (s.bool && flags.length < 32) flags.push(k)
    else if (s.num && s.n >= COLUMN_SHARE * E) nums.push(k)
    else if (s.str && s.n >= COLUMN_SHARE * E / 10) dicts[k] = [...s.str]
  }
  let P = 0, O = 0
  for (const e of f.edges) { P += e.points.length / 2; O += e.over.length / 3 }

  const arrays: Record<string, { kind: Kind; a: ArrayLike<number> & { [i: number]: number } }> = {}
  const add = (name: string, kind: Kind, n: number) => (arrays[name] = { kind, a: new CTOR[kind](n) }).a
  const flagCol = add('flags', 'u32', E)
  // a boolean the JSON states as false is kept as false (`foot: false` is on two thirds of the edges)
  const falseCol = add('noflags', 'u32', E)
  const numCol = Object.fromEntries(nums.map((k) => [k, add(`n:${k}`, seen.get(k)!.int ? 'i32' : 'f64', E)]))
  const dictCol = Object.fromEntries(Object.keys(dicts).map((k) => [k, add(`d:${k}`, 'u16', E)]))
  const dictIdx = Object.fromEntries(Object.entries(dicts).map(([k, vs]) => [k, new Map(vs.map((v, i) => [v, i + 1]))]))
  const pOff = add('pOff', 'u32', E + 1), px = add('px', 'f32', P), pz = add('pz', 'f32', P), ph = add('ph', 'f32', P)
  const hasH = add('hasH', 'u8', E)
  const oOff = add('oOff', 'u32', E + 1), oId = add('oId', 'f64', O), oRev = add('oRev', 'u8', O), oLen = add('oLen', 'f32', O)
  const extra: RideSide['extra'] = {}
  const INT_ABSENT = -(2 ** 31)
  let p = 0, o = 0
  f.edges.forEach((e, i) => {
    pOff[i] = p; oOff[i] = o
    for (let k = 0; k < e.points.length; k += 2) { px[p] = e.points[k]; pz[p] = e.points[k + 1]; ph[p] = e.heights?.[k / 2] ?? 0; p++ }
    hasH[i] = e.heights ? 1 : 0
    for (let k = 0; k + 2 < e.over.length; k += 3) { oId[o] = e.over[k]; oRev[o] = e.over[k + 1]; oLen[o] = e.over[k + 2]; o++ }
    let fl = 0, nf = 0
    flags.forEach((k, b) => { const v = (e as Record<string, unknown>)[k]; if (v === true) fl |= 1 << b; else if (v === false) nf |= 1 << b })
    flagCol[i] = fl >>> 0; falseCol[i] = nf >>> 0
    for (const k of nums) { const v = (e as Record<string, unknown>)[k]; numCol[k][i] = typeof v === 'number' ? v : (arrays[`n:${k}`].kind === 'i32' ? INT_ABSENT : NaN) }
    for (const k in dicts) { const v = (e as Record<string, unknown>)[k]; dictCol[k][i] = typeof v === 'string' ? dictIdx[k].get(v)! : 0 }
    for (const [k, v] of Object.entries(e)) {
      if (BULK.has(k) || v === undefined || nums.includes(k) || k in dicts) continue
      if (flags.includes(k)) continue
      ;(extra[i] ??= {})[k] = v
    }
  })
  pOff[E] = p; oOff[E] = o
  // lay the columns out, each 8-aligned
  const cols: Col[] = []
  let off = 0
  for (const [name, { kind, a }] of Object.entries(arrays)) { off = Math.ceil(off / 8) * 8; cols.push({ name, kind, off, len: a.length }); off += a.length * CTOR[kind].BYTES_PER_ELEMENT }
  const bin = new ArrayBuffer(off)
  for (const c of cols) new CTOR[c.kind](bin, c.off, c.len).set(arrays[c.name].a as never)
  return { bin, side: { v: 1, mode: f.mode, edges: E, cols, flags, nums, dicts, extra } }
}

/** The flat store behind every edge: columns, viewed straight onto the file's bytes (no copy, no parse). */
class Store {
  c: Record<string, ArrayLike<number>> = {}
  lru: (FlatEdge | null)[] = new Array(CACHE).fill(null)
  at = 0
  // (a plain field, not `readonly side` in the parameters: node's type stripping refuses parameter properties, and the bake runs on it)
  readonly side: RideSide
  constructor(bin: ArrayBuffer, side: RideSide) {
    this.side = side
    for (const col of side.cols) this.c[col.name] = new CTOR[col.kind](bin, col.off, col.len)
  }
  remember(e: FlatEdge): void {
    const old = this.lru[this.at]
    if (old && old !== e) old.forgetCache()
    this.lru[this.at] = e
    this.at = (this.at + 1) % CACHE
  }
}

/**
 * An edge whose scalars are own fields (as the JSON-built edges are, so spreading and `in` behave the same) and whose
 * bulk is read from the store on demand. Assigning points/heights/over pins the given value (the game rewrites heights
 * of walks on a model's levels, game.ts).
 */
class FlatEdge {
  declare id: number
  declare a: number
  declare b: number
  declare length: number
  #s: Store
  #i: number
  #pts?: Point[]
  #h?: number[]
  #over?: RideEdge['over']
  #pinned = 0
  constructor(s: Store, i: number) { this.#s = s; this.#i = i }
  forgetCache(): void {
    if (!(this.#pinned & 1)) this.#pts = undefined
    if (!(this.#pinned & 2)) this.#h = undefined
    if (!(this.#pinned & 4)) this.#over = undefined
  }
  get points(): Point[] {
    if (!this.#pts) {
      const { c } = this.#s, p0 = c.pOff[this.#i], p1 = c.pOff[this.#i + 1], out = new Array<Point>(p1 - p0)
      for (let p = p0; p < p1; p++) out[p - p0] = { x: c.px[p], z: c.pz[p] }
      this.#pts = out
      RIDE_BIN_STATS.points++
      this.#s.remember(this)
    }
    return this.#pts
  }
  set points(v: Point[]) { this.#pts = v; this.#pinned |= 1 }
  get heights(): number[] | undefined {
    const { c } = this.#s
    if (!c.hasH[this.#i] && !(this.#pinned & 2)) return undefined
    if (!this.#h) {
      const p0 = c.pOff[this.#i], p1 = c.pOff[this.#i + 1]
      this.#h = Array.from((c.ph as Float32Array).subarray(p0, p1))
      RIDE_BIN_STATS.heights++
      this.#s.remember(this)
    }
    return this.#h
  }
  set heights(v: number[] | undefined) { this.#h = v; this.#pinned |= 2 }
  get over(): RideEdge['over'] {
    if (!this.#over) {
      const { c } = this.#s, o0 = c.oOff[this.#i], o1 = c.oOff[this.#i + 1], out: RideEdge['over'] = []
      for (let o = o0; o < o1; o++) out.push({ id: c.oId[o], reversed: c.oRev[o] === 1, length: c.oLen[o] })
      this.#over = out
      RIDE_BIN_STATS.over++
      this.#s.remember(this)
    }
    return this.#over
  }
  set over(v: RideEdge['over']) { this.#over = v; this.#pinned |= 4 }
}

export function decodeRide(bin: ArrayBuffer, side: RideSide): RideGraph {
  const s = new Store(bin, side)
  const ids = new Float64Array(side.edges)
  const { c } = s
  const edges = new Map<number, RideEdge>()
  const nodes = new Map<number, Node>()
  const INT_ABSENT = -(2 ** 31)
  const node = (id: number, p: number, eid: number): void => {
    let n = nodes.get(id)
    if (!n) nodes.set(id, n = { id, at: { x: c.px[p], z: c.pz[p] }, edges: [] })
    if (!n.edges.includes(eid)) n.edges.push(eid)
  }
  for (let i = 0; i < side.edges; i++) {
    const e = new FlatEdge(s, i) as unknown as Record<string, unknown>
    for (const k of side.nums) { const v = c[`n:${k}`][i]; if (!(Number.isNaN(v) || v === INT_ABSENT)) e[k] = v }
    for (const k in side.dicts) { const v = c[`d:${k}`][i]; if (v) e[k] = side.dicts[k][v - 1] }
    const fl = c.flags[i], nf = c.noflags[i]
    side.flags.forEach((k, b) => { if (fl & (1 << b)) e[k] = true; else if (nf & (1 << b)) e[k] = false })
    const x = side.extra[i]
    if (x) Object.assign(e, x)
    // length is not in the file (packRide drops it): sum the segments here, from the columns
    const p0 = c.pOff[i], p1 = c.pOff[i + 1]
    let L = 0
    for (let p = p0 + 1; p < p1; p++) L += Math.hypot(c.px[p] - c.px[p - 1], c.pz[p] - c.pz[p - 1])
    e.length = L
    const re = e as unknown as RideEdge
    ids[i] = re.id
    if (edges.has(re.id)) continue
    edges.set(re.id, re)
    node(re.a, p0, re.id)
    node(re.b, p1 - 1, re.id)
  }
  const g: RideGraph = { nodes, edges }
  COLUMNS.set(g, { px: c.px as Float32Array, pz: c.pz as Float32Array, pOff: c.pOff as Uint32Array, oId: c.oId as Float64Array, oOff: c.oOff as Uint32Array, ids })
  return g
}

/**
 * The whole graph's geometry as flat arrays, for the passes that sweep every edge (the large map, the nearest street
 * to a drop-off, the set of rideable map edges). Reading `e.points` across every edge would run all of them through
 * the LRU and build the old graph's worth of objects again. A graph built from JSON (an old bake) gets columns built
 * once from its edges.
 */
export interface RideColumns {
  /** point x / z, every edge's points end to end; edge i's are [pOff[i], pOff[i+1]) */
  px: Float32Array
  pz: Float32Array
  pOff: Uint32Array
  /** the map edges each ride edge runs over; edge i's are [oOff[i], oOff[i+1]) */
  oId: Float64Array
  oOff: Uint32Array
  /** edge i's id */
  ids: Float64Array
}
const COLUMNS = new WeakMap<RideGraph, RideColumns>()

/** the columns of a graph that has them (decoded from the .bin, or `rideColumns` already asked), else undefined — never built here,
 *  so a graph that grows (the map graph, as tiles arrive) is never answered from a stale copy */
export const columnsOf = (g: object): RideColumns | undefined => COLUMNS.get(g as RideGraph)

export function rideColumns(g: RideGraph): RideColumns {
  const have = COLUMNS.get(g)
  if (have) return have
  const es = [...g.edges.values()]
  let P = 0, O = 0
  for (const e of es) { P += e.points.length; O += e.over.length }
  const c: RideColumns = { px: new Float32Array(P), pz: new Float32Array(P), pOff: new Uint32Array(es.length + 1), oId: new Float64Array(O), oOff: new Uint32Array(es.length + 1), ids: new Float64Array(es.length) }
  let p = 0, o = 0
  es.forEach((e, i) => {
    c.pOff[i] = p; c.oOff[i] = o; c.ids[i] = e.id
    for (const q of e.points) { c.px[p] = q.x; c.pz[p] = q.z; p++ }
    for (const v of e.over) c.oId[o++] = v.id
  })
  c.pOff[es.length] = p; c.oOff[es.length] = o
  COLUMNS.set(g, c)
  return c
}

/** every map edge id the ride graph runs over */
export function rideOverIds(g: RideGraph): Set<number> {
  const { oId } = rideColumns(g)
  const out = new Set<number>()
  for (let i = 0; i < oId.length; i++) out.add(oId[i])
  return out
}

/** the index (into the columns) of the first ride edge running over map edge `id`, or -1 */
export function rideEdgeOver(g: RideGraph, id: number): number {
  const { oId, oOff } = rideColumns(g)
  for (let k = 0; k < oId.length; k++) if (oId[k] === id) {
    // the edge whose [oOff[i], oOff[i+1]) holds k
    let lo = 0, hi = oOff.length - 2
    while (lo < hi) { const mid = (lo + hi + 1) >> 1; if (oOff[mid] <= k) lo = mid; else hi = mid - 1 }
    return lo
  }
  return -1
}

/** the grid over the columns' segments, for nearest-point questions: cell (m) */
export const RIDE_GRID = 100
export interface RideGrid { x0: number; z0: number; nx: number; nz: number; start: Uint32Array; seg: Uint32Array }
const GRIDS = new WeakMap<RideColumns, RideGrid>()
/** every segment (by its second point's index) filed in the cells its box touches; built once per graph, on first ask */
export function rideGrid(c: RideColumns): RideGrid {
  const have = GRIDS.get(c)
  if (have) return have
  let x0 = Infinity, z0 = Infinity, x1 = -Infinity, z1 = -Infinity
  for (let i = 0; i < c.px.length; i++) { x0 = Math.min(x0, c.px[i]); x1 = Math.max(x1, c.px[i]); z0 = Math.min(z0, c.pz[i]); z1 = Math.max(z1, c.pz[i]) }
  if (!(x1 >= x0)) { x0 = z0 = 0; x1 = z1 = 1 }
  const C = RIDE_GRID, nx = Math.floor((x1 - x0) / C) + 1, nz = Math.floor((z1 - z0) / C) + 1
  const each = (f: (cell: number, p: number) => void): void => {
    for (let ei = 0; ei < c.ids.length; ei++) for (let p = c.pOff[ei] + 1; p < c.pOff[ei + 1]; p++) {
      const ax = Math.floor((Math.min(c.px[p - 1], c.px[p]) - x0) / C), bx = Math.floor((Math.max(c.px[p - 1], c.px[p]) - x0) / C)
      const az = Math.floor((Math.min(c.pz[p - 1], c.pz[p]) - z0) / C), bz = Math.floor((Math.max(c.pz[p - 1], c.pz[p]) - z0) / C)
      for (let gx = ax; gx <= bx; gx++) for (let gz = az; gz <= bz; gz++) f(gz * nx + gx, p)
    }
  }
  const count = new Uint32Array(nx * nz + 1)
  each((cell) => count[cell + 1]++)
  for (let i = 1; i < count.length; i++) count[i] += count[i - 1]
  const seg = new Uint32Array(count[nx * nz]), fill = count.slice(0, nx * nz)
  each((cell, p) => { seg[fill[cell]++] = p })
  const g = { x0, z0, nx, nz, start: count, seg }
  GRIDS.set(c, g)
  return g
}
/** which edge (column index) holds point p: the one whose [pOff[i], pOff[i+1]) has it */
export function edgeOfPoint(c: RideColumns, p: number): number {
  let lo = 0, hi = c.pOff.length - 2
  while (lo < hi) { const mid = (lo + hi + 1) >> 1; if (c.pOff[mid] <= p) lo = mid; else hi = mid - 1 }
  return lo
}

export type { PackedRideEdge }
