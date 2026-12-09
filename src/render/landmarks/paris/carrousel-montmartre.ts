/**
 * CARROUSEL DE MONTMARTRE (OSM way 163689495, Place Saint-Pierre, Paris 18e): the old-fashioned manège below the Sacré-Coeur steps.
 * Footprint is an ~11 m round (about 11.1 x 11.0 m). A round deck, two rings of painted horses on brass poles, a mirrored
 * centre drum, twelve gilt posts, a rounding board of panels with bulbs and a red-and-cream striped tent roof with a finial.
 * Dimensions are named constants so they can be tuned.
 */
import type { MeshBuilder } from '../../buildings.ts'
import type { Fit } from '../fit.ts'
import { prism, box, EMIT, type Rgb } from '../../models.ts'
import { surfaceTag } from '../../cartoon-material.ts'
import { horse, tube } from '../sf/wharf-carnival.ts'

type V3 = [number, number, number]
const UVQ: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

const R_MAX = 5.3            // deck radius cap (the footprint is ~11 m across)
const R_MARGIN = 0.3         // inset from the footprint half-size
const BASE_H = 0.22          // static plinth height
const DECK_H = 0.45          // rotating deck top above y0
const TOP = 3.6              // rounding board top above y0
const BOARD_H = 0.7          // rounding board panel height
const PEAK_RISE = 2.4        // tent rise above TOP
const OVERHANG = 0.5         // canopy rim beyond the posts
const POSTS = 12
const STRIPES = 24           // tent gores (even): red / cream
const PANELS = 36
const DRUM_R = 0.8           // central mirrored drum radius
const RINGS: [number, number][] = [[-0.55, 16], [-1.7, 12], [-2.8, 8]]  // [radius offset from R, horse count]
const RPM = 4.5
const HORSE_LIFT = 0.28
const BOB = 0.22

const RED: Rgb = [0.74, 0.14, 0.16], CREAM: Rgb = [0.95, 0.9, 0.78], GOLD: Rgb = [0.88, 0.72, 0.3]
const BRASS: Rgb = [0.86, 0.72, 0.36], DECK: Rgb = [0.45, 0.3, 0.2], BLUE: Rgb = [0.2, 0.36, 0.62]
const COATS: Rgb[] = [[0.95, 0.94, 0.9], [0.55, 0.36, 0.22], [0.25, 0.2, 0.18], [0.92, 0.82, 0.62], [0.7, 0.7, 0.72], [0.8, 0.5, 0.25]]
const TRIMS: Rgb[] = [RED, BLUE, [0.95, 0.75, 0.2], [0.3, 0.6, 0.35]]

