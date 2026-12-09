/**
 * Two hôtels particuliers the generic pipeline made plain boxes (docs/paris-audit/README.md). Plan frames: metres east / north
 * of each entry's lat/lon (the OSM ring's centroid), x = Δlon·73343, z = Δlat·111200. Heights from the IGN lidar MNS
 * (tools/ign-mns.ts), colour and detail from Commons photographs (docs/landmarks/MODEL-HOTELS-2.md).
 *
 *   hotelPaiva     relation/1086118   L'Hôtel de la Païva, 25 avenue des Champs-Élysées (Manguin, 1856-66)
 *   hotelLambert   relation/554060    L'Hôtel Lambert, 2 rue Saint-Louis-en-l'Île (Le Vau, 1640s)
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Rgb } from '../../../models.ts'
import { prism } from '../../../models.ts'
import { buildRoof, safeInset } from '../../../roofs.ts'
import { block, hex } from '../../kit.ts'
import {
  arch, archWin, ccw, chimney, faceOf, gable, ledge, lifted, mass, obox, rect, ringMass, sqWin, storeyRows, toPts, windowFace,
  GLASS, IRON, SLATE, STONE, STONE_D, STONE_L, type Face, type P,
} from './hotel-kit.ts'

type Half = (p: P) => number
/** Sutherland-Hodgman: the part of `poly` where keep(p) <= 0. */
function clip(poly: P[], keep: Half): P[] {
  const out: P[] = []
  for (let i = 0; i < poly.length; i++) {
    const a = poly[i], b = poly[(i + 1) % poly.length], fa = keep(a), fb = keep(b)
    if (fa <= 0) out.push(a)
    if ((fa < 0 && fb > 0) || (fa > 0 && fb < 0)) {
      const k = fa / (fa - fb)
      out.push([a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k])
    }
  }
  return out
}
/** The face of `poly` whose outward normal is nearest `n`, among those at least `minLen` long. */
function faceToward(poly: P[], n: P, minLen = 3): Face {
  let best = faceOf(poly, 0), bd = -2
  for (let i = 0; i < poly.length; i++) {
    const f = faceOf(poly, i)
    const d = f.n[0] * n[0] + f.n[1] * n[1]
    if (f.len >= minLen && d > bd) { bd = d; best = f }
  }
  return best
}
const flat = (q: MeshBuilder, poly: P[], y: number, col: Rgb): void => { buildRoof(q, toPts(ccw(poly)), { shape: 'flat', y, height: 0, colour: col }) }
/** A balustrade along s0..s1 of a face: rail, dies, balusters, coping. */
function balustrade(q: MeshBuilder, f: Face, s0: number, s1: number, y: number, d: number, h = 1.0): void {
  ledge(q, f, s0, s1, y, y + 0.15, d + 0.25, STONE_L)
  rect(q, f, s0, s1, y + 0.15, y + h - 0.15, d, STONE_D)
  for (let s = s0 + 0.3; s < s1; s += 0.6) rect(q, f, s - 0.09, s + 0.09, y + 0.15, y + h - 0.15, d + 0.06, STONE_L)
  ledge(q, f, s0, s1, y + h - 0.15, y + h, d + 0.3, STONE_L)
}
/** An iron railing along a face line at d: plinth, bars, top rail. */
function railing(q: MeshBuilder, f: Face, s0: number, s1: number, y: number, d: number, h: number, plinth = 0.5): void {
  obox(q, f, s0, s1, y, y + plinth, d - 0.2, d + 0.2, STONE_D)
  for (let s = s0 + 0.12; s < s1; s += 0.24) {
    rect(q, f, s - 0.025, s + 0.025, y + plinth, y + h, d + 0.03, IRON)
    rect(q, f, s + 0.025, s - 0.025, y + plinth, y + h, d - 0.03, IRON)
  }
  for (const yy of [y + plinth + 0.15, y + h - 0.12]) obox(q, f, s0, s1, yy, yy + 0.06, d - 0.04, d + 0.04, IRON)
}

