/**
 * THE PAVILIONS OF THE JARDINS DES CHAMPS-ÉLYSÉES (8e), between the Concorde and the Rond-Point: Hittorff's restaurant
 * and café pavilions of the 1840s and their successors, free-standing in the gardens either side of the avenue, all
 * pale painted stucco, two storeys at most, with glass verandas at the ground and balustraded or low slate roofs.
 *
 *   pavillonGabriel   OSM way/67028579, the long one (65 × 25 m), white, a pedimented centre over a glazed front.
 *   theatreConcorde   OSM way/67028565, ex Théâtre des Ambassadeurs / Espace Pierre Cardin, cream, the square-pier
 *                     portico to the Avenue Gabriel, the upper storey over it, a flat roof.
 *   pavillonLedoyen   OSM way/108191689, south of the avenue, pale yellow with white pilasters, the two-storey core
 *                     in a U of one-storey verandas, a low slate roof behind the balustrade.
 *   pavillonLaurent   OSM way/67028566, pale yellow, a two-storey core with a pediment each side and round glazed ends.
 *   pavillonLenotre   OSM way/67028576 (Pavillon Élysée, 1898), cream Belle Époque stone, arched first-floor windows,
 *                     a glass veranda round its round west end and front, urns on the parapet, a little domed turret.
 *
 * Every one draws its ground storey on OSM's own outline (fit.ring) and a rectangular upper core inside it, sized off
 * the IGN lidar MNS (docs/landmarks/MODEL-CHAMPS-PAVILIONS.md). Front −z faces the avenue (manifest `front`: 206 north
 * of it, 26 south of it). Pale faces are tagged stucco so they do not take ashlar courses. Tunables in each SPEC.
 */
