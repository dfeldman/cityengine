/**
 * Modern apartments (OSM way 68925699, building:levels=10, roof:levels=1, Paris 18e south of Montmartre).
 * Panoramax: a 1960s-70s cream-rendered block whose street front sweeps in a convex curve; dark-brown
 * glazed ground floor with a supermarket, above it ribbon windows with loggia recesses in staggered
 * bays, and a set-back top floor. The loader fits the footprint as `fit.ring`. Every number is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 10           // OSM building:levels (the last is the set-back roof level)
const BASE_H = 4.5           // dark shopfront ground floor
const FLOOR_H = 3.1
const TOP_INSET = 2.2        // set-back of the roof storey
const CREAM = '#d9d0b8'
const BROWN = '#4a3a30'      // ground floor
const GLASS = '#3a4650'
const SPANDREL = 0.42        // wall share of each floor in the ribbon
const ROOF = '#8c8a86'
const PARAPET_H = 0.6

const MAIN_H = BASE_H + (STOREYS - 2) * FLOOR_H
const HEIGHT = MAIN_H + FLOOR_H

export const modernApartments68925699 = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: BASE_H, face: { kind: 'curtain', wall: hex(BROWN), glass: hex(GLASS), pitch: 3.5, solid: 0.3, floor: BASE_H, depth: 0.1 } },
  tiers: [
    { to: MAIN_H, face: { kind: 'bands', wall: hex(CREAM), glass: hex(GLASS), pitch: 3.2, solid: SPANDREL, floor: FLOOR_H },
      cornice: { depth: 0.35, height: 0.3 } },
    { to: HEIGHT, inset: TOP_INSET, face: { kind: 'bands', wall: hex(CREAM), glass: hex(GLASS), pitch: 3.2, solid: SPANDREL + 0.1, floor: FLOOR_H } },
  ],
  crown: { kind: 'parapet', height: PARAPET_H, colour: hex(CREAM) },
})
