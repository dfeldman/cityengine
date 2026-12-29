/**
 * The two EQUESTRIAN statues by Anna Hyatt Huntington on the lawns in front of the Legion of Honor, Lincoln Park
 * (SF_MINOR_MONUMENTS.md A2, A3, 2026-12-12): EL CID CAMPEADOR (1927, a cast of the Hispanic Society's) and JEANNE D'ARC
 * (1922, the Riverside Drive design). PEDESTALS ONLY: the riders are the Modly GLBs sf-el-cid and sf-jeanne-darc,
 * attached `draped` in public/landmarks/san-francisco-statues.json at each pedestal's `top`.
 * OSM maps each pedestal's lower step as a way (El Cid w393275338, 5.1 x 2.8 m, long axis bearing 50; Jeanne w393275322,
 * 4.6 x 2.9 m, bearing 139); the courses above it are read off the Commons photographs (El Cid DSC09241/09243: a white
 * limestone die on two steps; Jeanne: only backlit photos, a dark plain block under a wider cap), so heights to ~15%.
 * The lawn slopes: the courses start under the lowest corner's ground and the top is level over the ground at the middle.
 * Frame: +x east, +z north; drawn with its long axis along x (the horse's length) and turned to `bearing`, the
 * compass bearing the horse faces.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

type Course = { hx: number; hz: number; top: number; dark?: boolean }
type Pedestal = { bearing: number; surface: 'stucco' | 'granite'; stone: Rgb; dark: Rgb; courses: Course[]; top: number }

/** tunables, metres: courses as half length (x, along the horse), half width (z), top over the middle's ground */
export const LEGION_EQUESTRIANS: Record<'elCid' | 'jeanne', Pedestal> = {
  elCid: {
    bearing: 230,        // guess: side-on to the Golden Gate in Saylor's photo, the horse to the west
    surface: 'stucco',   // smooth pale limestone, as legion.ts's walls
    stone: [0.86, 0.85, 0.8],
    dark: [0.78, 0.77, 0.72],
    courses: [
      { hx: 2.55, hz: 1.4, top: 0.3, dark: true },  // OSM's step
      { hx: 2.3, hz: 1.2, top: 0.62 },              // second step, moulded
      { hx: 2.05, hz: 1.0, top: 0.8 },              // base moulding
      { hx: 1.95, hz: 0.92, top: 2.55 },            // the die
      { hx: 2.08, hz: 1.02, top: 2.75 },            // the cap's moulding
      { hx: 2.0, hz: 0.96, top: 2.9 },              // the cap
    ],
    top: 2.9,
  },
  jeanne: {
    bearing: 319,        // guess: along OSM's long axis, toward the Legion's court road
    surface: 'stucco',   // pale like El Cid's (the backlit photos hide its colour; dark granite read navy blue)
    stone: [0.8, 0.78, 0.74],
    dark: [0.72, 0.7, 0.66],
    courses: [
      { hx: 2.3, hz: 1.45, top: 0.3, dark: true },  // OSM's step
      { hx: 2.05, hz: 1.2, top: 0.6 },              // base course
      { hx: 1.85, hz: 1.0, top: 2.6 },              // the die
      { hx: 2.02, hz: 1.15, top: 2.85 },            // the wider cap
      { hx: 1.9, hz: 1.05, top: 3.0 },              // its top
    ],
    top: 3.0,
  },
}

function pedestal(out: MeshBuilder, fit: Fit, P: Pedestal): void {
  const g = surfaceTag(P.surface)
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const c0 = P.courses[0]
  const lowest = Math.min(...[[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([sx, sz]) => ground(sx * c0.hx, sz * c0.hx)))   // (a square round the turned step)
  const part = new MeshBuilder()
  let y = lowest - y0 - 0.3      // under the lowest corner
  for (const c of P.courses) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.dark ? P.dark : P.stone, g)
    y = c.top
  }
  const m = new MeshBuilder()
  // the horse's length along x faces +x; rotated() turns +z to the bearing, so turn by bearing - 90
  rotated(m, part, ((P.bearing - 90) * Math.PI) / 180)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}

export function elCidPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, LEGION_EQUESTRIANS.elCid) }
export function jeanneDarcPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, LEGION_EQUESTRIANS.jeanne) }