import { capPolygonWithHoles, MeshBuilder } from '../../../buildings.ts'
import { box, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { dome, hex, roof, shade } from '../../kit.ts'
import { boxAlong, edgeAt } from '../../parts.ts'
import { lettersOn } from '../palaces/showfront.ts'

type P2 = { x: number; z: number }
const STUCCO = surfaceTag('stucco'), METAL = surfaceTag('metal'), GLASSY = surfaceTag('glass')
const GLASS: Rgb = [0.2, 0.24, 0.27], DARK: Rgb = [0.14, 0.14, 0.15], ZINC: Rgb = [0.4, 0.43, 0.45], SLATE = hex('#555c62')
const IRON: Rgb = [0.16, 0.2, 0.18], GOLD_LETTER: Rgb = [0.62, 0.48, 0.2]

interface Spec {
  wall: Rgb; trim: Rgb
  /** the ground storey on the outline: its height, window bay/width/height, and which edges are glass veranda */
  G: number; bay: number; win: number; winH: number; arched?: boolean
  glassEdge?: (mid: P2, n: P2) => boolean
  /** the upper core: x0..x1 × z0..z1 (metres in the fitted frame), its eaves, window bay and the first-floor windows */
  core: [number, number, number, number]; E: number; cbay: number; cwin: number; cwinH: number; carched?: boolean
  /** pilasters between the core's bays */
  pilasters?: boolean
  roof: 'flat' | 'hip'; roofH?: number
  /** a balustrade on the core's roof line, and a parapet on the ground storey's terraces */
  balustrade?: boolean; terraceRail?: boolean
}

/* ------------------------------------------------------------------------------------------------ the helpers */

const area = (r: P2[]): number => r.reduce((a, p, i) => { const q = r[(i + 1) % r.length]; return a + p.x * q.z - q.x * p.z }, 0) / 2
const ccw = (r: P2[]): P2[] => (area(r) > 0 ? r : [...r].reverse())
function blk(out: MeshBuilder, x0: number, x1: number, z0: number, z1: number, y0: number, y1: number, c: Rgb, tag = STUCCO): void {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, tag)
}
/** a flat panel on an edge: u0..u1 along it, y0..y1, d proud */
function panel(out: MeshBuilder, e: ReturnType<typeof edgeAt>, u0: number, u1: number, y0: number, y1: number, d: number, c: Rgb, tag = 0): void {
  const P = (u: number, y: number): [number, number, number] => [e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d]
  out.quad([P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)], [e.nx, 0, e.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], c, tag)
}
/** a round head over a window on an edge: a half disc of `w` at `y` */
function head(out: MeshBuilder, e: ReturnType<typeof edgeAt>, u: number, y: number, w: number, d: number, c: Rgb): void {
  const r = w / 2, n = 6
  for (let k = 0; k < n; k++) {
    const a0 = (k / n) * Math.PI, a1 = ((k + 1) / n) * Math.PI
    const P = (uu: number, yy: number): [number, number, number] => [e.a.x + e.tx * uu + e.nx * d, yy, e.a.z + e.tz * uu + e.nz * d]
    out.quad([P(u, y), P(u + Math.cos(a0) * r, y + Math.sin(a0) * r), P(u + Math.cos(a1) * r, y + Math.sin(a1) * r), P(u, y)], [e.nx, 0, e.nz], [[0, 0], [1, 0], [1, 1], [0, 1]], c, 0)
  }
}
/** walls round a ring y0..y1, with windows (or veranda glass) on each edge, and its roof cap */
function ringStorey(out: MeshBuilder, ring: P2[], y0: number, y1: number, s: Spec, o: { winY?: number; capY?: number } = {}): void {
  const r = ccw(ring)
  for (let i = 0; i < r.length; i++) {
    const e = edgeAt(r, i)
    const glass = s.glassEdge?.(e.mid, { x: e.nx, z: e.nz }) ?? false
    if (glass) {
      // the veranda: glass from a low plinth to a fascia, iron mullions every 1.5 m
      panel(out, e, 0, e.L, y0, y1, 0, s.trim, STUCCO)
      panel(out, e, 0, e.L, y0 + 0.45, y1 - 0.55, 0.04, GLASS, GLASSY)
      const n = Math.max(1, Math.round(e.L / 1.5))
      for (let k = 0; k <= n; k++) boxAlong(out, e.a.x + e.tx * (e.L * k) / n + e.nx * 0.06, (y0 + y1) / 2, e.a.z + e.tz * (e.L * k) / n + e.nz * 0.06, 0.05, (y1 - y0) / 2 - 0.3, 0.05, e.heading, IRON, METAL)
      boxAlong(out, e.mid.x + e.nx * 0.1, y0 + (y1 - y0) * 0.62, e.mid.z + e.nz * 0.1, e.L / 2, 0.04, 0.06, e.heading, IRON, METAL)
      continue
    }
    panel(out, e, 0, e.L, y0, y1, 0, s.wall, STUCCO)
    if (e.L < 2.4) continue
    const nb = Math.max(1, Math.round((e.L - 0.8) / s.bay)), step = (e.L - 0.8) / nb
    const sill = y0 + (o.winY ?? 0.5)
    for (let j = 0; j < nb; j++) {
      const u = 0.4 + step * (j + 0.5), w = Math.min(s.win, step - 0.5)
      if (w < 0.6) continue
      const top = Math.min(sill + s.winH, y1 - 0.6 - (s.arched ? w / 2 : 0))
      panel(out, e, u - w / 2 - 0.16, u + w / 2 + 0.16, sill - 0.12, top + 0.14, 0.04, s.trim, STUCCO)
      panel(out, e, u - w / 2, u + w / 2, sill, top, 0.07, GLASS, GLASSY)
      if (s.arched) { head(out, e, u, top, w + 0.32, 0.04, s.trim); head(out, e, u, top, w, 0.07, GLASS) }
    }
  }
  // the fascia and the terrace or roof over it
  for (let i = 0; i < r.length; i++) {
    const e = edgeAt(r, i)
    boxAlong(out, e.mid.x + e.nx * 0.12, y1 - 0.22, e.mid.z + e.nz * 0.12, e.L / 2 + 0.12, 0.22, 0.2, e.heading, s.trim, STUCCO)
  }
  capPolygonWithHoles(out, [r], o.capY ?? y1, ZINC, METAL)
}
/** a solid parapet with a coping round a ring at y (the terraces' rail, read from a distance) */
function ringRail(out: MeshBuilder, ring: P2[], y: number, h: number, c: Rgb): void {
  const r = ccw(ring)
  for (let i = 0; i < r.length; i++) {
    const e = edgeAt(r, i)
    boxAlong(out, e.mid.x - e.nx * 0.1, y + h / 2, e.mid.z - e.nz * 0.1, e.L / 2, h / 2, 0.1, e.heading, c, STUCCO)
    boxAlong(out, e.mid.x - e.nx * 0.1, y + h + 0.06, e.mid.z - e.nz * 0.1, e.L / 2 + 0.1, 0.06, 0.18, e.heading, shade(c, 1.04), STUCCO)
  }
}
const rectRing = (x0: number, x1: number, z0: number, z1: number): P2[] => [{ x: x0, z: z0 }, { x: x1, z: z0 }, { x: x1, z: z1 }, { x: x0, z: z1 }]

