/**
 * Cité Curial-Michelet towers, Paris 19e (Rue Curial / Rue de Cambrai), 2026-12-04, claude-opus-5-5.
 * From Commons "Vue d'ensemble de la Cité Curial Michelet.jpg" and "Tour de la Cité Curial Michelet.jpg":
 * 19-storey square towers re-clad in cream panels, each storey a long recessed balcony/window strip behind a
 * white slab edge, and every few storeys a band of dark grey cladding. One shared builder; constants are the knobs.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower, type Tier, type Face } from '../../tower.ts'

const CREAM = hex('#e4e0d4')       // cream panel cladding
const SLATE = hex('#62676c')       // dark grey cladding bands
const GLASS = hex('#5a6168')
const ROOF = hex('#8d8a84')
const FLOOR = 3.25                 // storey height (19 storeys ~ 62 m)
const BASE_FLOORS = 1              // ground storey
const CYCLE = 5                    // storeys per cream+dark repeat
const DARK_EVERY = 1               // dark storeys in each cycle
const STRIP = 0.72                 // cream share of each storey (the rest is the recessed window strip)
const LEDGE = 0.35                 // white slab edge projection at each cycle

const cream: Face = { kind: 'bands', wall: CREAM, glass: GLASS, floor: FLOOR, solid: STRIP, material: 'concrete' }
const dark: Face = { kind: 'bands', wall: SLATE, glass: GLASS, floor: FLOOR, solid: 0.65, material: 'metal' }

export const curialTower = (out: MeshBuilder, fit: Fit): void => {
  const h = fit.height || 62
  const n = Math.max(3, Math.round(h / FLOOR))
  const tiers: Tier[] = []
  let f = BASE_FLOORS
  tiers.push({ to: f * FLOOR, face: { kind: 'punched', wall: CREAM, glass: GLASS, pitch: 3, solid: 0.4, floor: FLOOR, material: 'concrete' } })
  let i = 0
  while (f < n) {
    const isDark = i % CYCLE >= CYCLE - DARK_EVERY
    f++
    tiers.push({ to: Math.min(f * FLOOR, h), face: isDark ? dark : cream, cornice: isDark ? { depth: LEDGE, height: 0.3, colour: CREAM } : undefined })
    i++
  }
  tower(out, fit, { height: h, roof: ROOF, tiers, crown: { kind: 'parapet', height: 1.0, colour: CREAM, material: 'concrete' } })
}
