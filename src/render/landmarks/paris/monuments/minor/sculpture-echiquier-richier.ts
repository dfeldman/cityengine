import type { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { blob } from '../plaza-common.ts'
import { G, hoop, sweptTube } from './monument-kit.ts'

/*
 * L'ÉCHIQUIER, GRAND (Germaine Richier, 1959; Jardin des Tuileries, OSM way/69289032, Q3205132): five spindly bronze chess
 * pieces (king, queen, knight, bishop, rook) each on its own tall dark square pedestal, spread in a row across a lawn.
 * Procedural (round rule: thin rods and plates are always a builder; img2glb fails on them): each figure is thin knobbly
 * tubes for legs and arms, a hollowed flat torso, and a head that names the piece (the king's ladder crown, the queen's
 * beak and crest, the knight's horse head, the bishop's mitre, the rook's open tower), read off Flickr photos (Richier's
 * work is not on Commons). Sizes are photo ratios (figures ~2.2 m on ~1.1 m pedestals); the row's spacing and line are
 * guessed (the IGN ortho shows no pedestals under the trees' shade).
 * Frame: −z is the figures' front; the row runs along x; y up from the ground (G).
 */
export const HX = 10
export const HZ = 1.6

// tunables (m)
const SPACING = 4.6         // between pedestals along the row
const ROW_WOBBLE = 0.9      // pedestals step this far in and out of the line
const PED_H = 1.1
const PED_W = 0.5
const FIG_H = 2.2           // pedestal top to the head's top (each piece scales this a little)
const SCALE = [1.08, 1.0, 0.96, 1.02, 0.9]   // king, queen, knight, bishop, rook
const LIMB_R = 0.035
const BRONZE: Rgb = hex('#3e3a33')
const PED: Rgb = hex('#2f2d2a')

type V = [number, number, number]

function rod(q: MeshBuilder, pts: V[], r0: number, r1 = r0 * 0.6): void {
  sweptTube(q, pts, { r: (t) => r0 + (r1 - r0) * t, sides: 6, c: BRONZE, caps: true })
  for (const p of pts) blob(q, p[0], p[1], p[2], r0 * 1.4, r0 * 1.4, r0 * 1.4, shade(BRONZE, 1.1), 6, 4)   // knobbly joints
}

/** One piece standing on its pedestal top at (x, y0, z), h tall; `kind` 0 king … 4 rook. */
function piece(q: MeshBuilder, x: number, y0: number, z: number, h: number, kind: number): void {
  const Y = (f: number): number => y0 + f * h
  const sx = kind === 4 ? 0.2 : 0.13
  // legs: thin, a little bowed, knees forward
  for (const s of [-1, 1]) rod(q, [[x + s * sx, Y(0), z], [x + s * sx * 0.8, Y(0.22), z - 0.06], [x + s * 0.07, Y(0.42), z]], LIMB_R * 1.2)
  // torso: a flat hollowed body (a dark core with a rim round it)
  const tw = kind === 4 ? 0.24 : 0.17
  blob(q, x, Y(0.56), z, tw, 0.16 * h, 0.08, BRONZE, 8, 6)
  hoop(q, [x, Y(0.56), z], [0, 0, 1], tw * 1.05, 0.025, shade(BRONZE, 1.15), 12)
  // arms: hanging, one bent forward
  rod(q, [[x - tw, Y(0.68), z], [x - tw - 0.1, Y(0.52), z - 0.05], [x - tw - 0.05, Y(0.4), z - 0.12]], LIMB_R)
  rod(q, [[x + tw, Y(0.68), z], [x + tw + 0.12, Y(0.55), z], [x + tw + 0.08, Y(0.44), z + 0.04]], LIMB_R)
  const neck: V = [x, Y(0.74), z]
  rod(q, [[x, Y(0.68), z], neck], LIMB_R * 1.3)
  if (kind === 0) {          // king: a small head under a tall ladder crown
    blob(q, x, Y(0.79), z, 0.09, 0.1, 0.09, BRONZE, 8, 5)
    for (const s of [-1, 1]) rod(q, [[x + s * 0.11, Y(0.82), z], [x + s * 0.13, Y(1.0), z]], 0.02, 0.018)
    for (let i = 0; i < 4; i++) rod(q, [[x - 0.12, Y(0.85 + i * 0.045), z], [x + 0.12, Y(0.85 + i * 0.045), z]], 0.014, 0.014)
  } else if (kind === 1) {   // queen: a beaked head with a crest
    blob(q, x, Y(0.8), z, 0.08, 0.11, 0.1, BRONZE, 8, 5)
    rod(q, [[x, Y(0.82), z - 0.06], [x, Y(0.8), z - 0.3]], 0.045, 0.01)
    rod(q, [[x, Y(0.88), z + 0.02], [x, Y(1.0), z + 0.08]], 0.03, 0.012)
  } else if (kind === 2) {   // knight: a long horse's head and neck, ears up
    rod(q, [neck, [x, Y(0.88), z - 0.08], [x, Y(0.86), z - 0.34]], 0.07, 0.05)
    blob(q, x, Y(0.86), z - 0.36, 0.06, 0.07, 0.09, BRONZE, 8, 5)
    for (const s of [-1, 1]) rod(q, [[x + s * 0.04, Y(0.9), z - 0.08], [x + s * 0.05, Y(1.0), z - 0.06]], 0.02, 0.008)
  } else if (kind === 3) {   // bishop: a tall pointed mitre
    blob(q, x, Y(0.8), z, 0.08, 0.09, 0.08, BRONZE, 8, 5)
    sweptTube(q, [[x, Y(0.84), z], [x, Y(0.92), z], [x, Y(1.0), z]], { r: (t) => 0.1 * (1 - t) + 0.01, sides: 8, c: BRONZE, caps: true })
  } else {                   // rook: an open square tower of rods for a head
    const r = 0.13, y1 = Y(0.76), y2 = Y(1.0)
    for (const [dx, dz] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) rod(q, [[x + dx * r, y1, z + dz * r], [x + dx * r, y2, z + dz * r]], 0.02, 0.02)
    for (const yy of [y1, y2]) for (const [a, b] of [[[-1, -1], [1, -1]], [[1, -1], [1, 1]], [[1, 1], [-1, 1]], [[-1, 1], [-1, -1]]]) {
      rod(q, [[x + a[0] * r, yy, z + a[1] * r], [x + b[0] * r, yy, z + b[1] * r]], 0.018, 0.018)
    }
  }
}

function draw(q: MeshBuilder): void {
  for (let i = 0; i < 5; i++) {
    const x = (i - 2) * SPACING, z = Math.sin(i * 2.1) * ROW_WOBBLE
    box(q, x, G + PED_H / 2, z, PED_W / 2, PED_H / 2, PED_W / 2, PED, FIXED)
    box(q, x, G + PED_H + 0.03, z, 0.2, 0.03, 0.15, shade(BRONZE, 0.9), FIXED)   // the cast's own little base
    piece(q, x, G + PED_H + 0.06, z, FIG_H * SCALE[i], i)
  }
}

export function sculptureEchiquierRichier(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