/** the upper core: a rectangle from the ground to its eaves, the first floor's windows over the ground storey, pilasters, cornice, roof */
function core(out: MeshBuilder, s: Spec): void {
  const [x0, x1, z0, z1] = s.core
  const r = rectRing(x0, x1, z0, z1)
  blk(out, x0, x1, z0, z1, 0, s.E, s.wall)
  for (let i = 0; i < 4; i++) {
    const e = edgeAt(ccw(r), i)
    const nb = Math.max(1, Math.round((e.L - 1) / s.cbay)), step = (e.L - 1) / nb
    // the first floor's windows over the ground storey's string course
    panel(out, e, -0.15, e.L + 0.15, s.G - 0.2, s.G + 0.15, 0.12, s.trim, STUCCO)
    for (let j = 0; j < nb; j++) {
      const u = 0.5 + step * (j + 0.5), w = Math.min(s.cwin, step - 0.6), sill = s.G + 0.75
      const top = Math.min(sill + s.cwinH, s.E - 1.2 - (s.carched ? w / 2 : 0))
      panel(out, e, u - w / 2 - 0.18, u + w / 2 + 0.18, sill - 0.14, top + 0.16, 0.05, s.trim, STUCCO)
      panel(out, e, u - w / 2, u + w / 2, sill, top, 0.08, GLASS, GLASSY)
      if (s.carched) { head(out, e, u, top, w + 0.36, 0.05, s.trim); head(out, e, u, top, w, 0.08, GLASS) }
      // the ground floor's openings in the core's own walls (where no ring storey stands before them)
      const gw = Math.min(s.win, step - 0.6), gt = s.G - 0.7 - (s.arched ? gw / 2 : 0)
      panel(out, e, u - gw / 2, u + gw / 2, 0.4, gt, 0.06, GLASS, GLASSY)
      if (s.arched) head(out, e, u, gt, gw, 0.06, GLASS)
      if (s.pilasters && j > 0) panel(out, e, 0.5 + step * j - 0.28, 0.5 + step * j + 0.28, s.G + 0.15, s.E - 0.8, 0.14, s.trim, STUCCO)
    }
    if (s.pilasters) for (const u of [0.3, e.L - 0.3]) panel(out, e, u - 0.3, u + 0.3, 0.2, s.E - 0.8, 0.16, s.trim, STUCCO)
  }
  // the cornice
  blk(out, x0 - 0.45, x1 + 0.45, z0 - 0.45, z1 + 0.45, s.E - 0.7, s.E, s.trim)
  if (s.roof === 'hip') {
    const h = s.roofH ?? 2.6, w = x1 - x0 + 0.6, d = z1 - z0 + 0.6, i = Math.min(w, d) / 2
    roof(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, s.E, h, w >= d ? i : i - 0.001, w >= d ? i - 0.001 : i, SLATE)
  } else blk(out, x0 + 0.1, x1 - 0.1, z0 + 0.1, z1 - 0.1, s.E, s.E + 0.05, ZINC, METAL)
  if (s.balustrade) {
    for (let i = 0; i < 4; i++) {
      const e = edgeAt(ccw(r), i)
      const P = (u: number, y: number, hy: number, d: number, hx: number): void =>
        boxAlong(out, e.a.x + e.tx * u - e.nx * 0.2, y, e.a.z + e.tz * u - e.nz * 0.2, hx, hy, d, e.heading, s.trim, STUCCO)
      P(e.L / 2, s.E + 0.1, 0.1, 0.25, e.L / 2)
      P(e.L / 2, s.E + 0.95, 0.08, 0.26, e.L / 2)
      const n = Math.round(e.L / 0.6)
      for (let k = 1; k < n; k++) P((e.L * k) / n, s.E + 0.52, 0.34, k % 6 === 0 ? 0.24 : 0.07, k % 6 === 0 ? 0.24 : 0.07)
    }
  }
}

