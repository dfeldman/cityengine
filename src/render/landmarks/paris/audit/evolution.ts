/**
 * LA GRANDE GALERIE DE L'ÉVOLUTION (5e, Jardin des Plantes, OSM way/83913793): Jules André's gallery of 1889, a pale
 * cream stone palace closing the garden's central allée. The long garden front (about 91 m) is a rusticated ground
 * storey under a tall first floor of arched windows between pilasters, a deep cornice, a grey mansard, a domed
 * pavilion at each end (a great arched window over steps) and a low pedimented centre with a medallion. Over the
 * nave the roof is glass and iron. The OSM outline is a slightly tapered 91 × 56..75 m quadrilateral; it is used as is.
 *
 * Frame: fit.ring, front −z (manifest `front` ≈ 70, towards the garden's allée). The longest edge facing −z is the
 * garden front; the other three edges get the same storeys with plainer detail.
 * Heights from the IGN lidar MNS (docs/landmarks/MODEL-EVOLUTION.md): eaves ≈ 21 m, mansard top 27–28 m, glass ridge
 * ≈ 30–31 m, domes ≈ 29 m. Bay rhythm, the window shapes and the pavilion widths are read from Commons photos.
 */
import { MeshBuilder } from '../../../buildings.ts'
import { box, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { dome, hex } from '../../kit.ts'
import { boxAlong, edgeAt } from '../../parts.ts'

export type P2 = { x: number; z: number }
export const STUCCO = surfaceTag('stucco'), METAL = surfaceTag('metal'), GLASSY = surfaceTag('glass')

/* ---- tunables (metres) ---- */
const T = {
  plinth: 1.0,          // the stone base under the rustication
  ground: 8.2,          // top of the rusticated ground storey
  eaves: 21,            // the cornice's top
  cornice: 1.4,
  mansardLow: 4.2,      // first (steep) roof band: inset and rise
  mansardLowRise: 5.5,
  mansardTopInset: 9,   // second band reaches this inset, y = flatTop
  flatTop: 28,
  glassHalfW: 8.5, glassRise: 3.2, glassInsetX: 12,
  bay: 3.9,             // front bay pitch
  endPav: 13,           // end pavilion width along the front
  endPavTop: 24.5,      // walls of the end pavilions
  endProj: 1.6,
  domeR: 5.6, domeH: 5.2, drumH: 3,
  centre: 17, centreTop: 24.0, pedH: 3.2,
  sideBay: 4.4,
}
const STONE: Rgb = [0.82, 0.76, 0.62], TRIM: Rgb = [0.86, 0.81, 0.69], RUST: Rgb = [0.78, 0.72, 0.58]
const SLATE: Rgb = hex('#4a5057'), ZINC: Rgb = [0.5, 0.55, 0.58], GLASS: Rgb = [0.22, 0.27, 0.3]
const SKY: Rgb = [0.55, 0.68, 0.72], IRON: Rgb = [0.18, 0.2, 0.2], DARKW: Rgb = [0.16, 0.18, 0.2]

const area = (r: P2[]): number => r.reduce((a, p, i) => { const q = r[(i + 1) % r.length]; return a + p.x * q.z - q.x * p.z }, 0) / 2
const ccw = (r: P2[]): P2[] => (area(r) > 0 ? r : [...r].reverse())
export type E = ReturnType<typeof edgeAt>

export function panel(out: MeshBuilder, e: E, u0: number, u1: number, y0: number, y1: number, d: number, c: Rgb, tag = 0): void {
  const P = (u: number, y: number): [number, number, number] => [e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d]
  out.quad([P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)], [e.nx, 0, e.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], c, tag)
}
/** a round head: a half disc of width w centred at u, springing at y */
export function head(out: MeshBuilder, e: E, u: number, y: number, w: number, d: number, c: Rgb, tag = 0): void {
  const r = w / 2, n = 6
  const P = (uu: number, yy: number): [number, number, number] => [e.a.x + e.tx * uu + e.nx * d, yy, e.a.z + e.tz * uu + e.nz * d]
  for (let k = 0; k < n; k++) {
    const a0 = (k / n) * Math.PI, a1 = ((k + 1) / n) * Math.PI
    out.quad([P(u, y), P(u + Math.cos(a0) * r, y + Math.sin(a0) * r), P(u + Math.cos(a1) * r, y + Math.sin(a1) * r), P(u, y)], [e.nx, 0, e.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], c, tag)
  }
}
/** an arched window: surround (stone) then glass, springing at `top` */
export function arched(out: MeshBuilder, e: E, u: number, y0: number, y1: number, w: number, d: number, sur = 0.28): void {
  const top = y1 - w / 2
  panel(out, e, u - w / 2 - sur, u + w / 2 + sur, y0 - 0.2, top, d, TRIM, STUCCO)
  head(out, e, u, top, w + sur * 2, d, TRIM, STUCCO)
  panel(out, e, u - w / 2, u + w / 2, y0, top, d + 0.05, GLASS, GLASSY)
  head(out, e, u, top, w, d + 0.05, GLASS, GLASSY)
  // glazing bars: one mullion and a transom
  panel(out, e, u - 0.05, u + 0.05, y0, y1, d + 0.09, IRON, METAL)
  panel(out, e, u - w / 2, u + w / 2, y0 + (y1 - y0) * 0.45 - 0.05, y0 + (y1 - y0) * 0.45 + 0.05, d + 0.09, IRON, METAL)
}
export function square(out: MeshBuilder, e: E, u: number, y0: number, y1: number, w: number, d: number): void {
  panel(out, e, u - w / 2 - 0.2, u + w / 2 + 0.2, y0 - 0.15, y1 + 0.25, d, TRIM, STUCCO)
  panel(out, e, u - w / 2, u + w / 2, y0, y1, d + 0.05, GLASS, GLASSY)
  panel(out, e, u - 0.04, u + 0.04, y0, y1, d + 0.08, IRON, METAL)
}
/** a pilaster / engaged column strip on an edge */
export function pil(out: MeshBuilder, e: E, u: number, y0: number, y1: number, w: number, d: number): void {
  panel(out, e, u - w / 2, u + w / 2, y0, y1, d, TRIM, STUCCO)
  panel(out, e, u - w / 2 - 0.1, u + w / 2 + 0.1, y1 - 0.5, y1, d, TRIM, STUCCO)
}
/** a horizontal band (string course / cornice) along u0..u1 of an edge, proud by d, y0..y1 */
export function band(out: MeshBuilder, e: E, u0: number, u1: number, y0: number, y1: number, d: number, c: Rgb = TRIM): void {
  const x0 = e.a.x + e.tx * u0, z0 = e.a.z + e.tz * u0, x1 = e.a.x + e.tx * u1, z1 = e.a.z + e.tz * u1
  boxAlong(out, (x0 + x1) / 2 + e.nx * d / 2, (y0 + y1) / 2, (z0 + z1) / 2 + e.nz * d / 2, (u1 - u0) / 2, (y1 - y0) / 2, d / 2, e.heading, c, STUCCO)
}

