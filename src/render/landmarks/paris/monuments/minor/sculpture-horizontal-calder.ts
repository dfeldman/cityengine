import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { beam, hex } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { blob, taperedPlate as plate } from './monument-kit.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'

/*
 * HORIZONTAL (Alexander Calder, 1974, painted steel stabile-mobile; piazza of the Centre Pompidou; Q3140573, OSM
 * way/203827172): a black stabile of four tapering plate legs leaning in to a point, carrying on its tip a mobile of
 * wire arms whose flat leaves hang horizontal. Frame: x, z across (the legs on the diagonals), y up from the ground (G).
 * ~7.6 m overall from French Wikipedia (from memory, unchecked); the footprint from OSM's 6.4 m square; leg shapes,
 * the arms' lengths and which leaves are coloured are GUESSED (no photo was reachable: Commons rate-limited).
 */
export const HX = 3.2
export const HZ = 3.2

// tunables (metres)
const FOOT_R = 2.7        // feet on the diagonals at this radius
const APEX = 5.0          // where the legs meet
const FOOT_W = 1.5, TOP_W = 0.25, PLATE_T = 0.05
const PIVOT = 5.7         // the mobile's pivot on the spindle
const ARM = 3.6           // half-length of the main arm
const LEAF_R = 0.6        // a leaf's radius
const LEAF_T = 0.07, ROD = 0.04   // leaf half-thickness and wire radius, fattened so they survive at a distance
const BLACK: Rgb = hex('#1b1b1d')
const RED: Rgb = hex('#b8261d')
const YELLOW: Rgb = hex('#d9a71c')

type V3 = [number, number, number]

function leaf(q: MeshBuilder, p: V3, r: number, c: Rgb, tag: number): void {
  beam(q, [p[0], p[1] + 0.45, p[2]], p, ROD, BLACK)
  blob(q, p, [r, LEAF_T, r * 0.8], c, { tag, rings: 4, segs: 14 })
}

function draw(q: MeshBuilder): void {
  const tag = surfaceTag('metal')
  for (let i = 0; i < 4; i++) {
    const a = Math.PI / 4 + (i * Math.PI) / 2
    const foot: V3 = [Math.cos(a) * FOOT_R, G, Math.sin(a) * FOOT_R]
    const s: V3 = [-Math.sin(a), 0, Math.cos(a)]
    plate(q, foot, [0, G + APEX, 0], s, FOOT_W, TOP_W, PLATE_T, BLACK, tag)
  }
  beam(q, [0, G + APEX - 0.2, 0], [0, G + PIVOT, 0], 0.05, BLACK)
  // the mobile: a main arm across x, a sub-arm at each end, leaves lying flat
  const y = G + PIVOT
  beam(q, [-ARM, y + 0.15, 0.2], [ARM * 0.8, y - 0.1, -0.2], ROD * 1.8, BLACK)
  const left: V3 = [-ARM, y - 0.25, 0.2], right: V3 = [ARM * 0.8, y - 0.45, -0.2]
  beam(q, [left[0], y + 0.15, left[2]], left, ROD, BLACK)
  beam(q, [left[0] - 1.2, left[1], left[2] - 0.9], [left[0] + 1.0, left[1] - 0.1, left[2] + 1.1], ROD * 1.4, BLACK)
  leaf(q, [left[0] - 1.2, left[1] - 0.45, left[2] - 0.9], LEAF_R, BLACK, tag)
  leaf(q, [left[0] + 1.0, left[1] - 0.55, left[2] + 1.1], LEAF_R * 0.8, RED, tag)
  beam(q, [right[0], y - 0.1, right[2]], right, ROD, BLACK)
  beam(q, [right[0] - 0.8, right[1], right[2] + 1.3], [right[0] + 1.3, right[1] + 0.1, right[2] - 1.0], ROD * 1.4, BLACK)
  leaf(q, [right[0] + 1.3, right[1] - 0.35, right[2] - 1.0], LEAF_R * 1.1, BLACK, tag)
  leaf(q, [right[0] - 0.8, right[1] - 0.45, right[2] + 1.3], LEAF_R * 0.7, YELLOW, tag)
  leaf(q, [0.6, y - 0.55, 0.05], LEAF_R * 0.6, BLACK, tag)
}

export function sculptureHorizontalCalder(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
