/**
 * The bronze bust of DALIDA, Place Dalida, Paris 18e (OSM node 5133346044): a life-size dark-bronze bust, the chest
 * polished gold by touch, on a tall stone plinth in a small cobbled square. Procedural stand-in.
 *
 * Local frame: plinth centred on x = z = 0, y = 0 the paving; the bust FACES local −z (a manifest `front` turns −z
 * toward the street).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, prism, FIXED, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

// ---- tunables (metres)
const PLINTH_HW = 0.4
const PLINTH_HZ = 0.35
const PLINTH_H = 1.6
const BASE_HW = 0.5
const BASE_HZ = 0.45
const BASE_H = 0.25
const CAP_H = 0.1
const CAP_PROUD = 0.06
/** shoulders: half-width, half-depth, height; chest taper height above the shoulders */
const SHOULDER_HW = 0.27
const SHOULDER_HZ = 0.13
const SHOULDER_H = 0.12
const CHEST_H = 0.3
const CHEST_HW = 0.2
const NECK_R = 0.05
const NECK_H = 0.14
const HEAD_R = 0.1
const HEAD_H = 0.24
/** hair: radius, length down the back, how far it falls past the shoulders */
const HAIR_R = 0.125
const HAIR_DROP = 0.3

const BRONZE: Rgb = [0.22, 0.15, 0.09]
const GOLD: Rgb = [0.72, 0.55, 0.22]
const HAIR: Rgb = [0.15, 0.1, 0.06]
const STONE: Rgb = [0.78, 0.74, 0.65]

export function dalidaBust(out: MeshBuilder, _fit?: Fit): void {
  const ash = surfaceTag('ashlar')
  // plinth
  box(out, 0, BASE_H / 2, 0, BASE_HW, BASE_H / 2, BASE_HZ, STONE, ash)
  box(out, 0, BASE_H + (PLINTH_H - BASE_H - CAP_H) / 2, 0, PLINTH_HW, (PLINTH_H - BASE_H - CAP_H) / 2, PLINTH_HZ, STONE, ash)
  box(out, 0, PLINTH_H - CAP_H / 2, 0, PLINTH_HW + CAP_PROUD, CAP_H / 2, PLINTH_HZ + CAP_PROUD, STONE, ash)
  // bust
  const y0 = PLINTH_H
  box(out, 0, y0 + SHOULDER_H / 2, 0, SHOULDER_HW, SHOULDER_H / 2, SHOULDER_HZ, BRONZE, FIXED)
  // chest: tapering octagonal prism, gold
  prism(out, 0, 0, y0 + SHOULDER_H, y0 + SHOULDER_H + CHEST_H, SHOULDER_HW * 0.9, 8, GOLD, FIXED, CHEST_HW * 0.6)
  const yn = y0 + SHOULDER_H + CHEST_H * 0.9
  prism(out, 0, 0.01, yn, yn + NECK_H, NECK_R, 8, BRONZE, FIXED)
  const yh = yn + NECK_H * 0.8
  prism(out, 0, -0.01, yh, yh + HEAD_H, HEAD_R, 10, BRONZE, FIXED, HEAD_R * 0.8)
  // nose
  box(out, 0, yh + HEAD_H * 0.45, -HEAD_R - 0.01, 0.014, 0.03, 0.02, BRONZE, FIXED)
  // hair: cap over the crown and back, falling in a curtain behind to the shoulders
  prism(out, 0, 0.025, yh + HEAD_H * 0.35, yh + HEAD_H + 0.02, HAIR_R, 10, HAIR, FIXED, HAIR_R * 0.7)
  box(out, 0, yh + HEAD_H * 0.35 - HAIR_DROP / 2 + 0.04, 0.09, HAIR_R * 0.95, HAIR_DROP / 2, 0.045, HAIR, FIXED)
  for (const s of [-1, 1]) box(out, s * (HEAD_R + 0.02), yh + HEAD_H * 0.25, 0.0, 0.03, HEAD_H * 0.3, HEAD_R * 0.8, HAIR, FIXED)
}