/** inset a convex ccw ring by d: each edge's line moved inwards, corners at the intersections */
export function inset(r: P2[], d: number): P2[] {
  const n = r.length
  const line = (i: number): { p: P2; t: P2 } => {
    const e = edgeAt(r, i)
    return { p: { x: e.a.x - e.nx * d, z: e.a.z - e.nz * d }, t: { x: e.tx, z: e.tz } }
  }
  const out: P2[] = []
  for (let i = 0; i < n; i++) {
    const A = line((i + n - 1) % n), B = line(i)
    const den = A.t.x * B.t.z - A.t.z * B.t.x
    if (Math.abs(den) < 1e-6) { out.push({ x: B.p.x, z: B.p.z }); continue }
    const s = ((B.p.x - A.p.x) * B.t.z - (B.p.z - A.p.z) * B.t.x) / den
    out.push({ x: A.p.x + A.t.x * s, z: A.p.z + A.t.z * s })
  }
  return out
}
function normalOf(a: [number, number, number], b: [number, number, number], c: [number, number, number]): [number, number, number] {
  const ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2]
  let nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx
  const l = Math.hypot(nx, ny, nz) || 1; nx /= l; ny /= l; nz /= l
  return [nx, ny, nz]
}
/** a roof band between ring A at yA and ring B at yB (both ccw, same length) */
export function band3(out: MeshBuilder, A: P2[], yA: number, B: P2[], yB: number, c: Rgb, tag = 0): void {
  for (let i = 0; i < A.length; i++) {
    const j = (i + 1) % A.length
    const p: [number, number, number][] = [[A[i].x, yA, A[i].z], [A[j].x, yA, A[j].z], [B[j].x, yB, B[j].z], [B[i].x, yB, B[i].z]]
    let n = normalOf(p[0], p[1], p[3])
    // outward-up: the normal must lean away from the centroid
    const mx = (A[i].x + A[j].x) / 2, mz = (A[i].z + A[j].z) / 2
    const cx = A.reduce((s, q) => s + q.x, 0) / A.length, cz = A.reduce((s, q) => s + q.z, 0) / A.length
    if (n[0] * (mx - cx) + n[2] * (mz - cz) < 0) n = [-n[0], -n[1], -n[2]]
    if (n[1] < 0) n = [-n[0], -n[1], -n[2]]
    out.quad(p, n, [[0, 0], [1, 0], [1, 1], [0, 1]], c, tag)
  }
}
export function cap(out: MeshBuilder, R: P2[], y: number, c: Rgb, tag = 0): void {
  for (let i = 1; i < R.length - 1; i++) out.quad([[R[0].x, y, R[0].z], [R[i].x, y, R[i].z], [R[i + 1].x, y, R[i + 1].z], [R[i + 1].x, y, R[i + 1].z]], [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], c, tag)
}

