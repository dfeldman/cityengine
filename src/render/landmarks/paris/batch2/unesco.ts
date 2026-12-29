/**
 * THE UNESCO HOUSE (Breuer, Nervi and Zehrfuss, 1958; Place de Fontenoy): the three-pointed Y of the Secretariat, eight floors on great concrete pilotis, its long fronts in deep travertine-and-concrete sun grids; the pleated concrete roof of the Conference building beside it, green with weather in the aerial; Nervi's dead-flat wave of a canopy at the
 * door. OSM has the outlines and calls it offices. Plans: OSM way/249680748 (the Y), way/249680750 (the hall), in their own frames round their middles, simplified to 0.7 m. x east, z north (front 180) about the Y's middle.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { capPolygon } from '../../../buildings.ts'
import earcut from 'earcut'
import { surfaceTag } from '../../../cartoon-material.ts'
import { prism, strut } from '../../../models.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade, type Rgb } from '../../kit.ts'
import { block } from './tag.ts'

const Y_RING: [number, number][] = [[-0.1, -59.1], [11.0, -85.5], [22.8, -81.0], [0.0, -25.4], [-1.5, -11.6], [1.1, -1.5], [6.5, 8.1], [35.5, 37.5], [25.8, 47.1], [-5.7, 16.1], [-13.5, 11.8], [-22.6, 9.5], [-29.8, 9.2], [-38.8, 11.2], [-79.7, 27.9], [-84.6, 15.3], [-40.8, -2.6], [-29.9, -9.7], [-22.1, -16.7], [-12.0, -31.0]]
/** the hall's outline, from way/249680750's middle, with its offset from the Y's */
const HALL_RING: [number, number][] = [[14.1, -34.4], [45.7, -2.0], [-11.8, 36.7], [-36.1, 11.9], [3.4, -45.3]]
const HALL_AT: [number, number] = [-36.2, -104.7]

/** the door canopy (way/701276331; lidar MNS, 2026-12-11: a flat slab 9 m wide, its top 4.3 m at the door rising to 4.9 m at
 *  the square): its corners south-west, north-west, south-east, north-east */
const CANOPY: [number, number][] = [[-29.6, 10.5], [-29.6, 23.0], [-20.7, 10.5], [-20.7, 23.0]]
/** its height at the door and at the square, the wave's depth and count along its run, thickness, strips, where the legs stand */
const CAN_Y_IN = 4.0, CAN_Y_OUT = 4.6, CAN_WAVE = 0, CAN_WAVES = 2, CAN_T = 0.3, CAN_STRIPS = 24, CAN_LEG_V = 0.72
/** which way the canopy's side faces point (+1 out; the trapezoid's corner order decides it) */
const CAN_SIDE = 1
/** the glass pavilion on way/560033530: x0, z0, x1, z1; its height and the mullions across its street front */
const PAVILION: [number, number, number, number] = [-33.7, 23.1, -15.6, 33.9]
const PAV_H = 2.75, PAV_MULLIONS = 6

/** NERVI'S SHELL, the canopy in the south-west crotch (way/560033528): the lidar (MNS − MNT, 2026-12-11) shows a warped saddle,
 *  high at its outer tip (5.6 m) and at the arm's corner, swept down along its north and south-east edges; fitted as a
 *  hyperbolic paraboloid h = a + b·x' + c·z' + d·x'z' about (−24, −31), 0.65 m rms over 657 points. Its outline, thickness and
 *  the struts under its low corners (x, z, top) */
const SW_CANOPY: [number, number][] = [[-19.2, -22.2], [-25.0, -26.1], [-28.4, -27.3], [-33.0, -28.9], [-25.9, -41.2], [-23.3, -38.4], [-20.2, -34.9], [-13.9, -31.2]]
const SHELL_H = [3.91, -0.126, -0.0692, 0.0498], SHELL_T = 0.25, SHELL_SUB = 4
const SW_CAN_POSTS: [number, number, number][] = [[-20.5, -33.8, 3.0], [-26.5, -28.0, 3.4]]
/** the Conference building: wall top and ridge above grade, the roof's dip at mid-run, fold width, the end walls' recesses */
/** the Conference building's roof along its folds (lidar, 2026-12-11): the folds' mid-height at the north-west end, at the
 *  dip (a share of the run from that end) and at the south-east end; the folds' half-depth and half-width (a fold every
 *  4.1 m, ridges 2.2 m over the valleys); the end walls' recesses */
