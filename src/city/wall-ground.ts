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
import type { QuayWall } from './package.ts'
import type { Terrain } from './terrain.ts'

/** what refineAtWalls needs of a mesh builder (render/buildings.ts MeshBuilder) */
export interface Mesh3 { positions: number[]; normals: number[]; uvs: number[]; colors: number[]; indices: number[] }

/** off: the ground read as shipped */
export const WG_ON = true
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
 * FLAT (docs/MAP-MEMORY.md, 2026-12-10): Paris has 67k pieces of ~2 m each, and the water's index (land = 30 m) filed each in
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

/**
 * THE GROUND AT A QUAY WALL, DRAWN (owner, 2026-11-09; city/wall-ground.ts reads the ground side by side there). Every triangle of a
 * draped builder within a wall's reach is split (longest-edge bisection, before draping) to WT_NEAR_EDGE m, and one across the
 * wall's step — vertices on both sides of it — on to WT_EDGE m, so the step stands inside the stone, not as a slope out of its face
 * or a trench behind its cap. Nothing changes away from the walls. Returns the triangles added.
 */
export const WT_ON = true, WT_NEAR_EDGE = 4, WT_EDGE = 0.4
/** …and any triangle across a STEEP DROP — a trench wall's top, a tunnel mouth's cut, a road's corridor edge over the ground beside
 *  it (owner, 2026-11-10: "the ground needs more tesselation whenever there is a steep dropoff"): corners differing by WT_DROP_MIN m and
 *  more than WT_DROP_GRADE per metre are split on down to WT_DROP_EDGE m, so the drop is a step, not a ramp of big triangles */
export const WT_TUNE = { drop: true, dropMin: 0.5, dropGrade: 1.0, dropEdge: 0.4, dropScan: 1, dropStepFrac: 0.5, walls: true, conform: 0.15, conformEdge: 1, conformStep: 2 }
/**
 * CONFORM (owner, 2026-11-16, banks between street levels at La Défense and the Pont de Neuilly: shards of pavement over the bank that
 * moved with the camera). The base ground (triangles up to twice the post step) and each layer on it (the corridor's strip, the
 * pavements) are different chords of the same ground: at a bank's toe or lip they parted by a metre, and a layer drawn over the ground
 * (the ground groups clear depth) hung over the bank in pieces. An edge longer than `conformEdge` m whose middle lies more than
 * `conform` m off the ground there is split, so every draped layer follows the one surface. Planar ground is never split. 0: off.
 * Only over ground shipped at `conformStep` m or finer (the Seine band's): on San Francisco's 4–20 m hills it more than doubled the
 * ground layers' triangles (Russian Hill, 1.4M → 3.3M), and the chords there are as they have always been.
 */
/** (WT_TUNE: drop on/off, WT_DROP_MIN, WT_DROP_GRADE, WT_DROP_EDGE, the scan step along a long edge (m), the walls' own refinement on/off) */
/** triangles refineAtWalls has added so far (the heap report's question: what the walls' fine ground costs) */
export let wallTrianglesAdded = 0
/** `marked`: the triangles split here (out.indices offsets of their first corner) are pushed to it — render/city.ts draws them again as
 *  depth only in the building group, so ground at a drop hides the walls behind it */
/** how many triangles `refineAtWallsSteps` looks at between pauses (render/city.ts spreads a tile build over frames) */
export const REFINE_SLICE = 256

/** refineAtWallsSteps run through at once */
export function refineAtWalls(out: Mesh3, terrain: Terrain, marked?: number[]): number {
  const g = refineAtWallsSteps(out, terrain, marked)
  for (;;) { const r = g.next(); if (r.done) return r.value }
}

/**
 * The refinement in steps: it pauses every REFINE_SLICE triangles looked at, so a tile build can stop between frames. On
 * the Seine band's metre ground one tile's refinement ran for seconds in a single frame (2026-11-16).
 */