// ============================================================ L'Hôtel de la Païva
// Read off Commons "Paris - Hôtel de la Païva - 20 June 2015" (the five-bay front: a three-bay avant-corps with a balustraded
// balcony over the arched ground storey, paired round-headed windows in the end bays, pilasters, a balustrade, a slate mansard
// with a pedimented dormer and two oeil-de-boeuf dormers, tall end chimneys) and "25 avenue des Champs-Elysées Paris" (the
// green carriage gate between stone piers, the railing on the avenue). The avenue is on the ring's NNE edge (OSM axis ~36 m
// off). Lidar (centroid 48.869135 N 2.307515 E), measured back from the ring's SSW corner along the avenue's normal: a 3 m
// forecourt for the last 9 m (48-57 m), the house at 19-21 m from 20 to 48 m, the dependencies round a court at 9-12 m in
// front of that. relation/1099685 (also named Hôtel de la Païva) is the other one, 28 place Saint-Georges (9e): left generic.
export const PAIVA_FLOOR = 0.3
export const PAIVA_EAVE = 13.6         // the house's cornice (balustrade above)
export const PAIVA_TOP = 19.6          // its mansard deck (lidar 19-21)
export const PAIVA_GROUND = 5.6        // the ground storey's height
export const PAIVA_HOUSE_FROM = 20.2   // the house: from the court's far wall...
export const PAIVA_HOUSE_TO = 48.4     // ...to its front on the forecourt
export const PAIVA_DEP_EAVE = 9.4      // the dependencies round the court (lidar 9-12)
export const PAIVA_DEP_TOP = 11.2
export const PAIVA_DEP_DEPTH = 12.1    // their back range's depth (to the court)
export const PAIVA_END_FRAC = 0.21     // each end bay's share of the front
export const PAIVA_AVANT_OUT = 0.55
export const PAIVA_RAIL_H = 2.4
export const PAIVA_DECK: Rgb = hex('#5d636c')
export const PAIVA_OUTER: P[] = [[-18.8, -18.8], [-0.2, -28.1], [8.6, -9.6], [19.6, 13.2], [16.3, 14.9], [21.3, 25.8], [16.2, 28.2], [5.9, 33.2], [-8.8, 2.4], [-11.2, -2.7], [-18.1, -17.3]]
export const PAIVA_COURT: P[] = [[-9.1, -10.3], [1.3, -15.3], [4.7, -7.8], [-5.6, -2.8]]
const PAIVA_B: P = [-0.2, -28.1]           // the ring's SSW corner, the frame's start
const PAIVA_AX: P = [0.447, 0.894]         // toward the avenue
const PAIVA_T: P = [0.894, -0.447]         // across

