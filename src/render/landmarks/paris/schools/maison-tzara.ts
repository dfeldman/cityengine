/**
 * Maison de Tristan Tzara, 15 avenue Junot, Paris 18e (OSM way 77780351, Adolf Loos, 1926, MH).
 * A small cubic house on the hill: pale rendered walls, sparse square windows, a flat roof with a low
 * parapet (Loos built no pitched roof here). The loader fits the ~9-node footprint as `fit.ring`.
 * Every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 4            // street front reads as four levels over the slope
const GROUND_H = 3.4         // garden-level storey
const FLOOR_H = 3.1          // upper storeys
const BAY = 3.6              // window pitch along the wall
const SOLID = 0.62           // fraction of wall left solid: Loos's plain rendered planes
const WALL = '#e4dfd2'       // off-white render
const BASE_WALL = '#cfc8b8'  // slightly darker ground storey
const GLASS = '#3a4147'
const ROOF = '#8b8d8c'       // flat roof, grey
const PARAPET_H = 0.8
const CORNICE_DEPTH = 0.12   // barely any projection

const HEIGHT = GROUND_H + (STOREYS - 1) * FLOOR_H

export const maisonTzara = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: GROUND_H, face: { kind: 'punched', wall: hex(BASE_WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID, floor: GROUND_H, depth: 0.15, material: 'stucco' } },
  tiers: [{
    to: 1,
    face: { kind: 'punched', wall: hex(WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID, floor: FLOOR_H, depth: 0.15, material: 'stucco' },
    cornice: { depth: CORNICE_DEPTH, colour: hex(WALL) },
  }],
  crown: { kind: 'parapet', height: PARAPET_H, colour: hex(WALL) },
})
