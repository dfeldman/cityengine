/**
 * SEA CHANGE (Mark di Suvero, 1995), South Beach Park by Pier 40: red-orange painted steel I-beams, ~60 ft (Arts
 * Commission; the Port says 70 ft) tall, with a hung triangular plate that swings. The five beam feet are OSM's artwork
 * polygon parts (site ~8 x 8 m); how the beams lean and meet is a GUESS from memory of the silhouette (a tall diagonal,
 * two shorter legs, a cross beam at the top carrying the hanging piece). Local +x east, +z south or north as the entry's frame.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import type { Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

const ORANGE: Rgb = [0.86, 0.23, 0.07]
const TALL = 18.3             // m, top of the tallest beam (60 ft)
const DEPTH = 0.75            // I-beam depth, m
const FLANGE = 0.5            // flange width, m
const TF = 0.07               // flange thickness, m
const TW = 0.05               // web thickness, m
type V = [number, number, number]

/** an oriented box from a to b with half-sections ha (across u) and hb (across v); u from a reference up so beams keep one roll */
function obox(out: MeshBuilder, a: V, b: V, ha: number, hb: number, off: number, c: Rgb, roll = 0): void {
  const tag = surfaceTag('metal')
  let d: V = [b[0] - a[0], b[1] - a[1], b[2] - a[2]]
  const L = Math.hypot(...d); d = [d[0] / L, d[1] / L, d[2] / L]
  const ref: V = Math.abs(d[2]) > 0.9 ? [1, 0, 0] : [0, 0, 1]
  const cr = (p: V, q: V): V => [p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0]]
  const nm = (p: V): V => { const l = Math.hypot(...p); return [p[0] / l, p[1] / l, p[2] / l] }
  let u = nm(cr(ref, d))
  let v = cr(d, u)
  if (roll) { const cs = Math.cos(roll), sn = Math.sin(roll); const u2: V = [u[0] * cs + v[0] * sn, u[1] * cs + v[1] * sn, u[2] * cs + v[2] * sn]; v = cr(d, u2); u = u2 }
  const o: V = [v[0] * off, v[1] * off, v[2] * off]
  const P = (sx: number, sy: number, sz: number): V => {
    const base = sz > 0 ? b : a
    return [base[0] + o[0] + sx * ha * u[0] + sy * hb * v[0], base[1] + o[1] + sx * ha * u[1] + sy * hb * v[1], base[2] + o[2] + sx * ha * u[2] + sy * hb * v[2]]
  }
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  const N = (sx: number, sy: number, sz: number): V => [sx * u[0] + sy * v[0] + sz * d[0], sx * u[1] + sy * v[1] + sz * d[1], sx * u[2] + sy * v[2] + sz * d[2]]
  const faces: [[number, number, number][], [number, number, number]][] = [
    [[[-1, -1, 1], [1, -1, 1], [1, 1, 1], [-1, 1, 1]], [0, 0, 1]],
    [[[1, -1, -1], [-1, -1, -1], [-1, 1, -1], [1, 1, -1]], [0, 0, -1]],
    [[[1, -1, 1], [1, -1, -1], [1, 1, -1], [1, 1, 1]], [1, 0, 0]],
    [[[-1, -1, -1], [-1, -1, 1], [-1, 1, 1], [-1, 1, -1]], [-1, 0, 0]],
    [[[-1, 1, 1], [1, 1, 1], [1, 1, -1], [-1, 1, -1]], [0, 1, 0]],
    [[[-1, -1, -1], [1, -1, -1], [1, -1, 1], [-1, -1, 1]], [0, -1, 0]],
  ]
  for (const [cs, n] of faces) out.quad(cs.map(([x, y, z]) => P(x, y, z)), N(n[0], n[1], n[2]), uv, c, tag)
}

/** an I-beam from a to b: web and two flanges */
function ibeam(out: MeshBuilder, a: V, b: V, scale = 1, roll = 0): void {
  const d = DEPTH * scale, f = FLANGE * scale
  obox(out, a, b, TW / 2 * scale, d / 2 - TF * scale, 0, ORANGE, roll)
  for (const s of [-1, 1]) obox(out, a, b, f / 2, TF * scale / 2, s * (d / 2 - TF * scale / 2), ORANGE, roll)
}

export function diSuveroSeaChange(out: MeshBuilder, fit: Fit): void {
  void fit
  const g = (y: number): number => y
  // legs rising from OSM's beam feet (relative to the polygon's centre), then the long diagonal, the cross beam, the hung plate
  ibeam(out, [-0.5, 0, -2.0], [2.6, TALL, 1.0])               // the tall diagonal
  ibeam(out, [1.2, 0, 2.2], [0.1, 12.5, 0.6])                 // the second leg
  ibeam(out, [-1.8, 0, 0.0], [-3.4, 9.0, 0.9])                // the short outward leg
  ibeam(out, [2.6, 0, 0.1], [1.4, 7.0, 0.6])                  // the brace from the east foot
  ibeam(out, [3.9, g(TALL - 0.6), 1.2], [-3.6, g(TALL - 2.4), -0.4], 1.1)   // the cross beam across the top
  // the hanging piece: a rod from the cross beam's west end and a triangular plate swinging below
  const tag = surfaceTag('metal')
  obox(out, [-3.0, 11.0, -0.2], [-3.0, TALL - 2.3, -0.2], 0.03, 0.03, 0, ORANGE)
  const T: V[] = [[-3.0, 11.0, -0.2], [-4.2, 8.4, -0.2], [-1.8, 8.4, -0.2]]
  out.quad([T[0], T[1], T[2], T[2]], [0, 0, 1], [[0, 0], [1, 0], [1, 1], [0, 1]], ORANGE, tag)
  out.quad([T[0], T[2], T[1], T[1]], [0, 0, -1], [[0, 0], [1, 0], [1, 1], [0, 1]], ORANGE, tag)
}
