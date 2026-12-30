// lmSPb: SF showpieces (src/render/landmarks/sf/showpieces/*.ts), dispatch runtime/geo/landmarks/sf_showpieces_b.hpp.
// Each builder is taken from SHOWPIECES (never an older builder of the same name). The real fit is the OSM footprint
// (local metres, x east, z north) fitted as render/landmarks.ts does: fitSnug for a numeric `front`, fitTo for 'street'
// (the frontage bearing comes from the bake, which the golden lacks). Then a reversed ring with ground, a bare box, a small one.
import { SHOWPIECES } from '../../src/render/landmarks/sf/showpieces/index.ts'

const RINGS: Record<string, number[]> = {
  usCustomHouse_32859013: [-15.93, 37.10, -13.11, 18.20, 2.47, 20.49, 4.01, 10.20, 0.18, 9.63, -0.94, 17.16, -4.31, 17.72, -10.04, 17.02, -12.40, 15.20, -7.52, -17.21, -3.93, -17.71, 0.43, -17.27, 4.41, -15.45, 3.49, -9.29, 7.26, -8.74, 8.90, -19.70, -6.31, -21.95, -3.45, -41.13, 29.25, -36.31, 17.53, 42.03],
  deYoungBuilding: [-20.36, 7.81, -14.58, -26.93, -0.99, -25.44, 5.06, -21.68, 21.67, -5.19, 8.75, 6.99, 5.32, 11.58, 3.84, 13.53, 2.58, 15.17, -5.93, 13.65, -5.37, 10.51],
  b2_prewarOffice_112878589: [-21.35, -2.55, -3.42, -21.02, 21.46, 2.46, 3.31, 21.12],
  millsTower: [-10.14, 20.23, -3.38, -22.32, 10.12, -20.19, 3.40, 22.28],
  californiaBankAndTrust: [-22.42, 32.43, -20.13, 18.24, -15.35, -11.11, -13.79, -21.09, 3.15, -18.46, 12.09, -17.22, 22.16, -15.51, 20.57, -5.56, 13.71, 38.26],
  missionDolores: [-32.37, 6.32, -30.81, -4.52, -30.63, -5.83, 2.74, -1.09, 3.43, -5.81, 10.86, -4.76, 10.72, -3.80, 10.59, -2.91, 13.08, -2.56, 12.66, 0.37, 14.61, 0.65, 12.87, 12.73, 2.23, 11.22],
  haasLilienthalHouse: [-20.95, -4.92, -19.70, -12.20, -17.65, -11.85, -17.07, -15.29, -3.85, -13.08, -5.37, -4.13, -1.84, -3.54, -1.64, -4.73, 4.71, -3.66, 4.30, -1.30, 7.73, -0.73, 7.88, -1.61, 14.40, -0.52, 14.08, 1.34, 16.38, 1.73, 15.61, 6.27, 17.44, 6.57, 16.56, 11.72, 10.03, 10.67, 9.79, 12.06, 3.68, 11.03, 3.91, 9.65, -11.73, 7.03, -10.98, 2.62, -12.49, 2.37, -11.72, -2.17, -11.52, -3.34],
  cathedralApartments: [-13.16, 12.82, -11.94, 4.91, -10.10, -5.41, -9.39, -9.68, -8.23, -17.35, -7.38, -23.07, 23.52, -18.48, 21.44, -5.07, 18.01, 17.48, 6.07, 15.67, 1.01, 14.91, -9.84, 13.28],
  millsBuilding_3492808: [-47.59, 7.17, -40.05, -40.24, 44.73, -26.96, 37.96, 15.59, 28.69, 14.18, 25.86, 13.73, -24.42, 5.85, -25.19, 10.67],
  holyVirginCathedral: [-9.97, 9.23, -8.64, -16.03, -2.40, -15.71, -2.35, -16.53, 0.88, -16.36, 3.56, -16.22, 3.51, -15.36, 4.58, -15.31, 9.73, -15.04, 8.39, 10.24, 7.69, 10.20, 7.54, 12.77, 4.78, 12.62, 4.76, 13.08, 1.13, 12.89, -7.08, 12.46, -7.05, 11.97, -9.59, 11.84, -9.46, 9.25],
  hunterDulinBuilding: [-29.04, 17.77, -23.72, -15.00, -4.46, -11.91, 12.12, -9.27, 25.21, -7.17, 19.89, 25.59],
}
// [height, front] from public/landmarks/san-francisco/*.json (front: a bearing, or null for 'street')
const META: Record<string, [number, number | null]> = {
  missionDolores: [13, null], usCustomHouse_32859013: [25, null], holyVirginCathedral: [32, null], hunterDulinBuilding: [94, 351],
  millsBuilding_3492808: [47, null], millsTower: [92, null], deYoungBuilding: [95, null], cathedralApartments: [73, null],
  haasLilienthalHouse: [22, 80], b2_prewarOffice_112878589: [47, 137], californiaBankAndTrust: [61, null],
}
// keys wired in sf_showpieces_b.hpp (add a key only with its dispatch)
export const SPB_KEYS: string[] = [
  'hunterDulinBuilding', 'millsBuilding_3492808', 'millsTower', 'b2_prewarOffice_112878589',
  'cathedralApartments', 'deYoungBuilding', 'missionDolores', 'usCustomHouse_32859013', 'californiaBankAndTrust', 'holyVirginCathedral',
]
export function spb(h: { L: Record<string, (...a: any[]) => any>; frameFit: (f: any) => any; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any }): [string, any, any[]][] {
  const { L, frameFit, rrAt } = h
  return SPB_KEYS.map((k) => {
    const flat = RINGS[k]
    const ring: { x: number; z: number }[] = []
    for (let i = 0; i < flat.length; i += 2) ring.push({ x: flat[i], z: flat[i + 1] })
    const [height, front] = META[k]
    let real: any
    if (front !== null) {
      const f = L.fitSnug(ring, front)
      real = { hx: f.hx, hz: f.hz, height, ring: L.inFrame(ring, f.cx, f.cz, f.rotation) }
    } else {
      const f = L.fitTo(ring, height)
      real = { ...f.fit, ring: L.inFrame(ring, f.cx, f.cz, f.rotation) }
    }
    const fits = [real,
      frameFit({ ...real, ring: [...real.ring].reverse(), grade: 1.1, gk: [0.9, 0.03, -0.02] }),
      { hx: real.hx, hz: real.hz, height: 0 },
      { hx: 9, hz: 7, height: height * 0.7, ring: rrAt(9, 7, 0.4, 1, -1) }]
    return [k, (SHOWPIECES as any)[k], fits]
  })
}
