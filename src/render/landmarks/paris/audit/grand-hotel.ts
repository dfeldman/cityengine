/**
 * LE GRAND HÔTEL (InterContinental Paris Le Grand, 9e; Alfred Armand with Hittorff, Rohault de Fleury and Pellechet, 1862) with the
 * CAFÉ DE LA PAIX on its Place de l'Opéra corner: the triangular Second Empire block between the boulevard des Capucines (south), the
 * rue Scribe (west) and the rue Auber (north-east), its short east front facing the Palais Garnier. OSM relation/1085372 (the outer
 * ring and four courts), in metres east / north of 48.8708 N 2.33071 E. IGN lidar MNS (tools/ign-mns.ts, radius 75 at that point):
 * the stone fronts' cornice at 23-24 m, the zinc mansard's deck at 27-28 m all round, the courts open (5-10 m), no corner pavilion
 * rising above the rest. From Commons "Grand Hôtel & Café de la Paix 1" and "Paris 75009 Place de l'Opéra no 005 Café de la Paix":
 * a double-height glazed ground floor and entresol, a balcony at the first floor ("CAFÉ DE LA PAIX" in gold), three storeys between
 * pilasters, a cornice and balcony ("LE GRAND HÔTEL"), an attic storey, a mansard with dormers; the café's green awnings on the
 * Place and along the boulevard. Guessed: bay width, the dormer shape, the courts' walls (plain), the café's reach along the boulevard.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Rgb } from '../../../models.ts'
import { buildRoofAroundCourts } from '../../../roofs.ts'
import { hex } from '../../kit.ts'
import { archWin, at, ccw, chimney, faceOf, ledge, obox, rect, sqWin, STONE_D, STONE_L, GLASS, IRON, toPts, type Face, type P } from './hotel-kit.ts'

// ---- tunable
export const GH = {
  SINK: 2.0,          // walls start this far below the point's ground (the boulevard falls a little)
  EAVE: 23.5,         // top of the stone walls (lidar 23-24)
  ROOF_H: 4.0,        // the mansard's rise (deck 27.5; lidar 27-28)
  BAY: 4.1,           // bay width along the street fronts
  GF_TOP: 5.0,        // the ground floor's glazing
  ENT: [5.6, 8.0],    // entresol windows (arched heads)
  BALC1: 8.9,         // first balcony (the café's name)
  ROWS: [[9.6, 12.4], [13.3, 15.9], [16.8, 19.0]] as [number, number][], // the three storeys between pilasters
  CORN: 20.0,         // main cornice and second balcony (the hotel's name)
  ATTIC: [20.7, 22.6] as [number, number],
  WIN_W: 1.45, ATTIC_W: 1.2,
  PIL_W: 0.55,        // pilaster between bays
  PIER_W: 0.9,        // ground-floor pier between glazed bays
  DORMER: [0.3, 2.4, 0.75] as [number, number, number], // y above eave, top, half-width
  CHIMNEY_EVERY: 13, CHIMNEY_IN: 6.0,
  MIN_FACE: 3.0,      // fronts shorter than this get no bays
  // the café: faces east of CAFE_X0 that do not face north (the Place front and the boulevard's east end)
  CAFE_X0: 38,
  AWN_Y: [3.3, 4.4] as [number, number], AWN_OUT: 3.0, AWN_GAP: 0.25,
  SCREEN_H: 1.3,
  STONE_C: hex('#d6ccb2') as Rgb,
  ZINC: hex('#3f4853') as Rgb, ZINC_D: hex('#353c46') as Rgb,
  DOME_Y0: 9.0, DOME_TOP: 15.0, DOME_RINGS: 4, DOME_GLASS: hex('#6f8792') as Rgb, // the court's glass dome (way/607300506; lidar 8-20 m)
  AWNING: hex('#2e5b3a') as Rgb, GOLD: hex('#c7a24a') as Rgb, SCREEN: hex('#7d8d90') as Rgb,
}

// ---- the plan (OSM relation/1085372)
export const GH_OUTER: P[] = [[-39.6, -23.4], [-38.7, -23.7], [-39, -26], [-39.1, -27.5], [-38.6, -29.9], [-37.7, -31.6], [-36.5, -32.9], [-35, -34.1], [-32.9, -34.8], [-30.5, -35.2], [-28.1, -35], [-27.8, -36], [26.7, -21.8], [81.2, -7.6], [83, -7.1], [80.6, 1.5], [76.5, 15.9], [74.2, 23.9], [73.6, 23.7], [39.6, 52.8], [6, 81.6], [-0.9, 79.6], [-7.2, 77.8], [-10.7, 66.7], [-17, 47.1], [-34.4, -6.9]]
export const GH_COURTS: P[][] = [
  [[-22.9, -16.7], [-16.5, 3.5], [-9.2, 5.2], [-3.7, -15.4], [-20, -19.1]],
  [[-8, 27.3], [2, 58.7], [8.5, 60.3], [32.1, 40.4], [33.9, 39.3], [37, 40.5], [38.4, 39.3], [38.8, 35.4], [36.5, 33.4], [26.4, 30.9], [0.2, 24.2], [-7.2, 22.3]],
  [[4.2, 14], [27.5, 20.5], [33.3, -2.5], [9.8, -8.8]],
  [[44.1, 21.8], [47.9, 25.9], [56.8, 18.2], [55.6, 16.6], [56, 14.4], [59.3, 15.3], [61.7, 6.7], [60.1, 3.8], [49.8, 1.8]],
]

const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
/** the glass dome over the court behind the Place front (OSM way/607300506, a D in plan) */
export const GH_DOME: P[] = [[-2.5, 34.4], [0.2, 24.2], [26.4, 30.9], [24.7, 38.7], [23.6, 40.9], [21.7, 44.1], [17.6, 46.5], [14.1, 47.5], [11.2, 47.5], [7.4, 46.6], [2.1, 44], [-1, 39.4]]