function paivaFront(q: MeshBuilder, f: Face): void {
  const L = f.len, E = L * PAIVA_END_FRAC, G = PAIVA_GROUND, e = PAIVA_EAVE
  const a0 = E, a1 = L - E, ab = (a1 - a0) / 3, d = PAIVA_AVANT_OUT
  const sp = G * 0.6, tp = G * 0.86
  // the avant-corps, the rusticated ground storey
  obox(q, f, a0, a1, 0, e, 0, d, STONE_L)
  for (let y = 0.6; y < G; y += 0.6) rect(q, f, 0, L, y - 0.03, y + 0.03, 0.05, STONE_D)
  for (let y = 0.6; y < G; y += 0.6) rect(q, f, a0, a1, y - 0.03, y + 0.03, d + 0.05, STONE_D)
  ledge(q, f, 0, L, G, G + 0.4, 0.3, STONE_L)
  ledge(q, f, a0, a1, G, G + 0.4, d + 0.3, STONE_L)
  // ground storey: three arches in the avant-corps, one in each end bay
  for (let i = 0; i < 3; i++) {
    const s = a0 + (i + 0.5) * ab
    arch(q, f, s, ab * 0.72, 0.2, sp, tp, d + 0.04, STONE_D)
    arch(q, f, s, ab * 0.58, 0.3, sp, tp - 0.25, d + 0.08, GLASS)
    rect(q, f, s - 0.28, s + 0.28, tp - 0.3, tp + 0.3, d + 0.1, STONE_L)    // keystone
  }
  for (const s of [E / 2, L - E / 2]) {
    arch(q, f, s, E * 0.6, 0.2, sp, tp - 0.2, 0.04, STONE_D)
    arch(q, f, s, E * 0.47, 0.3, sp, tp - 0.45, 0.08, GLASS)
  }
  // the balcony over the avant-corps
  obox(q, f, a0 - 0.2, a1 + 0.2, G + 0.2, G + 0.45, d, d + 1.0, STONE_L)
  balustrade(q, f, a0 - 0.2, a1 + 0.2, G + 0.45, d + 0.9, 1.0)
  // piano nobile: three tall windows, the outer two under pediments, the middle one under an arch; paired round-headed windows in the end bays
  const y0 = G + 0.8, y1 = e - 2.0
  for (let i = 0; i < 3; i++) {
    const s = a0 + (i + 0.5) * ab
    sqWin(q, f, s, y0, y1, Math.min(1.9, ab * 0.5), d)
    if (i !== 1) gable(q, f, s - 1.3, s + 1.3, y1 + 0.4, 0.7, d + 0.2, STONE_L)
    else arch(q, f, s, 2.4, y1 + 0.35, y1 + 0.35, y1 + 1.0, d + 0.15, STONE_L)
  }
  for (const c of [E / 2, L - E / 2]) for (const k of [-0.27, 0.27]) archWin(q, f, c + k * E, y0, y1 - 0.6, y1 + 0.2, E * 0.22, 0)
  // pilasters at the bay divisions, the frieze, the cornice, the balustrade
  for (const s of [0.3, E - 0.3, L - E + 0.3, L - 0.3]) obox(q, f, s - 0.3, s + 0.3, G + 0.4, e - 0.6, 0, 0.18, STONE_L)
  for (const s of [a0 + 0.35, a0 + ab, a1 - ab, a1 - 0.35]) obox(q, f, s - 0.28, s + 0.28, G + 0.4, e - 0.6, d, d + 0.18, STONE_L)
  rect(q, f, 0, L, e - 1.2, e - 0.6, 0.06, STONE_D)
  ledge(q, f, 0, L, e - 0.6, e, 0.55, STONE_L)
  ledge(q, f, a0, a1, e - 0.6, e, d + 0.55, STONE_L)
  balustrade(q, f, 0, a0, e, 0.3)
  balustrade(q, f, a1, L, e, 0.3)
  balustrade(q, f, a0, a1, e, d + 0.3)
  // dormers on the mansard: a pedimented one in the middle, two oeil-de-boeuf ones over the avant-corps' outer bays
  const dd0 = -2.0, dd1 = -0.45
  obox(q, f, L / 2 - 1.3, L / 2 + 1.3, e + 0.6, e + 3.8, dd0, dd1, STONE_L)
  sqWin(q, f, L / 2, e + 1.1, e + 3.2, 1.2, dd1)
  gable(q, f, L / 2 - 1.55, L / 2 + 1.55, e + 3.9, 1.1, dd1 + 0.1, STONE_L)
  for (const s of [a0 + ab / 2, a1 - ab / 2]) {
    obox(q, f, s - 1.0, s + 1.0, e + 0.8, e + 2.9, dd0, dd1, STONE_L)
    const c = e + 1.85
    rect(q, f, s - 0.5, s + 0.5, c - 0.5, c + 0.5, dd1 + 0.05, GLASS)
    arch(q, f, s, 2.0, e + 2.9, e + 2.9, e + 3.7, dd1 + 0.02, STONE_L)
  }
}