/* ------------------------------------------------------------------------------------------ walls */

/** the plain run of an edge: rusticated ground, bays of windows, first-floor arched windows between pilasters */
function run(out: MeshBuilder, e: E, u0: number, u1: number, bay: number, front: boolean): void {
  const n = Math.max(1, Math.round((u1 - u0) / bay)), step = (u1 - u0) / n
  const Y1 = T.ground + 0.9, Y2 = T.eaves - 3.2
  for (let j = 0; j < n; j++) {
    const u = u0 + step * (j + 0.5), w = Math.min(step - 1.5, 2.3)
    // ground storey: a square-headed window in a rusticated bay
    square(out, e, u, T.plinth + 1.3, T.ground - 1.9, w, 0.08)
    // first floor: tall arched windows
    arched(out, e, u, Y1 + 0.9, Y2, front ? w + 0.3 : w, 0.12)
    if (j > 0) pil(out, e, u0 + step * j, Y1 - 0.3, T.eaves - 0.2, 0.7, 0.3)
  }
  // horizontal courses: rustication joints on the ground storey, string course, cornice
  for (let y = T.plinth + 1.5; y < T.ground - 0.2; y += 1.55) panel(out, e, u0, u1, y, y + 0.1, 0.03, DARKW, STUCCO)
  band(out, e, u0 - 0.2, u1 + 0.2, T.ground - 0.3, T.ground + 0.5, 0.5)
  band(out, e, u0 - 0.3, u1 + 0.3, T.eaves - T.cornice, T.eaves, 0.9)
  band(out, e, u0 - 0.1, u1 + 0.1, 0, T.plinth, 0.35, RUST)
}

/** the garden front's entablature frieze and ornament: the medallions between the arches under the cornice */
function frieze(out: MeshBuilder, e: E, u0: number, u1: number, bay: number): void {
  const n = Math.max(1, Math.round((u1 - u0) / bay)), step = (u1 - u0) / n
  for (let j = 0; j < n; j++) {
    const u = u0 + step * (j + 0.5)
    const cx = e.a.x + e.tx * u + e.nx * 0.2, cz = e.a.z + e.tz * u + e.nz * 0.2
    prism(out, cx, cz, T.eaves - 3.0, T.eaves - 1.6, 0.6, 8, TRIM, STUCCO, 0.6, true)
    void cx
  }
}