type V3 = [number, number, number]
function face4(q: MeshBuilder, a: V3, b: V3, c: V3, d: V3, col: Rgb): void {
  const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], v = [d[0] - a[0], d[1] - a[1], d[2] - a[2]]
  let n: V3 = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
  const l = Math.hypot(...n) || 1
  n = [n[0] / l, n[1] / l, n[2] / l]
  if (n[1] < 0) n = [-n[0], -n[1], -n[2]]
  q.quad([a, b, c, d], n, UV, col, 0)
}
function dome(q: MeshBuilder): void {
  const K = GH, ring = ccw(GH_DOME), N = K.DOME_RINGS
  const cx = ring.reduce((s, p) => s + p[0], 0) / ring.length, cz = ring.reduce((s, p) => s + p[1], 0) / ring.length
  const lvl = (k: number): V3[] => {
    const a = (k / N) * Math.PI / 2, sc = Math.cos(a), y = K.DOME_Y0 + (K.DOME_TOP - K.DOME_Y0) * Math.sin(a)
    return ring.map(([x, z]) => [cx + (x - cx) * sc, y, cz + (z - cz) * sc] as V3)
  }
  for (let i = 0; i < ring.length; i++) { const f = faceOf(ring, i); rect(q, f, 0, f.len, 0, K.DOME_Y0, 0, K.STONE_C) }
  for (let k = 0; k < N; k++) {
    const lo = lvl(k), hi = lvl(k + 1)
    for (let i = 0; i < ring.length; i++) { const j = (i + 1) % ring.length; face4(q, lo[i], lo[j], hi[j], hi[i], K.DOME_GLASS) }
  }
}

/** a green awning on a bay: a slope out from the wall and a valance */
function awning(q: MeshBuilder, f: Face, s0: number, s1: number): void {
  const K = GH, [y0, y1] = K.AWN_Y
  const a = at(f, s0, y1, 0), b = at(f, s1, y1, 0), c = at(f, s1, y0, K.AWN_OUT), d = at(f, s0, y0, K.AWN_OUT)
  const run = K.AWN_OUT, rise = y1 - y0, l = Math.hypot(run, rise)
  q.quad([a, b, c, d], [f.n[0] * rise / l, run / l, f.n[1] * rise / l], UV, K.AWNING, 0)
  rect(q, f, s0, s1, y0 - 0.4, y0, K.AWN_OUT, K.AWNING)
}