export function hotelPaiva(out: MeshBuilder): void {
  const back = (p: P): number => (p[0] - PAIVA_B[0]) * PAIVA_AX[0] + (p[1] - PAIVA_B[1]) * PAIVA_AX[1]
  const along = (p: P): number => (p[0] - PAIVA_B[0]) * PAIVA_T[0] + (p[1] - PAIVA_B[1]) * PAIVA_T[1]
  const cu = PAIVA_COURT.map(along), cuMin = Math.min(...cu), cuMax = Math.max(...cu)
  const out0 = PAIVA_OUTER
  lifted(out, PAIVA_FLOOR, () => {
    // the house
    const house = clip(clip(out0, (p) => PAIVA_HOUSE_FROM - back(p)), (p) => back(p) - PAIVA_HOUSE_TO)
    mass(out, house, PAIVA_EAVE, PAIVA_TOP, { steep: 2.0, deck: 1.8 })
    const deck = safeInset(toPts(house), 3.8)    // the deck read near-white from above: lay a darker zinc over it
    if (deck) buildRoof(out, deck, { shape: 'flat', y: PAIVA_TOP + 0.03, height: 0, colour: PAIVA_DECK })
    const ff = faceToward(house, PAIVA_AX, 10)
    paivaFront(out, ff)
    for (let i = 0; i < house.length; i++) {
      const f = faceOf(house, i)
      if (f.n[0] * PAIVA_AX[0] + f.n[1] * PAIVA_AX[1] > 0.9) continue
      windowFace(out, f, PAIVA_EAVE, 3.6, [[0.8, PAIVA_GROUND - 0.7, 1.4], [PAIVA_GROUND + 0.8, PAIVA_EAVE - 2.0, 1.5], [PAIVA_EAVE - 1.6, PAIVA_EAVE - 0.9, 0.9]], { arched: 1 })
    }
    for (const k of [0.05, 0.95]) {
      const s = ff.len * k
      chimney(out, ff.o[0] + ff.t[0] * s - ff.n[0] * 2.6, ff.o[1] + ff.t[1] * s - ff.n[1] * 2.6, PAIVA_TOP, 2.8)
    }
    // the forecourt: paving, the railing on the avenue, stone piers either side of the gate and at the ends
    const fc = clip(out0, (p) => PAIVA_HOUSE_TO - back(p))
    if (fc.length >= 3) {
      flat(out, fc, 0.04, hex('#bfb6a3'))
      const rf = faceToward(fc, PAIVA_AX, 8)
      railing(out, rf, 0, rf.len, 0, -0.3, PAIVA_RAIL_H)
      for (const s of [0.4, rf.len / 2 - 1.8, rf.len / 2 + 1.8, rf.len - 0.4]) {
        obox(out, rf, s - 0.45, s + 0.45, 0, PAIVA_RAIL_H + 0.6, -0.75, 0.15, STONE_L)
        obox(out, rf, s - 0.55, s + 0.55, PAIVA_RAIL_H + 0.6, PAIVA_RAIL_H + 0.85, -0.85, 0.25, STONE_D)
      }
    }
    // the dependencies round the court: a back range with a low mansard, plain flat-roofed wings either side of the court
    const dep = clip(out0, (p) => back(p) - PAIVA_DEP_DEPTH)
    mass(out, dep, PAIVA_DEP_EAVE, PAIVA_DEP_TOP, { steep: 1.2, deck: 1.0 })
    for (let i = 0; i < dep.length; i++) windowFace(out, faceOf(dep, i), PAIVA_DEP_EAVE, 3.4, [[0.7, 3.6, 1.2], [4.8, 7.6, 1.2]])
    const slab = clip(clip(out0, (p) => PAIVA_DEP_DEPTH - back(p)), (p) => back(p) - PAIVA_HOUSE_FROM)
    for (const w of [clip(slab, (p) => along(p) - cuMin), clip(slab, (p) => cuMax - along(p))]) {
      if (w.length < 3) continue
      mass(out, w, PAIVA_DEP_EAVE, PAIVA_DEP_EAVE, { wallsOnly: true })
      flat(out, w, PAIVA_DEP_EAVE, SLATE)
    }
  })
}

// ============================================================ L'Hôtel Lambert
// Read off Commons "Hôtel Lambert-2018" (the Galerie d'Hercule wing over its terrace garden: a high stone terrace wall with an
// iron railing on top, the gallery's tall windows, a balustrade with statues, the bowed end with a balcony) and "Quai Anjou -
// Paris IV 2026-06-28 - 1" (the terrace wall along the quai d'Anjou, ivy, the bow). Lidar (centroid 48.85096 N 2.359629 E):
// the house round the court 17-22 m to its ridges, the gallery 18-21 m, its bow 13-15 m, the garden terrace 3 m above the
// street with trees on its edges. OSM relation/554060 (outline and court) simplified to 0.8 m.
export const LAMBERT_EAVE = 14.2       // the house round the court (4 levels)
export const LAMBERT_ROOF = 5.6        // its hipped slate roof's rise
export const GAL_EAVE = 14.0           // the gallery wing's cornice (balustrade above)
export const GAL_TOP = 20.4            // its mansard deck
export const GAL_T0 = 8.4              // the gallery along its axis: from the house's garden front...
export const GAL_T1 = 24.6             // ...to the bow's centre
export const GAL_N0 = 4.13             // its garden front, across the axis
export const GAL_N1 = 13.85            // its north front
export const BOW_SEGS = 10
export const TERRACE_H = 3.0
export const LAMBERT_BAY = 3.6
export const STATUE_H = 1.7
export const LAMBERT_OUTER: P[] = [[-29, -5.5], [-18.4, -11.4], [-17.9, -10.6], [-16.2, -11.5], [-1.5, -20.4], [9.3, -0.5], [23.5, -8.5], [26.1, -8.9], [28.6, -7.2], [27.8, -3.8], [29.5, 1.4], [25, 1.8], [17.7, 5.8], [16.8, 4.1], [12.7, 6.3], [13.3, 8.4], [-9.9, 21.4], [-7.2, 26.3], [-9.9, 28.4], [-15.4, 17.4], [-22.3, 6.7], [-23.4, 7.3], [-24, 6.3], [-22.9, 5.6]]
export const LAMBERT_COURT: P[] = [[-19.7, -2.2], [-13.1, 9.8], [-10.9, 11.3], [-7.7, 10.8], [0.2, 5.2], [0.3, 2.4], [-6.5, -9.6]]
/** the terrace garden between the gallery, the house's garden front, the rue Saint-Louis-en-l'Île and the quai d'Anjou */
export const LAMBERT_GARDEN: P[] = [[-1.5, -20.4], [25.0, -34.0], [29.5, -28.0], [29.0, -10.0], [23.5, -8.5], [9.3, -0.5]]
const GT: P = [0.871, -0.491]          // the gallery's axis (west to east)
const GN: P = [0.491, 0.871]           // across it (garden to north)
const tn = (t: number, n: number): P => [t * GT[0] + n * GN[0], t * GT[1] + n * GN[1]]
/** the garden's edges with a retaining wall: the street, the tip, the quai (the rest stand against the buildings) */
const GARDEN_WALLS = [0, 1, 2]
const PORTAL_AT = 12.6                 // the carriage gate along the street line from (-29, -5.5)

