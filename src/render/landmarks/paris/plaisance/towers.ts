/**
 * Plaisance, 14e: the 1970s Vercingétorix renewal towers (Moulin de la Vierge A/B, Résidence Bardinet and the
 * unnamed slabs around Rue Vercingétorix), 2026-12-04, claude-opus-5-5. From Commons "Jardin du Moulin-de-la-Vierge @
 * Paris (33919543772).jpg" and "(31410397626).jpg": off-white concrete slabs, a tight grid of punched windows with
 * stacked balcony loggias, a dark recessed ground floor, flat roofs behind a plain parapet. One shared builder.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const WALL = hex('#eeeeea')     // cream concrete, sun side
const WALL_GREY = hex('#dcdcd8') // the greyer Bardinet / south slabs
const GLASS = hex('#4a5058')
const BASE_GLASS = hex('#33383d')
const ROOF = hex('#8d8a84')
const FLOOR = 3.0
const PITCH = 2.8               // one pane per bay (>= 2.5: no shimmer)
const SOLID = 0.34              // wall share of each bay
const DEPTH = 0.7               // loggia depth
const BASE_H = 4.5
const PARAPET = 1.2

const make = (wall: [number, number, number]) => (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: fit.height, roof: ROOF,
  base: { height: BASE_H, face: { kind: 'punched', wall: hex('#9a968e'), glass: BASE_GLASS, pitch: 3.2, solid: 0.25, floor: BASE_H, depth: 0.8, material: 'concrete' } },
  tiers: [{ to: 1, face: { kind: 'punched', wall, glass: GLASS, pitch: PITCH, solid: SOLID, floor: FLOOR, depth: DEPTH, material: 'stucco' } }],
  crown: { kind: 'parapet', height: PARAPET, colour: wall, material: 'stucco' },
  penthouse: 1,
})

/** Moulin de la Vierge A/B and the cream slabs north of Rue Vercingétorix. */
export const plaisanceTower = make(WALL)
/** Résidence Bardinet and the greyer slabs to the south. */
export const plaisanceTowerGrey = make(WALL_GREY)
