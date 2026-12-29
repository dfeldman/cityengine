/**
 * UNESCO'S ENCLOSURE (owner's street photos, 2026-12-11): along the avenues a wall of rough rubble stone about a metre high
 * with white steel pickets on it; across the Place de Fontenoy front, tall grey steel bars on a stone curb, broken by the
 * glass entrance pavilion (unesco.ts), which stands in the line. Traced from OSM way/105940447 (wall) and way/105940418
 * (fence), plus the run in front of the Conference hall's end on the Avenue de Ségur that OSM lacks (owner's photo).
 * Same frame as unescoSiege: x east, z north about the Y's middle. Draped: y = 0 is the ground under each vertex.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade, type Rgb } from '../../kit.ts'

type P2 = [number, number]
/** rubble and pickets: Avenue de Suffren, round the corner, Avenue de Lowendal (way/105940447 up to the Fontenoy gate) */
const RUBBLE_RUNS: P2[][] = [
  [[-34.4, -158.7], [-47.8, -145.6], [-67.0, -126.8], [-83.3, -110.9], [-90.5, -103.9], [-91.7, -102.7], [-96.2, -98.3], [-106.8, -88.0],
    [-120.3, -74.8], [-131.8, -63.5], [-142.7, -52.8], [-154.8, -41.0], [-162.8, -33.2], [-151.6, -21.5], [-122.5, 8.6], [-92.3, 40.1],
    [-87.2, 45.4], [-79.5, 53.3]],
  // the Avenue de Ségur: way/105940418, then on in front of the hall's end to the Suffren corner (not in OSM)
  [[86.9, -9.9], [74.3, -29.9], [57.6, -55.0], [27.2, -100.5], [18.7, -113.3], [-34.4, -158.7]],
]
/** tall bars: the Place de Fontenoy front, either side of the glass pavilion */
const BAR_RUNS: P2[][] = [
  [[-79.0, 53.0], [-91.7, 39.6], [-86.9, 35.6], [-73.7, 49.2], [-70.2, 46.9], [-60.6, 41.8], [-52.0, 38.5], [-46.2, 36.7], [-43.3, 36.0],
    [-33.8, 33.7]],
  [[-15.7, 34.0], [-9.1, 34.9], [-6.2, 35.4], [-0.4, 36.7], [9.9, 40.1], [18.6, 44.1], [26.7, 48.8], [30.7, 44.8], [39.5, 36.2],
    [54.1, 22.0], [66.7, 9.6]],
]
/** the gates: where the ride graph's drives, paths and the Garden of Peace's cycle exit cross the line (x, z, half-width) */
const GATES: [number, number, number][] = [[-43.4, 36.0, 2.6], [-6.3, 35.4, 2.6], [39.5, 36.2, 2.6], [54.1, 22.0, 1.6], [-90.5, -103.9, 2.6], [69.7, -36.8, 1.6]]
/** a gate pier's side and how far it stands above the fence's top */
const PIER = 0.55, PIER_UP = 0.15
/** the rubble wall's height and thickness; the pickets' height above it, their spacing and width */
const RUBBLE_H = 1.15, RUBBLE_T = 0.5, PICKET_H = 1.6, PICKET_GAP = 0.2, PICKET_W = 0.045
/** the Fontenoy curb, the bars' height above it, their spacing and width */
const CURB_H = 0.35, CURB_T = 0.45, BAR_H = 2.5, BAR_GAP = 0.15, BAR_W = 0.05

const RUBBLE: Rgb = hex('#9a8f7a'), CAP: Rgb = hex('#b3aa98'), PICKET: Rgb = hex('#e6e6e2'), BAR: Rgb = hex('#868a8e'), CURB: Rgb = hex('#b8b4ab')
const UVQ: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

