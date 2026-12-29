/**
 * The GOETHE–SCHILLER MONUMENT (1901; a bronze cast of Ernst Rietschel's 1857 Weimar group, given by the German societies of
 * California), Golden Gate Park, by the Music Concourse's north-east corner (SF_MINOR_MONUMENTS.md S2, 2026-12-12).
 * PEDESTAL ONLY: the pair is the Modly GLB sf-goethe-schiller, attached in public/landmarks/san-francisco-statues.json at
 * GOETHE_SCHILLER.top. Read from the Commons photographs (Category:Goethe-Schiller Monument (San Francisco): DSC05346/49/52,
 * "Statues of Goethe and Schiller-Golden gate Park-San Francisco.jpg", the postcard), scaled against the ~3.6 m figures, so
 * all to ~10–15%: a low paved step; a polished red granite pedestal — a moulded foot, the die lettered GOETHE · SCHILLER on
 * the front, a moulded cornice — and the group's bronze ground plate. Facing (bearing, towards the Concourse) is a guess:
 * no photograph is geotagged. Frame: +x east, +z north; drawn facing +z and turned to `bearing`.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

const RED_GRANITE: Rgb = [0.56, 0.34, 0.3]
const RED_DARK: Rgb = [0.48, 0.29, 0.26]
const PAVING: Rgb = [0.62, 0.6, 0.56]
const BRONZE: Rgb = [0.22, 0.24, 0.2]

/** tunables, metres: half widths (x, across the front) and half depths (z) of each course, and its top */
export const GOETHE_SCHILLER = {
  /** compass bearing the pair faces (guess: south-west, into the Music Concourse) */
  bearing: 235,
  step: { hx: 2.7, hz: 2.1, top: 0.2 },
  foot: { hx: 1.95, hz: 1.4, top: 0.55 },
  footMould: { hx: 1.85, hz: 1.3, top: 0.7 },
  die: { hx: 1.65, hz: 1.1, top: 2.95 },
  bed: { hx: 1.78, hz: 1.23, top: 3.1 },
  cornice: { hx: 1.95, hz: 1.4, top: 3.4 },
  plate: { hx: 1.35, hz: 0.85, top: 3.5 },
  /** lettering band on the front of the die: centre y, half width, half height */
  letters: { y: 2.45, hx: 1.1, hy: 0.09 },
  /** the figures' feet (the plate's top): where sf-goethe-schiller is attached */
  top: 3.5,
}

export function goetheSchillerPedestal(out: MeshBuilder, fit: Fit): void {
  void fit
  const G = GOETHE_SCHILLER
  const g = surfaceTag('granite'), m = surfaceTag('metal')
  const part = new MeshBuilder()
  let y = -0.3      // a little below ground, for a slope
  const course = (c: { hx: number; hz: number; top: number }, col: Rgb, tag = g): void => {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, col, tag)
    y = c.top
  }
  course(G.step, PAVING)
  course(G.foot, RED_DARK)
  course(G.footMould, RED_GRANITE)
  course(G.die, RED_GRANITE)
  course(G.bed, RED_GRANITE)
  course(G.cornice, RED_DARK)
  course(G.plate, BRONZE, m)
  // the gilt-less incised names read as a dark band on the polished front
  box(part, 0, G.letters.y, G.die.hz + 0.005, G.letters.hx, G.letters.hy, 0.01, RED_DARK, g)
  rotated(out, part, (G.bearing * Math.PI) / 180)
}
