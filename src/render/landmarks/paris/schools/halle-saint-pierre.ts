/**
 * Halle Saint-Pierre, Paris 18e (OSM way 45073393, museum of art brut): Paul Girard's 1868 market hall. Red-orange brick
 * walls between slender dark-green cast-iron pilasters, one tall round-arched, finely barred window in every bay with a
 * brick arch round it, a low zinc hipped roof with a broad overhang and a glazed lantern along the ridge. The walls follow
 * `fit.ring` (the footprint is ~38 m x 80 m with a half-round end), so the rounded end comes from the data; with no ring a
 * rectangle is used. The roof is a fan from each wall edge to a ridge line along local x, so it hips round either end.
 * Every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { block, hex, pane, roof, shade } from '../../kit.ts'
import { simplifyRing } from '../../tower.ts'

const EAVES_H = 9.0          // top of the brick walls
const ROOF_RIDGE_H = 11.2    // ridge of the zinc roof proper
const LANTERN_H = 1.4        // glazed lantern walls above the ridge
const LANTERN_CAP_H = 0.6    // its little roof (ridge about 13.2 m)
const LANTERN_W = 8.0        // lantern width across the hall
const LANTERN_END_GAP = 1.5  // lantern stops this far inside the ridge ends
const LANTERN_BAY = 2.4
const HIP_FRAC = 0.9         // ridge ends this fraction of the half-width inside the footprint ends
const OVERHANG = 1.4         // roof eaves beyond the wall
const EAVES_DROP = 0.35      // the eaves tip hangs this far below the wall top
const FASCIA_H = 0.3

const MIN_EDGE = 3.6         // ring simplification: shortest wall run
const BEND = 0.02
const BAY = 4.0              // pilaster pitch
const PIL_W = 0.4
const PIL_PROUD = 0.2
const PIL_TOP = 0.45         // pilaster stops this far under the eaves
const PLINTH_H = 0.9
const PLINTH_PROUD = 0.1
const CORNICE_H = 0.5
const CORNICE_PROUD = 0.25

const WIN_W = 2.7            // window width (cut down where a bay is narrower)
const WIN_SILL = 1.5
const WIN_CROWN = 8.0
const WIN_MARGIN = 0.8       // bay width kept as brick besides the window surround
const SURROUND = 0.3         // brick arch outline width
const SURROUND_PROUD = 0.08
const GLASS_PROUD = 0.04
const BAR_PROUD = 0.07
const BAR_W = 0.045
const VBARS = 6              // vertical glazing bars across a window
const HBAR_PITCH = 0.55
const ARCH_SEGS = 10
const ARCH_RADIALS = 5
const MIN_WIN_PITCH = 1.8

const BRICK = '#b8532f'
const BRICK_ARCH = '#9c3f27'
const PLINTH = '#7d776c'
const IRON = '#2f4d3b'       // dark green painted cast iron
const GLASS = '#44525d'
const LANTERN_GLASS = '#8fa9b4'
const ZINC = '#4b4f54'

type P2 = { x: number; z: number }
interface Edge { sx: number; sz: number; ux: number; uz: number; nx: number; nz: number; len: number }

export function halleSaintPierre(out: MeshBuilder, fit: Fit): void {
  const brick = hex(BRICK), arch = hex(BRICK_ARCH), plinth = hex(PLINTH), iron = hex(IRON)
  const glass = hex(GLASS), zinc = hex(ZINC)

  const ring: P2[] = fit.ring && fit.ring.length >= 3
    ? simplifyRing(fit.ring, MIN_EDGE, BEND)
    : [{ x: -fit.hx, z: -fit.hz }, { x: fit.hx, z: -fit.hz }, { x: fit.hx, z: fit.hz }, { x: -fit.hx, z: fit.hz }]
  const n = ring.length
  let cx = 0, cz = 0, xmin = Infinity, xmax = -Infinity, zmin = Infinity, zmax = -Infinity
  for (const p of ring) {
    cx += p.x / n; cz += p.z / n
    xmin = Math.min(xmin, p.x); xmax = Math.max(xmax, p.x); zmin = Math.min(zmin, p.z); zmax = Math.max(zmax, p.z)
  }
  const zc = (zmin + zmax) / 2

  const frameOf = (a: P2, b: P2): Edge => {
    const dx = b.x - a.x, dz = b.z - a.z
    const len = Math.hypot(dx, dz) || 1
    const ux = dx / len, uz = dz / len
    let nx = -uz, nz = ux
    if (nx * ((a.x + b.x) / 2 - cx) + nz * ((a.z + b.z) / 2 - cz) < 0) { nx = -nx; nz = -nz }
    return { sx: a.x, sz: a.z, ux, uz, nx, nz, len }
  }
  // walk each edge so that u x up = outward normal: the quad winding then faces out
  const edges: Edge[] = []
  for (let i = 0; i < n; i++) {
    const a = ring[i], b = ring[(i + 1) % n]
    let e = frameOf(a, b)
    if (-e.uz * e.nx + e.ux * e.nz < 0) e = frameOf(b, a)   // (-uz, ux) must be the outward side
    edges.push(e)
  }

  /** A point in an edge's frame: t along it, height y, o out from the wall. */
  const P = (e: Edge, t: number, y: number, o: number): [number, number, number] =>
    [e.sx + e.ux * t + e.nx * o, y, e.sz + e.uz * t + e.nz * o]
  /** A flat polygon (4 points, t/y plane) on an edge at offset o, wound to face out. */
  const flat = (e: Edge, pts: [number, number][], o: number, col: [number, number, number]): void => {
    let area = 0
    for (let i = 0; i < 4; i++) { const p = pts[i], q = pts[(i + 1) % 4]; area += p[0] * q[1] - q[0] * p[1] }
    const ps = area < 0 ? [...pts].reverse() : pts
    out.quad(ps.map(p => P(e, p[0], p[1], o)) as [number, number, number][], [e.nx, 0, e.nz],
      [[0, 0], [1, 0], [1, 1], [0, 1]], col, 0)
  }
  const rect = (e: Edge, t0: number, t1: number, y0: number, y1: number, o: number, col: [number, number, number]): void =>
    flat(e, [[t0, y0], [t1, y0], [t1, y1], [t0, y1]], o, col)
  /** A box proud of the wall: front, both ends and top. */
  const fbox = (e: Edge, t0: number, t1: number, y0: number, y1: number, o1: number, col: [number, number, number]): void => {
    rect(e, t0, t1, y0, y1, o1, col)
    out.quad([P(e, t1, y0, o1), P(e, t1, y0, 0), P(e, t1, y1, 0), P(e, t1, y1, o1)] as [number, number, number][],
      [e.ux, 0, e.uz], [[0, 0], [1, 0], [1, 1], [0, 1]], shade(col, 0.85), 0)
    out.quad([P(e, t0, y0, 0), P(e, t0, y0, o1), P(e, t0, y1, o1), P(e, t0, y1, 0)] as [number, number, number][],
      [-e.ux, 0, -e.uz], [[0, 0], [1, 0], [1, 1], [0, 1]], shade(col, 0.85), 0)
    out.quad([P(e, t0, y1, 0), P(e, t0, y1, o1), P(e, t1, y1, o1), P(e, t1, y1, 0)] as [number, number, number][],
      [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], shade(col, 1.1), 0)
  }
  /** A thin bar from (ta, ya) to (tb, yb), BAR_W wide, in the wall plane. */
  const bar = (e: Edge, ta: number, ya: number, tb: number, yb: number, o: number): void => {
    const dt = tb - ta, dy = yb - ya
    const l = Math.hypot(dt, dy) || 1
    const pt = -dy / l * BAR_W / 2, py = dt / l * BAR_W / 2
    flat(e, [[ta - pt, ya - py], [tb - pt, yb - py], [tb + pt, yb + py], [ta + pt, ya + py]], o, iron)
  }

  // ---- walls: brick, plinth, cornice, pilasters, arched windows
  for (const e of edges) {
    rect(e, 0, e.len, 0, EAVES_H, 0, brick)
    fbox(e, 0, e.len, 0, PLINTH_H, PLINTH_PROUD, plinth)
    fbox(e, 0, e.len, EAVES_H - CORNICE_H, EAVES_H, CORNICE_PROUD, iron)
    const bays = Math.max(1, Math.round(e.len / BAY))
    const pitch = e.len / bays
    for (let i = 0; i <= bays; i++) {
      const t = i * pitch
      fbox(e, Math.max(0, t - PIL_W / 2), Math.min(e.len, t + PIL_W / 2), PLINTH_H, EAVES_H - PIL_TOP, PIL_PROUD, iron)
    }
    if (pitch < MIN_WIN_PITCH) continue
    const w = Math.min(WIN_W, pitch - WIN_MARGIN)
    const r = w / 2
    const spring = WIN_CROWN - r
    for (let i = 0; i < bays; i++) {
      const t = (i + 0.5) * pitch
      const t0 = t - r, t1 = t + r
      // brick arch outline: jambs and an arch ring
      rect(e, t0 - SURROUND, t0, WIN_SILL - 0.15, spring, SURROUND_PROUD, arch)
      rect(e, t1, t1 + SURROUND, WIN_SILL - 0.15, spring, SURROUND_PROUD, arch)
      rect(e, t0 - SURROUND, t1 + SURROUND, WIN_SILL - 0.3, WIN_SILL - 0.15, SURROUND_PROUD, arch)   // sill
      // glass: lower rectangle and half-disc
      rect(e, t0, t1, WIN_SILL, spring, GLASS_PROUD, glass)
      for (let k = 0; k < ARCH_SEGS; k++) {
        const a0 = (k / ARCH_SEGS) * Math.PI, a1 = ((k + 1) / ARCH_SEGS) * Math.PI
        const q = (a: number, rad: number): [number, number] => [t + Math.cos(a) * rad, spring + Math.sin(a) * rad]
        flat(e, [[t, spring], q(a0, r), q(a1, r), q(a1, r)], GLASS_PROUD, glass)
        flat(e, [q(a1, r), q(a0, r), q(a0, r + SURROUND), q(a1, r + SURROUND)], SURROUND_PROUD, arch)
      }
      // glazing bars: a grid below, radials and a ring above
      for (let k = 1; k < VBARS; k++) { const tt = t0 + (w * k) / VBARS; bar(e, tt, WIN_SILL, tt, spring + Math.sqrt(Math.max(0, r * r - (tt - t) ** 2)), BAR_PROUD) }
      for (let y = WIN_SILL + HBAR_PITCH; y < spring; y += HBAR_PITCH) bar(e, t0, y, t1, y, BAR_PROUD)
      bar(e, t0, spring, t1, spring, BAR_PROUD)
      for (let k = 1; k < ARCH_RADIALS; k++) {
        const a = (k / ARCH_RADIALS) * Math.PI
        bar(e, t, spring, t + Math.cos(a) * r, spring + Math.sin(a) * r, BAR_PROUD)
      }
      for (const f of [0.45, 0.75]) {
        for (let k = 0; k < ARCH_SEGS; k++) {
          const a0 = (k / ARCH_SEGS) * Math.PI, a1 = ((k + 1) / ARCH_SEGS) * Math.PI
          bar(e, t + Math.cos(a0) * r * f, spring + Math.sin(a0) * r * f, t + Math.cos(a1) * r * f, spring + Math.sin(a1) * r * f, BAR_PROUD)
        }
      }
    }
  }

  // ---- roof: a fan from the overhanging eaves to a ridge line along x
  const vn: P2[] = ring.map((_, i) => {
    const a = edges[(i - 1 + n) % n], b = edges[i]
    const mx = a.nx + b.nx, mz = a.nz + b.nz
    const k = 1 + a.nx * b.nx + a.nz * b.nz
    return { x: (mx / (k || 1)), z: (mz / (k || 1)) }
  })
  const outer = ring.map((p, i) => ({ x: p.x + vn[i].x * OVERHANG, z: p.z + vn[i].z * OVERHANG }))
  const hip = HIP_FRAC * (zmax - zmin) / 2
  const rx0 = Math.min(xmin + hip, (xmin + xmax) / 2), rx1 = Math.max(xmax - hip, (xmin + xmax) / 2)
  const ridgeOf = (p: P2): [number, number, number] => [Math.min(rx1, Math.max(rx0, p.x)), ROOF_RIDGE_H, zc]
  const eavesY = EAVES_H - EAVES_DROP
  const upFacing = (pts: [number, number, number][], col: [number, number, number], up: boolean): void => {
    const u = [pts[1][0] - pts[0][0], pts[1][1] - pts[0][1], pts[1][2] - pts[0][2]]
    const v = [pts[2][0] - pts[1][0], pts[2][1] - pts[1][1], pts[2][2] - pts[1][2]]
    let ny = u[2] * v[0] - u[0] * v[2]
    const nxv = u[1] * v[2] - u[2] * v[1], nzv = u[0] * v[1] - u[1] * v[0]
    const ps = (ny > 0) === up ? pts : [...pts].reverse()
    const s = (ny > 0) === up ? 1 : -1
    ny *= s
    out.quad(ps as [number, number, number][], [nxv * s, ny, nzv * s], [[0, 0], [1, 0], [1, 1], [0, 1]], col, 0)
  }
  for (let i = 0; i < n; i++) {
    const j = (i + 1) % n
    const a = outer[i], b = outer[j]
    upFacing([[a.x, eavesY, a.z], [b.x, eavesY, b.z], ridgeOf(b), ridgeOf(a)], zinc, true)
    // soffit between the wall top and the eaves tip
    upFacing([[ring[i].x, EAVES_H, ring[i].z], [ring[j].x, EAVES_H, ring[j].z], [b.x, eavesY, b.z], [a.x, eavesY, a.z]], shade(zinc, 0.7), false)
    // fascia
    const f = frameOf(a, b)
    const fe: Edge = -f.uz * f.nx + f.ux * f.nz < 0 ? frameOf(b, a) : f
    rect(fe, 0, fe.len, eavesY - FASCIA_H, eavesY, 0, shade(zinc, 0.85))
  }

  // ---- lantern along the ridge
  const slope = (ROOF_RIDGE_H - EAVES_H) / Math.max(1, (zmax - zmin) / 2)
  const lx0 = rx0 + LANTERN_END_GAP, lx1 = rx1 - LANTERN_END_GAP
  if (lx1 - lx0 > 2) {
    const lz0 = zc - LANTERN_W / 2, lz1 = zc + LANTERN_W / 2
    const base = ROOF_RIDGE_H - slope * LANTERN_W / 2 - 0.05
    const top = ROOF_RIDGE_H + LANTERN_H
    const lglass = hex(LANTERN_GLASS)
    block(out, lx0, lx1, lz0, lz1, base, base + 0.5, iron)
    const nb = Math.max(1, Math.round((lx1 - lx0) / LANTERN_BAY))
    const step = (lx1 - lx0) / nb
    for (let i = 0; i < nb; i++) {
      const t = lx0 + step * (i + 0.5)
      pane(out, '-z', lz0, t, base + 0.5, step - 0.2, top - base - 0.5, lglass)
      pane(out, '+z', lz1, t, base + 0.5, step - 0.2, top - base - 0.5, lglass)
    }
    for (let i = 0; i <= nb; i++) {
      const t = lx0 + step * i
      block(out, t - 0.06, t + 0.06, lz0 - 0.05, lz0 + 0.05, base, top, iron)
      block(out, t - 0.06, t + 0.06, lz1 - 0.05, lz1 + 0.05, base, top, iron)
    }
    pane(out, '-x', lx0, zc, base + 0.5, LANTERN_W - 0.4, top - base - 0.5, lglass)
    pane(out, '+x', lx1, zc, base + 0.5, LANTERN_W - 0.4, top - base - 0.5, lglass)
    block(out, lx0 - 0.3, lx1 + 0.3, lz0 - 0.3, lz1 + 0.3, top, top + 0.12, iron)
    roof(out, lx0 - 0.3, lx1 + 0.3, lz0 - 0.3, lz1 + 0.3, top + 0.12, LANTERN_CAP_H, 0, LANTERN_W / 2 - 0.5, zinc)
  }
}
