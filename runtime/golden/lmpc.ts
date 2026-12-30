// lmPC golden cases (imported by landmarks.ts and polygon-clipping.ts): builders ported over runtime/geo/polygon_clipping.hpp.
import { versaillesOrangerie } from '../../src/render/landmarks/paris/versailles/communs.ts'
import { VAN_NESS_CIVIC } from '../../src/render/landmarks/sf/civic/van-ness.ts'
import { ORANGERIE_RING } from '../../src/render/landmarks/paris/versailles/orangerie-data.ts'

const rr = (hx: number, hz: number) => [{ x: -hx, z: -hz }, { x: hx, z: -hz }, { x: hx, z: hz }, { x: -hx, z: hz }]
const F3 = (hx: number, hz: number, height = 30) => [{ hx, hz, height }, { hx: hx * 0.6, hz: hz * 1.3, height }, { hx: hx * 1.2, hz: hz * 0.8, height, ring: rr(hx * 1.2, hz * 0.8) }]
const rot = (r: number[][], th: number, flip = false) => r.map(([e, n]) => { const m = flip ? -n : n; return { x: e * Math.cos(th) - m * Math.sin(th), z: e * Math.sin(th) + m * Math.cos(th) } })
// the real Orangerie plan as the ring (turned, and mirrored so it runs the other way), so the Cent-Marches cuts split the U
const U = [[-160, -70], [160, -70], [160, 70], [40, 70], [40, -20], [-40, -20], [-40, 70], [-160, 70]]
export const ORANGERIE_FITS = [...F3(170, 60, 14), { hx: 160, hz: 70, height: 14, ring: rot(U, 0) },
  { hx: 120, hz: 110, height: 14, ring: rot(ORANGERIE_RING, 0.37) }, { hx: 120, hz: 110, height: 14, ring: rot(ORANGERIE_RING, -1.1, true) }]
// a turned C (the school's plan has a courtyard) and a turned near-rectangle, for the van-ness builders' cuts
const C = [[-35, -25], [35, -25], [35, 25], [-35, 25], [-35, 8], [10, 8], [10, -8], [-35, -8]]
export const VAN_NESS_FITS = [...F3(30, 22), { hx: 35, hz: 25, height: 30, ring: rot(C, 0.41) }, { hx: 35, hz: 25, height: 30, ring: rot(C, 2.3, true) },
  { hx: 30, hz: 20, height: 30, ring: rot([[-30, -20], [30, -20], [30, 14], [24, 20], [-30, 20]], -0.62) }]

// lmT26: Fox Plaza's stepped slab (bays 9.1 / 8.7 m, slots, wings), the Nourse's jogged Hayes front, the Orpheum's Market/Hyde corner
const FOX = [[-34, -12], [34, -12], [34, -4.55], [38.4, -4.55], [38.4, 4.55], [34, 4.55], [34, 12], [-34, 12], [-34, 4.35], [-38.4, 4.35], [-38.4, -4.35], [-34, -4.35]]
export const FOX_FITS = [...F3(38, 12, 107), ...[0, 0.5, 2.2, -1.3].flatMap((th) => [false, true].map((fl) => ({ hx: 38.4, hz: 12, height: 107, ring: rot(FOX, th, fl) })))]
const NOU = [[-15, -14], [15, -14], [15, 14], [3, 14], [3, 15.3], [-15, 15.3]]
export const NOURSE_FITS = [...F3(15, 15, 20), ...[0, 0.9, 3.4].flatMap((th) => [false, true].map((fl) => ({ hx: 15, hz: 15, height: 20, ring: rot(NOU, th, fl) }))),
  { hx: 15, hz: 15, height: 20, ring: rot([[-15, -14], [15, -14], [15, 15.3], [-15, 15.3]], 0.3) }]
const ORP = [[0, 0], [80, 0], [80, 13], [0, 73]]
export const ORPHEUM_FITS = [...F3(40, 35, 46), ...[0, 1.1, -2.4].flatMap((th) => [false, true].map((fl) => ({ hx: 40, hz: 36, height: 46, ring: rot(ORP, th, fl) })))]

export const LMPC: [string, (m: any, fit: any) => void, any[]][] = [
  ['versaillesOrangerie', versaillesOrangerie, ORANGERIE_FITS],
  ['sfusdAdministration', VAN_NESS_CIVIC.sfusdAdministration, VAN_NESS_FITS],
  ['civicBuilding35176281', VAN_NESS_CIVIC.civicBuilding35176281, [...VAN_NESS_FITS, { hx: 30, hz: 22, height: 24, ring: [{ x: -30, z: -22 }, { x: 30, z: -22 }, { x: 30, z: 16 }, { x: 24, z: 22 }, { x: -30, z: 22 }] }]],  ['foxPlaza', VAN_NESS_CIVIC.foxPlaza, FOX_FITS],
  ['nourseTheater', VAN_NESS_CIVIC.nourseTheater, NOURSE_FITS],
  ['orpheumTheatre', VAN_NESS_CIVIC.orpheumTheatre, ORPHEUM_FITS],
]
