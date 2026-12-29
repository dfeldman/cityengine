import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { limb } from './monument-kit.ts'

/*
 * L'ARBRE DES VOYELLES (Giuseppe Penone, 1999; Jardin des Tuileries, Q2859769, OSM way/96156151): a bronze cast of a fallen
 * oak lying full length in the grass of the Tuileries' south-west bosquet, its root plate reared up at one end like a
 * spiky ball, the trunk and its branches sprawled along the ground. Frame: x along the tree (root plate at −x), z across,
 * y up from the ground (G). Length and spread from the OSM area (21.9 × 6.7 m); the 6 m overall height is Wikidata's (P2048), the root plate's form from a
 * Commons photo (assetkit statues_to_model/paris/l-arbre-des-voyelles/1.jpg); which end the roots are at is a GUESS, and
 * the branching is generated, not traced.
 */
export const HX = 11
export const HZ = 3.4

// tunables (metres)
const ROOT_X = -9.3, ROOT_Y = 2.7, ROOT_R = 3.0    // centre of the reared root plate, its reach (Wikidata P2048: 6 m overall)
const ROOTS = 16                                    // roots radiating from the plate
const TRUNK_END_X = 1.5, TRUNK_R0 = 0.55, TRUNK_R1 = 0.34
const LIMBS = 5                                     // main limbs leaving the trunk's end and flanks
const DEPTH = 3                                     // branching generations below each limb
const SPREAD = 3.1                                  // half-width the crown sprawls to
const BRONZE: Rgb = hex('#4b4337')

type V3 = [number, number, number]

function rnd(i: number): number {
  const s = Math.sin(i * 127.1 + 311.7) * 43758.5453
  return s - Math.floor(s)
}

function branch(q: MeshBuilder, p: V3, dir: V3, len: number, r: number, depth: number, seed: number): void {
  const e: V3 = [p[0] + dir[0] * len, Math.max(G + r * 0.6, p[1] + dir[1] * len), Math.max(-SPREAD, Math.min(SPREAD, p[2] + dir[2] * len))]
  if (e[0] > HX - 0.3) e[0] = HX - 0.3
  limb(q, p, e, r, r * 0.62, shade(BRONZE, 0.92 + rnd(seed) * 0.16), len * 0.08, [0, 1, 0], 4)
  if (depth <= 0) return
  const kids = 2 + (rnd(seed + 1) > 0.5 ? 1 : 0)
  for (let k = 0; k < kids; k++) {
    const a = Math.atan2(dir[2], dir[0]) + (rnd(seed * 3 + k) - 0.5) * 1.6
    const up = (rnd(seed * 7 + k) - 0.35) * 0.5
    branch(q, e, [Math.cos(a), up, Math.sin(a)], len * (0.55 + rnd(seed + k * 5) * 0.2), r * 0.6, depth - 1, seed * 4 + k + 1)
  }
}

function draw(q: MeshBuilder): void {
  // the root plate: roots radiating in a rough disc square to the trunk, leaning back
  for (let i = 0; i < ROOTS; i++) {
    const a = (i / ROOTS) * Math.PI * 2 + rnd(i) * 0.3
    const reach = ROOT_R * (0.7 + rnd(i + 40) * 0.5)
    const end: V3 = [ROOT_X - 0.5 - rnd(i + 80) * 0.9, Math.max(G + 0.05, ROOT_Y + Math.sin(a) * reach), Math.cos(a) * reach]
    limb(q, [ROOT_X + 0.3, ROOT_Y, 0], end, 0.2, 0.05, shade(BRONZE, 0.85 + rnd(i) * 0.2), 0.25, [0, 0, 1], 4)
  }
  limb(q, [ROOT_X + 0.6, ROOT_Y, 0], [ROOT_X - 0.4, ROOT_Y, 0], 0.75, 0.6, BRONZE, 0, [0, 1, 0], 2)
  // the trunk, sagging to the ground toward the crown
  limb(q, [ROOT_X + 0.4, ROOT_Y - 0.2, 0], [TRUNK_END_X, G + TRUNK_R1 + 0.15, 0.3], TRUNK_R0, TRUNK_R1, BRONZE, -0.3, [0, 1, 0], 8)
  // the main limbs
  for (let i = 0; i < LIMBS; i++) {
    const t = i / (LIMBS - 1)
    const x0 = ROOT_X + 5 + (TRUNK_END_X - ROOT_X - 5) * (0.4 + t * 0.6)
    const z0 = 0.3 * ((x0 - ROOT_X) / (TRUNK_END_X - ROOT_X))
    const a = (t - 0.5) * 1.7 + (rnd(i + 200) - 0.5) * 0.3
    branch(q, [x0, G + TRUNK_R1 + 0.15, z0], [Math.cos(a), 0.12, Math.sin(a)], 3.6 - Math.abs(t - 0.5) * 1.6, 0.26, DEPTH, 13 + i * 17)
  }
}

export function sculptureArbreDesVoyelles(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
