/**
 * Montparnasse south, 15e (2026-12-04, claude-opus-5-5): the slabs and towers around Place des Cinq-Martyrs and Place de Catalogne.
 *   montsudPasteurCurve (photo, Commons search "Place des Cinq-Martyrs-du-Lycée-Buffon"): the curved 9-storey office ring, white spandrel bands over blue glass.
 *   montsudCatalogneTower (photo, Commons search "Place de Catalogne Paris", background): 18-storey pale concrete housing towers, a fine punched grid.
 *   montsudSncfCampus: NO clear photo found. Massing guess: a grey glazed office with banded floors.
 * The Dubuisson slab on Bd Vaugirard is batch11/buildings.ts vaugirardSlab (shared DubuissonSlab spec).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower, type Face } from '../../tower.ts'

const face = (kind: Face['kind'], wall: string, glass: string, pitch: number, solid: number, floor: number, material: Face['material'] = 'concrete'): Face =>
  ({ kind, wall: hex(wall), glass: hex(glass), pitch, solid, floor, depth: 0.25, material })
const plinth = (h: number, c: string) => ({ height: h, face: { kind: 'blank' as const, wall: hex(c), material: 'concrete' as const } })

// Tunables
const CURVE = { height: 31, base: 4.2, floor: 3.0, pitch: 2.8, solid: 0.42, wall: '#e4e6e6', glass: '#5d7f9c' }
const CATALOGNE = { height: 60, base: 3.5, floor: 3.1, pitch: 2.8, solid: 0.45, wall: '#d4d2cb', glass: '#4b5560' }

export const montsudPasteurCurve = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: CURVE.height, roof: hex('#8c8c88'), base: plinth(CURVE.base, '#4a4d50'),
  tiers: [{ to: 1, face: face('bands', CURVE.wall, CURVE.glass, CURVE.pitch, CURVE.solid, CURVE.floor, 'metal') }],
  crown: { kind: 'parapet', height: 1.0, colour: hex(CURVE.wall) }, penthouse: 2,
})
export const montsudCatalogneTower = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: CATALOGNE.height, roof: hex('#8a8a86'), base: plinth(CATALOGNE.base, '#5a5a58'),
  tiers: [{ to: 1, face: face('punched', CATALOGNE.wall, CATALOGNE.glass, CATALOGNE.pitch, CATALOGNE.solid, CATALOGNE.floor, 'stucco') }],
  crown: { kind: 'parapet', height: 1.2, colour: hex(CATALOGNE.wall) }, penthouse: 3,
})