function pavilion(out: MeshBuilder, fit: Fit, s: Spec): MeshBuilder {
  const ring = fit.ring && fit.ring.length >= 3 ? fit.ring : rectRing(-fit.hx, fit.hx, -fit.hz, fit.hz)
  ringStorey(out, ring, 0, s.G, s)
  if (s.terraceRail) ringRail(out, ring, s.G, 0.9, s.trim)
  core(out, s)
  return out
}

/** a pediment over a face of the core: f = −1 the front (−z), +1 the back; t0..t1 along x, from y, h high */
function pediment(out: MeshBuilder, z: number, f: -1 | 1, t0: number, t1: number, y: number, h: number, c: Rgb, tym: Rgb): void {
  const zz = z + f * 0.5, m = (t0 + t1) / 2
  out.quad([[t0, y, zz], [t1, y, zz], [m, y + h, zz], [m, y + h, zz]], [0, 0, f], [[0, 0], [1, 0], [1, 1], [0, 1]], c, STUCCO)
  out.quad([[t0 + 0.6, y + 0.3, zz + f * 0.02], [t1 - 0.6, y + 0.3, zz + f * 0.02], [m, y + h - 0.35, zz + f * 0.02], [m, y + h - 0.35, zz + f * 0.02]], [0, 0, f], [[0, 0], [1, 0], [1, 1], [0, 1]], tym, STUCCO)
  // the raking cornices and the slope behind back to the roof
  const L = Math.hypot((t1 - t0) / 2, h), a = Math.atan2(h, (t1 - t0) / 2)
  for (const sgn of [-1, 1]) {
    const cx = m + (sgn * (t1 - t0)) / 4, cy = y + h / 2
    const q = new MeshBuilder()
    box(q, 0, 0, 0, L / 2 + 0.2, 0.16, 0.35, c, STUCCO)
    const ang = sgn < 0 ? a : -a
    for (let i = 0; i < q.positions.length; i += 3) {
      const X = q.positions[i], Y = q.positions[i + 1]
      q.positions[i] = cx + X * Math.cos(ang) - Y * Math.sin(ang)
      q.positions[i + 1] = cy + X * Math.sin(ang) + Y * Math.cos(ang)
      q.positions[i + 2] += zz - f * 0.3
    }
    const base = out.positions.length / 3
    out.positions.push(...q.positions); out.normals.push(...q.normals); out.uvs.push(...q.uvs); out.colors.push(...q.colors)
    for (const k of q.indices) out.indices.push(base + k)
  }
  out.quad([[t0, y, zz], [m, y + h, zz], [m, y + h, z - f * 3], [t0, y, z - f * 3]], [-0.5, 0.8, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], SLATE, 0)
  out.quad([[t1, y, zz], [m, y + h, zz], [m, y + h, z - f * 3], [t1, y, z - f * 3]], [0.5, 0.8, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], SLATE, 0)
}
/** a round column from y0 to y1 with a base and a capital */
function column(out: MeshBuilder, x: number, z: number, y0: number, y1: number, r: number, c: Rgb): void {
  prism(out, x, z, y0 + 0.3, y1 - 0.3, r, 10, c, STUCCO)
  blk(out, x - r - 0.12, x + r + 0.12, z - r - 0.12, z + r + 0.12, y0, y0 + 0.3, c)
  blk(out, x - r - 0.15, x + r + 0.15, z - r - 0.15, z + r + 0.15, y1 - 0.3, y1, c)
}
/** an urn on a parapet */
function urn(out: MeshBuilder, x: number, z: number, y: number, c: Rgb): void {
  prism(out, x, z, y, y + 0.25, 0.22, 8, c, STUCCO)
  prism(out, x, z, y + 0.25, y + 0.7, 0.3, 8, c, STUCCO, 0.16)
  prism(out, x, z, y + 0.7, y + 0.95, 0.12, 6, c, STUCCO, 0.02)
}

