/** Work on the grids of the ground: takes buildings and bridges off a survey, blurs, reads between posts. */
import { type PackedEdge, unpackPoints } from '../../../src/city/package.ts'

/** Min over a square window of `r` cells, then max over the same, then two box blurs. */
export function bareEarth(h: number[], cols: number, rows: number, r: number, wet?: boolean[]): number[] {
  const at = (a: number[], c: number, w: number): number =>
    a[Math.max(0, Math.min(rows - 1, w)) * cols + Math.max(0, Math.min(cols - 1, c))]
  const pass = (src: number[], f: (a: number, b: number) => number, rad: number): number[] => {
    // separable: along rows, then along columns
    const tmp = new Array<number>(src.length)
    for (let w = 0; w < rows; w++) {
      for (let c = 0; c < cols; c++) {
        let v = at(src, c, w)
        for (let k = -rad; k <= rad; k++) v = f(v, at(src, c + k, w))
        tmp[w * cols + c] = v
      }
    }
    const out = new Array<number>(src.length)
    for (let w = 0; w < rows; w++) {
      for (let c = 0; c < cols; c++) {
        let v = at(tmp, c, w)
        for (let k = -rad; k <= rad; k++) v = f(v, at(tmp, c, w + k))
        out[w * cols + c] = v
      }
    }
    return out
  }
  // water left out of the minimum (+∞) and the maximum (−∞); a cell with only water round it keeps its own
  const lowered = pass(wet ? h.map((v, i) => (wet[i] ? Infinity : v)) : h, Math.min, r).map((v, i) => (Number.isFinite(v) ? v : h[i]))
  const opened = pass(wet ? lowered.map((v, i) => (wet[i] ? -Infinity : v)) : lowered, Math.max, r).map((v, i) => (Number.isFinite(v) ? v : lowered[i]))
  const mean = (a: number, b: number): number => a + b
  let blurred = opened
  for (let i = 0; i < 2; i++) {
    const sum = pass(blurred, mean, 1)
    // each axis starts from the centre and then adds [left, centre, right], so the kernel is [1, 2, 1]
    // on each axis and 16 in total: a small binomial blur
    blurred = sum.map((v) => v / 16)
  }
  return blurred
}

/**
 * `bareEarth` on a typed grid — the fine grid is 14 million samples and this makes several working copies,
 * which as `number[]` is 115 MB each and enough allocation churn to matter in a four-hour bake.
 *
 * `r` is a radius in CELLS: the caller converts from metres, because the physical size of a building does
 * not change when the grid step does (see the call site).
 */
export function bareEarthF(h: Float64Array, cols: number, rows: number, r: number, wet?: Uint8Array): Float64Array {
  const at = (a: Float64Array, c: number, w: number): number =>
    a[Math.max(0, Math.min(rows - 1, w)) * cols + Math.max(0, Math.min(cols - 1, c))]
  const pass = (src: Float64Array, f: (a: number, b: number) => number, rad: number): Float64Array => {
    const tmp = new Float64Array(src.length)
    for (let w = 0; w < rows; w++) {
      for (let c = 0; c < cols; c++) {
        let v = at(src, c, w)
        for (let k = -rad; k <= rad; k++) v = f(v, at(src, c + k, w))
        tmp[w * cols + c] = v
      }
    }
    const out = new Float64Array(src.length)
    for (let w = 0; w < rows; w++) {
      for (let c = 0; c < cols; c++) {
        let v = at(tmp, c, w)
        for (let k = -rad; k <= rad; k++) v = f(v, at(tmp, c, w + k))
        out[w * cols + c] = v
      }
    }
    return out
  }
  const masked = (src: Float64Array, fill: number): Float64Array => {
    if (!wet) return src
    const out = new Float64Array(src.length)
    for (let i = 0; i < src.length; i++) out[i] = wet[i] ? fill : src[i]
    return out
  }
  const restore = (out: Float64Array, was: Float64Array): Float64Array => {
    for (let i = 0; i < out.length; i++) if (!Number.isFinite(out[i])) out[i] = was[i]
    return out
  }
  const lowered = restore(pass(masked(h, Infinity), Math.min, r), h)
  let blurred = restore(pass(masked(lowered, -Infinity), Math.max, r), lowered)
  for (let i = 0; i < 2; i++) {
    const sum = pass(blurred, (a, b) => a + b, 1)
    for (let k = 0; k < sum.length; k++) sum[k] /= 16
    blurred = sum
  }
  return blurred
}
/*
 * THE STRUCTURE MASK: the fine posts in the corridor of a bridge or an overpass (the ground under the deck, its banks), of the
 * first STRUCT_BRIDGE_HEAD m of road off each end of one, and of the first STRUCT_MOUTH m of road out of a tunnel's mouth (its cut).
 * A corridor is the way's half width, its pavement, and STRUCT_PAD.
 */