const HALL_NW = 15.6, HALL_DIP = 10.8, HALL_DIP_AT = 0.6, HALL_SE = 13.2, FOLD_AMP = 1.1, FOLD_W = 2.05, REC_D = 1.4, REC_TIP = 3.0
/** the end walls' level top band, and how wide a rib stays at the top (share of the half-fold) */
const HALL_BAND = 0.9, RIB_TOP = 0.18
/** its glazed long sides: bay width and storeys */
const HALL_BAY = 2.6, HALL_STOREYS = 3

/** Ando's drum: its middle, radius and height */
const ANDO: [number, number] = [3.7, -94.7]
const ANDO_R = 3.5, ANDO_H = 7.0

/** the Y's fronts: a bay, the window in it, its sill above the floor, the reveal; fronts whose outward normal points south past
 *  SUN_GRID_NZ wear the sun grid, the rest are punched */
/** the Y's roof above grade (lidar 28.5–28.8 m) */
const Y_TOP = 28.4
const BAY = 3.4, WIN_W = 2.5, WIN_H = 1.75, SILL = 0.85, REVEAL = 0.22, SUN_GRID_NZ = 0.35
/** the sun grid: its depth, a fin's width, a slab's thickness, the spandrel behind at each floor */
const SUN_D = 0.85, SUN_FIN = 0.28, SUN_T = 0.3, SPANDREL = 1.0

const PAV_GLASS: Rgb = hex('#aebdc2')
const CAN_TOP: Rgb = hex('#7b8276'), CAN_UNDER: Rgb = hex('#5d5f5b'), CAN_EDGE: Rgb = hex('#8c8f86')
const HALL_C: Rgb = hex('#c8c5bb')
const PALE: Rgb = hex('#d3d0c7'), FRAME: Rgb = hex('#e9e8e2')
const CONC: Rgb = hex('#a9a598'), CONC_DK: Rgb = hex('#7d7a6f'), GLASS: Rgb = hex('#7f9aa6'), COPPER: Rgb = hex('#88a497')
const conc = surfaceTag('concrete')
const UVQ: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
const P = (r: [number, number][]): { x: number; z: number }[] => r.map(([x, z]) => ({ x, z }))