/* ------------------------------------------------------------------------------------------------ the pavilions */

/** PAVILLON GABRIEL (Hittorff 1841, rebuilt; now a television and events venue): white, two storeys 8.8 m (lidar 8–9), the centre 10.8 m with its pediment over a four-column porch, the west half of the front a glass veranda (IGN ortho: blue glass roof), annexes behind lower. */
const GABRIEL = { G: 4.6, E: 8.8, CE: 10.8, CW: 8, wall: hex('#ebe7dc'), trim: hex('#f4f1e8'), glassFrom: -30, glassTo: -9 }
export function pavillonGabriel(out: MeshBuilder, fit: Fit): void {
  const g = GABRIEL, z0 = -fit.hz + 0.4
  const s: Spec = {
    wall: g.wall, trim: g.trim, G: g.G, bay: 3.2, win: 1.7, winH: 3.0, arched: true,
    glassEdge: (m, n) => n.z < -0.8 && m.x > g.glassFrom && m.x < g.glassTo,
    core: [-fit.hx + 1.4, fit.hx - 1.4, z0 + 2.4, Math.min(z0 + 13.5, fit.hz - 1)], E: g.E, cbay: 3.2, cwin: 1.4, cwinH: 2.3,
    pilasters: true, roof: 'flat', balustrade: true, terraceRail: true,
  }
  pavilion(out, fit, s)
  // the centre: a taller block with the pediment, the porch's four columns before it
  const cz0 = s.core[2], cz1 = s.core[3]
  blk(out, -g.CW, g.CW, cz0 - 0.3, cz1 - 2, g.E, g.CE, g.wall)
  blk(out, -g.CW - 0.4, g.CW + 0.4, cz0 - 0.7, cz1 - 1.6, g.CE - 0.6, g.CE, g.trim)
  pediment(out, cz0 - 0.3, -1, -g.CW + 0.5, g.CW - 0.5, g.CE, 2.2, g.trim, shade(g.wall, 0.96))
  for (const x of [-5.2, -1.75, 1.75, 5.2]) column(out, x, z0 - 0.6, 0, g.G + 0.1, 0.32, g.trim)
  blk(out, -6.4, 6.4, z0 - 1.4, cz0, g.G, g.G + 0.6, g.trim)
  lettersOn(out, '-z', z0 - 1.42, 0, g.G + 0.12, 'PAVILLON GABRIEL', { h: 0.36, c: GOLD_LETTER, th: 0.06, d: 0.03 })
}