export function* refineAtWallsSteps(out: Mesh3, terrain: Terrain, marked?: number[]): Generator<void, number, void> {
  const W = terrain.walls
  const D = WT_TUNE
  if (!WT_ON || ((!W || !D.walls) && !D.drop) || out.indices.length === 0 || terrain.flat) return 0
  const P = out.positions, N = out.normals, U = out.uvs, C = out.colors, I = out.indices.splice(0), n0 = I.length / 3
  const mid = (a: number, b: number): number => {
    const k = P.length / 3
    for (let d = 0; d < 3; d++) { P.push((P[a * 3 + d] + P[b * 3 + d]) / 2); N.push((N[a * 3 + d] + N[b * 3 + d]) / 2) }
    for (let d = 0; d < 2; d++) U.push((U[a * 2 + d] + U[b * 2 + d]) / 2)
    for (let d = 0; d < 4; d++) C.push((C[a * 4 + d] + C[b * 4 + d]) / 2)
    return k
  }
  const side = (x: number, z: number): number => W && D.walls ? W.side(x, z, terrain.stepAt(x, z)) : 0
  // (each vertex's ground height, NaN until asked: a typed array, not a Map — the Map of a Seine-band tile's ground was garbage enough
  //  to put collector pauses into the build, 2026-11-16)
  let hs = new Float64Array(Math.max(1024, P.length / 3 * 2)).fill(NaN)
  const hOf = (v: number): number => {
    if (v >= hs.length) { const g = new Float64Array(Math.max(v + 1, hs.length * 2)).fill(NaN); g.set(hs); hs = g }
    let h = hs[v]
    if (h !== h) { h = terrain.heightAt(P[v * 3], P[v * 3 + 2]); hs[v] = h }
    return h
  }
  // (a long edge is scanned every D.dropScan m: a drop between two samples that steep, a trench thinner than the triangle)
  // (no finer than half the ground's own post spacing — a bilinear surface has nothing finer to show — unless the drop is a street's
  //  level against the ground: a cut's or a grade's edge is sharp at any spacing)
  const sharp = (v: number): boolean => Math.abs(hOf(v) - terrain.rawHeightAt(P[v * 3], P[v * 3 + 2])) > 0.05
  const steep = (a: number, b: number, l: number): boolean => {
    if (l <= Math.max(D.dropEdge, terrain.stepAt(P[a * 3], P[a * 3 + 2]) * D.dropStepFrac) && !sharp(a) && !sharp(b)) return false
    const ha = hOf(a), hb = hOf(b), d = Math.abs(ha - hb)
    if (d >= D.dropMin && d > D.dropGrade * l) return true
    if (l <= D.dropScan * 1.5) return false
    const n = Math.ceil(l / D.dropScan), st = l / n, ax = P[a * 3], az = P[a * 3 + 2], dx = (P[b * 3] - ax) / n, dz = (P[b * 3 + 2] - az) / n
    let prev = ha
    for (let k = 1; k <= n; k++) {
      const h = k === n ? hb : terrain.heightAt(ax + dx * k, az + dz * k)
      if (Math.abs(h - prev) >= D.dropMin && Math.abs(h - prev) > D.dropGrade * st) return true
      prev = h
    }
    return false
  }
  const len = (a: number, b: number): number => { const dx = P[a * 3] - P[b * 3], dz = P[a * 3 + 2] - P[b * 3 + 2]; return Math.sqrt(dx * dx + dz * dz) }
  const bulge = (a: number, b: number, l: number): boolean => l > D.conformEdge && terrain.stepAt(P[a * 3], P[a * 3 + 2]) <= D.conformStep &&
    Math.abs(terrain.heightAt((P[a * 3] + P[b * 3]) / 2, (P[a * 3 + 2] + P[b * 3 + 2]) / 2) - (hOf(a) + hOf(b)) / 2) > D.conform
  // (a stack, not recursion, so the refinement can pause between any two splits)
  const stack: number[] = []
  let lo = false, hi = false
  const look = (x: number, z: number): void => { const v = side(x, z); if (v < 0) lo = true; else if (v > 0) hi = true }
  const split = (a: number, b: number, c: number, depth: number): void => {
    const ab = len(a, b), bc = len(b, c), ca = len(c, a), m = Math.max(ab, bc, ca)
    if (m > WT_EDGE && depth < 16) {
      // the sides at the corners, the edges' middles and the centre: a wall's reach is ~4 m across, a triangle here up to ~6 m
      // (no arrays or closures per triangle: this runs for every triangle of the Seine band's ground)
      const x0 = P[a * 3], z0 = P[a * 3 + 2], x1 = P[b * 3], z1 = P[b * 3 + 2], x2 = P[c * 3], z2 = P[c * 3 + 2]
      lo = false; hi = false
      look(x0, z0); look((x0 + x1) / 2, (z0 + z1) / 2)
      look(x1, z1); look((x1 + x2) / 2, (z1 + z2) / 2)
      look(x2, z2); look((x2 + x0) / 2, (z2 + z0) / 2)
      look((x0 + x1 + x2) / 3, (z0 + z1 + z2) / 3)
      if ((lo && hi) || ((lo || hi) && m > WT_NEAR_EDGE) || (D.drop && m > D.dropEdge && (steep(a, b, ab) || steep(b, c, bc) || steep(c, a, ca))) ||
        (D.conform > 0 && m > D.conformEdge && (bulge(a, b, ab) || bulge(b, c, bc) || bulge(c, a, ca)))) {
        if (m === ab) { const q = mid(a, b); stack.push(q, b, c, depth + 1, a, q, c, depth + 1) }
        else if (m === bc) { const q = mid(b, c); stack.push(q, c, a, depth + 1, b, q, a, depth + 1) }
        else { const q = mid(c, a); stack.push(q, a, b, depth + 1, c, q, b, depth + 1) }
        return
      }
    }
    if (marked && depth > 0) marked.push(out.indices.length)
    out.indices.push(a, b, c)
  }
  let t = 0
  for (let i = 0; i < I.length; i += 3) {
    stack.push(I[i], I[i + 1], I[i + 2], 0)
    while (stack.length) {
      const depth = stack.pop()!, c = stack.pop()!, b = stack.pop()!, a = stack.pop()!
      split(a, b, c, depth)
      if (++t % REFINE_SLICE === 0) yield
    }
  }
  const added = out.indices.length / 3 - n0
  wallTrianglesAdded += added
  return added
}

