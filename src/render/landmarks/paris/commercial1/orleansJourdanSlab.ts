/**
 * Way/68754143 south of the Porte d'Orléans (apartments, 13 levels, cadastre): a long 13-storey slab with a one-storey
 * podium behind. Lidar MNS (2026-12-12): the slab is a 10 m strip along the ring's south edge at 36 m (38 m lift rooms),
 * the rest of the ring 4–5 m. Panoramax from the tram: a long beige slab, regular French windows with railings, a
 * darker ground storey of shops and entrances, the top storey's balconies in a band. Tunable in ORLEANS_JOURDAN.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { ccwEN, type P2 } from '../museums/enframe.ts'
import { cityFrame, rawRing, roofBox, slabWalls, tools, type Facade } from './porteOrleansKit.ts'
import { ORLEANS_SKIN } from './orleansCurvedSlab.ts'

const ORIGIN: P2 = [-317, -4170]
/** OSM's south edge, then the slab's north line 10 m in (lidar) */
const SLAB = rawRing(ORIGIN, [-349.8, -4170.0, -347.1, -4170.9, -341.4, -4172.8, -323.3, -4178.9, -300.2, -4186.6, -296.8, -4187.8, -293.5, -4178.3, -345.4, -4160.9])
const PODIUM = rawRing(ORIGIN, [-345.4, -4160.9, -342.9, -4157.1, -341.2, -4154.6, -331.5, -4139.6, -285.1, -4153.4, -287.7, -4161.4, -293.5, -4178.3])

export const ORLEANS_JOURDAN = {
  GROUND: 3.8, FLOOR: 2.85, FLOORS: 11, PARAPET: 0.6, // ground + 11 + attic = 13 levels
  ATTIC_H: 2.6, ATTIC_SET: 1.4, // the top storey drawn back from both long faces
  BAY: 2.9, WIN: 1.4, WIN_H: 2.0, SILL: 0.45,
  PODIUM_H: 4.6, PODIUM_GLASS: 3.0,
  LIFTS: [[-330, -4171], [-308, -4178.5]] as number[][], LIFT_H: 2.6,
}

export const orleansJourdanSlab = (out: MeshBuilder, fit: Fit): void => {
  const K = ORLEANS_JOURDAN, C = ORLEANS_SKIN, F = cityFrame(fit, ORIGIN, [...SLAB, ...PODIUM]), T = tools(out, F)
  const skin: Facade = {
    body: hex('#d6c7a8'), glass: hex('#414f5e'), frame: hex('#cbbd9f'), shop: C.shop, balcony: hex('#e4ded0'), rail: hex('#e2dccd'),
    ground: K.GROUND, floor: K.FLOOR, floors: K.FLOORS, parapet: K.PARAPET, bay: K.BAY, win: K.WIN, winH: K.WIN_H, sill: K.SILL,
  }
  const slab = ccwEN(SLAB)
  const h = slabWalls(T, slab, skin)
  T.cap(slab, h, C.roof)
  // the attic: the slab's own outline pulled in across its width (south edge in, north line in)
  const ax = SLAB[0], bx = SLAB[5], al = Math.hypot(bx[0] - ax[0], bx[1] - ax[1]), u: P2 = [(bx[0] - ax[0]) / al, (bx[1] - ax[1]) / al], nIn: P2 = [-u[1], u[0]]
  const nS = 6
  const attic = ccwEN(SLAB.map((p, i) => { const s = i < nS ? K.ATTIC_SET : -K.ATTIC_SET; return [p[0] + nIn[0] * s, p[1] + nIn[1] * s] as P2 }))
  const h2 = slabWalls(T, attic, { ...skin, ground: 0, floors: 1, floor: K.ATTIC_H - 0.5, parapet: 0.5 }, h)
  T.cap(attic, h2, C.roof)
  for (const [x, z] of K.LIFTS) roofBox(T, [x - ORIGIN[0], z - ORIGIN[1]], u, 2.6, 1.8, h2, h2 + K.LIFT_H, C.plant, C.roof)
  // the podium
  const pod = ccwEN(PODIUM)
  for (let i = 0; i < pod.length; i++) {
    const p = pod[i], q = pod[(i + 1) % pod.length]
    T.wall(p, q, 0, K.PODIUM_GLASS, C.shop, 2.2, 0.06)
    T.wall(p, q, K.PODIUM_GLASS, K.PODIUM_H, skin.frame)
  }
  T.cap(pod, K.PODIUM_H, hex('#9a9890'))
}
