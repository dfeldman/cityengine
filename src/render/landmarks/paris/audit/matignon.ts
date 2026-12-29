/**
 * L'HÔTEL DE MATIGNON (7e, 57 rue de Varenne; OSM relation/1076880; Courtonne 1722-25, the Prime Minister's residence): a corps de logis between
 * a cour d'honneur on the rue de Varenne and the largest private garden in Paris, with wings round the court and a street front pierced by the
 * porte-cochère. OSM draws one outline with three holes (the court and two small light-wells), which the generic pipeline made a plain box.
 * Read off Commons "Hôtel de Matignon 2017" (a three-bay avant-corps with an iron balcony over arched French windows, a pediment, urns and a
 * perron of low steps before it; two storeys of tall windows under a balustraded attic, a third of small ones above) and "20140920 - Hôtel de
 * Matignon 19" (the garden front: cream limestone, an arched central window with a balcony and a pediment, the mansard behind). The lidar here is
 * all garden trees (25-30 m), no use; heights are from the photographs against the doors (cornice ~13 m, mansard ridge ~18 m). Plan: the OSM
 * outline simplified to 0.9 m, metres east / north of 48.85446 N 2.32068 E. The main block's outline is traced off the ring's garden side.
 * Guessed: the bay widths, the perron, the gate's rustication, the wings' height.
 *
 *   hotelMatignon     relation/1076880
 */
import { MeshBuilder } from '../../../buildings.ts'
import {
  at, arch, ccw, chimney, faceOf, gable, ledge, lifted, mass, obox, rect, ringMass, sqWin, storeyRows, windowFace,
  GLASS, IRON, STONE_D, STONE_L, type Face, type P,
} from './hotel-kit.ts'

// ---- tunable
export const MATIGNON_FLOOR = 0.5
export const WING_EAVE = 10.8
export const WING_ROOF = 4.0
export const MAIN_EAVE = 13.2       // the corps de logis' cornice
export const MAIN_TOP = 18.2        // its mansard's deck
export const BAY = 3.6
export const AVANT_BAYS = 3         // the central avant-corps
export const AVANT_OUT = 1.1
export const STEPS = 5              // the perron's low steps
export const GATE_W = 3.9
export const GATE_SPRING = 3.4
export const GATE_TOP = 5.3
export const GATE_PIER = 2.2        // the rusticated piers each side
export const GATE_ENT = 7.2         // the entablature's height
// ---- the plan
export const MATIGNON_OUTER: P[] = [[-35.0, -24.6], [-29.0, -25.3], [-28.1, -21.2], [-20.5, -22.2], [-22.8, -36.5], [-7.4, -38.1], [-5.7, -40.2], [-0.9, -40.8], [1.6, -39.4], [16.3, -42.6], [18.1, -31.9], [26.0, -33.1], [31.7, 18.4], [22.9, 21.5], [19.7, 19.7], [8.9, 21.6], [6.5, 24.8], [7.1, 27.4], [-22.3, 38.7]]
export const MATIGNON_HOLES: P[][] = [[[-6.7, 1.3], [-6.3, 3.6], [-2.5, 3.9], [-0.5, 15.9], [-20.1, 19.2], [-23.2, 3.8]], [[-18.7, -14.0], [-13.5, -14.8], [-13.0, -12.1], [-15.2, -11.7], [-14.2, -4.6], [-18.8, -3.9], [-20.2, -11.7]], [[-2.7, -16.6], [-3.4, -20.6], [3.7, -21.7], [7.0, -20.3], [10.4, -20.9], [12.1, -22.9], [19.2, -24.1], [19.9, -20.1], [22.0, -20.5], [26.4, 8.3], [24.2, 8.5], [23.3, 14.5], [20.9, 17.2], [16.1, 19.8], [8.5, 19.7], [3.8, 17.2], [1.5, 12.2], [-0.4, 12.5], [-5.1, -16.1]]]
/** the corps de logis, between the court's south wall and the garden: edge 0 is the garden front, edge 3 the court front */
export const MAIN_BLOCK: P[] = [[-22.8, -36.5], [16.3, -42.6], [18.1, -31.9], [19.2, -24.1], [-3.4, -20.6], [-20.5, -22.2]]
const STREET_EDGE = 17   // outer ring's edge along the rue de Varenne

