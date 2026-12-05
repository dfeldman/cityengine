/**
 * Belleville 1970s renewal slabs around Place Marcel Achard / Place Henri Fiszbin (Rue de Belleville, Rue Rébeval),
 * 2026-12-04, claude-opus-5-5. Commons "Allée Pernette Guillet - Paris XIX (FR75) - 2021-07-25 - 1.jpg" and
 * "Rue Atlas - Paris XIX (FR75) - 2021-07-25 - 2.jpg": pale rendered concrete, plain punched window grid, flat roofs,
 * a darker recessed ground floor. Wall colours follow OSM building:colour. Constants below are the knobs.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const BAY = 2.7             // one pane per bay (no finer: shimmer)
const FLOOR = 2.85
const BASE_H = 3.6
const SOLID = 0.55
const GLASS = '#4a5056'

const slab = (height: number, wall: string, material: 'stucco' | 'metal' = 'stucco') => (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height, roof: hex('#8a867e'),
  base: { height: BASE_H, face: { kind: 'punched', wall: hex('#6e6c68'), glass: hex('#3e454b'), pitch: 3.2, solid: 0.35, floor: BASE_H, depth: 0.4, material: 'stucco' } },
  tiers: [{ to: 1, face: { kind: 'punched', wall: hex(wall), glass: hex(GLASS), pitch: BAY, solid: SOLID, floor: FLOOR, depth: 0.25, material } }],
  crown: { kind: 'parapet', height: 0.9, colour: hex(wall), material: 'stucco' },
})

/** way 328231236 (19 levels, gainsboro). */
export const bellevilleTower = slab(57, '#d8d8d4')
/** way 63224729 (13 levels, beige). */
export const bellevilleBeige = slab(40, '#ddd3bb')
/** way 63235965 (13 levels, oldlace). */
export const bellevilleLace = slab(40, '#e8e2d4')
/** way 328240243 (13 levels, lightyellow). */
export const bellevilleYellow = slab(40, '#e6dfbf')
/** way 328240245 (13 levels, metal cladding, lightgoldenrodyellow). */
export const bellevilleGold = slab(40, '#ddd6b0', 'metal')
