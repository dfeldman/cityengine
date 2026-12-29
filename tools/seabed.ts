/**
 * THE SEA HAS A BED (2026-12-18). The elevation tiles leave shoals, sandbars and smeared fill under the drawn sea —
 * ground a metre or three OVER the sea's surface 50 m and more out from the coastline at Crissy Field, the Marina,
 * Aquatic Park and round the Ferry Building — and the water cut (render/city.ts dropDryWater) drops every water
 * triangle over ground above the sea, so those showed as dry green strips in the bay. The runtime held it off the
 * beaches only (render/beach-surf.ts seaClamp), because over the whole sea it also sank the ground under the piers'
 * sheds and flattened the sea stacks. Here, in the bake, with the structures known:
 *
 *   every post under OPEN sea is held at or under   sea + LIFT·(1 − w) − DEPTH·w,   w = smoothstep(d / BLEND),
 *
 * `d` being its distance to the nearest post that is not open sea (land, a hole in the sea ring, or GUARDED). Guarded
 * is anything that stands in the sea on the ground: a building's footprint, a pier, breakwater or bridge outline, a
 * bridge's way, a landmark placed by point (Seal Rocks' stacks) — each dilated by `PAD` so a bilinear sample on its
 * edge reads no lowered post. Guarded posts count as shore, so the bed ramps up to a pier rather than stepping at it.
 *
 * Only ever LOWERS, and only posts in the sea: land, ponds, rivers and the guarded posts keep their heights exactly.
 * LIFT is under render/city.ts WATER_DRY_RISE (1.5), so the water cut keeps every triangle over open sea.
 */
export const SEABED_BAKE_DEPTH = 2.5   // m under the sea the bed is held, BLEND m and more out
export const SEABED_BAKE_BLEND = 60    // m from the shore over which the allowance falls from LIFT to −DEPTH
export const SEABED_BAKE_LIFT = 1.2    // m over the sea the bed may stand at the shore itself (< WATER_DRY_RISE)
export const SEABED_BAKE_PAD = 6       // m: each guarded structure's footprint is dilated by this
export const SEABED_BAKE_PIER_HALF = 5 // m: half the width of a pier or breakwater drawn as a line (no width tag)
export const SEABED_BAKE_BRIDGE_HALF = 10 // m: half the width of a bridge's way (no width tag)
/**
 * m: on a tile that ships the COARSE grid (20 m posts, each the mean of the 4 m posts within 8 m of it, read bilinearly), a
 * lowered post this close to land or a guarded structure would drag the land's own heights down with it: a point on land
 * reads the four posts of its cell (up to 20·√2 m away), and each of those averages fine posts 8 m round it. 28.3 + 8 + a
 * post's slack: posts nearer than this to the shore there keep their data. Tiles that ship the fine grid need only PAD.
 */
export const SEABED_BAKE_COARSE_KEEP = 40

export interface Grid {
  h: { [i: number]: number; length: number }
  cols: number
  rows: number
  x0: number
  z0: number
  step: number
}

type Ring = { x: number; z: number }[]

/** A feature that stands in the sea on the ground: a polygon (`ring`) or a polyline (`line`) dilated by `half` + PAD, or a disc. */
export type Guard = { ring: Ring } | { line: Ring; half: number } | { x: number; z: number; r: number }

function inside(r: Ring, x: number, z: number): boolean {
  let o = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
    if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o
  }
  return o
}

function segDist(pts: Ring, closed: boolean, x: number, z: number): number {
  let best = Infinity
  const n = pts.length
  for (let i = closed ? 0 : 1; i < n; i++) {
    const a = pts[i === 0 ? n - 1 : i - 1], b = pts[i], dx = b.x - a.x, dz = b.z - a.z
    const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz || 1e-9)))
    best = Math.min(best, Math.hypot(a.x + dx * t - x, a.z + dz * t - z))
  }
  return best
}