/** an end pavilion on the front edge at u: a block rising to its own roof, great arch, steps, a dome */
function pavilion(out: MeshBuilder, e: E, uc: number, wide: number): void {
  const u0 = uc - wide / 2, u1 = uc + wide / 2, d = T.endProj
  // the projecting block
  const cx = e.a.x + e.tx * uc + e.nx * (d - 6.5), cz = e.a.z + e.tz * uc + e.nz * (d - 6.5)
  boxAlong(out, cx, T.endPavTop / 2, cz, wide / 2, T.endPavTop / 2, 6.5, e.heading, STONE, 0)
  // front face on the projection
  const f: E = { ...e, a: { x: e.a.x + e.nx * d, z: e.a.z + e.nz * d } }
  // rebuild f's origin: panels at d proud are given by the d argument, so keep e and use d offsets instead
  void f
  const m = d + 0.02
  // rusticated ground, with a great arched window to the first floor and the balcony
  for (let y = T.plinth + 1.5; y < T.ground - 0.2; y += 1.55) panel(out, e, u0, u1, y, y + 0.1, m + 0.02, DARKW, STUCCO)
  band(out, e, u0 - 0.2, u1 + 0.2, 0, T.plinth, d + 0.35, RUST)
  band(out, e, u0 - 0.2, u1 + 0.2, T.ground - 0.3, T.ground + 0.5, d + 0.5)
  band(out, e, u0 - 0.3, u1 + 0.3, T.endPavTop - 1.6, T.endPavTop, d + 0.9)
  // corner pilasters
  pil(out, e, u0 + 0.5, 0.5, T.endPavTop - 1.6, 1.0, m + 0.15)
  pil(out, e, u1 - 0.5, 0.5, T.endPavTop - 1.6, 1.0, m + 0.15)
  // the door under the balcony, the great arched window above
  panel(out, e, uc - 1.6, uc + 1.6, T.plinth, T.ground - 1.2, m + 0.06, DARKW, GLASSY)
  head(out, e, uc, T.ground - 1.2, 3.2, m + 0.06, DARKW, GLASSY)
  boxAlong(out, e.a.x + e.tx * uc + e.nx * (m + 0.6), T.ground + 0.9, e.a.z + e.tz * uc + e.nz * (m + 0.6), 3.2, 0.25, 0.6, e.heading, TRIM, STUCCO)
  arched(out, e, uc, T.ground + 1.2, T.endPavTop - 3.2, 4.4, m + 0.1, 0.5)
  for (const s of [-1, 1]) arched(out, e, uc + s * 4.2, T.ground + 1.8, T.endPavTop - 4.5, 1.4, m + 0.1, 0.2)
  // steps to the door
  for (let k = 0; k < 4; k++) {
    boxAlong(out, e.a.x + e.tx * uc + e.nx * (m + 0.9 + k * 0.4), 0.2 + (3 - k) * 0.0 + 0.0, e.a.z + e.tz * uc + e.nz * (m + 0.9 + k * 0.4), 3.4 + (3 - k) * 0.4, 0.2 + (3 - k) * 0.2 + 0.15, 0.4, e.heading, TRIM, STUCCO)
  }
  // roof: a square mansard to a drum and the dome
  const ci = { x: e.a.x + e.tx * uc - e.nx * 6.5, z: e.a.z + e.tz * uc - e.nz * 6.5 }
  const hw = wide / 2, hd = 6.5 + d
  const sq = (k: number): P2[] => {
    const px = (a: number, b: number): P2 => ({ x: ci.x + e.tx * a * k + e.nx * b * k, z: ci.z + e.tz * a * k + e.nz * b * k })
    return [px(-hw, -hd + d), px(hw, -hd + d), px(hw, hd), px(-hw, hd)]
  }
  void sq
  // simple pyramid roof (hip) on the block, then the drum and dome
  const topY = T.endPavTop
  const h0 = [-hw, hw]
  void h0
  const base: P2[] = [
    { x: ci.x + e.tx * -hw - e.nx * 6.5, z: ci.z + e.tz * -hw - e.nz * 6.5 },
    { x: ci.x + e.tx * hw - e.nx * 6.5, z: ci.z + e.tz * hw - e.nz * 6.5 },
    { x: ci.x + e.tx * hw + e.nx * (6.5 + d), z: ci.z + e.tz * hw + e.nz * (6.5 + d) },
    { x: ci.x + e.tx * -hw + e.nx * (6.5 + d), z: ci.z + e.tz * -hw + e.nz * (6.5 + d) },
  ]
  const bc = ccw(base)
  const top = inset(bc, 3.2)
  band3(out, bc, topY, top, topY + 3.4, SLATE)
  cap(out, top, topY + 3.4, SLATE)
  const mx = (top[0].x + top[2].x) / 2, mz = (top[0].z + top[2].z) / 2
  prism(out, mx, mz, topY + 3.4, topY + 3.4 + T.drumH, T.domeR * 0.75, 12, STONE, 0)
  dome(out, mx, mz, topY + 3.4 + T.drumH, T.domeR * 0.8, T.domeH, hex('#59656b'), 16, ZINC)
  prism(out, mx, mz, topY + 3.4 + T.drumH + T.domeH, topY + 3.4 + T.drumH + T.domeH + 2.6, 0.12, 6, IRON, METAL)
}

