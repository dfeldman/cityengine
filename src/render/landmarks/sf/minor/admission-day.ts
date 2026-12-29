/**
 * The ADMISSION DAY MONUMENT (Native Sons' monument; Douglas Tilden, 1897), Market, Post and Montgomery (SF_MINOR_MONUMENTS.md
 * S3, 2026-12-12). COLUMN ONLY: the winged figure holding the open book overhead is the Modly GLB sf-admission-day-angel,
 * attached in public/landmarks/san-francisco-statues.json at ADMISSION_DAY.top over the column; the bronze miner with his
 * flag is the older pool entry admission-day-miner (own lat/lon, 3.6 m from OSM's point at bearing 50, on a 0.9 m plinth),
 * left as it is. Read from the Commons photographs (Category:Admission Day Monument: Angel DSC03530, Flag waver DSC03527,
 * 2013 - 1, Tilden Admission Day Monument.jpg), scaled against a ~2 m miner, so to ~15%: a granite stepped base, a square
 * die the miner stands against, a plain round shaft, a carved flaring capital, a deep square abacus with a dentil band,
 * the top block. The column stands COLUMN.d metres from OSM's point toward the miner, so his back is just in front of the
 * die (the real one stands against the shaft); the base's top course is at the miner plinth's 0.9 m, so the two merge.
 * Frame: +x east, +z north; drawn facing +z and turned to `bearing`; heights over the ground at the column (fit.groundAt).
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

const GRANITE: Rgb = [0.7, 0.68, 0.63]
const GRANITE_DARK: Rgb = [0.6, 0.58, 0.54]

/** tunables, metres */
export const ADMISSION_DAY = {
  /** compass bearing the miner faces (the miner entry's bearing: down Market) */
  bearing: 50,
  /** the column's centre, metres from OSM's point along `bearing` (the miner stands at 3.6) */
  d: 2.2,
  /** square courses: half width and top */
  courses: [
    { h: 1.6, top: 0.35, dark: true },    // lower step
    { h: 1.25, top: 0.9, dark: true },    // upper step, level with the miner's plinth
    { h: 0.8, top: 2.55 },                // the die
    { h: 0.92, top: 2.8 },                // its cornice
    { h: 0.66, top: 3.05 },               // the shaft's plinth
  ] as { h: number; top: number; dark?: boolean }[],
  /** the shaft: radius at foot and top, top height */
  shaft: { r0: 0.46, r1: 0.4, top: 8.5 },
  /** the capital: radius at its top, height */
  capital: { r: 0.62, h: 0.6 },
  /** the square head above the capital: [half width, top] courses (abacus, dentil band, top block) */
  head: [[0.78, 9.35], [0.7, 9.85], [0.84, 10.0], [0.76, 10.25]] as [number, number][],
  /** the inscription panel on the die's front: centre y, half width, half height */
  panel: { y: 1.75, hx: 0.5, hy: 0.45 },
  /** the angel's feet (the top block's top): where sf-admission-day-angel is attached */
  top: 10.25,
}

/** the column's centre in the landmark's frame (for the angel's attach point) */
export function admissionDayColumnXZ(): [number, number] {
  const b = (ADMISSION_DAY.bearing * Math.PI) / 180
  return [ADMISSION_DAY.d * Math.sin(b), ADMISSION_DAY.d * Math.cos(b)]
}

export function admissionDayColumn(out: MeshBuilder, fit: Fit): void {
  const A = ADMISSION_DAY
  const [cx, cz] = admissionDayColumnXZ()
  const y0 = fit.groundAt?.(cx, cz) ?? 0
  const g = surfaceTag('granite')
  const part = new MeshBuilder()
  let y = -0.3      // a little below ground, for a slope
  for (const c of A.courses) {
    box(part, 0, (y + c.top) / 2, 0, c.h, (c.top - y) / 2, c.h, c.dark ? GRANITE_DARK : GRANITE, g)
    y = c.top
  }
  box(part, 0, A.panel.y, 0.8 + 0.01, A.panel.hx, A.panel.hy, 0.02, GRANITE_DARK, g)
  const s = A.shaft, k = A.capital
  lathe(part, 0, 0, [[s.r0 + 0.08, y], [s.r0 + 0.08, y + 0.12], [s.r0, y + 0.22], [s.r1, s.top], [s.r1 + 0.04, s.top],
    [s.r1 + 0.04, s.top + 0.06], [k.r, s.top + k.h]], 16, GRANITE, g, { capTop: true })
  y = s.top + k.h
  for (const [h, top] of A.head) {
    box(part, 0, (y + top) / 2, 0, h, (top - y) / 2, h, GRANITE, g)
    y = top
  }
  const m = new MeshBuilder()
  rotated(m, part, (A.bearing * Math.PI) / 180)
  // to the column's centre, on the ground there
  for (let i = 0; i < m.positions.length; i += 3) {
    m.positions[i] += cx
    m.positions[i + 1] += y0
    m.positions[i + 2] += cz
  }
  rotated(out, m, 0)
}
