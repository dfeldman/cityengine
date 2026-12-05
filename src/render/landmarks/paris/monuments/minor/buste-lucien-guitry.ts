import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, hex, shade, prism } from '../../../kit.ts'
import { box } from '../../../../models.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'

/*
 * BUSTE DE LUCIEN GUITRY (Paris 7e; OSM way 69034522, a ~0.9 m footprint; unveiled by his son Sacha on 10 Nov 1931;
 * OSM: bronze): a bronze bust on a pale stone pedestal. No photo seen; sizes are estimates (tunable). Frame: x/z the
 * way's axes, y up from the ground (G).
 */
export const HX = 0.5
export const HZ = 0.45

// tunables (metres)
const BASE_HW = 0.45, BASE_H = 0.3                       // the plinth's foot
const PED_HW = 0.34, PED_H = 1.35                        // the pedestal
const BUST_H = 0.62, SHOULDER_HW = 0.28, SHOULDER_D = 0.16
const HEAD_R = 0.12
const STONE: Rgb = hex('#c9c4b8')
const BRONZE: Rgb = hex('#4a4238')

function draw(q: MeshBuilder): void {
  const y = (v: number): number => G + v
  const METAL = surfaceTag('metal')
  block(q, -BASE_HW, BASE_HW, -BASE_HW, BASE_HW, y(0), y(BASE_H), shade(STONE, 0.94))
  block(q, -PED_HW, PED_HW, -PED_HW, PED_HW, y(BASE_H), y(BASE_H + PED_H), STONE)
  const top = BASE_H + PED_H
  block(q, -PED_HW - 0.05, PED_HW + 0.05, -PED_HW - 0.05, PED_HW + 0.05, y(top), y(top + 0.08), shade(STONE, 0.92))
  const b = top + 0.08
  // chest and shoulders, a neck, a head with a little crown of hair
  box(q, 0, y(b + 0.17), 0, SHOULDER_HW, 0.17, SHOULDER_D, BRONZE, METAL)
  box(q, 0, y(b + 0.4), 0, 0.2, 0.1, 0.13, BRONZE, METAL)
  prism(q, 0, 0.01, y(b + 0.35), y(b + BUST_H + 0.12), HEAD_R, 10, BRONZE, METAL, HEAD_R * 0.8)
  box(q, 0, y(b + BUST_H + 0.02), 0.07, 0.04, 0.045, 0.04, BRONZE, METAL) // the nose
}

export function busteLucienGuitry(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
