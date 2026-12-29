/**
 * Two Paris landscape set-pieces (audit 2026-12-07; photos from Commons: "Square du Vert-Galant, Paris February 2019",
 * "Flood in Paris january 2018 - Square du Vert-Galant from above", "Rendez-vous aux jardins 2013, Paris (7)", "Bibliothèque Nationale de
 * France, October 2016 008"; OSM leisure=park way/53570787 and the BnF's garden way/23823660, local pbf).
 *
 *   squareVertGalant      the willow-shaded tip of the Cité below the Pont Neuf: a low quay-level garden, its stone embankment with the
 *                         low iron rail of the photographs, a weeping willow at the very point, chestnuts and planes down the middle,
 *                         benches. The terre-plein with Henri IV and its two stairs are bugs/terre-plein.ts and stay as they are.
 *   bnfEsplanadeDeck      the Bibliothèque François-Mitterrand's raised plank deck round the sunken garden, the glass cloister walls
 *                         with the steel-mesh screens (surface NET) behind them, and the pine forest on the garden floor (Scots pines,
 *                         with oaks and birches among them, as in the photograph). Replaces extras.ts bnfEsplanade (axis-aligned
 *                         garden guessed at 0.72 x 0.42 of the deck, no trees).
 * Both place their ground-fixed details by world coordinates through fit.toLocal, so the entry's rotation and centre only have to be
 * near. Heights come from fit.groundAt (the bake's lidar has the quay and the sunken garden as ground).
 */
