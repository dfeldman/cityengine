/**
 * Iconic House Villa Junot, 18b avenue Junot, Paris 18e (OSM way 77780855): a 1920s modernist house.
 * White rendered cubic block, horizontal ribbon windows, flat roof with a low parapet. The loader fits
 * the 12-node footprint (~15 x 18 m) as `fit.ring`. Every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 4            // stepped down the Montmartre slope; OSM's levels=6 is the hotel count
const GROUND_H = 3.3         // garden-level storey
const FLOOR_H = 3.0          // upper storeys
const RIBBON_SOLID = 0.45    // wall share of each floor in the ribbon bands (spandrel + head)
const GROUND_SOLID = 0.6     // ground storey is more closed
const BAY = 3.4              // window pitch on the ground storey
const WALL = '#f1eee6'       // white render
const BASE_WALL = '#e0dccf'  // slightly dirtier plinth storey
const GLASS = '#39424a'
const ROOF = '#94969a'       // flat roof, grey
const PARAPET_H = 0.7
const CORNICE_DEPTH = 0.1    // barely any projection
const FACE_DEPTH = 0.12

const HEIGHT = GROUND_H + (STOREYS - 1) * FLOOR_H

export const villaJunot = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: GROUND_H, face: { kind: 'punched', wall: hex(BASE_WALL), glass: hex(GLASS), pitch: BAY, solid: GROUND_SOLID, floor: GROUND_H, depth: FACE_DEPTH, material: 'stucco' } },
  tiers: [{
    to: 1,
    face: { kind: 'bands', wall: hex(WALL), glass: hex(GLASS), solid: RIBBON_SOLID, floor: FLOOR_H, depth: FACE_DEPTH, material: 'stucco' },
    cornice: { depth: CORNICE_DEPTH, colour: hex(WALL) },
  }],
  crown: { kind: 'parapet', height: PARAPET_H, colour: hex(WALL) },
})
