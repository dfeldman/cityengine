import { MeshBuilder } from '../../../buildings.ts'
import { box, type Rgb } from '../../../models.ts'
import { band, archesOn, ring, walls, FIXED, type P2 } from '../monuments/common.ts'
import { shade } from '../../kit.ts'
import type { Fit } from '../../fit.ts'
import { fitted } from '../palaces/common.ts'

/**
 * Ancienne porcelainerie de Clignancourt (Paris 18e; monument historique, inscribed 1965, PA00086756). OSM holds it only
 * as a node (man_made=works, wikidata Q3287044), so the plan is the nearest untagged building outline, 11 m from the node
 * (a cadastre way, building=apartments, no building:levels). Plan below in metres east/north of the outline's centre
 * (osmium on the local extract, 2026-12-07). The brick-and-stone works front is drawn as a plain tall block with banded
 * storeys, round-headed windows, a cornice and a brick chimney.
 */
const STOREYS = 5            // OSM gives no building:levels for this way; 5 matches the neighbouring cadastre blocks
const STOREY_H = 3.2         // floor to floor, m
const GROUND_H = 4.0         // the tall ground floor (workshops)
const WIN_W = 1.1            // window width
const WIN_H = 1.9            // window height
const WIN_PITCH = 3.2        // bay spacing along a wall
const CORNICE_H = 0.5        // cornice depth and height
const PARAPET_H = 0.9        // roof-edge parapet
const CHIMNEY_X = 3.5        // chimney position in the model frame
const CHIMNEY_Z = 3.0
const CHIMNEY_R = 0.9        // half-width of the chimney shaft
const CHIMNEY_H = 14         // chimney height above the roof
const MIN_WALL = 3           // shortest wall that gets windows

const BRICK: Rgb = [0.62, 0.34, 0.26]
const STONE: Rgb = [0.74, 0.7, 0.62]
const GLASS: Rgb = [0.2, 0.23, 0.27]
const ROOF: Rgb = [0.3, 0.3, 0.32]

const RAW = [
  -13.7, -12.5, 8.1, -14.2, 9.3, -4.7, -2.2, -4.0, -1.0, 9.2, 1.9, 9.0, 1.5, 2.3, 3.5, 2.2, 3.1, -2.5, 7.8, -2.7, 8.0, 0.2,
  9.9, 0.1, 11.7, 14.7, 3.0, 15.1, -5.1, 15.5, -6.0, -1.5, -6.5, -1.4, -7.1, -6.4, -12.9, -6.1,
]
const BX0 = -13.7, BX1 = 11.7, BZ0 = -14.2, BZ1 = 15.5
/** the design half-extents (outline's bounding box), the plan recentred on it */
const HX = (BX1 - BX0) / 2
const HZ = (BZ1 - BZ0) / 2
const PLAN: P2[] = ring(RAW.map((v, i) => (i % 2 === 0 ? v - (BX0 + BX1) / 2 : v - (BZ0 + BZ1) / 2)))

const HEIGHT = GROUND_H + (STOREYS - 1) * STOREY_H

export function porcelaineriesClignancourt(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, (q) => draw(q))
}

function draw(out: MeshBuilder): void {
  walls(out, PLAN, 0, HEIGHT, BRICK, ROOF)
  band(out, PLAN, 0, 0.6, 0.15, STONE)                                  // plinth
  for (let s = 1; s < STOREYS; s++) band(out, PLAN, GROUND_H + (s - 1) * STOREY_H - 0.15, 0.3, 0.1, shade(STONE, 0.95))
  band(out, PLAN, HEIGHT - CORNICE_H, CORNICE_H, 0.35, STONE)           // cornice
  band(out, PLAN, HEIGHT, PARAPET_H, 0.0, shade(BRICK, 0.9))             // parapet
  archesOn(out, PLAN, 0.8, WIN_W + 0.4, GROUND_H - 1.4, WIN_PITCH, GLASS, MIN_WALL)
  for (let s = 1; s < STOREYS; s++) {
    archesOn(out, PLAN, GROUND_H + (s - 1) * STOREY_H + 0.7, WIN_W, WIN_H, WIN_PITCH, GLASS, MIN_WALL)
  }
  box(out, CHIMNEY_X, HEIGHT + CHIMNEY_H / 2, CHIMNEY_Z, CHIMNEY_R, CHIMNEY_H / 2, CHIMNEY_R, shade(BRICK, 0.85), FIXED)
  box(out, CHIMNEY_X, HEIGHT + CHIMNEY_H, CHIMNEY_Z, CHIMNEY_R + 0.2, 0.25, CHIMNEY_R + 0.2, STONE, FIXED)
}