export function unescoSiege(out: MeshBuilder, fit: Fit): void {
  const y = fit.grade ?? 0, Y0 = y + 5, Y1 = y + Y_TOP, FL = 3.3
  const ring = P(Y_RING), n = ring.length
  // the wings are the ring's edges; the outline is wound anticlockwise on x east, z north, so right of a→b is outward
  let area = 0
  for (let i = 0; i < n; i++) { const a = ring[i], b = ring[(i + 1) % n]; area += a.x * b.z - b.x * a.z }
  const sgn = area > 0 ? 1 : -1
  for (let i = 0; i < n; i++) {
    const a = ring[i], b = ring[(i + 1) % n], L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < 0.5) continue
    const tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz * sgn, nz = -tx * sgn
    const at = (u: number, h: number, d: number): [number, number, number] => [a.x + tx * u + nx * d, h, a.z + tz * u + nz * d]
    const N: [number, number, number] = [nx, 0, nz]
    const q = (u0: number, u1: number, y0: number, y1: number, d: number, c: Rgb, tag = 0): void => out.quad([at(u0, y0, d), at(u1, y0, d), at(u1, y1, d), at(u0, y1, d)], N, UVQ, c, tag)
    // the glazed ground storey set back between the pilotis
    q(0, L, y, Y0, -2.4, shade(GLASS, 0.78), surfaceTag('glass'))
    const floors = Math.round((Y1 - Y0) / FL), bays = Math.max(1, Math.round(L / BAY))
    if (nz < -SUN_GRID_NZ) {
      // a south front: the sun grid, a deep pale concrete egg-crate (a fin at each bay, a slab at each floor, SUN_D deep) in front
      // of glass with a concrete spandrel at each floor
      q(0, L, Y0, Y1, 0, GLASS, surfaceTag('glass'))
      for (let f = 0; f < floors; f++) q(0, L, Y0 + f * FL, Y0 + f * FL + SPANDREL, 0.02, shade(PALE, 0.9), conc)
      for (let f = 0; f <= floors; f++) {
        const yy = Y0 + f * FL, y0 = yy - SUN_T
        out.quad([at(0, yy, 0), at(L, yy, 0), at(L, yy, SUN_D), at(0, yy, SUN_D)], [0, 1, 0], UVQ, PALE, conc)
        out.quad([at(0, y0, 0), at(L, y0, 0), at(L, y0, SUN_D), at(0, y0, SUN_D)], [0, -1, 0], UVQ, shade(PALE, 0.7), conc)
        q(0, L, y0, yy, SUN_D, PALE, conc)
      }
      for (let b_ = 0; b_ <= bays; b_++) {
        const u = (b_ * L) / bays, h = SUN_FIN / 2
        for (const [uu, s_] of [[u - h, -1], [u + h, 1]] as const) {
          out.quad([at(uu, Y0, 0), at(uu, Y0, SUN_D), at(uu, Y1, SUN_D), at(uu, Y1, 0)], [tx * s_, 0, tz * s_], UVQ, shade(PALE, 0.86), conc)
        }
        q(u - h, u + h, Y0, Y1, SUN_D, PALE, conc)
      }
    } else {
      // the other fronts (owner's photo of the Fontenoy front): pale concrete punched with a four-light window a bay, in reveals
      const T: [number, number, number] = [tx, 0, tz], up: [number, number, number] = [0, 1, 0], dn: [number, number, number] = [0, -1, 0]
      const bw = L / bays, ww = Math.min(WIN_W, bw - 0.6), side = (bw - ww) / 2
      for (let f = 0; f < floors; f++) {
        const f0 = Y0 + f * FL, s0 = f0 + SILL, s1 = s0 + WIN_H
        q(0, L, f0, s0, 0, PALE, conc)
        q(0, L, s1, f0 + FL, 0, PALE, conc)
        for (let b_ = 0; b_ < bays; b_++) {
          const u0 = b_ * bw, w0 = u0 + side, w1 = w0 + ww
          q(u0, w0, s0, s1, 0, PALE, conc)
          q(w1, u0 + bw, s0, s1, 0, PALE, conc)
          q(w0, w1, s0, s1, -REVEAL, shade(GLASS, 0.8), surfaceTag('glass'))
          // the reveals: the jambs, the sill and the head
          out.quad([at(w0, s0, 0), at(w0, s0, -REVEAL), at(w0, s1, -REVEAL), at(w0, s1, 0)], T, UVQ, shade(PALE, 0.85), conc)
          out.quad([at(w1, s0, 0), at(w1, s0, -REVEAL), at(w1, s1, -REVEAL), at(w1, s1, 0)], [-tx, 0, -tz], UVQ, shade(PALE, 0.85), conc)
          out.quad([at(w0, s0, 0), at(w1, s0, 0), at(w1, s0, -REVEAL), at(w0, s0, -REVEAL)], up, UVQ, shade(PALE, 0.95), conc)
          out.quad([at(w0, s1, 0), at(w1, s1, 0), at(w1, s1, -REVEAL), at(w0, s1, -REVEAL)], dn, UVQ, shade(PALE, 0.7), conc)
          // the frame: three mullions and a transom, white
          for (let k = 1; k < 4; k++) { const u = w0 + (ww * k) / 4; q(u - 0.035, u + 0.035, s0, s1, -REVEAL + 0.02, FRAME, conc) }
          q(w0, w1, s1 - WIN_H * 0.28 - 0.035, s1 - WIN_H * 0.28 + 0.035, -REVEAL + 0.02, FRAME, conc)
        }
      }
    }
    // the blind travertine ends of a short edge: where the wing stops
    if (i === 1 || i === 7 || i === 14) q(0, L, Y0, Y1 + 0.4, 0.82, shade(CONC, 1.08), surfaceTag('ashlar'))
    // the pilotis, Y-shaped tapering, every other bay, set a little in
    for (let k = 0; k * 6.8 < L; k++) {
      const u = 3.4 + k * 6.8
      if (u > L) break
      const bx = a.x + tx * u - nx * 0.9, bz = a.z + tz * u - nz * 0.9
      block(out, bx - 0.5, bx + 0.5, bz - 0.5, bz + 0.5, y, Y0 - 1.3, CONC_DK, conc)
      strut(out, [bx, Y0 - 1.3, bz], [bx + nx * 0.8, Y0, bz + nz * 0.8], 0.9, 0.9, CONC_DK, conc)
    }
  }
  capPolygon(out, ring, Y0 - 0.2, CONC_DK, conc)
  capPolygon(out, ring, Y1, hex('#77756d'), conc)
  // the roof: a low plant house on the knot of the Y and a thin parapet line
  block(out, -22, -8, -10, 2, Y1, Y1 + 3, CONC_DK, conc)
  // the canopy over the door on the Place de Fontenoy's concave side (the north-west crotch of the Y): a plain slab on two legs,
  // rising a little toward the square (lidar), behind the glass pavilion
  const c = (u: number, v: number, h: number): [number, number, number] => {
    const [w0, w1, e0, e1] = CANOPY // south-west, north-west, south-east, north-east
    const sx = w0[0] + (e0[0] - w0[0]) * u, sz = w0[1] + (e0[1] - w0[1]) * u, nx = w1[0] + (e1[0] - w1[0]) * u, nz = w1[1] + (e1[1] - w1[1]) * u
    return [sx + (nx - sx) * v, h, sz + (nz - sz) * v]
  }
  // (the wave runs from the door out to the square, so from the street its edge is straight: owner's photo)
  const ch = (v: number): number => y + CAN_Y_IN + (CAN_Y_OUT - CAN_Y_IN) * v - CAN_WAVE * Math.sin(v * Math.PI * CAN_WAVES) ** 2
  for (let i = 0; i < CAN_STRIPS; i++) {
    const v0 = i / CAN_STRIPS, v1 = (i + 1) / CAN_STRIPS, h0 = ch(v0), h1 = ch(v1)
    out.quad([c(0, v0, h0 + CAN_T), c(1, v0, h0 + CAN_T), c(1, v1, h1 + CAN_T), c(0, v1, h1 + CAN_T)], [0, 1, 0], UVQ, CAN_TOP, conc)
    out.quad([c(1, v0, h0), c(0, v0, h0), c(0, v1, h1), c(1, v1, h1)], [0, -1, 0], UVQ, CAN_UNDER, conc)
    for (const [u, s] of [[0, -1], [1, 1]] as const) {
      const A = c(u, v0, h0), B = c(u, v1, h1), dx = B[0] - A[0], dz = B[2] - A[2], l = Math.hypot(dx, dz) || 1
      out.quad([A, B, c(u, v1, h1 + CAN_T), c(u, v0, h0 + CAN_T)], [(dz / l) * s * CAN_SIDE, 0, (-dx / l) * s * CAN_SIDE], UVQ, CAN_EDGE, conc)
    }
  }
  out.quad([c(0, 1, ch(1)), c(1, 1, ch(1)), c(1, 1, ch(1) + CAN_T), c(0, 1, ch(1) + CAN_T)], [0, 0, 1], UVQ, CAN_EDGE, conc)
  for (const u of [0.25, 0.75]) { const b0 = c(u, CAN_LEG_V, y), b1 = c(u, CAN_LEG_V, ch(CAN_LEG_V)); strut(out, b0, b1, 0.9, 0.6, CONC_DK, conc) }
  // the security pavilion in front of it on way/560033530: a one-storey glass box in a thin steel frame, its roof dark
  const [gx0, gz0, gx1, gz1] = PAVILION, steel = shade(hex('#b9bcbe'), 1), metal = surfaceTag('metal')
  block(out, gx0 + 0.1, gx1 - 0.1, gz0 + 0.1, gz1 - 0.1, y, y + PAV_H, PAV_GLASS, surfaceTag('glass'))
  block(out, gx0, gx1, gz0, gz1, y + PAV_H, y + PAV_H + 0.3, steel, metal)
  block(out, gx0 + 0.3, gx1 - 0.3, gz0 + 0.3, gz1 - 0.3, y + PAV_H + 0.3, y + PAV_H + 0.34, hex('#3c3f42'), metal)
  for (const x of [gx0, gx1]) for (const z of [gz0, gz1]) block(out, x - 0.12, x + 0.12, z - 0.12, z + 0.12, y, y + PAV_H, steel, metal)
  for (let k = 1; k < PAV_MULLIONS; k++) { const x = gx0 + ((gx1 - gx0) * k) / PAV_MULLIONS; block(out, x - 0.04, x + 0.04, gz1 - 0.04, gz1 + 0.12, y, y + PAV_H, steel, metal) }
  // the delegates' door in the south-west crotch, way/560033528 (wall=no): a flat concrete slab on two posts
  shell(out, SW_CANOPY, (x, z) => y + SHELL_H[0] + SHELL_H[1] * (x + 24) + SHELL_H[2] * (z + 31) + SHELL_H[3] * (x + 24) * (z + 31), SHELL_T, CONC, CONC_DK, conc)
  for (const [px, pz, h] of SW_CAN_POSTS) strut(out, [px, y, pz], [px, y + h, pz], 0.7, 0.5, CONC_DK, conc)
  // Tadao Ando's Space of Meditation (1995), off the hall's east corner: a drum of smooth concrete, its roof a pale rim round a
  // dark centre (IGN ortho; owner's photo of the hall's glazed side)
  prism(out, ANDO[0], ANDO[1], y, y + ANDO_H, ANDO_R, 32, shade(CONC, 1.12), conc)
  capPolygon(out, Array.from({ length: 24 }, (_, i) => ({ x: ANDO[0] + Math.cos((i / 24) * Math.PI * 2) * (ANDO_R - 0.7), z: ANDO[1] + Math.sin((i / 24) * Math.PI * 2) * (ANDO_R - 0.7) })), y + ANDO_H + 0.03, hex('#6b5446'), conc)
  // the Conference building (owner's street photos, 2026-12-11): its folded-plate roof runs on down the END walls as tapering V
  // pleats, blind concrete, each valley a recess wide at the top dying out near the ground; the long sides are glazed under a
  // slanting eave, for the roof dips toward its middle
  const hall = HALL_RING.map(([x, z]): [number, number] => [x + HALL_AT[0], z + HALL_AT[1]])
  const m = hall.length
  const t = (135 * Math.PI) / 180, ux = Math.sin(t), uz = Math.cos(t), vx = uz, vz = -ux
  const coords = hall.map(([x, z]) => ({ u: x * ux + z * uz, v: x * vx + z * vz }))
  const u0 = Math.min(...coords.map((c) => c.u)), u1 = Math.max(...coords.map((c) => c.u))
  const v0 = Math.min(...coords.map((c) => c.v)), v1 = Math.max(...coords.map((c) => c.v))
  /** the folds' mid-height along their run: high at the north-west end, down to the dip, up again to the south-east end */
  const mid = (u: number): number => {
    const f = Math.max(0, Math.min(1, (u - u0) / (u1 - u0)))
    return y + (f < HALL_DIP_AT ? HALL_NW + ((HALL_DIP - HALL_NW) * f) / HALL_DIP_AT : HALL_DIP + ((HALL_SE - HALL_DIP) * (f - HALL_DIP_AT)) / (1 - HALL_DIP_AT))
  }
  const toW = (u: number, v: number, h: number): [number, number, number] => [ux * u + vx * v, h, uz * u + vz * v]
  const W2 = (v1 - v0) / Math.round((v1 - v0) / FOLD_W)
  const ridge = (k: number): boolean => k % 2 === 1 // boundary k (at v0 + k·W2) is a ridge, else a valley
  const roofY = (u: number, k: number): number => mid(u) + (ridge(k) ? FOLD_AMP : -FOLD_AMP)
  // the long sides (near the folds' run): glass in a concrete frame of three storeys, then the eave band up to the roof's edge
  for (let i = 0; i < m; i++) {
    const [ax, az] = hall[i], [bx, bz] = hall[(i + 1) % m], L = Math.hypot(bx - ax, bz - az)
    const dx = (bx - ax) / L, dz = (bz - az) / L, nx = dz, nz = -dx
    if (Math.abs(dx * ux + dz * uz) < 0.7) continue // an end wall: pleated below
    const n: [number, number, number] = [nx, 0, nz]
    const steps = Math.max(2, Math.round(L / HALL_BAY))
    for (let s = 0; s < steps; s++) {
      const f0 = s / steps, f1 = (s + 1) / steps
      const p0x = ax + (bx - ax) * f0, p0z = az + (bz - az) * f0, p1x = ax + (bx - ax) * f1, p1z = az + (bz - az) * f1
      const m0 = mid(p0x * ux + p0z * uz) - FOLD_AMP, m1 = mid(p1x * ux + p1z * uz) - FOLD_AMP
      const e0 = m0 - 1, e1 = m1 - 1
      out.quad([[p0x, y, p0z], [p1x, y, p1z], [p1x, e1, p1z], [p0x, e0, p0z]], n, UVQ, GLASS, surfaceTag('glass'))
      out.quad([[p0x, e0, p0z], [p1x, e1, p1z], [p1x, m1 + 0.2, p1z], [p0x, m0 + 0.2, p0z]], n, UVQ, HALL_C, conc)
      // the frame: a mullion at each bay, a floor band at each storey, standing a little proud
      const mx = p0x + nx * 0.25, mz = p0z + nz * 0.25
      block(out, mx - 0.18, mx + 0.18, mz - 0.18, mz + 0.18, y, e0, shade(HALL_C, 0.92), conc)
      for (let f = 1; f < HALL_STOREYS; f++) {
        const h0 = y + ((e0 - y) * f) / HALL_STOREYS, h1 = y + ((e1 - y) * f) / HALL_STOREYS
        out.quad([[p0x + nx * 0.3, h0 - 0.5, p0z + nz * 0.3], [p1x + nx * 0.3, h1 - 0.5, p1z + nz * 0.3], [p1x + nx * 0.3, h1, p1z + nz * 0.3], [p0x + nx * 0.3, h0, p0z + nz * 0.3]], n, UVQ, HALL_C, conc)
      }
    }
  }
  // which edges the folds end on: the end walls, pleated (the long sides are glazed above)
  const isEnd = coords.map((a, i) => { const b = coords[(i + 1) % m], l = Math.hypot(b.u - a.u, b.v - a.v) || 1; return Math.abs(b.u - a.u) / l < 0.7 })
  /** the fold's two ends at v, and the edge each lies on */
  const ends = (v: number): { lo: number; hi: number; eLo: number; eHi: number } | null => {
    const hits: [number, number][] = []
    for (let i = 0; i < m; i++) { const a = coords[i], b = coords[(i + 1) % m]; if ((a.v - v) * (b.v - v) <= 0 && a.v !== b.v) hits.push([a.u + ((v - a.v) / (b.v - a.v)) * (b.u - a.u), i]) }
    if (hits.length < 2) return null
    hits.sort((p, q) => p[0] - q[0])
    return { lo: hits[0][0], hi: hits[hits.length - 1][0], eLo: hits[0][1], eHi: hits[hits.length - 1][1] }
  }
  for (let k = 0, v = v0; v < v1 - 0.01; k++, v += W2) {
    const a = ends(v + 0.01), b = ends(v + W2 - 0.01)
    if (!a || !b) continue
    // an end is pleated where both of the fold's corners there stand on an end wall; the roof stops REC_D short of it
    const pleatLo = isEnd[a.eLo] && isEnd[b.eLo], pleatHi = isEnd[a.eHi] && isEnd[b.eHi]
    const ra0 = a.lo + (pleatLo ? REC_D : 0), rb0 = b.lo + (pleatLo ? REC_D : 0), ra1 = a.hi - (pleatHi ? REC_D : 0), rb1 = b.hi - (pleatHi ? REC_D : 0)
    // the roof: each fold in two halves, down to the middle and up again
    const am = (ra0 + ra1) / 2, bm = (rb0 + rb1) / 2
    for (const [ua, ub, ua2, ub2] of [[ra0, rb0, am, bm], [am, bm, ra1, rb1]] as const) {
      const pA = toW(ua, v, roofY(ua, k)), pB = toW(ub, v + W2, roofY(ub, k + 1)), pC = toW(ub2, v + W2, roofY(ub2, k + 1)), pD = toW(ua2, v, roofY(ua2, k))
      const e1 = [pB[0] - pA[0], pB[1] - pA[1], pB[2] - pA[2]], e2 = [pD[0] - pA[0], pD[1] - pA[1], pD[2] - pA[2]]
      let nn: [number, number, number] = [e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]]
      if (nn[1] < 0) nn = [-nn[0], -nn[1], -nn[2]]
      out.quad([pA, pB, pC, pD], nn, UVQ, shade(COPPER, 0.92 + (k % 2) * 0.16), surfaceTag('copper'))
    }
    for (const [ua, ub, sd, pleat] of [[a.lo, b.lo, -1, pleatLo], [a.hi, b.hi, 1, pleatHi]] as const) {
      const out_: [number, number, number] = [ux * sd, 0, uz * sd], in_: [number, number, number] = [-ux * sd, 0, -uz * sd]
      const top = (u: number): number => mid(u) + FOLD_AMP
      if (!pleat) {
        // a fold ending on a long side (or round a corner): a plain fascia up to the fold's edge, or a flat wall at a corner
        const corner = isEnd[a.eLo] !== isEnd[b.eLo] || isEnd[a.eHi] !== isEnd[b.eHi]
        const h0 = corner ? y : mid(ua) - FOLD_AMP, h1 = corner ? y : mid(ub) - FOLD_AMP
        out.quad([toW(ua, v, h0), toW(ub, v + W2, h1), toW(ub, v + W2, corner ? top(ub) : roofY(ub, k + 1)), toW(ua, v, corner ? top(ua) : roofY(ua, k))], out_, UVQ, HALL_C, conc)
        continue
      }
      // THE END WALL, PLEATED (owner's photo from the street): flush at each ridge, folded in REC_D at each valley under a level top
      // band, the recess an inverted triangle dying out at REC_TIP, so the ribs between widen downward
      const tip = y + REC_TIP
      const R = ridge(k) ? { u: ua, v } : { u: ub, v: v + W2 }
      const V = ridge(k) ? { u: ub, v: v + W2 } : { u: ua, v }
      const wt = (u: number): number => top(u) - HALL_BAND
      const ru = R.u + (V.u - R.u) * RIB_TOP, rv = R.v + (V.v - R.v) * RIB_TOP
      const Rb = toW(R.u, R.v, tip), Vb = toW(V.u, V.v, tip), Rt = toW(R.u, R.v, wt(R.u)), Rt2 = toW(ru, rv, wt(ru))
      const Vf = toW(V.u, V.v, wt(V.u)), Vt = toW(V.u - sd * REC_D, V.v, wt(V.u))
      out.quad([toW(ua, v, y), toW(ub, v + W2, y), toW(ub, v + W2, tip), toW(ua, v, tip)], out_, UVQ, HALL_C, conc)
      out.quad([Rb, Vb, Rt2, Rt], out_, UVQ, HALL_C, conc)
      const f1 = [Vt[0] - Vb[0], Vt[1] - Vb[1], Vt[2] - Vb[2]], f2 = [Rt2[0] - Vb[0], Rt2[1] - Vb[1], Rt2[2] - Vb[2]]
      let rn: [number, number, number] = [f1[1] * f2[2] - f1[2] * f2[1], f1[2] * f2[0] - f1[0] * f2[2], f1[0] * f2[1] - f1[1] * f2[0]]
      if (rn[0] * out_[0] + rn[2] * out_[2] < 0) rn = [-rn[0], -rn[1], -rn[2]]
      out.quad([Vb, Vt, Rt2, Rt2], rn, UVQ, shade(HALL_C, 0.82), conc)
      // the band's underside over the recess, the band's face, its top and its back over the roof
      out.quad([Rt2, Vf, Vt, Vt], [0, -1, 0], UVQ, shade(HALL_C, 0.55), conc)
      out.quad([toW(ua, v, wt(ua)), toW(ub, v + W2, wt(ub)), toW(ub, v + W2, top(ub)), toW(ua, v, top(ua))], out_, UVQ, HALL_C, conc)
      const pa = ua - sd * REC_D, pb = ub - sd * REC_D
      out.quad([toW(ua, v, top(ua)), toW(ub, v + W2, top(ub)), toW(pb, v + W2, top(pb)), toW(pa, v, top(pa))], [0, 1, 0], UVQ, shade(HALL_C, 0.95), conc)
      out.quad([toW(pa, v, roofY(pa, k)), toW(pb, v + W2, roofY(pb, k + 1)), toW(pb, v + W2, top(pb)), toW(pa, v, top(pa))], in_, UVQ, shade(HALL_C, 0.9), conc)
    }
  }
}

