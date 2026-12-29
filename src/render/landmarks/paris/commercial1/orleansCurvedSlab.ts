/**
 * The curved 1960s slab on the avenue du Général-Leclerc at the Porte d'Orléans, way/68754083 (apartments, 12 levels,
 * cadastre). Its avenue face bends gently along the street; Panoramax (2026-12-12) shows it as a pale cream slab whose
 * avenue face is all continuous balconies with solid white fronts at every floor, shops in the ground storey (a Franprix
 * on the corner), punched windows on the court side. Lidar MNS: roof 36 m over the slab, a 33 m strip along the avenue —
 * the top storey is an attic set back behind the balconies. The slab runs on north into way/68754132's head
 * (orleansSlabHead.ts), same 36 m roof, same skin. Tunable in ORLEANS_CURVED.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { ccwEN, type P2 } from '../museums/enframe.ts'
import { cityFrame, rawRing, roofBox, slabWalls, tools, type Facade } from './porteOrleansKit.ts'

const ORIGIN: P2 = [-436, -4090]
/** OSM's ring: the avenue face (bending) north, then the court face south and the small jog at the south end */
const AVENUE = [-444.7, -4111.0, -443.9, -4106.8, -441.9, -4095.9, -440.2, -4086.9, -439.8, -4084.8, -439.0, -4079.5, -438.7, -4078.3, -437.7, -4072.7, -436.2, -4065.0]
const RING = rawRing(ORIGIN, [...AVENUE, -423.8, -4070.0, -426.3, -4084.0, -431.2, -4111.1, -430.2, -4111.2, -430.5, -4113.4, -431.6, -4113.3, -432.0, -4115.3])

export const ORLEANS_SKIN = {
  body: hex('#dcd2bf'), glass: hex('#5a6878'), frame: hex('#d2cbbd'), shop: hex('#2b3138'), balcony: hex('#ecebe5'), rail: hex('#e8e6de'),
  roof: hex('#8f8d88'), plant: hex('#b4b1aa'),
}

export const ORLEANS_CURVED = {
  GROUND: 3.6, FLOOR: 2.9, FLOORS: 10, PARAPET: 0.6, // ground + 10 + attic = OSM's 12 levels; 33.2 m to the balcony parapet
  BAY: 2.7, WIN: 1.5, WIN_H: 1.55, SILL: 0.9,
  BALCONY_DEPTH: 1.4, RAIL_H: 1.3, // solid white fronts: at 1.05 the avenue face read as a dark glass wall in the city (2026-12-12)
  ATTIC_H: 2.8, ATTIC_SET: 2.2, // lidar: 36 m less a 33 m strip on the avenue
  LIFT: [[-430, -4090, 3, 2.2]] as number[][], // x, z, half-length, half-width (city metres), 2.4 m high
  LIFT_H: 2.4,
}

export const orleansCurvedSlab = (out: MeshBuilder, fit: Fit): void => {
  const K = ORLEANS_CURVED, C = ORLEANS_SKIN, F = cityFrame(fit, ORIGIN, RING), T = tools(out, F)
  const skin: Facade = {
    body: C.body, glass: C.glass, frame: C.frame, shop: C.shop, balcony: C.balcony, rail: C.rail,
    ground: K.GROUND, floor: K.FLOOR, floors: K.FLOORS, parapet: K.PARAPET, bay: K.BAY, win: K.WIN, winH: K.WIN_H, sill: K.SILL,
    balconyDir: [-1, 0], balconyDot: 0.7, balconyDepth: K.BALCONY_DEPTH, railH: K.RAIL_H,
  }
  const r = ccwEN(RING)
  const h = slabWalls(T, r, skin)
  T.cap(r, h, C.roof)
  // the attic: the avenue face pulled back east
  const nAv = AVENUE.length / 2
  const attic = ccwEN(RING.map((p, i) => (i < nAv ? [p[0] + K.ATTIC_SET, p[1]] : p) as P2))
  const h2 = slabWalls(T, attic, { ...skin, ground: 0, floors: 1, floor: K.ATTIC_H - 0.5, parapet: 0.5, balconyDir: undefined }, h)
  T.cap(attic, h2, C.roof)
  // along the slab: the lift room
  const ax = RING[0], bx = RING[nAv - 1], al = Math.hypot(bx[0] - ax[0], bx[1] - ax[1])
  for (const [x, z, a, b] of K.LIFT) roofBox(T, [x - ORIGIN[0], z - ORIGIN[1]], [(bx[0] - ax[0]) / al, (bx[1] - ax[1]) / al], a, b, h2, h2 + K.LIFT_H, C.plant, C.roof)
}
