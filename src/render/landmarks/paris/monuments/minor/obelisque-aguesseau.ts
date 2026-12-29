import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { beam, block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { obelisk, plaque } from './monument-kit.ts'

/*
 * L'OBELISQUE D'AGUESSEAU (place de l'Église-d'Auteuil, Paris 16e; Wikidata Q22922266, MH 1929; 1753, the tomb of the
 * chancellor Henri François d'Aguesseau and his wife, restored 1800): a slim red-marble obelisk with a small iron cross on
 * its tip, on a pale limestone pedestal (moulded foot, a die with an inscribed plaque on each face, a cornice, then a short
 * shouldered block under the shaft). It stands in a small railed garden. Not measured: heights are scaled by eye off
 * Commons "Monument Aguesseau - Paris XVI - 2025-09-15 - 1" and "Paris Auteuil Obélisque 590" against cars and the railing
 * (total ~12 m, pedestal ~4.4 m). Procedural only (no sculpture). Frame: −z the front, x across, y up from G.
 */
export const HX = 3.4
export const HZ = 3.4

const STONE: Rgb = hex('#d3cdbf')
const MARBLE: Rgb = hex('#a9786c')   // pinkish-red marble shaft
const IRON: Rgb = hex('#2e2d2b')

const STEP_HW = 1.35, STEP_H = 0.22          // one low step at the foot
const FOOT_HW = 1.12, FOOT_H = 0.75          // the moulded foot block
const DIE_HW = 0.92, DIE_H = 2.25            // the inscribed die
const CORN_HW = 1.08, CORN_H = 0.32          // cornice
const SHOULDER = [[0.78, 0.5], [0.66, 0.38]] as const   // [half-width, height]: blocks stepping in under the shaft
const OBE_H = 6.9, OBE_W0 = 0.86, OBE_W1 = 0.46, OBE_TIP = 0.42
const CROSS_H = 0.75, CROSS_ARM = 0.38, CROSS_T = 0.05
const RAIL_HW = 3.2, RAIL_H = 0.95, RAIL_PITCH = 0.14   // low railing round the garden square

function draw(q: MeshBuilder): void {
  let y = G
  block(q, -STEP_HW, STEP_HW, -STEP_HW, STEP_HW, y, y + STEP_H, shade(STONE, 0.86)); y += STEP_H
  block(q, -FOOT_HW, FOOT_HW, -FOOT_HW, FOOT_HW, y, y + FOOT_H, shade(STONE, 0.94))
  block(q, -FOOT_HW + 0.06, FOOT_HW - 0.06, -FOOT_HW + 0.06, FOOT_HW - 0.06, y + FOOT_H, y + FOOT_H + 0.12, shade(STONE, 0.98))
  y += FOOT_H + 0.12
  block(q, -DIE_HW, DIE_HW, -DIE_HW, DIE_HW, y, y + DIE_H, STONE)
  // a framed plaque on every face
  const pz = DIE_HW + 0.001
  for (const [sx, sz, rot] of [[0, -1, 0], [0, 1, 0], [-1, 0, 1], [1, 0, 1]] as const) {
    if (rot) block(q, sx * pz - 0.02, sx * pz + 0.02, -0.66, 0.66, y + 0.3, y + DIE_H - 0.25, shade(STONE, 0.9))
    else block(q, -0.66, 0.66, sz * pz - 0.02, sz * pz + 0.02, y + 0.3, y + DIE_H - 0.25, shade(STONE, 0.9))
  }
  plaque(q, { x: 0, z: -DIE_HW - 0.025, y0: y + 0.38, w: 1.16, h: DIE_H - 0.75, panel: shade(STONE, 1.04), letters: shade(STONE, 0.5), lines: [0.7, 0.5, 0.3, 0.6, 0.4, 0.5] })
  y += DIE_H
  block(q, -CORN_HW, CORN_HW, -CORN_HW, CORN_HW, y, y + CORN_H, shade(STONE, 1.04)); y += CORN_H
  for (const [hw, h] of SHOULDER) { block(q, -hw, hw, -hw, hw, y, y + h, shade(STONE, 0.97)); y += h }
  obelisk(q, 0, 0, y, y + OBE_H, { w0: OBE_W0, w1: OBE_W1, c: MARBLE, tip: OBE_TIP, tipC: shade(MARBLE, 1.05) })
  const t = y + OBE_H + OBE_TIP - 0.05
  block(q, -CROSS_T, CROSS_T, -CROSS_T, CROSS_T, t, t + CROSS_H, IRON)
  block(q, -CROSS_ARM / 2, CROSS_ARM / 2, -CROSS_T, CROSS_T, t + CROSS_H * 0.62, t + CROSS_H * 0.62 + CROSS_T * 2, IRON)
  // the railing: a top bar and close bars on all four sides
  for (const s of [-1, 1]) {
    beam(q, [-RAIL_HW, G + RAIL_H, s * RAIL_HW], [RAIL_HW, G + RAIL_H, s * RAIL_HW], 0.025, IRON)
    beam(q, [s * RAIL_HW, G + RAIL_H, -RAIL_HW], [s * RAIL_HW, G + RAIL_H, RAIL_HW], 0.025, IRON)
    for (let a = -RAIL_HW; a <= RAIL_HW + 1e-6; a += RAIL_PITCH) {
      block(q, a - 0.01, a + 0.01, s * RAIL_HW - 0.01, s * RAIL_HW + 0.01, G, G + RAIL_H, IRON)
      block(q, s * RAIL_HW - 0.01, s * RAIL_HW + 0.01, a - 0.01, a + 0.01, G, G + RAIL_H, IRON)
    }
  }
}

export function obelisqueAguesseau(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
