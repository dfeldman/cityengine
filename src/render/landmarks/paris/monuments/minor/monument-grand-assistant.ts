import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'

/*
 * LE GRAND ASSISTANT (Max Ernst, 1967, cast 1974; Centre Pompidou's, rue Rambuteau at the rue Brantôme corner; OSM node
 * 11177101369, Wikidata Q3223171): the winged bronze figure (Modly `grand-assistant-ernst`, attached in paris-statues.json
 * at STATUE_AT) high on a square pillar of stacked rough slate slabs, each course a little offset from the last. Read off
 * a Panoramax frame (2024, ~15 m, a passer-by for scale): pillar ~1.1 m square and ~4.1 m tall, figure ~1.6 m, by eye.
 * Frame: −z the street front, x across, y up from the ground (G).
 */
export const HX = 0.75
export const HZ = 0.75

// tunables (metres)
const PILLAR_HW = 0.55, PILLAR_H = 4.1   // the slate pillar
const COURSE = 0.1                       // slab thickness
const JIT = 0.035                        // how far a slab sits out of line
const CAP_HW = 0.5, CAP_H = 0.06         // the flat top slab under the bronze
export const STATUE_AT: [number, number, number] = [0, G + PILLAR_H + CAP_H, 0]

const SLATE: Rgb = hex('#5d5f5a')

function draw(q: MeshBuilder): void {
  const n = Math.round(PILLAR_H / COURSE)
  for (let i = 0; i < n; i++) {
    // deterministic per-course jitter: offsets and a slight size change
    const a = Math.sin(i * 12.9898) * 43758.5453, b = Math.sin(i * 78.233) * 12345.678, s = Math.sin(i * 3.7) * 0.5 + 0.5
    const ox = (a - Math.floor(a) - 0.5) * 2 * JIT, oz = (b - Math.floor(b) - 0.5) * 2 * JIT
    const hw = PILLAR_HW - 0.02 + s * 0.03
    const y0 = G + i * COURSE, y1 = y0 + COURSE - 0.012
    block(q, ox - hw, ox + hw, oz - hw, oz + hw, y0, y1, shade(SLATE, 0.85 + 0.2 * s))
    // the dark joint between courses
    block(q, -PILLAR_HW + 0.05, PILLAR_HW - 0.05, -PILLAR_HW + 0.05, PILLAR_HW - 0.05, y1, y0 + COURSE, shade(SLATE, 0.55))
  }
  block(q, -CAP_HW, CAP_HW, -CAP_HW, CAP_HW, G + PILLAR_H, G + PILLAR_H + CAP_H, shade(SLATE, 0.9))
}

export function monumentGrandAssistant(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
