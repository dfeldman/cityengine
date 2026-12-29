/**
 * SIMÓN BOLÍVAR (equestrian, cast after Adamo Tadolini's Lima statue; given by Venezuela, 1984), Fulton Street in the
 * Civic Center (SF_MINOR_MONUMENTS.md A5, OSM n411095145, Q15717078; 2026-12-12). PEDESTAL ONLY: the rearing horse and
 * the Liberator are the Modly GLB sf-bolivar, attached in public/landmarks/san-francisco-statues.json at BOLIVAR.top.
 * Read from the Commons photographs (2017 Simon Bolivar Memorial United Nations Plaza.jpg, Simon Bolivar statue, San
 * Francisco (6000548453).jpg), scaled against the people sitting on its steps, so to ~15%: three wide granite steps, a
 * base course, the grey granite die with bronze plaques on its long faces and the arms on the front, a cornice, the cap.
 * Frame: +x east, +z north; drawn with the horse's length along x and turned so +x faces `bearing`.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

const GRANITE: Rgb = [0.64, 0.63, 0.6]
const GRANITE_DARK: Rgb = [0.56, 0.55, 0.52]
const BRONZE: Rgb = [0.24, 0.22, 0.18]

/** tunables, metres: courses as half length (x, along the horse), half width (z), top over the middle's ground */
export const BOLIVAR = {
  /** compass bearing the horse faces (guess: east, down Fulton Street to UN Plaza) */
  bearing: 90,
  courses: [
    { hx: 3.5, hz: 2.7, top: 0.22, dark: true },  // steps
    { hx: 3.1, hz: 2.3, top: 0.44, dark: true },
    { hx: 2.7, hz: 1.9, top: 0.66, dark: true },
    { hx: 2.2, hz: 1.45, top: 1.0 },              // base course
    { hx: 2.0, hz: 1.25, top: 2.85 },             // the die
    { hx: 2.15, hz: 1.4, top: 3.1 },              // cornice
    { hx: 2.05, hz: 1.3, top: 3.25 },             // cap
  ] as { hx: number; hz: number; top: number; dark?: boolean }[],
  /** bronze plaques on the die's long faces (two each side): centre y, half width, half height, centre x */
  plaque: { y: 1.95, hx: 0.42, hy: 0.6, x: 0.9 },
  /** the arms on the die's front (+x) end: centre y, half size */
  arms: { y: 2.0, r: 0.35 },
  /** the horse's hooves (the cap's top): where sf-bolivar is attached */
  top: 3.25,
}

export function bolivarPedestal(out: MeshBuilder, fit: Fit): void {
  const B = BOLIVAR
  const g = surfaceTag('granite')
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const c0 = B.courses[0]
  const lowest = Math.min(...[[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([sx, sz]) => ground(sx * c0.hx, sz * c0.hx)))
  const part = new MeshBuilder()
  let y = lowest - y0 - 0.3
  for (const c of B.courses) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.dark ? GRANITE_DARK : GRANITE, g)
    y = c.top
  }
  const die = B.courses[4]
  const P = B.plaque
  const metal = surfaceTag('metal')
  for (const sz of [-1, 1]) for (const sx of [-1, 1]) box(part, sx * P.x, P.y, sz * (die.hz + 0.02), P.hx, P.hy, 0.025, BRONZE, metal)
  box(part, die.hx + 0.03, B.arms.y, 0, 0.03, B.arms.r * 1.2, B.arms.r, BRONZE, metal)
  const m = new MeshBuilder()
  rotated(m, part, ((B.bearing - 90) * Math.PI) / 180)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}
