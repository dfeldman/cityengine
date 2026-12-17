// lmPC golden cases (imported by landmarks.ts and polygon-clipping.ts): builders ported over port/geo/polygon_clipping.hpp.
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

export const LMPC: [string, (m: any, fit: any) => void, any[]][] = [
  ['versaillesOrangerie', versaillesOrangerie, ORANGERIE_FITS],
  ['sfusdAdministration', VAN_NESS_CIVIC.sfusdAdministration, VAN_NESS_FITS],
  ['civicBuilding35176281', VAN_NESS_CIVIC.civicBuilding35176281, [...VAN_NESS_FITS, { hx: 30, hz: 22, height: 24, ring: [{ x: -30, z: -22 }, { x: 30, z: -22 }, { x: 30, z: 16 }, { x: 24, z: 22 }, { x: -30, z: 22 }] }]],
]