/** a thin warped shell over a plan, its top on h(x, z), t thick: each earcut triangle split SHELL_SUB times along each side */
function shell(out: MeshBuilder, ring: [number, number][], h: (x: number, z: number) => number, t: number, c: Rgb, under: Rgb, tag: number): void {
  const tris = earcut(ring.flat())
  const N = SHELL_SUB
  const nrm = (a: number[], b: number[], d: number[]): [number, number, number] => {
    const e = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], f = [d[0] - a[0], d[1] - a[1], d[2] - a[2]]
    const n: [number, number, number] = [e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]]
    return n[1] < 0 ? [-n[0], -n[1], -n[2]] : n
  }
  for (let i = 0; i < tris.length; i += 3) {
    const [A, B, C] = [ring[tris[i]], ring[tris[i + 1]], ring[tris[i + 2]]]
    const at = (p: number, q: number): [number, number] => [A[0] + (B[0] - A[0]) * p + (C[0] - A[0]) * q, A[1] + (B[1] - A[1]) * p + (C[1] - A[1]) * q]
    for (let a = 0; a < N; a++) for (let b = 0; a + b < N; b++) {
      const cells: [number, number][][] = [[[a, b], [a + 1, b], [a, b + 1]]]
      if (a + b + 1 < N) cells.push([[a + 1, b], [a + 1, b + 1], [a, b + 1]])
      for (const cell of cells) {
        const pts = cell.map(([p, q]) => at(p / N, q / N))
        const top = pts.map(([x, z]): [number, number, number] => [x, h(x, z), z])
        const bot = pts.map(([x, z]): [number, number, number] => [x, h(x, z) - t, z])
        const n = nrm(top[0], top[1], top[2])
        out.quad([top[0], top[1], top[2], top[2]], n, UVQ, c, tag)
        out.quad([bot[0], bot[1], bot[2], bot[2]], [-n[0], -n[1], -n[2]], UVQ, under, tag)
      }
    }
  }
  // the edge all round, stepped along each side
  let area = 0
  for (let i = 0; i < ring.length; i++) { const a = ring[i], b = ring[(i + 1) % ring.length]; area += a[0] * b[1] - b[0] * a[1] }
  const sg = area > 0 ? 1 : -1
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length], L = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1, steps = Math.max(1, Math.ceil(L / 1.5))
    const n: [number, number, number] = [((b[1] - a[1]) / L) * sg, 0, (-(b[0] - a[0]) / L) * sg]
    for (let s = 0; s < steps; s++) {
      const p0 = [a[0] + ((b[0] - a[0]) * s) / steps, a[1] + ((b[1] - a[1]) * s) / steps], p1 = [a[0] + ((b[0] - a[0]) * (s + 1)) / steps, a[1] + ((b[1] - a[1]) * (s + 1)) / steps]
      const h0 = h(p0[0], p0[1]), h1 = h(p1[0], p1[1])
      out.quad([[p0[0], h0 - t, p0[1]], [p1[0], h1 - t, p1[1]], [p1[0], h1, p1[1]], [p0[0], h0, p0[1]]], n, UVQ, shade(c, 0.9), tag)
    }
  }
}