/** The central avant-corps of a front: arched French windows under a balcony, a pediment, a perron. */
function avantCorps(q: MeshBuilder, f: Face, sc: number, eave: number, perron: boolean): void {
  const w = AVANT_BAYS * BAY
  const s0 = sc - w / 2, s1 = sc + w / 2
  obox(q, f, s0, s1, 0, eave, 0, AVANT_OUT, STONE_L)
  const d = AVANT_OUT + 0.04
  const sh = eave / 3
  for (let i = 0; i < AVANT_BAYS; i++) {
    const s = s0 + (i + 0.5) * BAY
    arch(q, f, s, 1.9, 0.5, 3.3, 4.8, d + 0.05, STONE_L)
    arch(q, f, s, 1.5, 0.5, 3.3, 4.6, d + 0.1, GLASS)
    rect(q, f, s - 0.03, s + 0.03, 0.5, 3.3, d + 0.12, STONE_L)
    sqWin(q, f, s, sh + 1.0, 2 * sh - 0.1, 1.4, d)
    obox(q, f, s - 0.95, s + 0.95, sh + 0.9, sh + 1.9, d, d + 0.25, IRON)
    sqWin(q, f, s, 2 * sh + 1.0, eave - 1.5, 1.0, d)
  }
  // columns-in-pilasters at the avant-corps' corners, an entablature and the pediment
  for (const s of [s0 + 0.35, s1 - 0.35]) obox(q, f, s - 0.3, s + 0.3, 0.6, eave, AVANT_OUT, AVANT_OUT + 0.15, STONE_D)
  ledge(q, f, s0 - 0.2, s1 + 0.2, eave - 0.7, eave + 0.1, AVANT_OUT + 0.4, STONE_L)
  gable(q, f, s0 - 0.2, s1 + 0.2, eave + 0.1, 2.3, AVANT_OUT + 0.4, STONE_L)
  rect(q, f, sc - 0.7, sc + 0.7, eave + 0.5, eave + 1.5, AVANT_OUT + 0.45, STONE_D)    // the oval relief
  if (perron) for (let k = 0; k < STEPS; k++) obox(q, f, s0 - 1.2 - k * 0.15, s1 + 1.2 + k * 0.15, 0, 0.9 - k * 0.18, AVANT_OUT, AVANT_OUT + 0.5 + (k + 1) * 0.4, STONE_L)
}
/** A balustraded attic along a face's whole length. */
function balustrade(q: MeshBuilder, f: Face, y: number): void {
  ledge(q, f, 0, f.len, y, y + 0.15, 0.25, STONE_L)
  rect(q, f, 0, f.len, y + 0.15, y + 0.95, 0.1, STONE_D)
  for (let s = 0.4; s < f.len; s += 0.8) rect(q, f, s - 0.1, s + 0.1, y + 0.15, y + 0.95, 0.14, STONE_L)
  ledge(q, f, 0, f.len, y + 0.95, y + 1.1, 0.3, STONE_L)
}
/** The porte-cochère in the street front: rusticated piers, a round-headed opening, an entablature and a segmental crown. */
function streetGate(q: MeshBuilder, f: Face): void {
  const sc = f.len / 2, half = GATE_W / 2 + GATE_PIER
  obox(q, f, sc - half, sc + half, 0, GATE_ENT, 0, 0.35, STONE_L)
  for (let y = 0.5; y < GATE_ENT; y += 0.62) rect(q, f, sc - half, sc + half, y - 0.03, y + 0.03, 0.37, STONE_D)    // the courses
  arch(q, f, sc, GATE_W + 0.5, 0, GATE_SPRING, GATE_TOP + 0.3, 0.4, STONE_D)
  arch(q, f, sc, GATE_W, 0, GATE_SPRING, GATE_TOP, 0.45, IRON)
  rect(q, f, sc - 0.3, sc + 0.3, GATE_TOP, GATE_TOP + 0.9, 0.5, STONE_L)    // the keystone
  ledge(q, f, sc - half - 0.2, sc + half + 0.2, GATE_ENT, GATE_ENT + 0.5, 0.7, STONE_L)
  gable(q, f, sc - half - 0.2, sc + half + 0.2, GATE_ENT + 0.5, 1.5, 0.7, STONE_L)
  obox(q, f, sc - 1.6, sc + 1.6, GATE_ENT + 1.0, GATE_ENT + 1.8, 0.5, 0.75, STONE_D)    // an attic cartouche
}

export function hotelMatignon(out: MeshBuilder): void {
  lifted(out, MATIGNON_FLOOR, () => {
    const outer = MATIGNON_OUTER
    ringMass(out, outer, MATIGNON_HOLES, WING_EAVE, WING_ROOF)
    const wrows = storeyRows(WING_EAVE)
    for (let i = 0; i < outer.length; i++) if (i !== STREET_EDGE) windowFace(out, faceOf(outer, i), WING_EAVE, BAY, wrows)
    for (const h of MATIGNON_HOLES) for (let i = 0; i < h.length; i++) windowFace(out, faceOf(h, i), WING_EAVE, BAY, wrows)
    // the street front with its gate
    const sf = faceOf(outer, STREET_EDGE)
    windowFace(out, sf, WING_EAVE, BAY, wrows.slice(1) as [number, number, number][], { skip: (s) => Math.abs(s - sf.len / 2) < 4.6 })
    streetGate(out, sf)
    // the corps de logis
    const main = ccw(MAIN_BLOCK)
    mass(out, main, MAIN_EAVE, MAIN_TOP, { steep: 3.0, deck: 2.0 })
    const rows = storeyRows(MAIN_EAVE)
    const garden = faceOf(main, 0), court = faceOf(main, 3)
    for (const [f, perron] of [[garden, true], [court, true]] as [Face, boolean][]) {
      windowFace(out, f, MAIN_EAVE, BAY, rows, { arched: 1, skip: (s) => Math.abs(s - f.len / 2) < AVANT_BAYS * BAY / 2 + 0.5 })
      avantCorps(out, f, f.len / 2, MAIN_EAVE, perron)
      balustrade(out, f, MAIN_EAVE + 0.1)
    }
    windowFace(out, faceOf(main, 1), MAIN_EAVE, BAY, rows)
    windowFace(out, faceOf(main, 4), MAIN_EAVE, BAY, rows)
    windowFace(out, faceOf(main, 5), MAIN_EAVE, BAY, rows)
    for (const k of [0.15, 0.35, 0.65, 0.85]) {
      const a = garden.o, f = garden
      chimney(out, a[0] + f.t[0] * f.len * k - f.n[0] * 8, a[1] + f.t[1] * f.len * k - f.n[1] * 8, MAIN_TOP, 2.6)
    }
    void at
  })
}
