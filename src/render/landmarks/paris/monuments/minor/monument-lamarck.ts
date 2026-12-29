import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { plaque } from './monument-kit.ts'

/*
 * LE MONUMENT À LAMARCK (Léon Fagel, 1909; Jardin des Plantes by the place Valhubert gate; Wikidata Q18177095; OSM way
 * 83976069, 3.0 × 3.2 m): a seated bronze Lamarck (Modly `lamarck-fagel-statue`, attached in paris-statues.json at
 * STATUE_AT) on a tall limestone pedestal: a broad low step, a moulded plinth, a shaft with the bas-relief panels (the
 * blind old Lamarck with his daughter Cornélie on the back, the dedication on the front), a cornice. Frame: −z the
 * front (toward the gate, bearing ~68°), x across, y up from the ground (G). Heights by eye off Commons photos (people
 * beside it), widths from the OSM footprint; not surveyed.
 */
export const HX = 1.6
export const HZ = 1.6

// tunables (metres; half-widths)
const STEP_HW = 1.55, STEP_H = 0.4                      // the broad step on the OSM footprint
const PLINTH_HW = 1.1, PLINTH_H = 0.75                  // moulded plinth
const SHAFT_HW = 0.88, SHAFT_H = 1.55                   // the panelled shaft
const CORN_HW = 1.0, CORN_H = 0.38                      // cornice
const CAP_HW = 0.82, CAP_H = 0.12                       // bronze-green plate under the figure
const MOULD = 0.06                                      // moulding bands proud of the block
const PANEL_IN = 0.14, PANEL_DEPTH = 0.03               // relief panels: margin and depth
export const STATUE_AT: [number, number, number] = [0, G + STEP_H + PLINTH_H + SHAFT_H + CORN_H + CAP_H, 0]

const STONE: Rgb = hex('#d5ccb6')
const RELIEF: Rgb = hex('#c4baa2')
const BRONZE: Rgb = hex('#4e6656')

function square(q: MeshBuilder, hw: number, y0: number, y1: number, c: Rgb): void {
  block(q, -hw, hw, -hw, hw, y0, y1, c)
}

function draw(q: MeshBuilder): void {
  let y = G
  square(q, STEP_HW, y, y + STEP_H, shade(STONE, 0.9)); y += STEP_H
  square(q, PLINTH_HW + MOULD, y, y + 0.14, shade(STONE, 0.95))
  square(q, PLINTH_HW, y, y + PLINTH_H, STONE)
  square(q, PLINTH_HW + MOULD * 0.6, y + PLINTH_H - 0.1, y + PLINTH_H, shade(STONE, 0.94)); y += PLINTH_H
  const s0 = y
  square(q, SHAFT_HW, y, y + SHAFT_H, STONE)
  // relief panels on all four faces (shallow carving stays procedural)
  const pw = SHAFT_HW - PANEL_IN, p0 = s0 + 0.18, p1 = s0 + SHAFT_H - 0.14
  for (const f of [-1, 1]) {
    block(q, -pw, pw, f * SHAFT_HW - (f < 0 ? PANEL_DEPTH : 0), f * SHAFT_HW + (f > 0 ? PANEL_DEPTH : 0), p0, p1, RELIEF)
    block(q, f * SHAFT_HW - (f < 0 ? PANEL_DEPTH : 0), f * SHAFT_HW + (f > 0 ? PANEL_DEPTH : 0), -pw, pw, p0, p1, RELIEF)
  }
  y += SHAFT_H
  square(q, SHAFT_HW + MOULD, y - 0.08, y, shade(STONE, 0.93))
  square(q, CORN_HW, y, y + CORN_H, shade(STONE, 0.97))
  square(q, CORN_HW + MOULD, y + CORN_H - 0.12, y + CORN_H, shade(STONE, 0.92)); y += CORN_H
  square(q, CAP_HW, y, y + CAP_H, BRONZE)
  // the dedication on the front panel, the plinth's name band
  plaque(q, { x: 0, z: -SHAFT_HW - PANEL_DEPTH - 0.002, y0: s0 + 0.3, w: 1.0, h: 0.5, panel: RELIEF, letters: shade(STONE, 0.45), lines: [0.6, 0.85, 0.7, 0.4] })
  plaque(q, { x: 0, z: -PLINTH_HW - 0.002, y0: G + STEP_H + 0.28, w: 1.2, h: 0.22, panel: STONE, letters: shade(STONE, 0.45), lines: [0.6] })
}

export function monumentLamarck(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