const STRUCT_PAD = 3
const STRUCT_BRIDGE_HEAD = 40
const STRUCT_MOUTH = 80

/** the mask's class for a tunnel's approach (1 is a bridge, its head): there a street is levelled from its centre line, not its corridor's highest */
export const STRUCT_MOUTH_CLASS = 2

export function structureMask(edges: PackedEdge[], x0: number, z0: number, cols: number, rows: number, step: number): Uint8Array {
  const m = new Uint8Array(cols * rows)
  // (STRUCT_MASK=0 bakes without it, for an A/B)
  const paint = (p: { x: number; z: number }[], r: number, k = 1): void => {
    for (let i = 1; i < p.length; i++) {
      const a = p[i - 1], b = p[i], dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz || 1
      const c0 = Math.max(0, Math.floor((Math.min(a.x, b.x) - r - x0) / step)), c1 = Math.min(cols - 1, Math.ceil((Math.max(a.x, b.x) + r - x0) / step))
      const r0 = Math.max(0, Math.floor((Math.min(a.z, b.z) - r - z0) / step)), r1 = Math.min(rows - 1, Math.ceil((Math.max(a.z, b.z) + r - z0) / step))
      for (let rr = r0; rr <= r1; rr++) for (let c = c0; c <= c1; c++) {
        const x = x0 + c * step, z = z0 + rr * step
        const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / L2))
        if (Math.hypot(a.x + dx * t - x, a.z + dz * t - z) <= r) m[rr * cols + c] = Math.max(m[rr * cols + c], k)
      }
    }
  }
  const radius = (e: PackedEdge): number => e.width / 2 + (e.foot ? 0 : e.walk) + STRUCT_PAD
  // the first `len` metres of a way from one of its ends
  const head = (p: { x: number; z: number }[], fromStart: boolean, len: number): { x: number; z: number }[] => {
    const q = fromStart ? p : [...p].reverse()
    const out = [q[0]]
    let run = 0
    for (let i = 1; i < q.length && run < len; i++) {
      const d = Math.hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z)
      if (run + d <= len) { out.push(q[i]); run += d; continue }
      const t = (len - run) / d
      out.push({ x: q[i - 1].x + (q[i].x - q[i - 1].x) * t, z: q[i - 1].z + (q[i].z - q[i - 1].z) * t })
      run = len
    }
    return out
  }
  const ends = new Map<number, 'bridge' | 'mouth'>()
  for (const e of edges) {
    if (e.foot) continue
    if (e.bridge && !e.tunnel) {
      paint(unpackPoints(e.points), radius(e))
      for (const n of [e.a, e.b]) if (!ends.has(n)) ends.set(n, 'bridge')
    } else if (e.tunnel) for (const n of [e.a, e.b]) ends.set(n, 'mouth')
  }
  for (const e of edges) {
    if (e.foot || e.bridge || e.tunnel) continue
    const p = unpackPoints(e.points)
    for (const [n, fromStart] of [[e.a, true], [e.b, false]] as const) {
      const k = ends.get(n)
      if (k) paint(head(p, fromStart, k === 'mouth' ? STRUCT_MOUTH : STRUCT_BRIDGE_HEAD), radius(e), k === 'mouth' ? STRUCT_MOUTH_CLASS : 1)
    }
  }
  return m
}

/** how far past a deck's edge the ground either side is read, and how far out to look for it past a neighbouring deck or the water */
const DECK_PAD = 1.5
const DECK_SEEK = 30