/** the low centre of the front: a projecting attic with a medallion and a pediment */
function centre(out: MeshBuilder, e: E, uc: number, wide: number): void {
  const u0 = uc - wide / 2, u1 = uc + wide / 2, d = 0.9
  const cx = e.a.x + e.tx * uc + e.nx * (d - 4), cz = e.a.z + e.tz * uc + e.nz * (d - 4)
  boxAlong(out, cx, T.centreTop / 2, cz, wide / 2, T.centreTop / 2, 4, e.heading, STONE, 0)
  band(out, e, u0 - 0.2, u1 + 0.2, T.ground - 0.3, T.ground + 0.5, d + 0.5)
  band(out, e, u0 - 0.3, u1 + 0.3, T.eaves - T.cornice, T.eaves, d + 0.9)
  const n = 3, step = wide / (n + 1)
  for (let j = 1; j <= n; j++) { const u = u0 + step * j; square(out, e, u, T.plinth + 1.3, T.ground - 1.9, 2.4, d + 0.08); arched(out, e, u, T.ground + 1.8, T.eaves - 3.2, 2.6, d + 0.12, 0.3) }
  for (let j = 0; j <= n + 1; j++) pil(out, e, u0 + 0.6 + (wide - 1.2) * j / (n + 1), T.ground + 0.5, T.eaves - 0.2, 0.9, d + 0.2)
  for (let y = T.plinth + 1.5; y < T.ground - 0.2; y += 1.55) panel(out, e, u0, u1, y, y + 0.1, d + 0.03, DARKW, STUCCO)
  // attic with the medallion of the pediment
  band(out, e, u0 - 0.2, u1 + 0.2, T.eaves, T.centreTop, d + 0.5, STONE)
  const mxc = e.a.x + e.tx * uc + e.nx * (d + 0.6), mzc = e.a.z + e.tz * uc + e.nz * (d + 0.6)
  prism(out, mxc, mzc, T.eaves + 0.2, T.centreTop - 0.4, 0, 3, TRIM, STUCCO)
  void mxc; void mzc
  // medallion: a disc proud of the attic
  const q = (a: number, r: number): [number, number, number] => [e.a.x + e.tx * (uc + Math.cos(a) * r) + e.nx * (d + 0.75), (T.eaves + T.centreTop) / 2 + Math.sin(a) * r * 0.9, e.a.z + e.tz * (uc + Math.cos(a) * r) + e.nz * (d + 0.75)]
  for (let k = 0; k < 10; k++) { const a0 = (k / 10) * 6.283, a1 = ((k + 1) / 10) * 6.283; out.quad([q(0, 0), q(a0, 1.3), q(a1, 1.3), q(0, 0)], [e.nx, 0, e.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], [0.62, 0.57, 0.45], STUCCO) }
  // the pediment on top (a triangle with its slope)
  const pm = (u: number, y: number): [number, number, number] => [e.a.x + e.tx * u + e.nx * (d + 0.9), y, e.a.z + e.tz * u + e.nz * (d + 0.9)]
  out.quad([pm(u0, T.centreTop), pm(u1, T.centreTop), pm(uc, T.centreTop + T.pedH), pm(uc, T.centreTop + T.pedH)], [e.nx, 0, e.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], TRIM, STUCCO)
}

