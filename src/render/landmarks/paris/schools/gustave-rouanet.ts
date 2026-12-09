/**
 * École élémentaire Gustave Rouanet, Paris 18e (OSM building=school, building:levels=4, centre 48.8963221, 2.3402026).
 * The OSM footprint is one 198-node outline about 156 m x 14 m (~1490 m2); the loader fits it as `fit.ring`, and
 * `tower` extrudes it with punched windows and a zinc mansard. Every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 4            // OSM building:levels
const GROUND_H = 4.2         // tall ground floor: entrance, hall
const FLOOR_H = 3.3          // upper storeys
const MANSARD_H = 3.0        // zinc attic roof above the eaves
const MANSARD_INSET = 2.2    // how far the roof is drawn in from the eaves
const BAY = 3.0              // window pitch along the wall
const SOLID = 0.5            // fraction of wall left solid between windows
const WALL = '#d9cdb4'       // buff stone, school of the 1900s
const BASE_WALL = '#b9ab90'  // darker ground-floor course
const GLASS = '#3e464d'
const ROOF = '#6d7378'       // zinc grey
const CORNICE_DEPTH = 0.35

const HEIGHT = GROUND_H + (STOREYS - 1) * FLOOR_H

export const gustaveRouanet = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: GROUND_H, face: { kind: 'punched', wall: hex(BASE_WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID * 0.8, floor: GROUND_H, depth: 0.3, material: 'stucco' } },
  tiers: [{
    to: 1,
    face: { kind: 'punched', wall: hex(WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID, floor: FLOOR_H, depth: 0.25, material: 'stucco' },
    cornice: { depth: CORNICE_DEPTH, colour: hex(BASE_WALL) },
  }],
  crown: { kind: 'mansard', height: MANSARD_H, inset: MANSARD_INSET, colour: hex(ROOF) },
})
