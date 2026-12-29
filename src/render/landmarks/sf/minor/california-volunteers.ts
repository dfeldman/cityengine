/**
 * The CALIFORNIA VOLUNTEERS MEMORIAL (Douglas Tilden, sculptor, Willis Polk, pedestal; 1906), Market and Dolores
 * (SF_MINOR_MONUMENTS.md S4, 2026-12-12). PEDESTAL ONLY: the winged horse rearing with Victory on its back (sword and
 * flag) and the volunteer soldier below is the Modly GLB sf-volunteers-group, attached in
 * public/landmarks/san-francisco-statues.json at VOLUNTEERS.top. Read from the Commons photographs (Category:California
 * Volunteers by Douglas Tilden: 2013 - 1 to 4, San Francisco (35577060103).jpg), scaled against the pedestal's width, so
 * to ~15%: a granite curb step, a moulded base, an oblong die with the inscription on the front and carved scrolls at the
 * corners, a moulded cornice and the top slab. Market Street slopes here: the courses start under the lowest corner's
 * ground and the top is level, over the ground at the middle (fit.groundAt). The facing (bearing) is a guess: in the
 * photographs the lettered front shows the group side-on, the horse to the left, as the GLB's own front does.
 * Frame: +x east, +z north; drawn facing +z and turned to `bearing`.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

const GRANITE: Rgb = [0.68, 0.67, 0.63]
const GRANITE_DARK: Rgb = [0.58, 0.57, 0.53]

/** tunables, metres */
export const VOLUNTEERS = {
  /** compass bearing the lettered front faces (guess: north-east, down Market) */
  bearing: 45,
  /** courses, over the ground at the middle: half width (x, across the front), half depth (z), top */
  courses: [
    { hx: 2.1, hz: 1.8, top: 0.25, dark: true },  // curb step
    { hx: 1.85, hz: 1.55, top: 0.7 },             // moulded base
    { hx: 1.7, hz: 1.4, top: 0.9 },               // its upper moulding
    { hx: 1.5, hz: 1.2, top: 2.6 },               // the die
    { hx: 1.62, hz: 1.32, top: 2.8 },             // bed moulding
    { hx: 1.75, hz: 1.45, top: 3.05 },            // the cornice
    { hx: 1.6, hz: 1.3, top: 3.3 },               // the top slab
  ] as { hx: number; hz: number; top: number; dark?: boolean }[],
  /** the inscription panel on the die's front: centre y, half width, half height */
  panel: { y: 1.8, hx: 0.85, hy: 0.6 },
  /** the corner scrolls: half size and the y span */
  scroll: { r: 0.2, y0: 1.1, y1: 2.55 },
  /** the group's foot (the top slab's top): where sf-volunteers-group is attached */
  top: 3.3,
}

export function volunteersPedestal(out: MeshBuilder, fit: Fit): void {
  const V = VOLUNTEERS
  const g = surfaceTag('granite')
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const c0 = V.courses[0]
  const lowest = Math.min(...[[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([sx, sz]) => ground(sx * c0.hx, sz * c0.hz)))
  const part = new MeshBuilder()
  let y = lowest - y0 - 0.3      // under the lowest corner
  for (const c of V.courses) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.dark ? GRANITE_DARK : GRANITE, g)
    y = c.top
  }
  const die = V.courses[3]
  box(part, 0, V.panel.y, die.hz + 0.01, V.panel.hx, V.panel.hy, 0.02, GRANITE_DARK, g)
  const s = V.scroll
  for (const sx of [-1, 1]) for (const sz of [-1, 1]) {
    box(part, sx * (die.hx + s.r * 0.4), (s.y0 + s.y1) / 2, sz * (die.hz + s.r * 0.4), s.r, (s.y1 - s.y0) / 2, s.r, GRANITE, g)
  }
  const m = new MeshBuilder()
  rotated(m, part, (V.bearing * Math.PI) / 180)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}
