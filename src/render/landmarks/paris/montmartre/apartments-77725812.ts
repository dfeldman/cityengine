/**
 * Modern apartments (OSM way 77725812, building:levels=10, Montmartre, Paris 18e, beside a Super U).
 * Panoramax: a 1960s-70s flat-roofed concrete block. White-rendered rounded-corner podium with dark glazed
 * shop corner and recessed entrance; above, continuous horizontal ribbon windows between brown/ochre spandrels.
 * (The cream Haussmann block in the photos is the neighbour.) The loader fits the footprint as `fit.ring`.
 * Every number is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 10           // OSM building:levels
const PODIUM_H = 4.0         // white rendered shop podium
const FLOOR_H = 3.1          // upper storeys
const RIBBON_SOLID = 0.45    // spandrel share of each floor
const PODIUM_SOLID = 0.35    // white render between the dark shop glazing
const WHITE = '#e9e7e0'      // rendered podium
const SPANDREL = '#9a6a3c'   // brown/ochre bands
const GLASS = '#26313a'      // dark curtain glazing
const ROOF = '#8a8b88'
const PARAPET_H = 0.5        // slim flat-roof parapet
const PODIUM_BAY = 4.0
const PODIUM_DEPTH = 0.12

const HEIGHT = PODIUM_H + (STOREYS - 1) * FLOOR_H

export const modernApartments77725812 = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: PODIUM_H, face: { kind: 'curtain', wall: hex(WHITE), glass: hex(GLASS), pitch: PODIUM_BAY, solid: PODIUM_SOLID, floor: PODIUM_H, depth: PODIUM_DEPTH } },
  tiers: [{
    to: 1,
    face: { kind: 'bands', wall: hex(SPANDREL), glass: hex(GLASS), pitch: 3, solid: RIBBON_SOLID, floor: FLOOR_H },
  }],
  crown: { kind: 'parapet', height: PARAPET_H, colour: hex(WHITE) },
})