function statue(q: MeshBuilder, x: number, z: number, y: number): void {
  block(q, x - 0.35, x + 0.35, z - 0.35, z + 0.35, y, y + 0.6, STONE_L)
  prism(q, x, z, y + 0.6, y + 0.6 + STATUE_H, 0.24, 6, STONE, undefined, 0.16)
  prism(q, x, z, y + 0.6 + STATUE_H, y + 0.85 + STATUE_H, 0.15, 6, STONE)
}

export function hotelLambert(out: MeshBuilder): void {
  // the house round the court: the outline up to the garden front (t <= GAL_T0)
  const house = clip(LAMBERT_OUTER, (p) => p[0] * GT[0] + p[1] * GT[1] - GAL_T0 - 0.1)
  ringMass(out, house, [ccw(LAMBERT_COURT)], LAMBERT_EAVE, LAMBERT_ROOF)    // (the kit takes its courts counter-clockwise)
  const rows = storeyRows(LAMBERT_EAVE)
  for (let i = 0; i < house.length; i++) windowFace(out, faceOf(house, i), LAMBERT_EAVE, LAMBERT_BAY, rows, { arched: 0 })
  // the court's windows on the clockwise ring, whose faces look into the court
  for (let i = 0; i < LAMBERT_COURT.length; i++) windowFace(out, faceOf(LAMBERT_COURT, i), LAMBERT_EAVE, LAMBERT_BAY, rows, { arched: 1 })
  // the carriage gate on the rue Saint-Louis-en-l'Île
  const st = faceOf([[-29, -5.5], [-1.5, -20.4]], 0), sc = PORTAL_AT
  obox(out, st, sc - 3.2, sc + 3.2, 0, 7.4, -1.0, 0.35, STONE_L)
  for (let y = 0.5; y < 7; y += 0.6) rect(out, st, sc - 3.2, sc + 3.2, y - 0.03, y + 0.03, 0.37, STONE_D)
  arch(out, st, sc, 4.0, 0, 3.6, 5.6, 0.4, STONE_D)
  arch(out, st, sc, 3.5, 0, 3.6, 5.4, 0.45, hex('#2c3a33'))
  ledge(out, st, sc - 3.4, sc + 3.4, 7.4, 7.9, 0.6, STONE_L)
  gable(out, st, sc - 3.4, sc + 3.4, 7.9, 1.4, 0.6, STONE_L)
  // the terrace garden: retaining walls on the street and quai sides, a railing on top, lawn and gravel
  const g = LAMBERT_GARDEN
  for (const i of GARDEN_WALLS) {
    const f = faceOf(g, i)
    rect(out, f, 0, f.len, 0, TERRACE_H, 0, hex('#c9bfa6'))
    ledge(out, f, 0, f.len, TERRACE_H - 0.1, TERRACE_H + 0.2, 0.15, STONE_L)
    railing(out, f, 0.3, f.len - 0.3, TERRACE_H + 0.2, -0.2, 2.0, 0.3)
  }
  flat(out, g, TERRACE_H, hex('#6e8a4e'))
  // the gallery wing: walls, a mansard, tall windows, a balustrade with statues; then its bow
  const gal: P[] = [tn(GAL_T0, GAL_N0), tn(GAL_T1, GAL_N0), tn(GAL_T1, GAL_N1), tn(GAL_T0, GAL_N1)]
  mass(out, gal, GAL_EAVE, GAL_TOP, { steep: 2.6, deck: 2.0 })
  const grows: [number, number, number][] = [[TERRACE_H + 0.6, TERRACE_H + 3.6, 1.4], [TERRACE_H + 4.6, GAL_EAVE - 2.6, 1.6], [GAL_EAVE - 1.9, GAL_EAVE - 0.9, 1.0]]
  const gf = faceOf(gal, 0), nf = faceOf(gal, 2)
  windowFace(out, gf, GAL_EAVE, LAMBERT_BAY, grows, { arched: 1 })
  // (the north face is a party wall: the lidar has the quai d'Anjou houses hard against it, 19-23 m)
  void nf
  for (const f of [gf]) {
    for (let s = 0.3; s < f.len; s += LAMBERT_BAY) obox(out, f, s - 0.25, s + 0.25, TERRACE_H, GAL_EAVE - 0.5, 0, 0.16, STONE_L)
    balustrade(out, f, 0, f.len, GAL_EAVE, 0.3)
    for (let s = LAMBERT_BAY; s < f.len - 1; s += LAMBERT_BAY * 2) {
      const x = f.o[0] + f.t[0] * s + f.n[0] * 0.3, z = f.o[1] + f.t[1] * s + f.n[1] * 0.3
      statue(out, x, z, GAL_EAVE + 1.0)
    }
  }
  for (const k of [0.3, 0.7]) { const p = tn(GAL_T0 + (GAL_T1 - GAL_T0) * k, (GAL_N0 + GAL_N1) / 2); chimney(out, p[0], p[1], GAL_TOP, 2.4) }
  // the bow: a half-round end, walls to the cornice, a flat lead roof behind a balustrade with statues, a balcony
  const R = (GAL_N1 - GAL_N0) / 2, nc = (GAL_N0 + GAL_N1) / 2
  const bow: P[] = []
  for (let i = 0; i <= BOW_SEGS; i++) {
    const a = -Math.PI / 2 + Math.PI * i / BOW_SEGS
    bow.push(tn(GAL_T1 + Math.cos(a) * R, nc + Math.sin(a) * R))
  }
  const bowRing = ccw(bow)
  for (let i = 0; i < bowRing.length; i++) {
    const f = faceOf(bowRing, i)
    if (f.len > 2 * R - 0.1) continue    // the chord against the gallery
    rect(out, f, 0, f.len, 0, GAL_EAVE, 0, STONE)
    rect(out, f, 0, f.len, 0, TERRACE_H, 0.05, STONE_D)
    const s = f.len / 2
    archWin(out, f, s, TERRACE_H + 0.6, TERRACE_H + 2.8, TERRACE_H + 3.5, 1.1, 0.02)
    sqWin(out, f, s, TERRACE_H + 4.6, GAL_EAVE - 2.6, 1.2, 0.02)
    sqWin(out, f, s, GAL_EAVE - 1.9, GAL_EAVE - 0.9, 0.8, 0.02)
    obox(out, f, s - 0.85, s + 0.85, TERRACE_H + 4.2, TERRACE_H + 4.45, 0, 0.9, STONE_L)       // the balcony
    obox(out, f, s - 0.85, s + 0.85, TERRACE_H + 4.45, TERRACE_H + 5.4, 0.85, 0.9, IRON)
    obox(out, f, -0.2, 0.2, TERRACE_H, GAL_EAVE - 0.5, 0, 0.16, STONE_L)
    ledge(out, f, 0, f.len, GAL_EAVE - 0.5, GAL_EAVE, 0.45, STONE_L)
    balustrade(out, f, 0, f.len, GAL_EAVE, 0.3)
    if (i % 2 === 0) statue(out, f.o[0] + f.n[0] * 0.3, f.o[1] + f.n[1] * 0.3, GAL_EAVE + 1.0)
  }
  flat(out, bowRing, GAL_EAVE, hex('#7b8088'))
}
