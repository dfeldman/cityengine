/**
 * PORTE DE CHAMPERRET / LEVALLOIS (Rue Victor Hugo, 2026-12-04, claude-opus-5-5): four 1970s residential slabs of 16–21 floors on
 * sawtooth plans (OSM's outline gives the teeth). Commons "Rue Victor Hugo - Levallois-Perret (FR92) - 2023-07-06 - 1.jpg" and "- 2.jpg":
 * white continuous balcony bands, green-tinted glass railings, dark recessed windows behind. Tune here.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower, type TowerSpec } from '../../tower.ts'

const CHAMP_WALL = '#e2e0da', CHAMP_GLASS = '#7a8e88', CHAMP_SOLID = 0.58, CHAMP_FLOOR = 2.95
const CHAMP: TowerSpec = {
  height: 60, roof: hex('#8e8b84'),
  base: { height: 4.5, face: { kind: 'curtain', wall: hex('#6a6966'), glass: hex('#3b4245'), pitch: 3, floor: 4.5 } },
  tiers: [{ to: 1, face: { kind: 'bands', wall: hex(CHAMP_WALL), glass: hex(CHAMP_GLASS), solid: CHAMP_SOLID, floor: CHAMP_FLOOR, material: 'concrete' } }],
  crown: { kind: 'parapet', height: 1.2, colour: hex('#e6e4de') },
  penthouse: 1,
}
export function champSlab(out: MeshBuilder, fit: Fit): void { tower(out, fit, CHAMP) }
