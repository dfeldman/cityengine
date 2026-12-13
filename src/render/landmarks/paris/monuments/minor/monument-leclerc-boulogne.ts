import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { plaque } from './monument-kit.ts'

/*
 * MONUMENT MARÉCHAL LECLERC, Boulogne-Billancourt (OSM node 3574923487, historic=memorial, war_memorial; by the Pont de
 * Saint-Cloud approach, beside the D907/quai roads): a tall stone stele with a round bronze portrait medallion high on
 * its face and an inscription below, a lower stone wall running off its side. Procedural only (the medallion is a shallow
 * relief). Read off one Panoramax frame (2023, ~35 m, blurred): every size is by eye, and the face's bearing is a guess.
 * Frame: −z the face, x across, y up from the ground (G).
 */
export const HX = 1.6
export const HZ = 0.5

// tunables (metres)
const STELE_HW = 0.62, STELE_HD = 0.3, STELE_H = 3.0     // the main stele
const BAND_IN = 0.1, BAND_D = 0.03                       // the framed face panel
const WALL_X0 = STELE_HW, WALL_X1 = 1.6, WALL_H = 2.6, WALL_HD = 0.22 // the lower wall to one side
const MED_Y = 2.35, MED_R = 0.24                         // medallion centre and radius
const STONE: Rgb = hex('#c6a58e')
const BRONZE: Rgb = hex('#4a4a3c')

function disc(q: MeshBuilder, x: number, z: number, yc: number, r: number, d: number, c: Rgb): void {
  const N = 12
  for (let i = 0; i < N; i++) {
    const t0 = -1 + (2 * i) / N, t1 = -1 + (2 * (i + 1)) / N, tm = (t0 + t1) / 2
    const w = r * Math.sqrt(Math.max(0, 1 - tm * tm))
    block(q, x - w, x + w, z - d, z, yc + t0 * r, yc + t1 * r, c)
  }
}

function draw(q: MeshBuilder): void {
  const y = (v: number): number => G + v
  block(q, -STELE_HW - 0.06, STELE_HW + 0.06, -STELE_HD - 0.06, STELE_HD + 0.06, y(0), y(0.15), shade(STONE, 0.85))
  block(q, -STELE_HW, STELE_HW, -STELE_HD, STELE_HD, y(0.15), y(STELE_H), STONE)
  block(q, -STELE_HW + BAND_IN, STELE_HW - BAND_IN, -STELE_HD - BAND_D, -STELE_HD, y(0.4), y(STELE_H - 0.15), shade(STONE, 1.05))
  block(q, -STELE_HW - 0.03, STELE_HW + 0.03, -STELE_HD - 0.03, STELE_HD + 0.03, y(STELE_H - 0.1), y(STELE_H), shade(STONE, 0.9))
  block(q, WALL_X0, WALL_X1, -WALL_HD, WALL_HD, y(0), y(WALL_H), shade(STONE, 0.93))
  disc(q, 0, -STELE_HD - BAND_D, y(MED_Y), MED_R + 0.03, 0.02, shade(BRONZE, 0.8))
  disc(q, 0, -STELE_HD - BAND_D - 0.02, y(MED_Y), MED_R, 0.03, BRONZE)
  plaque(q, { x: 0, z: -STELE_HD - BAND_D - 0.002, y0: y(1.0), w: 0.8, h: 0.7, panel: shade(STONE, 1.05), letters: shade(STONE, 0.45), lines: [0.7, 0.9, 0.5, 0.8, 0.6] })
}

export function monumentLeclercBoulogne(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
