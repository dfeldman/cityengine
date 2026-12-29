import type { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { hex } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { blob, sweptTube } from './monument-kit.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'

/*
 * FIGURE COUCHÉE (Henry Moore, Reclining Figure: Festival, 1951, LH 293, bronze; Jardin des Tuileries; Q3422002, OSM
 * way/92316097, mapped as a building: claimed): a long, hollowed reclining woman, knees drawn up into two arches at one
 * end, the upright torso propped on an arm at the other, a small notched head, on a plain stone block. Frame: x along the
 * figure (feet at +x), z across, y up from the ground (G). Plinth from OSM's footprint (2.9 × 1.3 m); the figure's ~2.3 m
 * length is LH 293's catalogued size (from memory), its form read off the Tate's plaster cast (Commons "Reclining Figure
 * Festival - Henry Moore in Tate Britain 02"); the plinth height and which end the head is at are GUESSED.
 */
export const HX = 1.45
export const HZ = 0.65

// tunables (metres)
const PED_HX = 1.35, PED_HZ = 0.58, PED_H = 0.7
const KNEE_H = 0.58          // the leg arches' crown above the plinth
const HEAD_H = 1.02          // the head's top above the plinth
const BRONZE: Rgb = hex('#3a352c')

type V3 = [number, number, number]

function draw(q: MeshBuilder): void {
  const metal = surfaceTag('metal')
  box(q, 0, G + PED_H / 2, 0, PED_HX, PED_H / 2, PED_HZ, hex('#b3ab9a'), surfaceTag('concrete'))
  const t = G + PED_H
  const tube = (p: V3[], r0: number, r1: number): void => sweptTube(q, p, { r: (s) => r0 + (r1 - r0) * s, sides: 10, c: BRONZE })
  // the two legs: arches from the feet up over the knees down to the hip
  for (const s of [-1, 1]) {
    const z = s * 0.2
    tube([[1.08, t, z * 1.2], [0.95, t + KNEE_H * 0.7, z], [0.75, t + KNEE_H, z], [0.5, t + KNEE_H * 0.75, z * 0.9], [0.25, t + 0.2, z * 0.8]], 0.07, 0.13)
  }
  // pelvis and belly, low and swelling
  blob(q, [0.12, t + 0.16, 0], [0.32, 0.16, 0.27], BRONZE, { tag: metal })
  // the thin bridge of the waist to the chest
  tube([[0.0, t + 0.2, 0], [-0.35, t + 0.33, 0]], 0.07, 0.07)
  // the upright torso, leaning back
  tube([[-0.42, t + 0.12, 0], [-0.55, t + 0.5, 0], [-0.68, t + 0.82, 0]], 0.2, 0.13)
  blob(q, [-0.52, t + 0.42, 0], [0.14, 0.28, 0.22], BRONZE, { tag: metal, pitchDeg: -15 })
  // the propping arm, from the shoulder to a hand flat on the block
  tube([[-0.66, t + 0.74, 0.16], [-0.95, t + 0.35, 0.24], [-1.12, t + 0.03, 0.28]], 0.08, 0.06)
  blob(q, [-1.15, t + 0.03, 0.28], [0.1, 0.04, 0.07], BRONZE, { tag: metal, rings: 5, segs: 10 })
  // neck, head, and its notch (two points)
  tube([[-0.7, t + 0.82, 0], [-0.74, t + HEAD_H - 0.08, 0]], 0.08, 0.07)
  for (const s of [-1, 1]) tube([[-0.74, t + HEAD_H - 0.1, 0], [-0.74 + s * 0.06, t + HEAD_H, 0]], 0.06, 0.02)
}

export function sculptureFigureCoucheeMoore(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
