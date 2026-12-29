/**
 * VERSAILLES GARDEN VASES: the park's ~100 ornamental vases (OSM `artwork_type=ornamental_vase`; no bake reads them), each a
 * smooth lathe on a square moulded pedestal, placed at runtime from public/landmarks/versailles-vases.json
 * (tools/versailles-vases.ts). No rebake.
 *
 * Three profiles after the garden's vases: CAMPANA (the Medici bell krater: the Vases de la Paix and de la Guerre, the
 * Vases du Soleil, the great marble vases with reliefs), URN (an ovoid pot with a lid and a bud finial, as the Douze vases),
 * HANDLED (Ballin's squat bronze vases round the Parterre d'Eau: gadrooned belly, big scrolled handles). Each is ONE indexed
 * surface of revolution (shared vertices across each smooth band, a ring doubled only at a moulding's crisp edge, so no seam
 * opens), closed at the foot and in the bowl; handles are closed tubes whose ends sink into the body. The pedestal is a square
 * profile (plinth, ogee, die, cornice, cap), flat-shaded, its foot sunk SINK into the draped ground.
 *
 * Faces are tagged (marble 'stucco', granite 'granite', bronze 'copper'), never tag 0: a pale untagged face is dressed as ashlar.
 * In the city: merged into one mesh per CELL and level of detail, shown by distance (Vases.update).
 * Frame: x east, z north, y up; profiles are in shares of the vase's height.
 */