export function unescoEnclosure(out: MeshBuilder, fit: Fit): void {
  void fit
  const rock = surfaceTag('rock'), metal = surfaceTag('metal'), granite = surfaceTag('granite')
  /** a straight wall along a→b, t thick, from h0 to h1: both faces, the top and the two ends */
  const wall = (a: P2, b: P2, t: number, h0: number, h1: number, c: Rgb, top: Rgb, tag: number): void => {
    const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1, nx = dz / l, nz = -dx / l, o = t / 2
    const P = (q: P2, s: number, h: number): [number, number, number] => [q[0] + nx * o * s, h, q[1] + nz * o * s]
    for (const s of [1, -1]) out.quad([P(a, s, h0), P(b, s, h0), P(b, s, h1), P(a, s, h1)], [nx * s, 0, nz * s], UVQ, c, tag)
    out.quad([P(a, 1, h1), P(b, 1, h1), P(b, -1, h1), P(a, -1, h1)], [0, 1, 0], UVQ, top, tag)
    for (const [q, s] of [[a, -1], [b, 1]] as const) out.quad([P(q, 1, h0), P(q, -1, h0), P(q, -1, h1), P(q, 1, h1)], [(dx / l) * s, 0, (dz / l) * s], UVQ, shade(c, 0.9), tag)
  }
  /** upright flat bars along a→b, every `gap`, `w` wide, h0..h1, seen from both sides; and a rail along the top */
  const bars = (a: P2, b: P2, gap: number, w: number, h0: number, h1: number, c: Rgb): void => {
    const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1, tx = dx / l, tz = dz / l, nx = tz, nz = -tx
    const n = Math.max(1, Math.round(l / gap))
    for (let i = 0; i <= n; i++) {
      const cx = a[0] + (dx * i) / n, cz = a[1] + (dz * i) / n, hw = w / 2
      const A: [number, number, number] = [cx - tx * hw, h0, cz - tz * hw], B: [number, number, number] = [cx + tx * hw, h0, cz + tz * hw]
      const C: [number, number, number] = [B[0], h1, B[2]], D: [number, number, number] = [A[0], h1, A[2]]
      out.quad([A, B, C, D], [nx, 0, nz], UVQ, c, metal)
      out.quad([A, B, C, D], [-nx, 0, -nz], UVQ, shade(c, 0.9), metal)
    }
    for (const h of [h1 - 0.12, h0 + 0.1]) {
      const A: [number, number, number] = [a[0], h, a[1]], B: [number, number, number] = [b[0], h, b[1]]
      const C: [number, number, number] = [b[0], h + 0.06, b[1]], D: [number, number, number] = [a[0], h + 0.06, a[1]]
      out.quad([A, B, C, D], [nx, 0, nz], UVQ, c, metal)
      out.quad([A, B, C, D], [-nx, 0, -nz], UVQ, shade(c, 0.9), metal)
    }
  }
  /** the pieces of a→b left between the gates, and a pier at each gate's side */
  const pieces = (a: P2, b: P2, top: number): [P2, P2][] => {
    const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1
    const cut: [number, number][] = []
    for (const [gx, gz, hw] of GATES) {
      const t = ((gx - a[0]) * dx + (gz - a[1]) * dz) / (l * l), d = Math.abs((gx - a[0]) * dz - (gz - a[1]) * dx) / l
      if (d < 1.5 && t > -hw / l && t < 1 + hw / l) cut.push([t - hw / l, t + hw / l])
    }
    cut.sort((p, q) => p[0] - q[0])
    const out_: [P2, P2][] = []
    let t0 = 0
    const P = (t: number): P2 => [a[0] + dx * t, a[1] + dz * t]
    for (const [c0, c1] of cut) {
      if (c0 > t0) out_.push([P(t0), P(Math.min(1, c0))])
      for (const t of [c0, c1]) if (t > 0 && t < 1) { const [px, pz] = P(t); pierAt(px, pz, top) }
      t0 = Math.max(t0, c1)
    }
    if (t0 < 1) out_.push([P(t0), P(1)])
    return out_
  }
  const pierAt = (x: number, z: number, top: number): void => wall([x - PIER / 2, z], [x + PIER / 2, z], PIER, -0.3, top + PIER_UP, CURB, CAP, granite)
  for (const run of RUBBLE_RUNS) for (let i = 0; i + 1 < run.length; i++) for (const [a, b] of pieces(run[i], run[i + 1], RUBBLE_H + PICKET_H)) {
    wall(a, b, RUBBLE_T, -0.3, RUBBLE_H, RUBBLE, CAP, rock)
    bars(a, b, PICKET_GAP, PICKET_W, RUBBLE_H, RUBBLE_H + PICKET_H, PICKET)
  }
  for (const run of BAR_RUNS) for (let i = 0; i + 1 < run.length; i++) for (const [a, b] of pieces(run[i], run[i + 1], CURB_H + BAR_H)) {
    wall(a, b, CURB_T, -0.3, CURB_H, CURB, CURB, granite)
    bars(a, b, BAR_GAP, BAR_W, CURB_H, CURB_H + BAR_H, BAR)
  }
}