/** one street front: the ground-floor arcade, entresol, balconies, three storeys between pilasters, attic, dormers */
function front(q: MeshBuilder, f: Face, cafe: boolean, named: boolean): void {
  const K = GH
  // the cornices and balconies run the whole face, short or not
  ledge(q, f, 0, f.len, K.BALC1 - 0.25, K.BALC1, 0.7, STONE_L)
  rect(q, f, 0, f.len, K.BALC1, K.BALC1 + 0.95, 0.62, IRON)
  ledge(q, f, 0, f.len, K.CORN - 0.6, K.CORN, 0.75, STONE_L)
  rect(q, f, 0, f.len, K.CORN - 1.0, K.CORN - 0.6, 0.06, STONE_D)
  rect(q, f, 0, f.len, K.CORN, K.CORN + 0.95, 0.68, IRON)
  ledge(q, f, 0, f.len, K.EAVE - 0.35, K.EAVE, 0.45, STONE_L)
  rect(q, f, 0, f.len, -K.SINK, 0.5, 0.05, STONE_D)
  if (f.len < K.MIN_FACE) return
  if (cafe) rect(q, f, f.len * 0.2, f.len * 0.8, K.BALC1 + 0.25, K.BALC1 + 0.75, 0.66, K.GOLD)
  if (named) rect(q, f, f.len * 0.3, f.len * 0.7, K.CORN + 0.25, K.CORN + 0.75, 0.72, K.GOLD)
  const nb = Math.max(1, Math.round(f.len / K.BAY)), b = f.len / nb
  for (let i = 0; i < nb; i++) {
    const s = (i + 0.5) * b, s0 = i * b, s1 = (i + 1) * b
    // ground floor: dark glazing between piers
    rect(q, f, s0 + K.PIER_W / 2, s1 - K.PIER_W / 2, 0, K.GF_TOP, 0.03, GLASS)
    rect(q, f, s0 + K.PIER_W / 2, s1 - K.PIER_W / 2, K.GF_TOP - 0.9, K.GF_TOP - 0.8, 0.06, IRON)
    archWin(q, f, s, K.ENT[0], K.ENT[1] - 0.7, K.ENT[1], b - K.PIER_W - 0.9, 0.04)
    // pilasters between bays, the storeys
    if (i > 0) rect(q, f, s0 - K.PIL_W / 2, s0 + K.PIL_W / 2, K.BALC1 + 0.1, K.CORN - 1.0, 0.12, STONE_L)
    for (const [y0, y1] of K.ROWS) sqWin(q, f, s, y0, y1, K.WIN_W, 0.04)
    sqWin(q, f, s, K.ATTIC[0], K.ATTIC[1], K.ATTIC_W, 0.04)
    // a dormer in the mansard
    const [dy0, dy1, dw] = K.DORMER
    obox(q, f, s - dw, s + dw, K.EAVE + dy0, K.EAVE + dy1, -2.6, -0.35, K.ZINC_D)
    rect(q, f, s - dw + 0.18, s + dw - 0.18, K.EAVE + dy0 + 0.2, K.EAVE + dy1 - 0.35, -0.3, GLASS)
    if (cafe) {
      awning(q, f, s0 + K.AWN_GAP, s1 - K.AWN_GAP)
      rect(q, f, s0 + 0.05, s1 - 0.05, 0, K.SCREEN_H, K.AWN_OUT - 0.15, K.SCREEN)
    }
  }
}

export function grandHotel(out: MeshBuilder): void {
  const K = GH
  const outer = ccw(GH_OUTER), courts = GH_COURTS.map((c) => ccw(c))
  // stone walls: the street fronts and the courts
  for (const poly of [outer, ...courts]) for (let i = 0; i < poly.length; i++) {
    const f = faceOf(poly, i)
    rect(out, f, 0, f.len, -K.SINK, K.EAVE, 0, K.STONE_C)
  }
  // the mansard round the courts
  buildRoofAroundCourts(out, toPts(outer), courts.map((c) => toPts([...c].reverse())), { shape: 'mansard', y: K.EAVE, height: K.ROOF_H, colour: K.ZINC })
  dome(out)
  // the fronts; the Place front is the longest east-facing one
  for (let i = 0; i < outer.length; i++) {
    const f = faceOf(outer, i)
    const mx = f.o[0] + f.t[0] * f.len / 2
    const cafe = mx > K.CAFE_X0 && f.n[1] < 0.45
    const named = cafe && f.n[0] > 0.8
    front(out, f, cafe, named)
    // chimneys on the deck, set in from the front
    if (f.len > K.CHIMNEY_EVERY) for (let s = K.CHIMNEY_EVERY / 2; s < f.len; s += K.CHIMNEY_EVERY) {
      const p = at(f, s, 0, -K.CHIMNEY_IN)
      chimney(out, p[0], p[2], K.EAVE + K.ROOF_H - 0.2, 1.8)
    }
  }
}