export function deckOff(h: Float64Array, edges: PackedEdge[], x0: number, z0: number, cols: number, rows: number, step: number, wet: Uint8Array, survey: Uint8Array): number {
  // pass 1: which posts are under a deck, and across which way
  const under = new Int32Array(cols * rows).fill(-1)
  const across: { ux: number; uz: number }[] = []
  for (const e of edges) {
    if (!e.bridge || e.tunnel) continue
    const p = unpackPoints(e.points), r = e.width / 2 + (e.foot ? 0.5 : e.walk) + DECK_PAD
    for (let i = 1; i < p.length; i++) {
      const a = p[i - 1], b = p[i], dx = b.x - a.x, dz = b.z - a.z, L = Math.hypot(dx, dz)
      if (L < 0.5) continue
      const k = across.push({ ux: -dz / L, uz: dx / L }) - 1
      // (strictly inside the way's run: its first and last segment stop short of the ends, where the abutment is earth)
      const t0 = i === 1 ? 2 / L : 0, t1 = i === p.length - 1 ? 1 - 2 / L : 1
      const c0 = Math.max(0, Math.floor((Math.min(a.x, b.x) - r - x0) / step)), c1 = Math.min(cols - 1, Math.ceil((Math.max(a.x, b.x) + r - x0) / step))
      const r0 = Math.max(0, Math.floor((Math.min(a.z, b.z) - r - z0) / step)), r1 = Math.min(rows - 1, Math.ceil((Math.max(a.z, b.z) + r - z0) / step))
      for (let rr = r0; rr <= r1; rr++) for (let c = c0; c <= c1; c++) {
        const x = x0 + c * step, z = z0 + rr * step
        const t = ((x - a.x) * dx + (z - a.z) * dz) / (L * L)
        if (t <= t0 || t >= t1) continue
        if (Math.abs((x - a.x) * (-dz / L) + (z - a.z) * (dx / L)) <= r) under[rr * cols + c] = k
      }
    }
  }
  // pass 2: each such post from the nearest open ground out either side, weighted by nearness
  const free = (x: number, z: number): number | null => {
    const c = Math.round((x - x0) / step), r = Math.round((z - z0) / step)
    if (c < 0 || r < 0 || c >= cols || r >= rows) return null
    const i = r * cols + c
    return under[i] >= 0 || wet[i] || !survey[i] ? null : h[i]
  }
  const out = Float64Array.from(h)
  let n = 0
  for (let i = 0; i < under.length; i++) {
    const k = under[i]
    if (k < 0 || wet[i] || !survey[i]) continue
    const { ux, uz } = across[k], x = x0 + (i % cols) * step, z = z0 + Math.floor(i / cols) * step
    let ya: number | null = null, yb: number | null = null, da = 0, db = 0
    for (let o = step; o <= DECK_SEEK && ya === null; o += step / 2) { ya = free(x + ux * o, z + uz * o); da = o }
    for (let o = step; o <= DECK_SEEK && yb === null; o += step / 2) { yb = free(x - ux * o, z - uz * o); db = o }
    const v = ya !== null && yb !== null ? (ya * db + yb * da) / (da + db) : ya ?? yb
    if (v === null || v >= h[i]) continue
    out[i] = v
    n++
  }
  h.set(out)
  return n
}

/** the bare-earth blur ([1,2,1] twice each way), each post averaged only with the posts of its own class */
export function classBlur(h: Float64Array, cols: number, rows: number, cls: Uint8Array): Float64Array {
  let a = Float64Array.from(h)
  for (let it = 0; it < 2; it++) {
    for (const [dc, dr] of [[1, 0], [0, 1]]) {
      const b = new Float64Array(a.length)
      for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) {
        const i = r * cols + c
        let s = 2 * a[i], w = 2
        for (const k of [-1, 1]) {
          const cc = c + dc * k, rr = r + dr * k
          if (cc < 0 || rr < 0 || cc >= cols || rr >= rows) continue
          const j = rr * cols + cc
          if (cls[j] !== cls[i]) continue
          s += a[j]; w++
        }
        b[i] = s / w
      }
      a = b
    }
  }
  return a
}

/** `sampleGrid` on a typed grid. */
export function sampleGridF(h: Float64Array, cols: number, rows: number, ox: number, oz: number, step: number,
                     x: number, z: number): number {
  const fx = (x - ox) / step
  const fz = (z - oz) / step
  const ix = Math.floor(fx)
  const iz = Math.floor(fz)
  const tx = fx - ix
  const tz = fz - iz
  const g = (c: number, w: number): number =>
    h[Math.max(0, Math.min(rows - 1, w)) * cols + Math.max(0, Math.min(cols - 1, c))]
  const a = g(ix, iz) * (1 - tx) + g(ix + 1, iz) * tx
  const b = g(ix, iz + 1) * (1 - tx) + g(ix + 1, iz + 1) * tx
  return a * (1 - tz) + b * tz
}

/** Bilinear sample of a height grid at world metres. */
export function sampleGrid(h: number[], cols: number, rows: number, ox: number, oz: number, step: number,
                    x: number, z: number): number {
  const fx = (x - ox) / step
  const fz = (z - oz) / step
  const ix = Math.floor(fx)
  const iz = Math.floor(fz)
  const tx = fx - ix
  const tz = fz - iz
  const g = (c: number, w: number): number =>
    h[Math.max(0, Math.min(rows - 1, w)) * cols + Math.max(0, Math.min(cols - 1, c))]
  const a = g(ix, iz) * (1 - tx) + g(ix + 1, iz) * tx
  const b = g(ix, iz + 1) * (1 - tx) + g(ix + 1, iz + 1) * tx
  return a * (1 - tz) + b * tz
}
