/**
 * Pedestals of the standing bronzes in Golden Gate Park near the Music Concourse and the Rhododendron Dell
 * (SF_MINOR_MONUMENTS.md A8 Robert Burns, A9 Robert Emmet, A11 Chaplain McKinnon; 2026-12-12). PEDESTALS ONLY: the
 * figures are Modly GLBs (sf-burns, sf-emmet, sf-mckinnon) attached in public/landmarks/san-francisco-statues.json at
 * each table entry's `top`. Read from the Commons photographs (Category:Robert Burns by Melvin Earl Cummings 01–08;
 * Robert Emmet by Jerome Connor (San Francisco) DSC05264/05268; Chaplain William D. McKinnon by John MacQuarrie
 * DSC05376 and Statue of William D. McKinnon.jpg), scaled against the figures, so to ~15%. Facings are guesses.
 * Burns: three steps, a base, the die lettered BURNS with a wreath, a cornice, a plinth. Emmet: one lettered granite
 * block on a low step. McKinnon: three square steps, a tall lettered die, a cap.
 * Frame: +x east, +z north; courses square to the front (+z) and turned so the front faces `bearing`.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

type Course = { hx: number; hz: number; top: number; dark?: boolean }
type Spec = {
  bearing: number; stone: Rgb; dark: Rgb; courses: Course[]
  /** a panel on the front of course `on`: centre y, half width, half height, colour (the lettering or the wreath) */
  panels: { on: number; y: number; hx: number; hy: number; c: Rgb }[]
  top: number
}

/** tunables, metres: courses as half width (x, across the front), half depth (z), top over the middle's ground */
export const GGP_PEDESTALS: Record<'burns' | 'emmet' | 'mckinnon', Spec> = {
  burns: {
    bearing: 180,   // guess
    stone: [0.8, 0.78, 0.73], dark: [0.7, 0.68, 0.64],
    courses: [
      { hx: 2.3, hz: 2.3, top: 0.22, dark: true }, { hx: 2.0, hz: 2.0, top: 0.44, dark: true }, { hx: 1.7, hz: 1.7, top: 0.66, dark: true },
      { hx: 1.35, hz: 1.35, top: 1.3 },    // base
      { hx: 1.15, hz: 1.15, top: 3.2 },    // the die
      { hx: 1.3, hz: 1.3, top: 3.5 },      // cornice
      { hx: 0.95, hz: 0.95, top: 4.1 },    // the plinth under the figure
    ],
    panels: [{ on: 4, y: 2.75, hx: 0.6, hy: 0.16, c: [0.62, 0.6, 0.56] }, { on: 4, y: 2.1, hx: 0.5, hy: 0.4, c: [0.7, 0.68, 0.63] }],
    top: 4.1,
  },
  emmet: {
    bearing: 0,     // guess: north, to the Music Concourse's drive
    stone: [0.78, 0.77, 0.73], dark: [0.68, 0.67, 0.63],
    courses: [
      { hx: 0.95, hz: 0.95, top: 0.15, dark: true },
      { hx: 0.75, hz: 0.75, top: 1.55 },   // the lettered block
      { hx: 0.8, hz: 0.8, top: 1.65 },     // its top
    ],
    panels: [{ on: 1, y: 0.95, hx: 0.5, hy: 0.35, c: [0.66, 0.65, 0.61] }],
    top: 1.65,
  },
  mckinnon: {
    bearing: 90,    // guess
    stone: [0.8, 0.79, 0.75], dark: [0.7, 0.69, 0.65],
    courses: [
      { hx: 1.9, hz: 1.9, top: 0.25, dark: true }, { hx: 1.55, hz: 1.55, top: 0.5, dark: true },
      { hx: 1.15, hz: 1.15, top: 0.95 },   // base
      { hx: 0.95, hz: 0.95, top: 2.75 },   // the lettered die
      { hx: 1.05, hz: 1.05, top: 2.95 },   // cap
    ],
    panels: [{ on: 3, y: 2.2, hx: 0.6, hy: 0.4, c: [0.68, 0.67, 0.63] }],
    top: 2.95,
  },
}

function pedestal(out: MeshBuilder, fit: Fit, P: Spec): void {
  const g = surfaceTag('granite')
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const c0 = P.courses[0]
  const lowest = Math.min(...[[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([sx, sz]) => ground(sx * c0.hx, sz * c0.hx)))
  const part = new MeshBuilder()
  let y = lowest - y0 - 0.3
  for (const c of P.courses) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.dark ? P.dark : P.stone, g)
    y = c.top
  }
  for (const p of P.panels) box(part, 0, p.y, P.courses[p.on].hz + 0.015, p.hx, p.hy, 0.02, p.c, g)
  const m = new MeshBuilder()
  rotated(m, part, (P.bearing * Math.PI) / 180)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}

export function burnsPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, GGP_PEDESTALS.burns) }
export function emmetPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, GGP_PEDESTALS.emmet) }
export function mckinnonPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, GGP_PEDESTALS.mckinnon) }
