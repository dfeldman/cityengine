/**
 * THE GROUND AT A QUAY WALL (owner, 2026-11-09: "because they aren't tesselated finely enough, they really break the rendering").
 *
 * A wall's job is to interrupt the ground. The shipped ground is a grid of posts (1 m in a deck zone's tiles), read bilinearly, and
 * drawn in triangles a metre or more across: between the last post on the low side and the first on the high side it is a SLOPE,
 * which stood out of the wall's face in front (a wedge) or left a trench behind its cap (a slot). Here every point within a wall's
 * reach reads the ground on ITS OWN side, clear of the post cell the wall cuts: the high side flat up to the stone, the low side
 * flat up to its toe, the step at the middle of the stone. The renderer refines its triangles across that step
 * (render/city.ts `refineAtWalls`) so the step stays inside the stone.
 *
 * The stone (render/quays.ts, THE SHIPPED WALLS): QW_THICK on the high side (the RIGHT of a → b), and a deck zone's wall (parapet
 * set) QW_DECK_TOE more on the low side.
 */
import type { QuayWall } from '../package.ts'

/** the stone's thickness on the high side, and a deck zone's toe on the low side (render/quays.ts QW_THICK, QW_DECK_TOE) */
export const WG_THICK = 0.6, WG_TOE = 1.1
/** a point this far past the stone (m, and at least WG_CLEAR_CELLS post cells) reads the ground as shipped; nearer, it reads it there */
export const WG_CLEAR = 1.5, WG_CLEAR_CELLS = 1.45
/** not over ground shipped coarser than this (m): a 20 m post cell is no wall's to fix */
export const WG_MAX_STEP = 4
/** a piece reaches this far past its ends along its line (m; QW_OVERLAP and a little) */
export const WG_END = 0.3
/** the index's cell (m): at least this, and at least the reach / WG_CELL_REACH, so a short piece is filed in a few cells */
const WG_CELL = 8, WG_CELL_REACH = 1

/*
 * FLAT (docs/archive/MAP-MEMORY.md, 2026-12-10): Paris has 67k pieces of ~2 m each, and the water's index (land = 30 m) filed each in
 * ~100 cells of 8 m — 6.6M array slots holding object pointers in 180k little arrays, 120+ MB of the heap for the two indexes.
 * Now the pieces are six columns of one Float64Array, the cells an open-addressed hash of int keys onto runs of one Uint32Array
 * of piece numbers, and the cell grows with the reach (WG_CELL_REACH).
 */
const PF = 6 // per piece: ax, az, ux, uz, len, toe

/** the pieces of a set of walls (PF numbers each), made once per walls array: the terrain's index and the water's (render/city.ts
 *  `waterWalls`, a longer land reach) are built over the same `pkg.quayWalls`, and each held the same 3 MB of pieces in Paris */
const PIECES = new WeakMap<readonly QuayWall[], Float64Array>()
function piecesOf(walls: readonly QuayWall[]): Float64Array {
  let P = PIECES.get(walls)
  if (P) return P
  const out: number[] = []
  for (const w of walls) {
    const len = Math.hypot(w.bx - w.ax, w.bz - w.az)
    if (len < 0.2) continue
    out.push(w.ax, w.az, (w.bx - w.ax) / len, (w.bz - w.az) / len, len, w.parapet !== undefined ? WG_TOE : 0)
  }
  PIECES.set(walls, P = new Float64Array(out))
  return P
}