/** the nave's glass-and-iron roof over the middle of the footprint */
function glassRoof(out: MeshBuilder, R: P2[], fit: Fit): void {
  const cx = R.reduce((s, p) => s + p.x, 0) / R.length, cz = R.reduce((s, p) => s + p.z, 0) / R.length
  const hx = fit.hx - T.glassInsetX, hw = T.glassHalfW, y0 = T.flatTop, y1 = T.flatTop + T.glassRise
  const slope: [number, number] = [hw, T.glassRise]
  const nl = Math.hypot(slope[1], slope[0])
  for (const s of [-1, 1]) {
    out.quad([[cx - hx, y0, cz + s * hw], [cx + hx, y0, cz + s * hw], [cx + hx, y1, cz], [cx - hx, y1, cz]], [0, (slope[0] / nl), s * (slope[1] / nl)], [[0, 0], [1, 0], [1, 1], [0, 1]], SKY, GLASSY)
  }
  for (const s of [-1, 1]) out.quad([[cx + s * hx, y0, cz - hw], [cx + s * hx, y0, cz + hw], [cx + s * hx, y1, cz], [cx + s * hx, y1, cz]], [s, 0, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], SKY, GLASSY)
  const nb = Math.round((2 * hx) / 3.4)
  for (let k = 0; k <= nb; k++) {
    const x = cx - hx + (2 * hx * k) / nb
    for (const s of [-1, 1]) boxAlong(out, x, (y0 + y1) / 2 + 0.05, cz + s * hw / 2, 0.07, 0.07, nl / 2, s > 0 ? Math.atan2(slope[1], slope[0]) * 0 : 0, IRON, METAL)
  }
  box(out, cx, y1, cz, hx, 0.12, 0.15, IRON, METAL)
}

export function grandeGalerieEvolution(out: MeshBuilder, fit: Fit): void {
  const ring = ccw(fit.ring && fit.ring.length >= 3 ? fit.ring : [{ x: -fit.hx, z: -fit.hz }, { x: fit.hx, z: -fit.hz }, { x: fit.hx, z: fit.hz }, { x: -fit.hx, z: fit.hz }])
  // simplify: keep the corners (drop near-collinear vertices) so each wall is one run
  const R: P2[] = ring.filter((p, i) => {
    const a = ring[(i + ring.length - 1) % ring.length], b = ring[(i + 1) % ring.length]
    return Math.abs((p.x - a.x) * (b.z - p.z) - (p.z - a.z) * (b.x - p.x)) > 8
  })
  // the front edge: the longest edge whose outward normal points most to −z
  let fi = 0, best = -1e9
  for (let i = 0; i < R.length; i++) { const e = edgeAt(R, i); const sc = -e.nz * e.L; if (sc > best) { best = sc; fi = i } }
  // walls up to the eaves as a solid
  const wallPts = R
  for (let i = 0; i < wallPts.length; i++) {
    const e = edgeAt(wallPts, i)
    panel(out, e, 0, e.L, 0, T.eaves, 0, STONE, 0)
  }
  for (let i = 0; i < R.length; i++) {
    const e = edgeAt(R, i)
    if (i === fi) {
      const L = e.L, pw = T.endPav
      run(out, e, pw + 1.5, L / 2 - T.centre / 2, T.bay, true)
      run(out, e, L / 2 + T.centre / 2, L - pw - 1.5, T.bay, true)
      frieze(out, e, pw + 1.5, L / 2 - T.centre / 2, T.bay)
      frieze(out, e, L / 2 + T.centre / 2, L - pw - 1.5, T.bay)
      pavilion(out, e, pw / 2 + 1, pw)
      pavilion(out, e, L - pw / 2 - 1, pw)
      centre(out, e, L / 2, T.centre)
    } else run(out, e, 2, e.L - 2, T.sideBay, false)
  }
  // roof: a steep mansard band, a shallow band, the flat top, the glass nave
  const r1 = inset(R, T.mansardLow), r2 = inset(R, T.mansardTopInset)
  band3(out, R, T.eaves, r1, T.eaves + T.mansardLowRise, SLATE)
  band3(out, r1, T.eaves + T.mansardLowRise, r2, T.flatTop, SLATE)
  cap(out, r2, T.flatTop, ZINC, METAL)
  glassRoof(out, R, fit)
}
