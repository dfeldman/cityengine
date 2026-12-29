/**
 * Way/68754132 at the Porte d'Orléans (apartments, 14 levels, cadastre), behind the avenue du Général-Leclerc. The
 * cadastre ring takes in three things the lidar MNS (2026-12-12) tells apart: its west end is the north head of the
 * curved slab (orleansCurvedSlab.ts, way/68754083) — the same 36 m roof with a 39 m lift room; its long arm east is a
 * one-storey podium (4–5 m) with planted roofs, seen green on the IGN orthophoto; its east end is the head of the 26 m
 * slab running south-west to the boulevard, eight storeys in beige stone panels with balconies on its street face
 * (Panoramax). OSM's 14 levels match none of it (the slab head counts 12 storeys + plant); the lidar wins. Tunable in
 * ORLEANS_HEAD.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { ccwEN, type P2 } from '../museums/enframe.ts'
import { cityFrame, rawRing, roofBox, slabWalls, tools, type Facade } from './porteOrleansKit.ts'
import { ORLEANS_CURVED, ORLEANS_SKIN } from './orleansCurvedSlab.ts'

const ORIGIN: P2 = [-395, -4075]
/** the slab head: OSM's west vertices, the slab's east line traced from the lidar (36 m edge) */
const HEAD = rawRing(ORIGIN, [-436.2, -4065.0, -435.3, -4060.0, -433.0, -4048.7, -417.0, -4054.9, -423.8, -4070.0])
const PODIUM = rawRing(ORIGIN, [-417.0, -4054.9, -405.2, -4059.5, -397.0, -4062.6, -370.8, -4072.7, -370.9, -4091.7, -384.7, -4086.1, -381.4, -4078.3, -408.3, -4067.4, -411.5, -4075.1, -423.8, -4070.0])
const EAST = rawRing(ORIGIN, [-370.8, -4072.7, -355.4, -4078.6, -344.2, -4082.9, -353.1, -4096.3, -354.5, -4098.4, -355.6, -4098.0, -357.9, -4097.0, -370.9, -4091.7])

export const ORLEANS_HEAD = {
  PODIUM_H: 4.6, PODIUM_GLASS: 3.0,
  LIFT: [-428, -4062, 2.2, 3.2] as number[], LIFT_H: 3.0, // lidar 39 m patch
  EAST_GROUND: 3.6, EAST_FLOOR: 3.0, EAST_FLOORS: 7, // 25.2 m + plant ≈ the lidar's 26–27 m
  EAST_BALCONY: [0.83, -0.55] as P2, // the street face, south-east
}

export const orleansSlabHead = (out: MeshBuilder, fit: Fit): void => {
  const K = ORLEANS_HEAD, S = ORLEANS_CURVED, C = ORLEANS_SKIN
  const F = cityFrame(fit, ORIGIN, [...HEAD, ...PODIUM, ...EAST]), T = tools(out, F)
  const skin: Facade = {
    body: C.body, glass: C.glass, frame: C.frame, shop: C.shop, balcony: C.balcony, rail: C.rail,
    ground: S.GROUND, floor: S.FLOOR, floors: S.FLOORS, parapet: S.PARAPET, bay: S.BAY, win: S.WIN, winH: S.WIN_H, sill: S.SILL,
    balconyDir: [-1, 0], balconyDot: 0.7, balconyDepth: S.BALCONY_DEPTH, railH: S.RAIL_H,
  }
  // the head, continuing the curved slab: body, then the attic pulled back from the avenue (first three vertices)
  const head = ccwEN(HEAD)
  const h = slabWalls(T, head, skin)
  T.cap(head, h, C.roof)
  const attic = ccwEN(HEAD.map((p, i) => (i < 3 ? [p[0] + S.ATTIC_SET, p[1]] : p) as P2))
  const h2 = slabWalls(T, attic, { ...skin, ground: 0, floors: 1, floor: S.ATTIC_H - 0.5, parapet: 0.5, balconyDir: undefined }, h)
  T.cap(attic, h2, C.roof)
  const [lx, lz, la, lb] = K.LIFT
  roofBox(T, [lx - ORIGIN[0], lz - ORIGIN[1]], [0.37, 0.93], la, lb, h2, h2 + K.LIFT_H, C.plant, C.roof)
  // the podium: shopfront glazing under a pale fascia, planted roof
  const pod = ccwEN(PODIUM)
  for (let i = 0; i < pod.length; i++) {
    const p = pod[i], q = pod[(i + 1) % pod.length]
    T.wall(p, q, 0, K.PODIUM_GLASS, C.shop, 2.2, 0.06)
    T.wall(p, q, K.PODIUM_GLASS, K.PODIUM_H, C.frame)
  }
  T.cap(pod, K.PODIUM_H, hex('#6e8456'))
  // the east head: beige stone panels, balconies on the street face
  const east = ccwEN(EAST)
  const he = slabWalls(T, east, {
    ...skin, body: hex('#d3c4a6'), frame: hex('#c9bb9f'), ground: K.EAST_GROUND, floor: K.EAST_FLOOR, floors: K.EAST_FLOORS,
    balconyDir: K.EAST_BALCONY, balconyDot: 0.8, balconyDepth: 1.0, rail: hex('#3c4148'),
  })
  T.cap(east, he, C.roof)
}
