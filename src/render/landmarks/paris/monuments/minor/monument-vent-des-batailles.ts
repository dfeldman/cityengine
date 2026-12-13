import type { MeshBuilder } from '../../../../buildings.ts'
import { box, type Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'
import { blob, taperedPlate, UV } from './monument-kit.ts'
import { surfaceTag } from '../../../../cartoon-material.ts'

/*
 * VENT DES BATAILLES (Albert Féraud; memorial to Général Kœnig and the Free French at Bir Hakeim, place du
 * Général-Kœnig by the Porte Maillot; OSM n12025332853): a heap of polished stainless steel — great tubes like shell
 * cases, crumpled and torn sheets, a few rods — tumbling over a planted mound, behind a long low wall of grey granite
 * cut with Kœnig's words ("… que la France vous regarde et que vous êtes son orgueil"). Frame: −z the inscribed face,
 * x along the wall, y up from the ground (G). From two Commons photos (Monument Vent Batailles - Paris XVI, 2026-07-20):
 * wall ~0.95 m high scaled off its lettering; its 12 m length, the heap's ~4 m height and spread, and which way the wall
 * faces, are GUESSED (the photos are close-ups). The tubes' and sheets' placing is generated.
 */
export const HX = 6.4
export const HZ = 4.2

// tunables (metres)
const WALL_L = 12, WALL_H = 0.95, WALL_T = 0.4, WALL_Z = -3.4   // the inscribed granite wall
const STEP_H = 0.12, STEP_OUT = 0.25                             // its foot
const MOUND_H = 0.7                                              // the planted mound behind
const TUBES = 9, SHEETS = 12
const HEAP_X = 4.2, HEAP_Z = 1.4, HEAP_H = 4.2                   // the steel heap's half-spread and top
const GRANITE: Rgb = hex('#8b8a86')
const STEEL: Rgb = hex('#b9bcbf')
const EARTH: Rgb = hex('#4f5a35')

type V3 = [number, number, number]

function rnd(i: number): number {
  const s = Math.sin(i * 57.3 + 9.1) * 43758.5453
  return s - Math.floor(s)
}

/** A straight round tube p0..p1 of radius r, open ends, drawn with `tag` (the kit's sweptTube is tag 0, which turns pale steel to ashlar). */
function tube(q: MeshBuilder, p0: V3, p1: V3, r: number, c: Rgb, tag: number, n = 14): void {
  const d: V3 = [p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]]
  const l = Math.hypot(d[0], d[1], d[2]) || 1
  const t: V3 = [d[0] / l, d[1] / l, d[2] / l]
  let s: V3 = Math.abs(t[1]) > 0.9 ? [1, 0, 0] : [t[2], 0, -t[0]]
  const sl = Math.hypot(s[0], s[1], s[2]); s = [s[0] / sl, s[1] / sl, s[2] / sl]
  const u: V3 = [t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]]
  const dir = (k: number): V3 => { const a = (k / n) * Math.PI * 2; return [s[0] * Math.cos(a) + u[0] * Math.sin(a), s[1] * Math.cos(a) + u[1] * Math.sin(a), s[2] * Math.cos(a) + u[2] * Math.sin(a)] }
  for (let k = 0; k < n; k++) {
    const a = dir(k), b = dir(k + 1), m = dir(k + 0.5)
    const P = (p: V3, v: V3): V3 => [p[0] + v[0] * r, p[1] + v[1] * r, p[2] + v[2] * r]
    q.quad([P(p0, a), P(p0, b), P(p1, b), P(p1, a)], m, UV, c, tag)
  }
}

function draw(q: MeshBuilder): void {
  const gran = surfaceTag('granite'), metal = surfaceTag('metal')
  // the wall, its foot step and the inscription lines
  box(q, 0, G + STEP_H / 2, WALL_Z - STEP_OUT / 2, WALL_L / 2 + STEP_OUT, STEP_H / 2, WALL_T / 2 + STEP_OUT / 2, shade(GRANITE, 0.92), gran)
  box(q, 0, G + WALL_H / 2, WALL_Z, WALL_L / 2, WALL_H / 2, WALL_T / 2, GRANITE, gran)
  for (let r = 0; r < 3; r++) {
    const y = G + WALL_H * (0.8 - r * 0.22), w = WALL_L * (0.92 - r * 0.25)
    box(q, 0, y, WALL_Z - WALL_T / 2 - 0.004, w / 2, 0.045, 0.005, shade(GRANITE, 0.62), gran)
  }
  // the mound
  blob(q, [0, G - 0.2, HEAP_Z * 0.3], [HEAP_X + 1, MOUND_H + 0.2, HEAP_Z + 1.3], EARTH, { tag: surfaceTag('foliage'), rings: 6, segs: 18 })
  const base = G + MOUND_H * 0.7
  // the tubes, tumbled
  for (let i = 0; i < TUBES; i++) {
    const cx = (rnd(i) * 2 - 1) * HEAP_X * 0.8, cz = (rnd(i + 20) * 2 - 1) * HEAP_Z
    const r = 0.3 + rnd(i + 40) * 0.3, len = 1.6 + rnd(i + 60) * 1.6
    const a = rnd(i + 80) * Math.PI, tilt = (rnd(i + 100) * 0.9 + 0.1) * (i % 3 === 0 ? 1.2 : 0.5)
    const d: V3 = [Math.cos(a) * Math.cos(tilt), Math.sin(tilt), Math.sin(a) * Math.cos(tilt)]
    const cy = base + r + rnd(i + 120) * (HEAP_H - 2 * r - base + G) * 0.55
    const p0: V3 = [cx - d[0] * len / 2, Math.max(base, cy - d[1] * len / 2), cz - d[2] * len / 2]
    const p1: V3 = [cx + d[0] * len / 2, cy + d[1] * len / 2, cz + d[2] * len / 2]
    tube(q, p0, p1, r, shade(STEEL, 0.9 + rnd(i) * 0.2), metal)
    blob(q, p1, [r * 0.75, r * 0.75, r * 0.75], STEEL, { tag: metal, rings: 6, segs: 12 })
  }
  // crumpled and torn sheets, leaning out of the heap
  for (let i = 0; i < SHEETS; i++) {
    const a = (i / SHEETS) * Math.PI * 2 + rnd(i + 300)
    const foot: V3 = [Math.cos(a) * HEAP_X * 0.55 * rnd(i + 310), base, Math.sin(a) * HEAP_Z * 0.8]
    const lean = 0.3 + rnd(i + 320) * 0.5
    const h = 1.8 + rnd(i + 330) * (HEAP_H - 2)
    const top: V3 = [foot[0] + Math.cos(a) * h * lean, base + h, foot[2] + Math.sin(a) * h * lean * 0.6]
    const s: V3 = [-Math.sin(a + 0.6), 0, Math.cos(a + 0.6)]
    taperedPlate(q, foot, top, s, 1.0 + rnd(i + 340) * 0.8, 0.12, 0.02, shade(STEEL, 0.85 + rnd(i + 350) * 0.3), metal)
  }
  // a pale stone stele standing in the heap
  box(q, -1.2, G + 1.5, 0.6, 0.35, 1.5, 0.22, hex('#a9a59b'), surfaceTag('concrete'))
}

export function monumentVentDesBatailles(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
