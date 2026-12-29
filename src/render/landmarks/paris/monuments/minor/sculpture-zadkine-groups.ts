import type { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { beam, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { blob } from '../plaza-common.ts'
import { G } from './monument-kit.ts'

/*
 * Two late cubist bronzes by Ossip Zadkine with no freely licensed photograph to make a Modly model from (Zadkine died in
 * 1967; Commons has deleted his works' photos and Flickr has no CC ones), so both are procedural massings, read off
 * all-rights-reserved Flickr photos for form only:
 * - LA NAISSANCE DES FORMES (1958; OSM way/169987897, Q23448433; allée Georges-Besse on the boulevard Edgar-Quinet, put
 *   up 2012): a dense dark knot of bent, interlocking planes and tubes on a pale battered stone pedestal.
 * - LE RETOUR DU FILS PRODIGUE (1964; OSM node/8930105478, Q23385498; by the mairie of the 13e, place d'Italie): a tall
 *   group of standing figures in faceted slabs, the father's arms raised at the top.
 * The planes are seeded pseudo-random beams inside each work's envelope (the facets are invented; the envelope, pedestal
 * and the raised arms are photo ratios, not measured). Frame: −z is the front; x across; y up from the ground (G).
 */
export const HX = 1.6
export const HZ = 1.2

const BRONZE: Rgb = hex('#34302a')
const STONE: Rgb = hex('#c8c2b5')

type V = [number, number, number]

/** Deterministic noise in [0, 1). */
const rnd = (i: number): number => { const s = Math.sin(i * 127.1 + 311.7) * 43758.5453; return s - Math.floor(s) }

/** A battered (tapering) stone pedestal: bottom half-sizes b, top half-sizes t, h tall. */
function battered(q: MeshBuilder, b: [number, number], t: [number, number], h: number): void {
  const n = 4
  for (let i = 0; i < n; i++) {
    const f0 = i / n, f1 = (i + 1) / n
    const hx = b[0] + (t[0] - b[0]) * (f0 + f1) / 2, hz = b[1] + (t[1] - b[1]) * (f0 + f1) / 2
    box(q, 0, G + h * (f0 + f1) / 2, 0, hx, h / n / 2, hz, i === n - 1 ? shade(STONE, 1.05) : STONE, FIXED)
  }
}

// --- La Naissance des formes: tunables (m)
const NF_PED_H = 1.05, NF_PED_B: [number, number] = [0.95, 0.6], NF_PED_T: [number, number] = [0.78, 0.48]
const NF_W = 1.0, NF_H = 2.3, NF_D = 0.5      // the knot's half-width, height and half-depth
const NF_PLANES = 46                          // bent planes in the knot
const NF_TUBES = 14

function naissance(q: MeshBuilder): void {
  battered(q, NF_PED_B, NF_PED_T, NF_PED_H)
  const y0 = G + NF_PED_H
  // a solid dark core so the knot reads as one mass from afar
  blob(q, 0, y0 + NF_H * 0.42, 0, NF_W * 0.55, NF_H * 0.38, NF_D * 0.6, shade(BRONZE, 0.85), 10, 7)
  const inside = (u: number, v: number): V => {
    // the envelope narrows a little toward the top, as a flame
    const y = v * NF_H, w = NF_W * (1 - 0.35 * v)
    return [(u * 2 - 1) * w, y0 + y, 0]
  }
  for (let i = 0; i < NF_PLANES; i++) {
    const c = inside(rnd(i), 0.08 + 0.88 * rnd(i + 99))
    c[2] = (rnd(i + 7) * 2 - 1) * NF_D
    const a = rnd(i + 3) * Math.PI * 2, l = 0.25 + 0.45 * rnd(i + 5), tilt = (rnd(i + 11) - 0.5) * 2.2
    const d: V = [Math.cos(a) * Math.cos(tilt) * l, Math.sin(tilt) * l, Math.sin(a) * Math.cos(tilt) * l * 0.5]
    const w = 0.07 + 0.12 * rnd(i + 13)
    beam(q, [c[0] - d[0], c[1] - d[1], c[2] - d[2]], [c[0] + d[0], c[1] + d[1], c[2] + d[2]], w, i % 4 ? BRONZE : shade(BRONZE, 1.25), 0.025)
  }
  for (let i = 0; i < NF_TUBES; i++) {
    const c = inside(rnd(i + 200), 0.1 + 0.85 * rnd(i + 300))
    c[2] = (rnd(i + 207) * 2 - 1) * NF_D * 0.8
    blob(q, c[0], c[1], c[2], 0.09, 0.12 + 0.12 * rnd(i + 400), 0.09, shade(BRONZE, 1.1), 7, 4)
  }
}

// --- Le Retour du fils prodigue: tunables (m)
const FP_PED_H = 0.55, FP_PED: [number, number] = [0.55, 0.42]
const FP_H = 2.7                              // base to the raised hands
const FP_W = 0.45                             // the group's half-width
const FP_FACETS = 26

function prodigue(q: MeshBuilder): void {
  box(q, 0, G + FP_PED_H / 2, 0, FP_PED[0], FP_PED_H / 2, FP_PED[1], STONE, FIXED)
  const y0 = G + FP_PED_H, H = FP_H
  // three standing bodies as faceted slabs: legs, torso, head
  const bodies: [number, number, number][] = [[-0.26, 0.05, 0.86], [0.02, -0.08, 1.0], [0.27, 0.06, 0.8]]   // x, z, height share
  for (const [x, z, s] of bodies) {
    const top = y0 + H * 0.78 * s
    beam(q, [x - 0.06, y0, z], [x - 0.05, y0 + H * 0.38 * s, z], 0.08, BRONZE, 0.1)
    beam(q, [x + 0.06, y0, z], [x + 0.06, y0 + H * 0.38 * s, z], 0.08, shade(BRONZE, 1.15), 0.1)
    beam(q, [x, y0 + H * 0.36 * s, z], [x, top - 0.18, z], 0.15, BRONZE, 0.11)
    blob(q, x, top - 0.08, z - 0.02, 0.09, 0.12, 0.1, BRONZE, 8, 5)
  }
  // the father's raised arms, hands open at the top
  for (const s of [-1, 1]) {
    const sh: V = [0.02 + s * 0.14, y0 + H * 0.68, -0.08]
    beam(q, sh, [0.02 + s * 0.24, y0 + H * 0.86, -0.1], 0.045, BRONZE, 0.04)
    beam(q, [0.02 + s * 0.24, y0 + H * 0.86, -0.1], [0.02 + s * 0.28, y0 + H, -0.08], 0.05, shade(BRONZE, 1.2), 0.025)
  }
  // embracing arms across the middle and loose facets for the cubist breaks
  beam(q, [-0.36, y0 + H * 0.5, -0.12], [0.3, y0 + H * 0.46, -0.14], 0.05, shade(BRONZE, 1.1), 0.04)
  for (let i = 0; i < FP_FACETS; i++) {
    const x = (rnd(i + 500) * 2 - 1) * FP_W, y = y0 + H * (0.08 + 0.7 * rnd(i + 600)), z = (rnd(i + 700) * 2 - 1) * 0.18
    const a = (rnd(i + 800) - 0.5) * 1.6, l = 0.12 + 0.18 * rnd(i + 900)
    beam(q, [x - Math.sin(a) * l, y - Math.cos(a) * l, z], [x + Math.sin(a) * l, y + Math.cos(a) * l, z - 0.04], 0.06 + 0.05 * rnd(i + 1000),
      i % 3 ? BRONZE : shade(BRONZE, 1.25), 0.03)
  }
}

export function sculptureNaissanceFormes(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, naissance)
}

export function sculptureFilsProdigue(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, prodigue)
}
