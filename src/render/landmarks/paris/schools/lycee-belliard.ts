/**
 * Lycée des métiers de l'hôtellerie Belliard, 135 rue Belliard, Paris 18e (OSM way 77670181, amenity=school, no
 * building:levels tag, centre 48.89604, 2.33437). A 7-node outline roughly 33 m x 40 m; the loader fits it as
 * `fit.ring`, and `tower` extrudes it with punched windows and a zinc roof. Every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { tower } from '../../tower.ts'

const STOREYS = 5            // no OSM tag: default of 5
const GROUND_H = 4.0         // taller ground floor: entrance, restaurant school
const FLOOR_H = 3.2          // upper storeys
const ROOF_H = 2.6           // zinc attic roof above the eaves
const ROOF_INSET = 2.0       // how far the roof is drawn in from the eaves
const BAY = 3.2              // window pitch along the wall
const SOLID = 0.48           // fraction of wall left solid between windows
const WALL = '#d8ccb2'       // buff stone
const BASE_WALL = '#b5a78c'  // darker ground-floor course
const GLASS = '#3b444b'
const ROOF = '#6b7176'       // zinc grey
const CORNICE_DEPTH = 0.35

const HEIGHT = GROUND_H + (STOREYS - 1) * FLOOR_H

export const lyceeBelliard = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: GROUND_H, face: { kind: 'punched', wall: hex(BASE_WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID * 0.8, floor: GROUND_H, depth: 0.3, material: 'stucco' } },
  tiers: [{
    to: 1,
    face: { kind: 'punched', wall: hex(WALL), glass: hex(GLASS), pitch: BAY, solid: SOLID, floor: FLOOR_H, depth: 0.25, material: 'stucco' },
    cornice: { depth: CORNICE_DEPTH, colour: hex(BASE_WALL) },
  }],
  crown: { kind: 'mansard', height: ROOF_H, inset: ROOF_INSET, colour: hex(ROOF) },
})