export function carrouselMontmartre(out: MeshBuilder, fit: Fit): void {
  const y0 = fit.grade ?? 0
  const R = Math.max(3, Math.min(R_MAX, Math.min(fit.hx, fit.hz) - R_MARGIN))
  const MT = surfaceTag('metal'), WT = surfaceTag('clapboard')
  const TWO = Math.PI * 2
  const at = (a: number, r: number, y: number): V3 => [Math.sin(a) * r, y0 + y, Math.cos(a) * r]

  // standing plinth with a step, and the gilt posts
  prism(out, 0, 0, y0, y0 + BASE_H, R + 0.35, 32, [0.58, 0.56, 0.52], surfaceTag('concrete'))
  for (let k = 0; k < POSTS; k++) {
    const a = ((k + 0.5) / POSTS) * TWO
    tube(out, at(a, R + 0.1, BASE_H), at(a, R + 0.1, TOP - BOARD_H), 0.07, 6, k % 2 ? GOLD : CREAM, MT)
  }

  // rounding board: painted panels, gilt rails, bulbs
  for (let k = 0; k < PANELS; k++) {
    const a0 = (k / PANELS) * TWO, a1 = ((k + 1) / PANELS) * TWO, am = (a0 + a1) / 2
    const n: V3 = [Math.sin(am), 0, Math.cos(am)]
    const rb = R + OVERHANG * 0.5
    out.quad([at(a0, rb, TOP - BOARD_H), at(a1, rb, TOP - BOARD_H), at(a1, rb, TOP), at(a0, rb, TOP)], n, UVQ, k % 2 ? BLUE : RED, WT)
    out.quad([at(a0, rb + 0.01, TOP - 0.08), at(a1, rb + 0.01, TOP - 0.08), at(a1, rb + 0.01, TOP + 0.05), at(a0, rb + 0.01, TOP + 0.05)], n, UVQ, GOLD, MT)
    out.quad([at(a0, rb + 0.01, TOP - BOARD_H), at(a1, rb + 0.01, TOP - BOARD_H), at(a1, rb + 0.01, TOP - BOARD_H + 0.08), at(a0, rb + 0.01, TOP - BOARD_H + 0.08)], n, UVQ, GOLD, MT)
    const b = at(am, rb + 0.04, TOP - BOARD_H - 0.08)
    box(out, b[0], b[1], b[2], 0.05, 0.05, 0.05, [1, 0.92, 0.6], EMIT)
  }

  // striped tent roof: red / cream gores up to a peak, finial and pennant
  const PEAK = TOP + PEAK_RISE
  for (let k = 0; k < STRIPES; k++) {
    const a0 = (k / STRIPES) * TWO, a1 = ((k + 1) / STRIPES) * TWO, am = (a0 + a1) / 2
    const col = k % 2 ? CREAM : RED
    const rim = (a: number): V3 => at(a, R + OVERHANG + 0.15, TOP)
    const mid = (a: number): V3 => at(a, R * 0.45, TOP + PEAK_RISE * 0.7)
    const apex: V3 = [0, y0 + PEAK, 0]
    out.quad([rim(a0), rim(a1), mid(a1), mid(a0)], [Math.sin(am) * 0.5, 1, Math.cos(am) * 0.5], UVQ, col, WT)
    out.quad([mid(a0), mid(a1), apex, apex], [Math.sin(am) * 0.9, 1, Math.cos(am) * 0.9], UVQ, col, WT)
  }
  tube(out, [0, y0 + PEAK - 0.1, 0], [0, y0 + PEAK + 1.0, 0], 0.04, 6, GOLD, MT)
  prism(out, 0, 0, y0 + PEAK + 0.05, y0 + PEAK + 0.3, 0.16, 8, RED, MT, 0.02)
  out.quad([[0, y0 + PEAK + 0.95, 0], [0.7, y0 + PEAK + 0.8, 0.05], [0.7, y0 + PEAK + 0.8, 0.05], [0, y0 + PEAK + 0.6, 0]], [0, 0, 1], UVQ, RED, WT)
  out.quad([[0, y0 + PEAK + 0.95, 0], [0, y0 + PEAK + 0.6, 0], [0.7, y0 + PEAK + 0.8, 0.05], [0.7, y0 + PEAK + 0.8, 0.05]], [0, 0, -1], UVQ, CREAM, WT)

  // rotating part: deck, centre drum with mirrors, brass poles with painted horses
  const turn = new (out.constructor as new () => MeshBuilder)()
  prism(turn, 0, 0, y0 + BASE_H, y0 + DECK_H, R, 32, DECK, WT)
  prism(turn, 0, 0, y0 + DECK_H, y0 + TOP - BOARD_H, DRUM_R, 12, RED, WT)
  prism(turn, 0, 0, y0 + 1.0, y0 + 2.4, DRUM_R + 0.03, 12, [0.75, 0.82, 0.88], surfaceTag('glass'))
  let n = 0
  for (const [off, cnt] of RINGS) {
    const rr = R + off
    if (rr < DRUM_R + 0.7) continue
    for (let k = 0; k < cnt; k++) {
      const a = ((k + (n % 2 ? 0.5 : 0)) / cnt) * TWO
      const x = Math.sin(a) * rr, z = Math.cos(a) * rr
      const heading = Math.atan2(-Math.sin(a), Math.cos(a))
      const bob = BOB * Math.sin(k * 1.9 + rr)
      tube(turn, [x, y0 + DECK_H, z], [x, y0 + TOP - BOARD_H - 0.1, z], 0.03, 6, BRASS, MT)
      horse(turn, x, y0 + DECK_H + HORSE_LIFT + bob, z, heading, COATS[(k + n) % COATS.length], TRIMS[(k * 3 + n) % TRIMS.length], WT)
    }
    n++
  }
  out.rotors.push({ x: 0, y: 0, z: 0, nx: 0, ny: 1, nz: 0, mb: turn, rpm: RPM })
}
