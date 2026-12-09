/**
 * Apartments above the Montmartre cemetery (OSM way 77757523, building:levels=10, roof:levels=1).
 * Panoramax: a long curved cream-rendered 1960s block with stacked balcony ribbons, a plain dark
 * ground floor and a slightly lower end wing. Every number is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 10
const BASE_H = 3.6
const FLOOR_H = 3.1
const TOP_INSET = 2.0
const CREAM = '#d8cfb6'
const DARK = '#3c3a38'
const GLASS = '#4a5560'
const SPANDREL = 0.5
const ROOF = '#8a8884'

const MAIN_H = BASE_H + (STOREYS - 2) * FLOOR_H
const HEIGHT = MAIN_H + FLOOR_H

export const modernApartments77757523 = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: BASE_H, face: { kind: 'curtain', wall: hex(DARK), glass: hex(GLASS), pitch: 3.5, solid: 0.35, floor: BASE_H, depth: 0.1 } },
  tiers: [
    { to: MAIN_H, face: { kind: 'bands', wall: hex(CREAM), glass: hex(GLASS), pitch: 2.8, solid: SPANDREL, floor: FLOOR_H },
      cornice: { depth: 0.3, height: 0.3 } },
    { to: HEIGHT, inset: TOP_INSET, face: { kind: 'bands', wall: hex(CREAM), glass: hex(GLASS), pitch: 2.8, solid: SPANDREL + 0.1, floor: FLOOR_H } },
  ],
  crown: { kind: 'parapet', height: 0.5, colour: hex(CREAM) },
})