/** The guarded posts (1) among the sea posts (`sea[k]` 1) of a grid. */
export function rasterGuards(g: Grid, sea: Uint8Array, guards: Guard[], pad = SEABED_BAKE_PAD): Uint8Array {
  const out = new Uint8Array(g.cols * g.rows)
  for (const f of guards) {
    let x0: number, x1: number, z0: number, z1: number, reach: number
    if ('r' in f) { reach = f.r + pad; x0 = f.x - reach; x1 = f.x + reach; z0 = f.z - reach; z1 = f.z + reach } else {
      const pts = 'ring' in f ? f.ring : f.line
      if (pts.length < 2) continue
      reach = pad + ('half' in f ? f.half : 0)
      x0 = Infinity; x1 = -Infinity; z0 = Infinity; z1 = -Infinity
      for (const p of pts) { x0 = Math.min(x0, p.x); x1 = Math.max(x1, p.x); z0 = Math.min(z0, p.z); z1 = Math.max(z1, p.z) }
      x0 -= reach; x1 += reach; z0 -= reach; z1 += reach
    }
    const c0 = Math.max(0, Math.floor((x0 - g.x0) / g.step)), c1 = Math.min(g.cols - 1, Math.ceil((x1 - g.x0) / g.step))
    const r0 = Math.max(0, Math.floor((z0 - g.z0) / g.step)), r1 = Math.min(g.rows - 1, Math.ceil((z1 - g.z0) / g.step))
    for (let r = r0; r <= r1; r++) {
      for (let c = c0; c <= c1; c++) {
        const k = r * g.cols + c
        if (!sea[k] || out[k]) continue
        const x = g.x0 + c * g.step, z = g.z0 + r * g.step
        let hit: boolean
        if ('r' in f) hit = Math.hypot(x - f.x, z - f.z) <= reach
        else if ('ring' in f) hit = inside(f.ring, x, z) || segDist(f.ring, true, x, z) <= reach
        else hit = segDist(f.line, false, x, z) <= reach
        if (hit) out[k] = 1
      }
    }
  }
  return out
}

/**
 * Lower the open-sea posts of `g` to the bed profile above. `sea[k]`: the post is under a sea ring (holes excluded);
 * `guard[k]`: it is a guarded structure's; `skip[k]` (optional): leave it as it is (it still counts as sea or not for
 * the distances — the coarse grid's posts the fine grid covers); `coarse[k]` (optional): the post's tile ships the coarse
 * grid, so it is left within COARSE_KEEP of the shore. Returns the number of posts lowered and the largest drop.
 */
export function carveSeabed(g: Grid, seaLevel: number, sea: Uint8Array, guard: Uint8Array, skip?: Uint8Array,
  coarse?: Uint8Array, k = { depth: SEABED_BAKE_DEPTH, blend: SEABED_BAKE_BLEND, lift: SEABED_BAKE_LIFT, keep: SEABED_BAKE_COARSE_KEEP }): { lowered: number; maxDrop: number } {
  const { cols, rows, step } = g, n = cols * rows
  // chamfer distance (3-4 weights, in metres) to the nearest post that is not open sea; capped past the blend
  const CAP = Math.max(k.blend, k.keep) + 2 * step
  const d = new Float32Array(n)
  for (let i = 0; i < n; i++) d[i] = sea[i] && !guard[i] ? CAP : 0
  const diag = step * Math.SQRT2
  for (let r = 0; r < rows; r++) {
    for (let c = 0; c < cols; c++) {
      const i = r * cols + c
      if (!d[i]) continue
      let v = d[i]
      if (c > 0) v = Math.min(v, d[i - 1] + step)
      if (r > 0) {
        v = Math.min(v, d[i - cols] + step)
        if (c > 0) v = Math.min(v, d[i - cols - 1] + diag)
        if (c < cols - 1) v = Math.min(v, d[i - cols + 1] + diag)
      }
      d[i] = v
    }
  }
  for (let r = rows - 1; r >= 0; r--) {
    for (let c = cols - 1; c >= 0; c--) {
      const i = r * cols + c
      if (!d[i]) continue
      let v = d[i]
      if (c < cols - 1) v = Math.min(v, d[i + 1] + step)
      if (r < rows - 1) {
        v = Math.min(v, d[i + cols] + step)
        if (c < cols - 1) v = Math.min(v, d[i + cols + 1] + diag)
        if (c > 0) v = Math.min(v, d[i + cols - 1] + diag)
      }
      d[i] = v
    }
  }
  let lowered = 0, maxDrop = 0
  for (let i = 0; i < n; i++) {
    if (!sea[i] || guard[i] || skip?.[i] || (coarse?.[i] && d[i] < k.keep)) continue
    const q = Math.min(1, d[i] / k.blend), w = q * q * (3 - 2 * q)
    const bed = seaLevel + k.lift * (1 - w) - k.depth * w
    if (g.h[i] > bed) {
      maxDrop = Math.max(maxDrop, g.h[i] - bed)
      g.h[i] = Math.round(bed * 100) / 100
      lowered++
    }
  }
  return { lowered, maxDrop }
}
