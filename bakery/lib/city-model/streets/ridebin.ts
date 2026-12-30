/**
 * THE RIDE GRAPH AS COLUMNS (docs/archive/MAP-MEMORY.md): typed-array columns in `ride-<mode>.bin`, with a JSON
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
import type { RideFile } from './ridefile.ts'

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