export class WallGround {
  readonly count: number
  /** the pieces, PF numbers each */
  private readonly P: Float64Array
  private readonly cell: number
  /** the hash: cell key, and (its run's number + 1), 0 = empty */
  private readonly hk: Int32Array
  private readonly hv: Int32Array
  private readonly mask: number
  /** run r's piece numbers are ent[start[r] .. start[r + 1]) */
  private readonly start: Uint32Array
  private readonly ent: Uint32Array
  /** `land`: how much further the reach runs on the high side (m) — the water's cut (render/city.ts dropDryWater) stops a river ring at
   *  the wall well inland of the stone; the ground's reads keep 0 */
  constructor(walls: readonly QuayWall[], readonly land = 0) {
    const reach = WG_TOE + WG_CLEAR + WG_MAX_STEP * WG_CLEAR_CELLS + land
    const C = this.cell = Math.max(WG_CELL, reach / WG_CELL_REACH)
    this.P = piecesOf(walls)
    const n = this.count = this.P.length / PF
    /*
     * Only the cells the reach can touch, not the whole box round it: `find` accepts a point within `reach` of the line and WG_END
     * past its ends, and every point of a cell is within half its diagonal of the centre — a cell whose centre is further is never asked.
     */
    const cells = (i: number, f: (k: number) => void): void => {
      const o = i * PF, ax = this.P[o], az = this.P[o + 1], ux = this.P[o + 2], uz = this.P[o + 3], len = this.P[o + 4]
      const bx = ax + ux * len, bz = az + uz * len, far = reach + WG_END + C * Math.SQRT1_2
      for (let cx = Math.floor((Math.min(ax, bx) - reach) / C); cx <= Math.floor((Math.max(ax, bx) + reach) / C); cx++)
        for (let cz = Math.floor((Math.min(az, bz) - reach) / C); cz <= Math.floor((Math.max(az, bz) + reach) / C); cz++) {
          const dx = (cx + 0.5) * C - ax, dz = (cz + 0.5) * C - az
          const t = Math.max(0, Math.min(len, dx * ux + dz * uz))
          if (Math.hypot(dx - t * ux, dz - t * uz) <= far) f(WallGround.key(cx, cz))
        }
    }
    const counts = new Map<number, number>()
    for (let i = 0; i < n; i++) cells(i, (k) => counts.set(k, (counts.get(k) ?? 0) + 1))
    let cap = 16
    while (cap < counts.size * 2) cap *= 2
    this.hk = new Int32Array(cap); this.hv = new Int32Array(cap); this.mask = cap - 1
    this.start = new Uint32Array(counts.size + 1)
    let r = 0, at = 0
    for (const [k, c] of counts) {
      let h = WallGround.hash(k) & this.mask
      while (this.hv[h]) h = (h + 1) & this.mask
      this.hk[h] = k; this.hv[h] = r + 1
      this.start[r] = at; counts.set(k, at); at += c; r++
    }
    this.start[r] = at
    this.ent = new Uint32Array(at)
    // (counts now holds each run's next free slot)
    for (let i = 0; i < n; i++) cells(i, (k) => { const s = counts.get(k)!; this.ent[s] = i; counts.set(k, s + 1) })
  }
  private static key(cx: number, cz: number): number { return ((cx & 0xffff) << 16) | (cz & 0xffff) }
  private static hash(k: number): number { return Math.imul(k, 0x9e3779b1) >>> 7 }
  /** the run of piece numbers for the cell holding (x, z), as [from, to) in `ent` (to = from: none) */
  private run(x: number, z: number): void {
    const k = WallGround.key(Math.floor(x / this.cell), Math.floor(z / this.cell))
    let h = WallGround.hash(k) & this.mask
    for (;;) {
      const v = this.hv[h]
      if (!v) { this.r0 = this.r1 = 0; return }
      if (this.hk[h] === k) { this.r0 = this.start[v - 1]; this.r1 = this.start[v]; return }
      h = (h + 1) & this.mask
    }
  }
  private r0 = 0
  private r1 = 0
  /** `find`'s signed s for the piece it returned (a field, not a fresh object: asked on every ground height near a wall, 2026-11-30) */
  private fs = 0
  /** `readAt`'s answer, reused: read it before the next call */
  private readonly at: [number, number] = [0, 0]
  /** the nearest piece (its offset into P, or -1) whose reach (`clear` m past the stone) holds the point (its signed s, + = high side, left in `fs`) */
  private find(x: number, z: number, clear: number): number {
    this.run(x, z)
    const P = this.P
    let best = -1, bs = 0, bd = Infinity
    for (let e = this.r0; e < this.r1; e++) {
      const o = this.ent[e] * PF
      const dx = x - P[o], dz = z - P[o + 1], t = dx * P[o + 2] + dz * P[o + 3]
      if (t < -WG_END || t > P[o + 4] + WG_END) continue
      const s = dx * P[o + 3] - dz * P[o + 2], toe = P[o + 5]
      if (s > WG_THICK + clear + this.land || s < -toe - clear) continue
      const d = Math.abs(s - (WG_THICK - toe) / 2)
      if (d < bd) { bd = d; best = o; bs = s }
    }
    this.fs = bs
    return best
  }
  private clearFor(step: number): number { return Math.max(WG_CLEAR, step * WG_CLEAR_CELLS) }
  /** where to read the ground for a point near a wall (null: where it is), for ground shipped at `step` m */
  readAt(x: number, z: number, step: number): [number, number] | null {
    if (step > WG_MAX_STEP) return null
    const c = this.clearFor(step), o = this.find(x, z, c)
    if (o < 0) return null
    const P = this.P, toe = P[o + 5], s = this.fs, mid = (WG_THICK - toe) / 2
    const to = s >= mid ? Math.max(s, WG_THICK + c) : Math.min(s, -toe - c)
    if (to === s) return null
    this.at[0] = x + P[o + 3] * (to - s); this.at[1] = z - P[o + 2] * (to - s)
    return this.at
  }
  /** signed metres from the walls' steps, + on a high side: the MOST landward over every wall whose reach holds the point (a lower quai
   *  is the river wall's land even where it lies in the upper wall's toe reach), null out of every reach */
  signed(x: number, z: number, step: number): number | null {
    if (step > WG_MAX_STEP) return null
    this.run(x, z)
    if (this.r0 === this.r1) return null
    const clear = this.clearFor(step), P = this.P
    let best: number | null = null
    for (let e = this.r0; e < this.r1; e++) {
      const o = this.ent[e] * PF
      const dx = x - P[o], dz = z - P[o + 1], t = dx * P[o + 2] + dz * P[o + 3]
      if (t < -WG_END || t > P[o + 4] + WG_END) continue
      const s = dx * P[o + 3] - dz * P[o + 2], toe = P[o + 5]
      if (s > WG_THICK + clear + this.land || s < -toe - clear) continue
      const v = s - (WG_THICK - toe) / 2
      if (best === null || v > best) best = v
    }
    return best
  }
  /** which side of the nearest wall's step the point is on (+1 high, −1 low), 0 out of every wall's reach */
  side(x: number, z: number, step: number): number {
    if (step > WG_MAX_STEP) return 0
    const o = this.find(x, z, this.clearFor(step))
    return o >= 0 ? (this.fs >= (WG_THICK - this.P[o + 5]) / 2 ? 1 : -1) : 0
  }
}
