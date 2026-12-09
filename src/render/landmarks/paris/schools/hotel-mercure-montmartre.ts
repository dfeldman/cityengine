/**
 * Hôtel Mercure Paris Montmartre Sacré-Cœur, Paris 18e (OSM way 76031756, building=hotel, building:levels=10,
 * contains 48.88524, 2.33006). The OSM footprint is a stepped 82-node outline about 93 m x 86 m; the loader fits it
 * as `fit.ring`, and `tower` extrudes it with punched windows, a cornice and a zinc mansard. Every number is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 10           // OSM building:levels
const GROUND_H = 4.0         // lobby floor
const FLOOR_H = 3.2          // upper storeys
const MANSARD_H = 3.2        // zinc attic roof above the eaves
const MANSARD_INSET = 2.0    // how far the roof is drawn in from the eaves
const BAY = 3.2              // window pitch along the wall
const SOLID = 0.45           // fraction of wall left solid between windows
const WALL = '#d6cdb8'       // pale stone
const BASE_WALL = '#a89d88'  // darker ground-floor course
const GLASS = '#37424b'
const ROOF = '#6b7075'       // zinc grey
const CORNICE_DEPTH = 0.4
const BASE_DEPTH = 0.3
const UPPER_DEPTH = 0.25

const HEIGHT = GROUND_H + (STOREYS - 1) * FLOOR_H

export const hotelMercureMontmartre = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: GROUND_H, face: { kind: 'punched', wall: hex(BASE_WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID * 0.8, floor: GROUND_H, depth: BASE_DEPTH, material: 'stucco' } },
  tiers: [{
    to: 1,
    face: { kind: 'punched', wall: hex(WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID, floor: FLOOR_H, depth: UPPER_DEPTH, material: 'stucco' },
    cornice: { depth: CORNICE_DEPTH, colour: hex(BASE_WALL) },
  }],
  crown: { kind: 'mansard', height: MANSARD_H, inset: MANSARD_INSET, colour: hex(ROOF) },
})
