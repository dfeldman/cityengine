import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, hex, shade, prism } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'

/*
 * MONUMENT AUX MORTS DE LA GUERRE DE 1870 (place de Fontenoy, Paris 7e; Wikidata Q23640002; OSM way 68906600, a ~4.8 m
 * square): a pale stone obelisk on a stepped base. Frame: x/z the way's square axes, y up from the ground (G). No
 * dimensions are written anywhere; the base is the OSM footprint and the heights below are estimates (tunable), a
 * stand-in until a photo says otherwise.
 */
export const HX = 2.4
export const HZ = 2.35

// tunables (metres)
const STEP_H = 0.18, STEPS = 2, STEP_IN = 0.3            // the stepped foot: each step this high, this much narrower
const DIE_HW = 1.05, DIE_H = 1.5                         // the square die the shaft stands on (half width, height)
const SHAFT_HW0 = 0.62, SHAFT_HW1 = 0.34, SHAFT_H = 5.2  // the obelisk shaft, narrowing upward
const TIP_H = 0.55                                       // its pyramidion
const STONE: Rgb = hex('#c4bfb2')

function draw(q: MeshBuilder): void {
  const y = (v: number): number => G + v
  let h = 0
  for (let i = 0; i < STEPS; i++) {
    const hw = HX - 0.1 - i * STEP_IN
    block(q, -hw, hw, -hw, hw, y(h), y(h + STEP_H), shade(STONE, 0.95 - i * 0.02))
    h += STEP_H
  }
  block(q, -DIE_HW, DIE_HW, -DIE_HW, DIE_HW, y(h), y(h + DIE_H), STONE)
  block(q, -DIE_HW - 0.08, DIE_HW + 0.08, -DIE_HW - 0.08, DIE_HW + 0.08, y(h + DIE_H), y(h + DIE_H + 0.16), shade(STONE, 0.92))
  h += DIE_H + 0.16
  const s = Math.SQRT2
  prism(q, 0, 0, y(h), y(h + SHAFT_H), SHAFT_HW0 * s, 4, STONE, undefined, SHAFT_HW1 * s, true, Math.PI / 4)
  h += SHAFT_H
  prism(q, 0, 0, y(h), y(h + TIP_H), SHAFT_HW1 * s, 4, shade(STONE, 0.96), undefined, 0.02, true, Math.PI / 4)
}

export function monument1870Fontenoy(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