/** THÉÂTRE DE LA CONCORDE (ex Théâtre des Ambassadeurs, rebuilt 1931; Espace Pierre Cardin 1970–2016; reopened 2024): cream, the Avenue Gabriel front (+z) a portico of square piers with glass between, the upper storey over; the garden front (−z) lower (lidar 6–7 m) before the 10 m hall; flat roofs. */
const CONCORDE = { G: 6.4, E: 10, back: 8.5, pier: 0.45, piers: 12, wall: hex('#e4dcc4'), trim: hex('#efe9d8') }
export function theatreConcorde(out: MeshBuilder, fit: Fit): void {
  const c = CONCORDE, hx = fit.hx, hz = fit.hz
  const s: Spec = {
    wall: c.wall, trim: c.trim, G: c.G, bay: 3.6, win: 2.2, winH: 4.2,
    glassEdge: (m, n) => n.z > 0.8 && Math.abs(m.x) < hx - 4,
    core: [-hx + 0.6, hx - 0.6, -hz + c.back, hz - 1.6], E: c.E, cbay: 3.4, cwin: 1.5, cwinH: 1.8,
    roof: 'flat', terraceRail: true,
  }
  pavilion(out, fit, s)
  // the portico of square piers before the glass, its entablature, the name over the door
  const z = hz + 0.15, x0 = -hx + 4, x1 = hx - 4
  for (let i = 0; i <= c.piers; i++) {
    const x = x0 + ((x1 - x0) * i) / c.piers
    blk(out, x - c.pier, x + c.pier, z, z + 2 * c.pier, 0, c.G - 0.8, c.trim)
  }
  blk(out, x0 - 0.8, x1 + 0.8, z - 0.1, z + 2 * c.pier + 0.2, c.G - 0.8, c.G, c.trim)
  // the upper storey's parapet over the hall
  blk(out, -hx + 0.6, hx - 0.6, hz - 1.9, hz - 1.6, c.E, c.E + 0.7, c.trim)
  lettersOn(out, '+z', z + 2 * c.pier + 0.22, 0, c.G - 0.66, 'THEATRE DE LA CONCORDE', { h: 0.48, c: DARK, th: 0.07, d: 0.03 })
  // the entrance canopy
  blk(out, -3.5, 3.5, z + 1, z + 3.2, 3.4, 3.6, IRON, METAL)
}

/** PAVILLON LEDOYEN (Hittorff 1848; three-star restaurant): pale yellow with white trim, the two-storey core (lidar 10 m) with pilasters and tall windows, a low slate roof behind its balustrade, in a U of one-storey verandas (4 m) glazed to the avenue. Front −z is the avenue (front 26). */
const LEDOYEN = { G: 4.3, E: 10.2, core: [-6, 12, -10, 8] as [number, number, number, number], wall: hex('#e3cf93'), trim: hex('#f2ecdc') }
export function pavillonLedoyen(out: MeshBuilder, fit: Fit): void {
  const l = LEDOYEN
  const s: Spec = {
    wall: l.wall, trim: l.trim, G: l.G, bay: 2.8, win: 1.7, winH: 2.6, arched: true,
    glassEdge: (m, n) => n.z < -0.8 || (n.x < -0.8 && m.x < -8),
    core: l.core, E: l.E, cbay: 2.9, cwin: 1.5, cwinH: 3.0, pilasters: true, roof: 'hip', roofH: 2.2, balustrade: true, terraceRail: true,
  }
  pavilion(out, fit, s)
  // the canopy of glass and iron over the door, on the front
  const [x0, x1, z0] = l.core, m = (x0 + x1) / 2
  blk(out, m - 3, m + 3, z0 - 2.2, z0, l.G - 0.6, l.G - 0.45, IRON, METAL)
}

