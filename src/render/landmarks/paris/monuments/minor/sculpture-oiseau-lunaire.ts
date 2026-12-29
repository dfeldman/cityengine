import type { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { blob, sweptTube } from './monument-kit.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'

/*
 * L'OISEAU LUNAIRE (Joan Miró, 1966, bronze; square de l'Oiseau-Lunaire, rue Blomet, Paris 15e; Q23459543, OSM
 * way/80236949): a squat dark bronze bird on a plain white cube in the middle of the gravel square, a round swelling body
 * on short splayed legs, its head a great crescent moon whose two horns rise left and right. Frame: x across the crescent,
 * −z the plaque face, y up from the ground (G). Plinth from OSM's footprint (3.1 × 2.6 m, drawn a little inside it) and
 * a Commons photo (statues_to_model/paris/l-oiseau-lunaire/1.jpg, far off); the bird's ~2 m and its parts scaled by eye.
 */
export const HX = 1.55
export const HZ = 1.3

// tunables (metres)
const PED_HX = 1.25, PED_HZ = 0.95, PED_H = 0.85        // the white cube
const BODY: [number, number, number] = [0.62, 0.5, 0.42]  // body semi-axes; it sits on the legs
const LEG_H = 0.32, LEG_SPLAY = 0.42
const HORN_R = 0.72, HORN_THICK = 0.2                    // the crescent's radius and its thickness at the middle
const PLAQUE: Rgb = hex('#2f5aa0')
const WHITE: Rgb = hex('#d9d6cf')
const BRONZE: Rgb = hex('#2d2a26')

type V3 = [number, number, number]

function draw(q: MeshBuilder): void {
  const conc = surfaceTag('concrete'), metal = surfaceTag('metal')
  box(q, 0, G + PED_H / 2, 0, PED_HX, PED_H / 2, PED_HZ, WHITE, conc)
  box(q, 0, G + PED_H * 0.55, -PED_HZ - 0.005, 0.18, 0.11, 0.008, PLAQUE, metal)
  const y0 = G + PED_H
  // legs, splayed, with flat feet
  for (const s of [-1, 1]) {
    sweptTube(q, [[s * LEG_SPLAY, y0, 0.05], [s * LEG_SPLAY * 0.6, y0 + LEG_H, 0], [s * 0.2, y0 + LEG_H + 0.25, 0]], { r: (t) => 0.13 - t * 0.03, sides: 8, c: BRONZE })
    blob(q, [s * LEG_SPLAY, y0 + 0.05, 0.02], [0.2, 0.06, 0.14], BRONZE, { tag: metal, rings: 6, segs: 10 })
  }
  const by = y0 + LEG_H + BODY[1]
  blob(q, [0, by, 0], BODY, BRONZE, { tag: metal })
  // a short pointed tail behind and a beak-like knob in front
  sweptTube(q, [[0, by + 0.1, BODY[2] * 0.8], [0, by + 0.35, BODY[2] + 0.35]], { r: (t) => 0.12 * (1 - t) + 0.02, sides: 8, c: BRONZE })
  blob(q, [0, by + 0.2, -BODY[2] * 0.9], [0.13, 0.12, 0.12], BRONZE, { tag: metal, rings: 6, segs: 10 })
  // the crescent: a U across x opening upward, thick at the bottom, tapering to two rising points
  const neckTop = by + BODY[1] + 0.12
  const cyc = neckTop + HORN_R
  const path: V3[] = []
  for (let i = 0; i <= 16; i++) {
    const a = Math.PI * 0.9 + (i / 16) * Math.PI * 1.2
    path.push([Math.cos(a) * HORN_R, cyc + Math.sin(a) * HORN_R, 0])
  }
  sweptTube(q, path, { r: (t) => 0.02 + HORN_THICK * Math.sin(t * Math.PI), sides: 10, c: shade(BRONZE, 1.05) })
  // neck between body and crescent
  sweptTube(q, [[0, by + BODY[1] * 0.7, 0], [0, neckTop + 0.05, 0]], { r: 0.17, sides: 10, c: BRONZE })
}

export function sculptureOiseauLunaire(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
