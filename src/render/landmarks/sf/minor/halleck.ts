/**
 * The HENRY W. HALLECK statue (Carl H. Conrads, granite, 1886; moved to Golden Gate Park), south of JFK Drive by the
 * Conservatory (SF_MINOR_MONUMENTS.md S5, 2026-12-12). PEDESTAL ONLY: the standing general in his cloak, arms folded, is
 * the Modly GLB sf-halleck, attached in public/landmarks/san-francisco-statues.json at HALLECK.top. Read from the Commons
 * photographs (Category:Henry Wager Halleck by Carl H. Conrads, 01–06), scaled against a ~2.6 m figure, so to ~10–15%:
 * two grey granite steps, a base block with a moulded top, a tall square die (lettered HALLECK on the front), a carved
 * band under the cap, the cap. Square in plan; the facing (bearing, towards JFK Drive) is a guess: no photo is geotagged.
 * Frame: +x east, +z north; drawn facing +z and turned to `bearing`.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

const GRANITE: Rgb = [0.76, 0.75, 0.7]
const GRANITE_DARK: Rgb = [0.68, 0.67, 0.62]

/** tunables, metres: half width of each square course and its top */
export const HALLECK = {
  /** compass bearing the figure faces (guess: north, to JFK Drive) */
  bearing: 10,
  courses: [
    { h: 1.05, top: 0.3, dark: true },    // lower step
    { h: 0.85, top: 0.55, dark: true },   // upper step
    { h: 0.72, top: 0.95 },               // base block
    { h: 0.64, top: 1.1 },                // its moulded top
    { h: 0.55, top: 2.5 },                // the die
    { h: 0.6, top: 2.72 },                // the carved band
    { h: 0.68, top: 2.98 },               // the cap
  ] as { h: number; top: number; dark?: boolean }[],
  /** the name panel on the die's front: centre y, half width, half height */
  panel: { y: 2.1, hx: 0.38, hy: 0.22 },
  /** the figure's feet (the cap's top): where sf-halleck is attached */
  top: 2.98,
}

export function halleckPedestal(out: MeshBuilder, fit: Fit): void {
  void fit
  const H = HALLECK
  const g = surfaceTag('granite')
  const part = new MeshBuilder()
  let y = -0.3      // a little below ground, for a slope
  for (const c of H.courses) {
    box(part, 0, (y + c.top) / 2, 0, c.h, (c.top - y) / 2, c.h, c.dark ? GRANITE_DARK : GRANITE, g)
    y = c.top
  }
  box(part, 0, H.panel.y, 0.55 + 0.01, H.panel.hx, H.panel.hy, 0.02, GRANITE_DARK, g)
  rotated(out, part, (H.bearing * Math.PI) / 180)
}
