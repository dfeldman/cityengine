/**
 * PLACE DU TERTRE, Paris 18e (OSM area way 23369825, 36 nodes): Montmartre's painters' square. Local frame: origin at the area's
 * centroid, x east, z north (a `front: 180` point entry). Painters' easels, stools and canvases crowd the cobbled middle,
 * red-umbrella café terraces sit by the OSM restaurant nodes round the edge, a low stone kerb runs along the outline.
 * No buildings, no trees. Seeded layout; every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { box, prism, FIXED, type Rgb } from '../../../models.ts'

type P = [number, number]
// ---- the square's outline, metres from its centroid (x east, z north)
const RING: P[] = [[-18.4, -18.2], [-15.6, -18.9], [-13.5, -19.5], [-12.3, -15.6], [-7.3, -16.7], [3.4, -18.9], [7.8, -19.8], [10.6, -20.4], [17.6, -21.8], [17.9, -21.9], [18.0, -21.2], [18.2, -20.6], [18.5, -19.7], [22.3, -6.0], [26.4, 8.6], [27.6, 15.3], [28.5, 20.4], [21.8, 22.3], [11.4, 25.3], [-0.2, 28.6], [-1.3, 28.9], [-4.9, 31.0], [-5.2, 30.3], [-6.8, 26.2], [-8.1, 23.2], [-9.2, 20.5], [-10.4, 17.4], [-11.6, 11.6], [-12.6, 7.2], [-12.9, 5.8], [-14.0, 0.9], [-15.7, -7.2], [-16.2, -9.1], [-17.5, -14.6], [-17.7, -15.4]]
// café terrace anchors (the OSM restaurant nodes), pulled inward by TERRACE_PULL
const CAFES: P[] = [[17.2, 25.3], [5.6, 28.3], [29.0, 23.6], [28.5, 5.0], [-12.8, 12.7]]
// ---- tunables
const SEED = 18
const TERRACE_PULL = 3.2       // m inward from the café node
const TABLES_PER_CAFE = 5
const TABLE_SPACING = 1.9
const TABLE_R = 0.38
const TABLE_H = 0.74
const CHAIRS_PER_TABLE = 2
const UMBRELLA_EVERY = 2       // one umbrella per this many tables
const UMBRELLA_R = 1.6
const UMBRELLA_H = 2.5
const EASELS = 42
const EASEL_MIN_GAP = 2.3
const EASEL_LEG = 0.02          // half-thickness of an easel leg (m)
const EASEL_LEG_SPREAD = 0.24   // legs this far either side of the canvas centre
const EDGE_CLEAR = 6.0         // easels stay this far from the outline
const CAFE_CLEAR = 5.5         // ... and this far from a terrace centre
const PAINTER_FRACTION = 0.45  // easels with a seated painter
const KERB_H = 0.16
const KERB_W = 0.28
const KERB_GAP_AT_CAFES = 0    // m of kerb left open round a café (0 = unbroken)
const SKIP_KERB_LEN = 0.6      // kerb edges shorter than this are dropped
const COL_KERB = '#b9b2a4'
const COL_UMB = ['#b3262b', '#b3262b', '#b3262b', '#c8322f']
const COL_UMB_POLE = '#d8d2c6'
const COL_TABLE = '#2b2b2b'
const COL_CHAIR = '#5a3b26'
const COL_EASEL = '#8a6a44'
const COL_CANVAS = ['#e9dfc8', '#6d8fb8', '#d6a23a', '#b4553f', '#7aa06b', '#c9c1b5', '#3d4f7a', '#e4b6a0']
const COL_STOOL = '#3b3b40'
const COL_PAINTER = ['#2d3a5c', '#7a2e2e', '#3c5a3c', '#555', '#8a6a2a']
const COL_SKIN = '#e0b898'

const rng = (seed: number): (() => number) => {
  let s = seed >>> 0
  return () => { s = (s + 0x6d2b79f5) >>> 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
}
const inside = (x: number, z: number): boolean => {
  let c = false
  for (let i = 0, j = RING.length - 1; i < RING.length; j = i++) {
    const [xi, zi] = RING[i], [xj, zj] = RING[j]
    if ((zi > z) !== (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c
  }
  return c
}
const edgeDist = (x: number, z: number): number => {
  let best = 1e9
  for (let i = 0, j = RING.length - 1; i < RING.length; j = i++) {
    const [ax, az] = RING[j], [bx, bz] = RING[i]
    const dx = bx - ax, dz = bz - az
    const t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)))
    best = Math.min(best, Math.hypot(x - ax - t * dx, z - az - t * dz))
  }
  return best
}

export const placeDuTertre = (out: MeshBuilder, fit: Fit): void => {
  const gy = (x: number, z: number): number => fit.groundAt?.(x, z) ?? fit.grade ?? 0
  const rnd = rng(SEED)
  const c = (h: string): Rgb => hex(h)
  const tables: P[] = []

  // ---- café terraces: small round tables, bentwood chairs, red umbrellas over every second table
  for (const [cx, cz] of CAFES) {
    const L = Math.hypot(cx, cz) || 1
    const ox = cx - (cx / L) * TERRACE_PULL, oz = cz - (cz / L) * TERRACE_PULL
    // a short row of tables running along the edge (perpendicular to the pull direction)
    const tx = -cz / L, tz = cx / L
    for (let i = 0; i < TABLES_PER_CAFE; i++) {
      const o = (i - (TABLES_PER_CAFE - 1) / 2) * TABLE_SPACING
      const row = (i % 2) * 0.9
      const x = ox + tx * o - (cx / L) * row, z = oz + tz * o - (cz / L) * row
      if (!inside(x, z) || edgeDist(x, z) < 0.5) continue
      tables.push([x, z])
      const y = gy(x, z)
      prism(out, x, z, y, y + TABLE_H - 0.03, 0.04, 5, c(COL_TABLE))
      prism(out, x, z, y + TABLE_H - 0.03, y + TABLE_H, TABLE_R, 10, c(COL_TABLE))
      for (let k = 0; k < CHAIRS_PER_TABLE; k++) {
        const a = rnd() * Math.PI * 2 + k * Math.PI
        const sx = x + Math.cos(a) * (TABLE_R + 0.3), sz = z + Math.sin(a) * (TABLE_R + 0.3)
        box(out, sx, y + 0.22, sz, 0.17, 0.02, 0.17, c(COL_CHAIR))
        box(out, sx, y + 0.1, sz, 0.15, 0.1, 0.15, c(COL_CHAIR))
        box(out, sx + Math.cos(a) * 0.15, y + 0.5, sz + Math.sin(a) * 0.15, 0.03, 0.26, 0.15, c(COL_CHAIR))
      }
      if (i % UMBRELLA_EVERY === 0) {
        prism(out, x + 0.6, z, y, y + UMBRELLA_H, 0.025, 5, c(COL_UMB_POLE))
        prism(out, x + 0.6, z, y + UMBRELLA_H - 0.1, y + UMBRELLA_H + 0.35, UMBRELLA_R, 10, c(COL_UMB[i % COL_UMB.length]), undefined, 0.05)
      }
    }
  }

  // ---- painters' easels over the cobbled middle (rejection-sampled, kept clear of the terraces)
  const easels: P[] = []
  const bx0 = -18, bx1 = 28, bz0 = -21, bz1 = 29
  for (let tries = 0; easels.length < EASELS && tries < 4000; tries++) {
    const x = bx0 + rnd() * (bx1 - bx0), z = bz0 + rnd() * (bz1 - bz0)
    if (!inside(x, z) || edgeDist(x, z) < EDGE_CLEAR) continue
    if (CAFES.some(([cx, cz]) => Math.hypot(x - cx, z - cz) < CAFE_CLEAR + TERRACE_PULL * 0.3)) continue
    if (easels.some(([ex, ez]) => Math.hypot(x - ex, z - ez) < EASEL_MIN_GAP)) continue
    easels.push([x, z])
    const y = gy(x, z)
    const a = rnd() * Math.PI * 2
    const fx = Math.cos(a), fz = Math.sin(a)      // canvas faces along (fx, fz); the painter stands behind it
    const alongX = Math.abs(fx) > Math.abs(fz)
    const hx = alongX ? 0.03 : 0.3, hz = alongX ? 0.3 : 0.03
    // two splayed legs and a canvas (axis-aligned: cheap, and reads fine at ride distance)
    // two thin legs at the canvas's edges and a back leg, not one solid slab (it read as a blocky post close up)
    for (const k of [-1, 1]) box(out, x + (alongX ? 0 : k * EASEL_LEG_SPREAD), y + 0.55, z + (alongX ? k * EASEL_LEG_SPREAD : 0), EASEL_LEG, 0.55, EASEL_LEG, c(COL_EASEL))
    box(out, x - fx * 0.3, y + 0.5, z - fz * 0.3, EASEL_LEG, 0.5, EASEL_LEG, c(COL_EASEL))
    box(out, x, y + 1.25, z + (alongX ? 0 : 0.04), hx, 0.3, hz, c(COL_CANVAS[Math.floor(rnd() * COL_CANVAS.length)]))
    box(out, x + (alongX ? -0.04 * Math.sign(fx) : 0), y + 0.95, z + (alongX ? 0 : -0.04 * Math.sign(fz)), hx + 0.02, 0.02, hz + 0.02, c(COL_EASEL))
    if (rnd() < PAINTER_FRACTION) {
      const px = x - fx * 0.9, pz = z - fz * 0.9
      const py = gy(px, pz)
      box(out, px, py + 0.2, pz, 0.14, 0.2, 0.14, c(COL_STOOL))                         // stool
      box(out, px, py + 0.68, pz, 0.15, 0.25, 0.1, c(COL_PAINTER[Math.floor(rnd() * COL_PAINTER.length)]))  // torso
      prism(out, px, pz, py + 0.93, py + 1.12, 0.09, 6, c(COL_SKIN))                    // head
    }
  }

  // ---- low stone kerb along the outline: a top strip and an outer face per edge
  const kc = c(COL_KERB)
  for (let i = 0, j = RING.length - 1; i < RING.length; j = i++) {
    const [ax, az] = RING[j], [bx, bz] = RING[i]
    const len = Math.hypot(bx - ax, bz - az)
    if (len < SKIP_KERB_LEN) continue
    if (KERB_GAP_AT_CAFES > 0 && CAFES.some(([cx, cz]) => Math.hypot((ax + bx) / 2 - cx, (az + bz) / 2 - cz) < KERB_GAP_AT_CAFES)) continue
    // inward normal of the (anticlockwise-or-not) edge, chosen by testing a point just inside
    let nx = -(bz - az) / len, nz = (bx - ax) / len
    if (!inside((ax + bx) / 2 + nx * 0.4, (az + bz) / 2 + nz * 0.4)) { nx = -nx; nz = -nz }
    const ya = gy(ax, az), yb = gy(bx, bz)
    const A: [number, number, number] = [ax, ya + KERB_H, az], B: [number, number, number] = [bx, yb + KERB_H, bz]
    const A2: [number, number, number] = [ax + nx * KERB_W, ya + KERB_H, az + nz * KERB_W], B2: [number, number, number] = [bx + nx * KERB_W, yb + KERB_H, bz + nz * KERB_W]
    const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
    out.quad([A, B, B2, A2], [0, 1, 0], uv, kc, FIXED)
    out.quad([A2, B2, B, A], [0, -1, 0], uv, kc, FIXED)
    const Ag: [number, number, number] = [ax, ya, az], Bg: [number, number, number] = [bx, yb, bz]
    out.quad([Ag, Bg, B, A], [-nx, 0, -nz], uv, kc, FIXED)
    out.quad([A, B, Bg, Ag], [nx, 0, nz], uv, kc, FIXED)
  }
}
