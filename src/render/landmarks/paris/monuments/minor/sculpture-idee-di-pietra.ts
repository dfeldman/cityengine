import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { blob, limb } from './monument-kit.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'

/*
 * IDEE DI PIETRA (Giuseppe Penone, 2010; set up in May 2024 in the Jardin Nelson-Mandela by the Bourse de Commerce, OSM
 * n11102224211): a slender leafless tree cast in bronze, its branches holding a big river boulder of granite up in a fork.
 * Frame: x, z across, y up from the ground (G). No photo of the Paris cast was reachable (Commons rate-limited); the form
 * follows the Kassel cast of the same work (Commons "Kassel-Giuseppe Penone-Idee di Pietra" titles), the ~9 m height and
 * the boulder's ~1.3 m and ~6 m height are from memory of that cast: GUESSED. The branching is generated.
 */
export const HX = 3.2
export const HZ = 3.2

// tunables (metres)
const TRUNK_H = 4.2, TRUNK_R0 = 0.24, TRUNK_R1 = 0.14   // the bare trunk up to the first fork
const LEAN = 0.35                                        // the trunk's lean toward +x over its height
const TOP = 9.0                                          // highest twig
const STONE_AT: [number, number, number] = [0.55, 6.0, 0.2], STONE_R: [number, number, number] = [0.75, 0.6, 0.65]
const BRONZE: Rgb = hex('#4a4034')
const GRANITE: Rgb = hex('#8d887c')

type V3 = [number, number, number]

function rnd(i: number): number {
  const s = Math.sin(i * 91.7 + 17.3) * 43758.5453
  return s - Math.floor(s)
}

function grow(q: MeshBuilder, p: V3, dir: V3, len: number, r: number, depth: number, seed: number): void {
  const e: V3 = [p[0] + dir[0] * len, Math.min(G + TOP, p[1] + dir[1] * len), p[2] + dir[2] * len]
  limb(q, p, e, r, r * 0.65, shade(BRONZE, 0.92 + rnd(seed) * 0.15), len * 0.06, [dir[2], 0, -dir[0]], 4)
  if (depth <= 0) return
  for (let k = 0; k < 2; k++) {
    const a = Math.atan2(dir[2], dir[0]) + (k ? 1 : -1) * (0.5 + rnd(seed + k) * 0.6)
    const tilt = 0.55 + rnd(seed * 3 + k) * 0.35
    const d: V3 = [Math.cos(a) * Math.cos(tilt), Math.sin(tilt), Math.sin(a) * Math.cos(tilt)]
    grow(q, e, d, len * 0.72, r * 0.62, depth - 1, seed * 2 + k + 3)
  }
}

function draw(q: MeshBuilder): void {
  const top: V3 = [LEAN, G + TRUNK_H, 0]
  limb(q, [0, G - 0.1, 0], top, TRUNK_R0, TRUNK_R1, BRONZE, 0.12, [0, 0, 1], 8)
  // root flare
  for (let i = 0; i < 5; i++) {
    const a = (i / 5) * Math.PI * 2 + 0.4
    limb(q, [0, G + 0.35, 0], [Math.cos(a) * 0.7, G + 0.02, Math.sin(a) * 0.7], 0.13, 0.05, BRONZE, 0, [0, 1, 0], 3)
  }
  // three leaders from the fork, each branching
  for (let i = 0; i < 3; i++) {
    const a = (i / 3) * Math.PI * 2 + 0.3
    grow(q, top, [Math.cos(a) * 0.45, 0.9, Math.sin(a) * 0.45], 2.0, TRUNK_R1 * 0.8, 3, 7 + i * 11)
  }
  // the boulder, wedged in the fork of the leader toward +x
  blob(q, [STONE_AT[0], G + STONE_AT[1], STONE_AT[2]], STONE_R, GRANITE, { yawDeg: 25, pitchDeg: 10, tag: surfaceTag('rock'), rings: 8, segs: 12 })
  // the two limbs that cradle it
  limb(q, [LEAN, G + TRUNK_H, 0], [STONE_AT[0] + 0.5, G + STONE_AT[1] - 0.45, STONE_AT[2] + 0.4], 0.12, 0.08, BRONZE, 0.1)
  limb(q, [LEAN, G + TRUNK_H, 0], [STONE_AT[0] - 0.3, G + STONE_AT[1] - 0.5, STONE_AT[2] - 0.45], 0.12, 0.08, BRONZE, 0.1)
}

export function sculptureIdeeDiPietra(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