/** RESTAURANT LAURENT (Hittorff 1842): pale yellow, a two-storey core (lidar 9–11 m) with a pediment each side under a low hip roof, LAURENT in the frieze to the Avenue Gabriel (+z), the round ends glazed verandas (4 m). */
const LAURENT = { G: 4.3, E: 9.6, coreX: 11, wall: hex('#e7d6a3'), trim: hex('#f4efe0') }
export function pavillonLaurent(out: MeshBuilder, fit: Fit): void {
  const l = LAURENT, hz = fit.hz
  const s: Spec = {
    wall: l.wall, trim: l.trim, G: l.G, bay: 2.6, win: 1.4, winH: 2.7,
    glassEdge: (m) => Math.abs(m.x) > l.coreX + 1,
    core: [-l.coreX, l.coreX, -hz + 1.8, hz - 1.8], E: l.E, cbay: 2.7, cwin: 1.2, cwinH: 2.4, pilasters: true, roof: 'hip', roofH: 2.4, terraceRail: true,
  }
  pavilion(out, fit, s)
  for (const f of [-1, 1] as const) pediment(out, f * (hz - 1.8), f, -4.2, 4.2, l.E, 1.9, l.trim, shade(l.wall, 0.97))
  lettersOn(out, '+z', hz - 1.8 + 0.14, 0, l.G + 0.0, 'LAURENT', { h: 0.42, c: GOLD_LETTER, th: 0.07, d: 0.03 })
}

/** PAVILLON ÉLYSÉE (LENÔTRE) (1898, for the 1900 Exposition): cream Belle Époque stone, arched first-floor windows, the core to 11 m (lidar), a glass veranda round the round west end and along the front (4 m), urns on the parapet, a little domed turret at the front's east corner. */
const LENOTRE = { G: 4.4, E: 11, coreX: [-8, 10.5], turret: { x: 10.4, z: -7.6, r: 1.9, h: 13.4, dome: 2.4 }, wall: hex('#ddd2b8'), trim: hex('#ece5d2') }
export function pavillonLenotre(out: MeshBuilder, fit: Fit): void {
  const l = LENOTRE, hz = fit.hz
  const s: Spec = {
    wall: l.wall, trim: l.trim, G: l.G, bay: 3.0, win: 1.6, winH: 2.6, arched: true,
    glassEdge: (m, n) => m.x < l.coreX[0] - 0.5 || n.z < -0.8,
    core: [l.coreX[0], l.coreX[1], -hz + 2.2, hz - 1.2], E: l.E, cbay: 2.9, cwin: 1.6, cwinH: 2.8, carched: true, pilasters: true, roof: 'flat', balustrade: true, terraceRail: false,
  }
  pavilion(out, fit, s)
  const [x0, x1, z0, z1] = s.core
  for (const [x, z] of [[x0, z0], [x1, z0], [x0, z1], [x1, z1], [(x0 + x1) / 2, z0], [(x0 + x1) / 2, z1]]) urn(out, x, z, l.E + 1.05, l.trim)
  // the green awnings over the veranda's front
  blk(out, x0 - 4, x1 - 2, -hz - 0.9, -hz + 0.2, l.G - 1.0, l.G - 0.85, hex('#2f5a3c'), 0)
  // the turret
  const t = l.turret
  prism(out, t.x, t.z, 0, t.h, t.r, 12, l.wall, STUCCO)
  prism(out, t.x, t.z, t.h - 0.6, t.h, t.r + 0.25, 12, l.trim, STUCCO)
  dome(out, t.x, t.z, t.h, t.r, t.dome, ZINC, 12)
  prism(out, t.x, t.z, t.h + t.dome - 0.1, t.h + t.dome + 1.1, 0.35, 8, ZINC, METAL, 0.05)
  for (let k = 0; k < 4; k++) {
    const a = (k / 4) * Math.PI * 2 + Math.PI / 4
    blk(out, t.x + Math.sin(a) * (t.r + 0.02) - 0.35, t.x + Math.sin(a) * (t.r + 0.02) + 0.35, t.z + Math.cos(a) * (t.r + 0.02) - 0.35, t.z + Math.cos(a) * (t.r + 0.02) + 0.35, l.G + 1, l.E - 1.5, GLASS, GLASSY)
  }
}
