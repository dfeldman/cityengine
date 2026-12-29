import type { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { beam, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { blob } from '../plaza-common.ts'
import { G } from './monument-kit.ts'

/*
 * VÉNUS DES ARTS (Arman, 1992; OSM node/4546850480, Q3564171; rue Jacques-Callot at the rue de Seine): a classical
 * standing Venus in green-patinated bronze, sliced into upright slabs that are pulled apart, with a cello and other
 * instruments cut in among the slices, on a square stone pedestal. A procedural STAND-IN after three failed Modly
 * attempts (2026-12-12: Hunyuan twice and trellis2 once all returned a flat card from the only free photo, Commons
 * 'Rue Jacques-Callot Paris, Île-de-France, France - panoramio.jpg', where motorbikes hide its foot). The figure is
 * drawn three times as slices side by side, each shifted a little in depth, with a cello beside it. Sizes are photo
 * ratios against the motorbikes (figure ~2.3 m, pedestal ~1.2 m), not measured.
 * Frame: −z is the front; x across; y up from the ground (G).
 */
export const HX = 0.8
export const HZ = 0.7

// tunables (m)
const PED: [number, number, number] = [0.45, 0.4, 1.2]   // pedestal half-width, half-depth, height
const FIG_H = 2.3
const SLICES = 3
const SLICE_W = 0.13       // half-width of each slice's share of the body
const SLICE_SHIFT = 0.07   // the slices step this far in depth
const PATINA: Rgb = hex('#4f7a66')
const STONE: Rgb = hex('#bdb6a6')

function figure(q: MeshBuilder, dx: number, dz: number, sx: number, c: Rgb): void {
  const y = (f: number): number => G + PED[2] + f * FIG_H
  // legs and the drapery round them, then hips, waist, chest, neck and head (one slice's share each)
  blob(q, dx, y(0.22), dz, sx, 0.22 * FIG_H, 0.16, shade(c, 0.9), 8, 6)
  blob(q, dx, y(0.48), dz, sx * 1.05, 0.08 * FIG_H, 0.15, c, 8, 5)
  blob(q, dx, y(0.62), dz, sx * 0.85, 0.08 * FIG_H, 0.12, c, 8, 5)
  blob(q, dx, y(0.74), dz - 0.02, sx * 0.95, 0.06 * FIG_H, 0.13, shade(c, 1.08), 8, 5)
  blob(q, dx * 0.6, y(0.86), dz, 0.07, 0.04 * FIG_H, 0.07, c, 6, 4)
  blob(q, dx * 0.6, y(0.93), dz - 0.01, 0.085, 0.05 * FIG_H, 0.1, shade(c, 1.1), 8, 5)
}

function draw(q: MeshBuilder): void {
  box(q, 0, G + PED[2] / 2, 0, PED[0], PED[2] / 2, PED[1], STONE, FIXED)
  box(q, 0, G + PED[2] - 0.03, 0, PED[0] + 0.03, 0.03, PED[1] + 0.03, shade(STONE, 1.06), FIXED)
  box(q, 0, G + PED[2] + 0.04, 0, 0.3, 0.04, 0.25, shade(PATINA, 0.8), FIXED)   // the cast's own plinth
  for (let i = 0; i < SLICES; i++) {
    const t = i - (SLICES - 1) / 2
    figure(q, t * SLICE_W * 1.6, (i % 2 ? 1 : -1) * SLICE_SHIFT, SLICE_W, i === 1 ? PATINA : shade(PATINA, 0.88 + 0.1 * i))
  }
  // the arms: one hanging, one bent across the body
  const y = (f: number): number => G + PED[2] + f * FIG_H
  beam(q, [-0.3, y(0.76), 0], [-0.36, y(0.5), -0.04], 0.045, PATINA, 0.045)
  beam(q, [0.3, y(0.76), 0], [0.12, y(0.6), -0.16], 0.045, PATINA, 0.045)
  // a cello cut in at her right side: body, neck and scroll
  blob(q, 0.42, y(0.3), -0.05, 0.17, 0.26, 0.08, shade(hex('#5c4a32'), 1.0), 10, 6)
  beam(q, [0.42, y(0.42), -0.05], [0.4, y(0.72), -0.06], 0.025, shade(PATINA, 0.8), 0.02)
  blob(q, 0.4, y(0.74), -0.06, 0.03, 0.04, 0.03, shade(PATINA, 0.8), 6, 4)
}

export function sculptureVenusDesArts(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
