/**
 * IN-PAGE RECORDER RUNTIME (runtime/golden/recorder): wraps a module's exported functions so every external call is logged with
 * city-exact inputs and outputs while the real game builds tiles. The C++ tests replay the log (docs/archive/NATIVE-PORT-PLAN.md §3).
 *
 * A record: { mod, fn, n (call number), args: snap[], ret: snap, mb: [{arg, v0, i0, P,N,U,C,I,U2}] , hooks: [[name, args, ret]] }
 *   - MeshBuilder arguments (anything with positions+indices arrays) are recorded as what the call APPENDED (from v0/i0 on).
 *   - Function arguments are wrapped (sampled or not): each later call logs [name, args, ret] into every record then active (`hooks`).
 *   - Other objects are snapshotted before the call (deep, cycles and class instances marked), arrays and typed arrays as arrays.
 * Sampling: the first FIRST calls of each function, then every EVERY-th, up to CAP records each (tunables below).
 */
type Rec = Record<string, unknown>
const W = window as unknown as { __rec?: Rec[]; __recCount?: Record<string, number>; __recCfg?: { first: number; every: number; cap: number } }
const cfg = (): { first: number; every: number; cap: number } => W.__recCfg ?? { first: 40, every: 25, cap: 400 }
const MAX_DEPTH = 12

const isMB = (v: unknown): v is { positions: number[]; normals: number[]; uvs: number[]; colors: number[]; indices: number[]; uvs2?: number[] } =>
  !!v && typeof v === 'object' && Array.isArray((v as { positions?: unknown }).positions) && Array.isArray((v as { indices?: unknown }).indices)

export function snap(v: unknown, depth = 0, seen = new Set<unknown>()): unknown {
  if (v === undefined) return { __u: 1 }
  if (v === null || typeof v === 'boolean' || typeof v === 'string') return v
  if (typeof v === 'number') return Number.isFinite(v) ? v : { __n: String(v) }
  if (typeof v === 'bigint') return { __big: String(v) }
  if (typeof v === 'function') return { __fn: v.name || 'anon' }
  if (depth > MAX_DEPTH) return { __deep: 1 }
  if (ArrayBuffer.isView(v)) return { __typed: v.constructor.name, a: Array.from(v as unknown as ArrayLike<number>).map((x) => snap(x)) }
  if (seen.has(v)) return { __cycle: 1 }
  seen.add(v)
  try {
    if (Array.isArray(v)) return v.map((x) => snap(x, depth + 1, seen))
    if (v instanceof Map) return { __map: [...v.entries()].map(([k, x]) => [snap(k, depth + 1, seen), snap(x, depth + 1, seen)]) }
    if (v instanceof Set) return { __set: [...v].map((x) => snap(x, depth + 1, seen)) }
    if (isMB(v)) return { __mb: v.positions.length / 3 }
    const proto = Object.getPrototypeOf(v)
    if (proto !== Object.prototype && proto !== null) return { __obj: proto?.constructor?.name ?? '?' }
    const o: Record<string, unknown> = {}
    for (const k of Object.keys(v as object)) o[k] = snap((v as Record<string, unknown>)[k], depth + 1, seen)
    return o
  } finally {
    seen.delete(v)
  }
}

/** the sampled calls in progress (outermost first): every hook call is logged into each of them */
const active: Rec[] = []
const HOOK_CAP = 20000
/** wrap a callback so each call is logged into every active record — also when it was installed earlier and is called later
 *  (a setter like setWallGround(fn) whose fn buildBuilding calls): a record's `hooks` are [name, args, ret] */
function hook(fn: (...x: unknown[]) => unknown, name: string): (...x: unknown[]) => unknown {
  return function (this: unknown, ...ca: unknown[]) {
    const r = fn.apply(this, ca)
    if (active.length) {
      const entry = [name, ca.map((x) => snap(x)), snap(r)]
      for (const rec of active) { const h = rec.hooks as unknown[]; if (h.length < HOOK_CAP) h.push(entry) }
    }
    return r
  }
}

export function __recWrap<F extends (...a: never[]) => unknown>(mod: string, name: string, fn: F): F {
  const key = `${mod}:${name}`
  return function (this: unknown, ...args: unknown[]) {
    const counts = (W.__recCount ??= {})
    const n = (counts[key] = (counts[key] ?? 0) + 1)
    const c = cfg()
    // every function argument is wrapped, sampled or not, so hooks installed by an unsampled setter still log
    const callArgs = args.map((a, i) => (typeof a === 'function' ? hook(a as (...x: unknown[]) => unknown, `${key}#${i}:${(a as { name?: string }).name || 'anon'}`) : a))
    const taken = (W as unknown as { __recTaken?: Record<string, number> }).__recTaken ??= {}
    const take = (n <= c.first || n % c.every === 0) && (taken[key] ?? 0) < c.cap
    if (take) { taken[key] = (taken[key] ?? 0) + 1; W.__rec ??= [] }
    if (!take) return (fn as unknown as (...a: unknown[]) => unknown).apply(this, callArgs)
    const before = args.map((a) => snap(a))
    const mbs = args.map((a, i) => (isMB(a) ? { arg: i, v0: a.positions.length / 3, i0: a.indices.length, n2: a.uvs2?.length ?? 0 } : null)).filter(Boolean) as
      { arg: number; v0: number; i0: number; n2: number }[]
    const rec: Rec = { k: key, mod, fn: name, n, args: before, hooks: [] }
    active.push(rec)
    let ret: unknown, err: unknown
    try { ret = (fn as unknown as (...a: unknown[]) => unknown).apply(this, callArgs) } catch (e) { err = e } finally { active.pop() }
    const mbOut = mbs.map((m) => {
      const b = args[m.arg] as { positions: number[]; normals: number[]; uvs: number[]; colors: number[]; indices: number[]; uvs2?: number[] }
      return { arg: m.arg, v0: m.v0, i0: m.i0, P: b.positions.slice(m.v0 * 3), N: b.normals.slice(m.v0 * 3), U: b.uvs.slice(m.v0 * 2),
        C: b.colors.slice(m.v0 * 4), I: b.indices.slice(m.i0), U2: b.uvs2 ? b.uvs2.slice(m.n2) : [] }
    })
    Object.assign(rec, { after: args.map((a) => (typeof a === 'object' && a && !isMB(a) ? snap(a) : null)), ret: snap(ret), err: err ? String(err) : undefined, mb: mbOut })
    W.__rec!.push(rec)
    if (err) throw err
    return ret
  } as unknown as F
}

/** write the log to runtime/golden/out/<name> through the recorder server, in parts (window.__recSave('rec-x.jsonl')) */
;(window as unknown as { __recSave?: (name: string) => Promise<string> }).__recSave = async (name: string): Promise<string> => {
  const recs = W.__rec ?? []
  const PART = 40
  for (let i = 0, part = 0; i < recs.length || part === 0; i += PART, part++) {
    const body = recs.slice(i, i + PART).map((r) => JSON.stringify(r)).join('\n') + '\n'
    await fetch(`/__rec/save?name=${encodeURIComponent(name)}&part=${part}`, { method: 'POST', body })
    if (i + PART >= recs.length) break
  }
  return `${recs.length} records → runtime/golden/out/${name}`
}
