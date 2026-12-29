/**
 * L'HÔTEL DE SOUBISE (Archives nationales, 3e, 60 rue des Francs-Bourgeois; OSM relation/3371164; Delamair, 1705-08): the building round the
 * cour d'honneur — OSM draws it as one outline with the court as its hole — which the generic pipeline made a plain box. The court itself (the
 * horseshoe colonnade, the frontispiece with its pediment) is soubiseCourt (../soubise-court.ts, an `on` entry that stays); this builder is the
 * mass round it: stone walls in bays of windows, a slate roof round the court, and the corps de logis on the court's head (NE) side taller, as a
 * mansard block with a pavilion roof at each end, chimneys on its ridge. Read off Commons "Hotel de Soubise cour d'honneur 1" and "Courtyard,
 * Hôtel de Soubise, Paris 9 June 2017" (a low slate roof over two tall storeys of windows, wings a storey lower). IGN lidar MNS (tools/ign-mns.ts
 * at 48.86036 N 2.35759 E): the head block's ridge 20-23 m, the side wings' 13-17 m, the colonnades 5-9 m. Plan: the OSM outline simplified to
 * 0.9 m, in metres east / north of 48.86036 N 2.35759 E. Guessed: the bay widths, the dormers (none drawn), the street-front detail.
 */
import { MeshBuilder } from '../../../buildings.ts'
import { chimney, faceOf, lifted, mass, ringMass, storeyRows, windowFace, type P } from './hotel-kit.ts'

// ---- tunable
export const SOUBISE_FLOOR = 0.5
export const WING_EAVE = 12.6       // the side wings' cornice
export const WING_ROOF = 4.2        // their slate roof's rise
export const HEAD_EAVE = 14.6       // the corps de logis' cornice (the court front is 15 m)
export const HEAD_TOP = 21.0        // its mansard deck (lidar ridge 20-23)
export const HEAD_DEPTH = 14.5      // its depth behind the court's head wall
export const BAY = 3.9
// ---- the plan
export const SOUBISE_OUTER: P[] = [[-43.5, -32.2], [-41.9, -37.0], [-36.9, -41.6], [-34.9, -40.1], [-31.7, -40.3], [-27.5, -43.5], [-28.3, -44.5], [-26.9, -45.8], [-26.0, -44.9], [-23.0, -47.6], [-23.9, -48.5], [-22.5, -49.9], [-21.6, -48.9], [-20.0, -50.2], [-17.4, -55.1], [-19.1, -58.9], [-13.7, -64.0], [-13.8, -66.4], [6.8, -47.2], [40.9, -2.1], [26.1, 9.7], [45.2, 34.5], [28.2, 47.4], [34.7, 55.9], [25.1, 63.1], [14.6, 49.1], [30.7, 36.8], [12.9, 13.1], [3.9, 19.9], [3.6, 24.0], [-1.0, 28.1], [-4.6, 23.9], [-4.1, 19.1], [-6.5, 19.5], [-43.3, -29.6]]
export const SOUBISE_COURT: P[] = [[-30.4, -32.1], [-26.2, -38.7], [-15.5, -46.9], [-4.6, -48.3], [5.0, -42.9], [31.3, -7.9], [-2.6, 17.4], [-28.6, -16.6], [-31.5, -25.4]]
/** the court's head side: from the court's east corner to its north corner (the corps de logis stands behind it) */
const HEAD: [number, number] = [5, 6]

export function hotelSoubise(out: MeshBuilder): void {
  lifted(out, SOUBISE_FLOOR, () => {
    const outer = SOUBISE_OUTER, court = SOUBISE_COURT
    ringMass(out, outer, [court], WING_EAVE, WING_ROOF)
    const rows = storeyRows(WING_EAVE)
    for (let i = 0; i < outer.length; i++) windowFace(out, faceOf(outer, i), WING_EAVE, BAY, rows, { arched: 1 })
    for (let i = 0; i < court.length; i++) if (i !== HEAD[0]) windowFace(out, faceOf(court, i), WING_EAVE, BAY, rows, { arched: 1 })
    // the corps de logis: the court's head side thrown back HEAD_DEPTH, a mansard block
    const a = court[HEAD[0]], b = court[HEAD[1]]
    const f = faceOf(court, HEAD[0])
    const nx = f.n[0] * HEAD_DEPTH, nz = f.n[1] * HEAD_DEPTH
    const block: P[] = [[a[0], a[1]], [a[0] + nx, a[1] + nz], [b[0] + nx, b[1] + nz], [b[0], b[1]]]
    mass(out, block, HEAD_EAVE, HEAD_TOP, { steep: 3.2, deck: 2.2 })
    for (const i of [0, 1, 2]) windowFace(out, faceOf(block, i), HEAD_EAVE, BAY, storeyRows(HEAD_EAVE), { arched: 1 })
    for (const k of [0.2, 0.4, 0.6, 0.8]) {
      const px = a[0] + (b[0] - a[0]) * k + nx * 0.55, pz = a[1] + (b[1] - a[1]) * k + nz * 0.55
      chimney(out, px, pz, HEAD_TOP, 2.6)
    }
  })
}