import { keepGeometry } from './keep-geometry.ts'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { Scene } from '@babylonjs/core/scene'
import type { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { MeshBuilder } from './buildings.ts'
import { cartoonMaterial, surfaceTag } from './cartoon-material.ts'
import { hex, shade } from './landmarks/kit.ts'
import { Projection } from '../city/geo.ts'
import type { Terrain } from '../city/terrain.ts'

type Rgb = [number, number, number]
type V = [number, number, number]
export type VaseKind = 'campana' | 'urn' | 'handled'
export type VaseMaterial = 'marble' | 'bronze' | 'granite'

// ---- tunables
export const VASE = {
  /** sides round a vase near / far */
  SIDES: 24, SIDES_FAR: 10,
  /** how far a pedestal's foot goes into the ground, m */
  SINK: 0.15,
  /** a vase's height when OSM gives none, m, by material */
  H_DEFAULT: { marble: 1.6, granite: 1.5, bronze: 0.85 } as Record<VaseMaterial, number>,
  /** pedestal height for a big vase / for one under SMALL m */
  PED_H: 1.3, PED_H_SMALL: 1.1, SMALL: 1.0,
  /** the pedestal die's half-width as a share of the vase's widest radius, and its least, m */
  PED_DIE: 0.82, PED_DIE_MIN: 0.3,
  /** pedestals turned with the park's grid (the parterres run 21.7° off east-west), degrees */
  TURN_DEG: -21.7,
  /** gadroons: count round, depth (share of radius) */
  GADROONS: 16, GADROON_DEPTH: 0.07,
  /** handle tube sides and segments, and its thickness as a share of the vase's height */
  HANDLE_SIDES: 6, HANDLE_SEGS: 8,
  /** merge cell, m; near LOD within NEAR m, nothing beyond FAR m (of the cell's nearest edge) */
  CELL: 120, NEAR: 90, FAR: 420,
}

const COLOURS: Record<VaseMaterial, { body: Rgb; ped: Rgb; tag: number; pedTag: number }> = {
  marble: { body: hex('#e6e1d5'), ped: hex('#d9d4c8'), tag: surfaceTag('stucco'), pedTag: surfaceTag('stucco') },
  granite: { body: hex('#9d978e'), ped: hex('#d9d4c8'), tag: surfaceTag('granite'), pedTag: surfaceTag('stucco') },
  bronze: { body: hex('#4d4130'), ped: hex('#d9d4c8'), tag: surfaceTag('copper'), pedTag: surfaceTag('stucco') },
}

/** a profile point: radius, height (shares of H), crisp (a moulding edge: the ring is doubled, each side its own normal) */
type PP = [number, number, boolean?]
interface Profile {
  pts: PP[]
  /** gadroons on this band of height shares */
  gadroon?: [number, number]
  /** two handles: from height y0 to y1 on the body, standing out `out` (share of H) at mid-way, tube radius `t` */
  handle?: { y0: number; y1: number; out: number; t: number }
}
const C = true
export const PROFILES: Record<VaseKind, Profile> = {
  // the Medici krater: square-ish foot, stem with a knop, gadrooned bowl bottom, a belly band, flaring lip; open bowl
  campana: {
    pts: [[0.2, 0, C], [0.2, 0.05, C], [0.15, 0.075], [0.105, 0.12], [0.1, 0.165, C], [0.145, 0.19, C], [0.145, 0.225, C], [0.2, 0.25],
      [0.29, 0.32], [0.33, 0.4, C], [0.345, 0.43, C], [0.32, 0.46, C], [0.335, 0.6], [0.38, 0.77], [0.43, 0.9], [0.46, 0.95, C],
      [0.46, 1, C], [0.4, 1, C], [0.34, 0.9], [0, 0.84]],
    gadroon: [0.25, 0.4],
    handle: { y0: 0.33, y1: 0.5, out: 0.1, t: 0.025 },
  },
  // ovoid urn with a lid and a bud finial
  urn: {
    pts: [[0.18, 0, C], [0.18, 0.05, C], [0.13, 0.07], [0.085, 0.12], [0.085, 0.15, C], [0.125, 0.165, C], [0.125, 0.19, C], [0.11, 0.21],
      [0.19, 0.28], [0.265, 0.4], [0.285, 0.5], [0.265, 0.6], [0.2, 0.68], [0.15, 0.72, C], [0.15, 0.75, C], [0.195, 0.76, C],
      [0.195, 0.79, C], [0.165, 0.8, C], [0.17, 0.835], [0.12, 0.895], [0.05, 0.925, C], [0.065, 0.955], [0.04, 0.99], [0, 1]],
    gadroon: [0.21, 0.38],
    handle: { y0: 0.56, y1: 0.73, out: 0.07, t: 0.02 },
  },
  // Ballin's bronze: squat gadrooned belly, band, short neck, rolled lip, big handles
  handled: {
    pts: [[0.2, 0, C], [0.2, 0.05, C], [0.14, 0.08], [0.1, 0.14], [0.1, 0.18, C], [0.16, 0.205, C], [0.16, 0.235, C], [0.22, 0.29],
      [0.33, 0.44], [0.36, 0.53, C], [0.37, 0.56, C], [0.35, 0.59, C], [0.32, 0.72], [0.27, 0.84], [0.28, 0.92], [0.33, 0.975, C],
      [0.33, 1, C], [0.27, 1, C], [0.22, 0.95], [0, 0.88]],
    gadroon: [0.235, 0.53],
    handle: { y0: 0.5, y1: 0.95, out: 0.15, t: 0.035 },
  },
}

/** the vase kind a name (or, without one, the material) asks for */
export function vaseKindFor(name: string | undefined, material: VaseMaterial): VaseKind {
  const n = (name ?? '').toLowerCase()
  if (/anses|dauphin|dragon|protom|satyre|sirène|chimère|boucs|hures|grimaç|volutes|médai/.test(n)) return 'handled'
  if (/douze|canaux|bélier|termes|raisins/.test(n)) return 'urn'
  if (n) return 'campana'
  return material === 'bronze' ? 'handled' : material === 'granite' ? 'campana' : 'urn'
}

// ---- mesh helpers
function vert(out: MeshBuilder, p: V, n: V, c: Rgb, tag: number): number {
  out.positions.push(p[0], p[1], p[2]); out.normals.push(n[0], n[1], n[2]); out.uvs.push(0, 0); out.colors.push(c[0], c[1], c[2], tag)
  return out.positions.length / 3 - 1
}
/** a triangle wound to face its vertices' mean normal (as topiary.ts) */
function tri(out: MeshBuilder, a: number, b: number, c: number): void {
  const P = out.positions, N = out.normals
  const ax = P[b * 3] - P[a * 3], ay = P[b * 3 + 1] - P[a * 3 + 1], az = P[b * 3 + 2] - P[a * 3 + 2]
  const bx = P[c * 3] - P[a * 3], by = P[c * 3 + 1] - P[a * 3 + 1], bz = P[c * 3 + 2] - P[a * 3 + 2]
  const cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx
  if (cx * cx + cy * cy + cz * cz < 1e-14) return
  const mx = N[a * 3] + N[b * 3] + N[c * 3], my = N[a * 3 + 1] + N[b * 3 + 1] + N[c * 3 + 1], mz = N[a * 3 + 2] + N[b * 3 + 2] + N[c * 3 + 2]
  if (cx * mx + cy * my + cz * mz > 0) out.indices.push(a, c, b)
  else out.indices.push(a, b, c)
}
const norm = (v: V): V => { const l = Math.hypot(v[0], v[1], v[2]) || 1; return [v[0] / l, v[1] / l, v[2] / l] }

/** the profile's radius at height share y (linear between points; the outer surface only) */
function radiusAt(pts: PP[], y: number): number {
  for (let k = 0; k + 1 < pts.length; k++) {
    const [r0, y0] = pts[k], [r1, y1] = pts[k + 1]
    if (y1 <= y0) break
    if (y >= y0 && y <= y1) return r0 + ((r1 - r0) * (y - y0)) / (y1 - y0)
  }
  return pts[0][0]
}

/**
 * A vase on its pedestal: centred (x, z), the pedestal's foot at `ground` (sunk SINK below it), the vase `h` metres tall.
 * Returns nothing; appends to `out`. `far`: few sides, no gadroons or handles.
 */
export function vase(out: MeshBuilder, x: number, ground: number, z: number, h: number, kind: VaseKind, material: VaseMaterial,
                     o: { far?: boolean; turnDeg?: number; pedH?: number } = {}): void {
  const prof = PROFILES[kind], col = COLOURS[material]
  const turn = ((o.turnDeg ?? VASE.TURN_DEG) * Math.PI) / 180
  const ux = Math.cos(turn), uz = Math.sin(turn)
  const rMax = Math.max(...prof.pts.map((p) => p[0])) * h
  const pedH = o.pedH ?? (h < VASE.SMALL ? VASE.PED_H_SMALL : VASE.PED_H)
  const die = Math.max(VASE.PED_DIE_MIN, rMax * VASE.PED_DIE, prof.pts[0][0] * h * 1.15)
  pedestal(out, x, ground, z, die, pedH, ux, uz, col.ped, col.pedTag)
  const y0 = ground + pedH - 0.01
  revolve(out, x, y0, z, h, prof, o.far ? VASE.SIDES_FAR : VASE.SIDES, o.far ? undefined : prof.gadroon, turn, col.body, col.tag)
  if (!o.far && prof.handle) for (const s of [1, -1]) handle(out, x, y0, z, h, prof, s * ux, s * uz, col.body, col.tag)
}

/** the vase body: rings per profile point (two at a crisp one), smooth normals within each band, the bowl closed at its pole */
function revolve(out: MeshBuilder, x: number, y0: number, z: number, h: number, prof: Profile, sides: number,
                 gad: [number, number] | undefined, phase: number, c: Rgb, tag: number): void {
  const pts = prof.pts
  const seg = (k: number): [number, number] => {          // (radial, up) unit normal of segment k (k..k+1), pointing out of the solid
    const [r0, a0] = pts[k], [r1, a1] = pts[k + 1]
    const dy = a1 - a0, dr = r1 - r0, l = Math.hypot(dy, dr) || 1
    return [dy / l, -dr / l]
  }
  const nSeg = pts.length - 1
  const tone = (t: number): Rgb => shade(c, 0.9 + 0.12 * t)
  // rings: [profile index, normal] — a crisp point gives a ring for the segment below and one for the segment above
  const rings: { k: number; n: [number, number] }[] = []
  for (let k = 0; k < pts.length; k++) {
    const below = k > 0 ? seg(k - 1) : null, above = k < nSeg ? seg(k) : null
    if (pts[k][2] || !below || !above) {
      if (below) rings.push({ k, n: below })
      if (above) rings.push({ k, n: above })
    } else {
      const m = [(below[0] + above[0]) / 2, (below[1] + above[1]) / 2], l = Math.hypot(m[0], m[1]) || 1
      rings.push({ k, n: [m[0] / l, m[1] / l] })
    }
  }
  const idx: number[][] = []
  for (const ring of rings) {
    const [r, yy] = pts[ring.k]
    const row: number[] = []
    const count = r * h < 1e-4 ? 1 : sides
    for (let j = 0; j < count; j++) {
      const a = (j / sides) * Math.PI * 2 + phase, s = Math.sin(a), co = Math.cos(a)
      let rr = r * h, nt = 0
      if (gad && count > 1 && yy > gad[0] && yy < gad[1]) {
        const w = Math.sin((Math.PI * (yy - gad[0])) / (gad[1] - gad[0]))
        const g = VASE.GADROON_DEPTH * w, G = VASE.GADROONS
        rr *= 1 - g + g * Math.abs(Math.cos((G / 2) * a))
        nt = -g * (G / 2) * -Math.sin((G / 2) * a) * Math.sign(Math.cos((G / 2) * a)) // −(1/r) dr/dθ
      }
      const n: V = count === 1 ? [0, ring.n[1] >= 0 ? 1 : -1, 0] : norm([s * ring.n[0] + co * nt, ring.n[1], co * ring.n[0] - s * nt])
      row.push(vert(out, [x + s * rr, y0 + yy * h, z + co * rr], n, tone(yy), tag))
    }
    idx.push(row)
  }
  for (let q = 0; q + 1 < idx.length; q++) {
    if (rings[q].k === rings[q + 1].k) continue          // the doubled ring of a crisp point: same positions, no band
    const A = idx[q], B = idx[q + 1]
    for (let j = 0; j < sides; j++) {
      const j1 = (j + 1) % sides
      if (A.length === 1) tri(out, A[0], B[j], B[j1])
      else if (B.length === 1) tri(out, A[j], A[j1], B[0])
      else { tri(out, A[j], A[j1], B[j1]); tri(out, A[j], B[j1], B[j]) }
    }
  }
  // the foot: a disc on the first ring's positions, facing down
  const first = idx[0]
  if (first.length > 1) {
    const cen = vert(out, [x, y0, z], [0, -1, 0], tone(0), tag)
    const ring = first.map((i) => vert(out, [out.positions[i * 3], out.positions[i * 3 + 1], out.positions[i * 3 + 2]], [0, -1, 0], tone(0), tag))
    for (let j = 0; j < sides; j++) tri(out, cen, ring[(j + 1) % sides], ring[j])
  }
}

/** one handle: a closed tube from the body at y0 out and up to the body at y1, in the vertical plane through (dx, dz) */
function handle(out: MeshBuilder, x: number, y0: number, z: number, h: number, prof: Profile, dx: number, dz: number, c: Rgb, tag: number): void {
  const H = prof.handle!, S = VASE.HANDLE_SEGS, n = VASE.HANDLE_SIDES, t = H.t * h
  // the centreline (radial distance, height), the ends a tube's radius inside the body
  const at = (u: number): [number, number] => {
    const y = H.y0 + (H.y1 - H.y0) * u
    const body = radiusAt(prof.pts, y) * h
    const bulge = H.out * h * Math.sin(Math.PI * Math.pow(u, 0.8))
    return [body + bulge - t * 1.2 * (1 - Math.sin(Math.PI * u)), y0 + y * h]
  }
  const rings: number[][] = []
  const W = (rad: number, y: number, side: number, up: number): V => [x + dx * rad + -dz * side, y + up, z + dz * rad + dx * side]
  for (let i = 0; i <= S; i++) {
    const u = i / S, [r, y] = at(u), [r2, y2] = at(Math.min(1, u + 0.02)), [r1, y1] = at(Math.max(0, u - 0.02))
    const tr = r2 - r1, ty = y2 - y1, tl = Math.hypot(tr, ty) || 1
    const nr = ty / tl, ny = -tr / tl                      // the in-plane normal of the centreline
    const row: number[] = []
    for (let j = 0; j < n; j++) {
      const a = (j / n) * Math.PI * 2, ca = Math.cos(a), sa = Math.sin(a)
      const off: [number, number, number] = [nr * ca * t, sa * t, ny * ca * t]   // (radial, sideways, up)
      const p = W(r + off[0], y, off[1], off[2])
      const nn = norm([dx * off[0] - dz * off[1], off[2], dz * off[0] + dx * off[1]])
      row.push(vert(out, p, nn, c, tag))
    }
    rings.push(row)
  }
  for (let i = 0; i < S; i++) for (let j = 0; j < n; j++) {
    const A = rings[i], B = rings[i + 1], j1 = (j + 1) % n
    tri(out, A[j], A[j1], B[j1]); tri(out, A[j], B[j1], B[j])
  }
  // end caps (inside the body, but closed all the same)
  for (const [i, sgn] of [[0, -1], [S, 1]] as const) {
    const [r, y] = at(i / S), [r2, y2] = at(i === 0 ? 0.02 : 0.98)
    const tn = norm([dx * (r - r2) * -sgn, (y - y2) * -sgn, dz * (r - r2) * -sgn])
    const cen = vert(out, W(r, y, 0, 0), tn, c, tag)
    const ring = rings[i].map((v) => vert(out, [out.positions[v * 3], out.positions[v * 3 + 1], out.positions[v * 3 + 2]], tn, c, tag))
    for (let j = 0; j < n; j++) tri(out, cen, ring[j], ring[(j + 1) % n])
  }
}

/** a square moulded pedestal: plinth, ogee, die, cornice, cap; flat faces; foot SINK below `ground`; top at ground + ph */
function pedestal(out: MeshBuilder, x: number, ground: number, z: number, d: number, ph: number, ux: number, uz: number, c: Rgb, tag: number): void {
  // [half-width, height] from the buried foot up, each step its own band
  const prof: [number, number][] = [
    [d + 0.12, -VASE.SINK], [d + 0.12, 0.14], [d + 0.07, 0.17], [d + 0.03, 0.24], [d, 0.27],
    [d, ph - 0.2], [d + 0.04, ph - 0.17], [d + 0.09, ph - 0.11], [d + 0.12, ph - 0.09], [d + 0.12, ph],
  ]
  const P = (s: number, t: number, y: number): V => [x + ux * s - uz * t, ground + y, z + uz * s + ux * t]
  const faces: [number, number][] = [[1, 0], [0, 1], [-1, 0], [0, -1]]
  for (let k = 0; k + 1 < prof.length; k++) {
    const [w0, y0] = prof[k], [w1, y1] = prof[k + 1]
    const dy = y1 - y0, dw = w1 - w0, l = Math.hypot(dy, dw) || 1
    const shadeK = 0.92 + 0.08 * (k / prof.length)
    for (const [fx, fz] of faces) {
      // local outward (fx, fz); along the face (−fz, fx)
      const ln: V = [fx * (dy / l), -dw / l, fz * (dy / l)]
      const n = norm([ux * ln[0] - uz * ln[2], ln[1], uz * ln[0] + ux * ln[2]])
      const corner = (w: number, side: number): [number, number] => [fx * w - fz * w * side, fz * w + fx * w * side]
      const q = [corner(w0, -1), corner(w0, 1), corner(w1, 1), corner(w1, -1)].map(([s, t], i) => vert(out, P(s, t, i < 2 ? y0 : y1), n, shade(c, shadeK), tag))
      tri(out, q[0], q[1], q[2]); tri(out, q[0], q[2], q[3])
    }
  }
  for (const [w, y, up] of [[prof[prof.length - 1][0], ph, 1], [prof[0][0], -VASE.SINK, -1]] as const) {
    const q = [[-w, -w], [w, -w], [w, w], [-w, w]].map(([s, t]) => vert(out, P(s, t, y), [0, up, 0], c, tag))
    tri(out, q[0], q[1], q[2]); tri(out, q[0], q[2], q[3])
  }
}

/** the showcase: the three kinds in marble, granite and bronze, side by side */
export function vaseShowcase(out: MeshBuilder): void {
  vase(out, -3.2, 0, 0, 1.8, 'campana', 'marble', { turnDeg: 0 })
  vase(out, -1.1, 0, 0, 1.6, 'urn', 'marble', { turnDeg: 0 })
  vase(out, 0.9, 0, 0, 0.85, 'handled', 'bronze', { turnDeg: 0 })
  vase(out, 2.7, 0, 0, 1.4, 'campana', 'granite', { turnDeg: 0 })
  vase(out, 4.6, 0, 0, 1.6, 'urn', 'marble', { turnDeg: 0, far: true })
}

// ---- in the city
export interface VaseEntry { id: string; lat: number; lon: number; name?: string; material: VaseMaterial; height?: number; support?: string }

interface Cell { cx: number; cz: number; near: Mesh; far: Mesh }

/** the vases of a city: merged per cell, near and far, toggled by distance */
export class Vases {
  readonly count: number
  readonly triangles: { near: number; far: number }
  readonly positions: { x: number; z: number; id: string }[] = []
  private readonly cells: Cell[] = []
  private last = { x: Infinity, z: Infinity }

  constructor(scene: Scene, entries: VaseEntry[], origin: { lat: number; lon: number }, terrain: Terrain,
              box?: { x0: number; x1: number; z0: number; z1: number }) {
    const proj = new Projection(origin)
    const groups = new Map<string, { near: MeshBuilder; far: MeshBuilder; cx: number; cz: number }>()
    for (const e of entries) {
      const p = proj.toLocal({ lat: e.lat, lon: e.lon })
      if (box && (p.x < box.x0 || p.x > box.x1 || p.z < box.z0 || p.z > box.z1)) continue
      const h = e.height ?? VASE.H_DEFAULT[e.material] ?? 1.5
      const kind = vaseKindFor(e.name, e.material)
      // the pedestal's foot on the lowest of its corners, so none floats
      const d = 0.75
      const g = Math.min(terrain.heightAt(p.x, p.z), terrain.heightAt(p.x + d, p.z + d), terrain.heightAt(p.x - d, p.z + d),
        terrain.heightAt(p.x + d, p.z - d), terrain.heightAt(p.x - d, p.z - d))
      const ix = Math.floor(p.x / VASE.CELL), iz = Math.floor(p.z / VASE.CELL), key = `${ix},${iz}`
      let gr = groups.get(key)
      if (!gr) groups.set(key, gr = { near: new MeshBuilder(), far: new MeshBuilder(), cx: (ix + 0.5) * VASE.CELL, cz: (iz + 0.5) * VASE.CELL })
      vase(gr.near, p.x, g, p.z, h, kind, e.material)
      vase(gr.far, p.x, g, p.z, h, kind, e.material, { far: true })
      this.positions.push({ x: p.x, z: p.z, id: e.id })
    }
    this.count = this.positions.length
    const mat = cartoonMaterial(scene, 'cartoonLandmark', false)
    let tn = 0, tf = 0
    const mesh = (name: string, b: MeshBuilder): Mesh => {
      const m = new Mesh(name, scene)
      b.toVertexData().applyToMesh(m)
      m.material = mat
      m.renderingGroupId = 3
      m.isPickable = false
      m.freezeWorldMatrix()
      m.setEnabled(false)
      // (built once and never read back: the CPU copy of its vertices dropped once uploaded — 7 MB over Paris, docs/MAP-MEMORY.md)
      if (!keepGeometry()) m.geometry?.clearCachedData()
      return m
    }
    for (const [key, gr] of groups) {
      tn += gr.near.indices.length / 3; tf += gr.far.indices.length / 3
      this.cells.push({ cx: gr.cx, cz: gr.cz, near: mesh(`vases:${key}`, gr.near), far: mesh(`vases-far:${key}`, gr.far) })
    }
    this.triangles = { near: tn, far: tf }
  }

  /** each cell near, far or hidden by the eye's distance to its nearest edge */
  update(eye: Vector3): void {
    if (Math.hypot(eye.x - this.last.x, eye.z - this.last.z) < 4) return
    this.last = { x: eye.x, z: eye.z }
    const half = VASE.CELL / 2
    for (const c of this.cells) {
      const d = Math.hypot(Math.max(0, Math.abs(eye.x - c.cx) - half), Math.max(0, Math.abs(eye.z - c.cz) - half))
      c.near.setEnabled(d < VASE.NEAR)
      c.far.setEnabled(d >= VASE.NEAR && d < VASE.FAR)
    }
  }

  /** the vases for a city: landmarks/versailles-vases.json in the Paris region, or none */
  static async load(scene: Scene, base: string, region: string | undefined, origin: { lat: number; lon: number }, terrain: Terrain,
                    box?: { x0: number; x1: number; z0: number; z1: number }): Promise<Vases | null> {
    if (region !== 'paris') return null
    try {
      const r = await fetch(new URL('landmarks/versailles-vases.json', base).href)
      const text = await r.text()
      if (!r.ok || !text.trimStart().startsWith('[')) return null
      const v = new Vases(scene, JSON.parse(text) as VaseEntry[], origin, terrain, box)
      return v.count ? v : null
    } catch {
      return null
    }
  }
}