import { MeshBuilder } from '../../../buildings.ts'
import { box, prism, strut, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { topiaryBall } from '../../../topiary.ts'
import type { Fit } from '../../fit.ts'

type P = [number, number]
const FIXED = 0
const STONE = surfaceTag('ashlar'), METAL = surfaceTag('metal'), LEAF = surfaceTag('foliage'), PLANKS = surfaceTag('planks')
const GLASS = surfaceTag('glass'), NET = surfaceTag('net')

// ---- tunable: Vert-Galant
export const VG_RING_WORLD: P[] = [[643, -348], [636, -346], [629, -342], [622, -340], [602, -332], [600, -331], [583, -324], [563, -316], [562, -317], [561, -318], [560, -320], [561, -321], [578, -335], [580, -337], [591, -345], [593, -347], [629, -373], [630, -372], [636, -364], [637, -361], [638, -359], [640, -356], [643, -350]]
export const VG_COPING_W = 0.45      // the stone coping round the edge
export const VG_COPING_H = 0.3
export const VG_WALL_DROP = 4.0      // the embankment wall goes this far below the ground, down into the water
export const VG_RAIL_H = 0.95        // the iron rail along the edge (the photographs show a low one)
export const VG_RAIL_STEP = 2.2
export const VG_TREES = 15           // chestnuts and planes down the middle
export const VG_TREE_H: [number, number] = [9, 15]
export const VG_WILLOW_R = 6.5       // the weeping willow's crown at the point
export const VG_WILLOW_H = 9.5
export const VG_BENCHES = 8
export const VG_WILLOW_WORLD: P = [573, -324]   // the point, drawn in
export const VG_WALK_FROM: P = [585, -332]      // the benches stand along this walk, to the terre-plein end
export const VG_WALK_TO: P = [634, -355]
const STONE_COL: Rgb = [0.74, 0.69, 0.58]
const COPING_COL: Rgb = [0.82, 0.78, 0.68]
const IRON: Rgb = [0.12, 0.13, 0.12]
const LAWN: Rgb = [0.26, 0.37, 0.15]
const GRAVEL: Rgb = [0.67, 0.6, 0.47]
const WOOD: Rgb = [0.4, 0.3, 0.2]

// ---- tunable: BnF
export const BNF_GARDEN_WORLD: P[] = [[3287, -3041], [3197, -2934], [3194, -2937], [3181, -2920], [3184, -2917], [3173, -2904], [3134, -2935], [3214, -3032], [3216, -3031], [3229, -3047], [3228, -3048], [3248, -3073]]
export const BNF_MARGIN = 2.0        // the deck's opening outside the garden's own outline
export const BNF_DECK_T = 0.3
export const BNF_PINE_GRID = 7.4     // m between trees, jittered
export const BNF_PINE_SHARE = 0.68   // the rest oak and birch
export const BNF_PINE_H: [number, number] = [13, 21]
export const BNF_RAIL_H = 1.1
export const BNF_POST_STEP = 6
export const BNF_FLOOR_PATH_W = 3.2
const WOOD_DECK: Rgb = [0.52, 0.4, 0.28]
const STEEL: Rgb = [0.5, 0.53, 0.55]
const GLASS_COL: Rgb = [0.22, 0.3, 0.34]
const PINE: Rgb = [0.1, 0.22, 0.13]
const OAK: Rgb = [0.2, 0.34, 0.12]
const BIRCH: Rgb = [0.34, 0.5, 0.2]
const BARK: Rgb = [0.3, 0.2, 0.14]
const FLOOR_GREEN: Rgb = [0.17, 0.25, 0.11]

const rng = (seed: number) => (): number => { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296 }
const inside = (poly: P[], x: number, z: number): boolean => {
  let c = false
  for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
    const [xi, zi] = poly[i], [xj, zj] = poly[j]
    if ((zi > z) !== (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c
  }
  return c
}
/** the distance from a point to the nearest edge of a ring */
const edgeDist = (poly: P[], x: number, z: number): number => {
  let best = 1e9
  for (let i = 0; i < poly.length; i++) {
    const [ax, az] = poly[i], [bx, bz] = poly[(i + 1) % poly.length]
    const dx = bx - ax, dz = bz - az, t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
    best = Math.min(best, Math.hypot(x - ax - t * dx, z - az - t * dz))
  }
  return best
}
/** world ring into the model's frame; without fit.toLocal (a test, a showcase) the ring is recentred on itself and, if `box` is given, scaled to fill that share of the footprint */
const toLocalRing = (fit: Fit, w: P[], box?: [number, number]): P[] => {
  if (fit.toLocal) return w.map(([x, z]) => { const l = fit.toLocal!(x, z); return [l.x, l.z] as P })
  const cx = w.reduce((a, p) => a + p[0], 0) / w.length, cz = w.reduce((a, p) => a + p[1], 0) / w.length
  let k = 1
  if (box) {
    const ex = Math.max(...w.map((p) => Math.abs(p[0] - cx))), ez = Math.max(...w.map((p) => Math.abs(p[1] - cz)))
    k = Math.min(box[0] / ex, box[1] / ez)
  }
  return w.map(([x, z]) => [(x - cx) * k, (z - cz) * k] as P)
}

/** a broad-leaved tree: a trunk and two masses of leaf */
function broadTree(out: MeshBuilder, x: number, y: number, z: number, h: number, leaf: Rgb, seed: number): void {
  const r = h * 0.3
  prism(out, x, z, y - 0.2, y + h * 0.5, Math.max(0.2, h * 0.022), 6, BARK, FIXED, Math.max(0.12, h * 0.014))
  topiaryBall(out, x, y + h * 0.36, z, r, leaf, { tag: LEAF, seed, sink: 0, wobble: 0.16 })
  topiaryBall(out, x + r * 0.25, y + h * 0.6, z - r * 0.15, r * 0.75, leaf, { tag: LEAF, seed: seed + 1, sink: 0.4, wobble: 0.16 })
}
/** a Scots pine: a tall bare trunk and three narrow tiers of dark needle at the top */
function pine(out: MeshBuilder, x: number, y: number, z: number, h: number, seed: number): void {
  prism(out, x, z, y - 0.2, y + h * 0.9, Math.max(0.18, h * 0.014), 6, BARK, FIXED, 0.08)
  const r = h * 0.17
  for (let k = 0; k < 3; k++) {
    const y0 = y + h * (0.5 + k * 0.17)
    prism(out, x, z, y0, y0 + h * 0.28, r * (1 - k * 0.22), 7, PINE, LEAF, r * 0.1, true, seed + k)
  }
}

/** SQUARE DU VERT-GALANT (see the file header). */
export function squareVertGalant(out: MeshBuilder, fit: Fit): void {
  const g = (x: number, z: number): number => fit.groundAt ? fit.groundAt(x, z) : 0
  const ring = toLocalRing(fit, VG_RING_WORLD, [fit.hx * 0.9, fit.hz * 0.9])
  const n = ring.length
  // the embankment: coping and the wall down into the water, along every edge
  for (let i = 0; i < n; i++) {
    const [ax, az] = ring[i], [bx, bz] = ring[(i + 1) % n]
    const len = Math.hypot(bx - ax, bz - az)
    if (len < 0.3) continue
    const steps = Math.max(1, Math.ceil(len / 6))
    for (let s = 0; s < steps; s++) {
      const t0 = s / steps, t1 = (s + 1) / steps
      const x0 = ax + (bx - ax) * t0, z0 = az + (bz - az) * t0, x1 = ax + (bx - ax) * t1, z1 = az + (bz - az) * t1
      const cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, y = Math.min(g(cx, cz), g(x0, z0), g(x1, z1))
      // a slab turned along the edge, as a strut: coping on top, the wall below it
      strut(out, [x0, y - VG_WALL_DROP / 2, z0], [x1, y - VG_WALL_DROP / 2, z1], 0.5, VG_WALL_DROP, STONE_COL, STONE, false)
      strut(out, [x0, y - VG_COPING_H / 2 + 0.02, z0], [x1, y - VG_COPING_H / 2 + 0.02, z1], VG_COPING_W * 2, VG_COPING_H, COPING_COL, STONE, false)
      // the low iron rail: a top bar and a post every VG_RAIL_STEP
      strut(out, [x0, y + VG_RAIL_H, z0], [x1, y + VG_RAIL_H, z1], 0.05, 0.05, IRON, METAL, false)
      strut(out, [x0, y + VG_RAIL_H * 0.45, z0], [x1, y + VG_RAIL_H * 0.45, z1], 0.03, 0.03, IRON, METAL, false)
      for (let p = 0; p < len / steps; p += VG_RAIL_STEP) {
        const u = t0 + ((t1 - t0) * p) / (len / steps)
        box(out, ax + (bx - ax) * u, y + VG_RAIL_H / 2, az + (bz - az) * u, 0.03, VG_RAIL_H / 2, 0.03, IRON, METAL)
      }
    }
  }
  // the lawn and its gravel walk down the middle: a thin skin just over the ground, in the polygon's own outline
  const cxs = ring.map((p) => p[0]), czs = ring.map((p) => p[1])
  const x0 = Math.min(...cxs), x1 = Math.max(...cxs), z0 = Math.min(...czs), z1 = Math.max(...czs)
  const cell = 2.5
  for (let x = x0; x < x1; x += cell) {
    for (let z = z0; z < z1; z += cell) {
      const mx = x + cell / 2, mz = z + cell / 2
      if (!inside(ring, mx, mz) || edgeDist(ring, mx, mz) < VG_COPING_W + 0.1) continue
      const y = g(mx, mz) + 0.04
      out.quad([[x, y, z], [x, y, z + cell], [x + cell, y, z + cell], [x + cell, y, z]], [0, 1, 0], [[0, 0], [0, 1], [1, 1], [1, 0]], LAWN, FIXED)
    }
  }
  // trees, deterministically placed inside, away from the edge: chestnuts and planes, a few tall ones
  const r = rng(53570787)
  const leaves: Rgb[] = [[0.14, 0.27, 0.09], [0.18, 0.31, 0.1], [0.21, 0.33, 0.12]]
  let placed = 0
  for (let tries = 0; tries < 400 && placed < VG_TREES; tries++) {
    const x = x0 + r() * (x1 - x0), z = z0 + r() * (z1 - z0)
    if (!inside(ring, x, z) || edgeDist(ring, x, z) < 2.2) continue
    broadTree(out, x, g(x, z), z, VG_TREE_H[0] + r() * (VG_TREE_H[1] - VG_TREE_H[0]), leaves[placed % 3], placed * 3)
    placed++
  }
  // the weeping willow at the point (world coordinates, drawn in a few metres from the tip)
  const w: P[] = fit.toLocal ? toLocalRing(fit, [VG_WILLOW_WORLD, VG_WALK_FROM, VG_WALK_TO]) : [[x0 + 3, (z0 + z1) / 2], [x0 + 6, (z0 + z1) / 2], [x1 - 6, (z0 + z1) / 2]]
  const [wx, wz] = w[0]
  const wy = g(wx, wz)
  prism(out, wx, wz, wy - 0.2, wy + VG_WILLOW_H * 0.35, 0.45, 7, BARK, FIXED, 0.3)
  topiaryBall(out, wx, wy + VG_WILLOW_H * 0.3, wz, VG_WILLOW_R, [0.3, 0.4, 0.14], { tag: LEAF, seed: 7, sink: 0, wobble: 0.2 })
  // the hanging curtain: long pale-green strands round the crown
  for (let i = 0; i < 18; i++) {
    const a = (i / 18) * Math.PI * 2, rr = VG_WILLOW_R * (0.85 + 0.2 * Math.sin(i * 2.7))
    const top: [number, number, number] = [wx + Math.sin(a) * rr, wy + VG_WILLOW_H * 0.62, wz + Math.cos(a) * rr]
    strut(out, top, [top[0] + Math.sin(a) * 0.5, wy + 1.2 + 0.8 * Math.abs(Math.sin(i * 1.9)), top[2] + Math.cos(a) * 0.5], 0.5, 0.25, [0.45, 0.55, 0.24], LEAF, false)
  }
  // benches along the middle walk (long axis), facing the water
  for (let i = 0; i < VG_BENCHES; i++) {
    const t = (i + 0.5) / VG_BENCHES
    const bx = w[1][0] + (w[2][0] - w[1][0]) * t, bz = w[1][1] + (w[2][1] - w[1][1]) * t
    if (!inside(ring, bx, bz) || edgeDist(ring, bx, bz) < 2) continue
    const by = g(bx, bz)
    box(out, bx, by + 0.45, bz, 0.9, 0.04, 0.22, WOOD, FIXED)
    box(out, bx, by + 0.75, bz - 0.2, 0.9, 0.2, 0.03, WOOD, FIXED)
    box(out, bx - 0.8, by + 0.22, bz, 0.04, 0.22, 0.2, IRON, METAL)
    box(out, bx + 0.8, by + 0.22, bz, 0.04, 0.22, 0.2, IRON, METAL)
  }
  void GRAVEL
}

/** THE BnF ESPLANADE (see the file header). Local frame as the entry places it: x along the deck's long axis. */
export function bnfEsplanadeDeck(out: MeshBuilder, fit: Fit): void {
  const hx = fit.hx, hz = fit.hz
  const g = (x: number, z: number): number => fit.groundAt ? fit.groundAt(x, z) : 0
  const gr = toLocalRing(fit, BNF_GARDEN_WORLD, [hx * 0.6, hz * 0.45])
  const gxs = gr.map((p) => p[0]), gzs = gr.map((p) => p[1])
  const ox0 = Math.min(...gxs) - BNF_MARGIN, ox1 = Math.max(...gxs) + BNF_MARGIN
  const oz0 = Math.min(...gzs) - BNF_MARGIN, oz1 = Math.max(...gzs) + BNF_MARGIN
  const ocx = (ox0 + ox1) / 2, ocz = (oz0 + oz1) / 2
  const floor = g(ocx, ocz)
  // the deck's level: the median of the ground just outside the opening on four sides (the corners hold the towers' stairs)
  const around = [g(ox0 - 10, ocz), g(ox1 + 10, ocz), g(ocx, oz0 - 10), g(ocx, oz1 + 10)].sort((p, q) => p - q)
  const deck = fit.groundAt ? (around[1] + around[2]) / 2 + 0.08 : floor + 14
  // the deck: four slabs of planks round the opening
  const slab = (x0: number, x1: number, z0: number, z1: number): void => box(out, (x0 + x1) / 2, deck - BNF_DECK_T / 2, (z0 + z1) / 2, (x1 - x0) / 2, BNF_DECK_T / 2, (z1 - z0) / 2, WOOD_DECK, PLANKS)
  slab(-hx, hx, oz1, hz)
  slab(-hx, hx, -hz, oz0)
  slab(-hx, ox0, oz0, oz1)
  slab(ox1, hx, oz0, oz1)
  // the cloister: glass down from the deck edge to the garden, steel-mesh screens just inside it, and a glass-and-steel rail on top
  const mid = (deck + floor) / 2, half = (deck - floor) / 2
  const wall = (x0: number, z0: number, x1: number, z1: number): void => {
    const cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, hxw = Math.abs(x1 - x0) / 2, hzw = Math.abs(z1 - z0) / 2
    const alongX = hxw > hzw
    const inwardX = alongX ? 0 : (cx < ocx ? 1 : -1), inwardZ = alongX ? (cz < ocz ? 1 : -1) : 0
    box(out, cx, mid, cz, alongX ? hxw : 0.08, half, alongX ? 0.08 : hzw, GLASS_COL, GLASS)
    // the screen, a hand's breadth in front, on a steel frame
    box(out, cx + inwardX * 0.5, mid, cz + inwardZ * 0.5, alongX ? hxw : 0.03, half * 0.96, alongX ? 0.03 : hzw, STEEL, NET)
    // balustrade
    box(out, cx, deck + BNF_RAIL_H, cz, alongX ? hxw : 0.04, 0.04, alongX ? 0.04 : hzw, STEEL, METAL)
    box(out, cx, deck + BNF_RAIL_H * 0.5, cz, alongX ? hxw : 0.02, BNF_RAIL_H * 0.5, alongX ? 0.02 : hzw, GLASS_COL, GLASS)
    const len = alongX ? hxw * 2 : hzw * 2
    for (let p = 0; p <= len; p += BNF_POST_STEP) {
      const px = alongX ? x0 + p : cx, pz = alongX ? cz : Math.min(z0, z1) + p
      box(out, px, mid, pz, 0.1, half, 0.1, STEEL, METAL)
      box(out, px, deck + BNF_RAIL_H / 2, pz, 0.04, BNF_RAIL_H / 2, 0.04, STEEL, METAL)
    }
    for (let y = floor + 3.4; y < deck - 0.5; y += 3.4) box(out, cx, y, cz, alongX ? hxw : 0.07, 0.05, alongX ? 0.07 : hzw, STEEL, METAL)
  }
  wall(ox0, oz0, ox1, oz0)
  wall(ox0, oz1, ox1, oz1)
  wall(ox0, oz0, ox0, oz1)
  wall(ox1, oz0, ox1, oz1)
  // the forest floor, and a path down the garden's length
  const FL = floor + 0.05
  out.quad([[ox0, FL, oz0], [ox0, FL, oz1], [ox1, FL, oz1], [ox1, FL, oz0]], [0, 1, 0], [[0, 0], [0, 1], [1, 1], [1, 0]], FLOOR_GREEN, FIXED)
  box(out, ocx, FL + 0.03, ocz, (ox1 - ox0) / 2 - 1, 0.02, BNF_FLOOR_PATH_W / 2, [0.55, 0.48, 0.36], FIXED)
  // the pine forest: a jittered grid inside the garden, a few metres back from the glass
  const r = rng(23823660)
  let i = 0
  for (let x = ox0 + 3; x < ox1 - 3; x += BNF_PINE_GRID) {
    for (let z = oz0 + 3; z < oz1 - 3; z += BNF_PINE_GRID) {
      const tx = x + (r() - 0.5) * BNF_PINE_GRID * 0.8, tz = z + (r() - 0.5) * BNF_PINE_GRID * 0.8
      if (Math.abs(tz - ocz) < BNF_FLOOR_PATH_W / 2 + 1.2) continue
      const h = BNF_PINE_H[0] + r() * (BNF_PINE_H[1] - BNF_PINE_H[0])
      if (r() < BNF_PINE_SHARE) pine(out, tx, floor, tz, h, i)
      else broadTree(out, tx, floor, tz, h * 0.7, r() < 0.5 ? OAK : BIRCH, i)
      i++
    }
  }
}
