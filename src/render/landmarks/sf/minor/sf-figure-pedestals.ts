/**
 * Pedestals of single bronzes in San Francisco (SF_MINOR_MONUMENTS.md section A, 2026-12-12). PEDESTALS ONLY: the
 * figures are Modly GLBs attached in public/landmarks/san-francisco-statues.json at each spec's `top`.
 * - Hall McAllister (A21, Aitken 1904, McAllister St by City Hall): a round granite disc, a flared base, a plain round
 *   shaft lettered on its front, a thin cap (Commons DSC02819/02820, scaled off the 2.4 m figure, to ~15%).
 * - Frank Marini (A20, Quilici 1949, Marini Plaza): a polished grey granite block with a bronze plaque on its front, on a
 *   low slab (Commons Marini Plaza.jpg).
 * - Christopher Columbus (A26, di Colbertaldo 1957, Pioneer Park by Coit Tower; removed 2020, kept here at the owner's
 *   wish): a round granite drum on a moulded base inside a low round planter wall (Commons "Frontal, Christopher
 *   Columbus statue, Pioneer Park, SF.jpg"; sizes scaled off the 3.7 m figure).
 * Frame: +x east, +z north; each turned so its front (+z) faces `bearing`; drawn on fit.groundAt at the middle and
 * sunk to the lowest ground under its foot.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

type Spec = {
  bearing: number; stone: Rgb
  /** a round pedestal: (radius, y) up the outline, lathed; y over the middle's ground */
  profile?: [number, number][]
  /** a square one: half widths (x across the front, z) and tops */
  courses?: { hx: number; hz: number; top: number; c?: Rgb }[]
  /** a panel on the front at radius/half depth `d`: centre y, half width, half height, colour (lettering, a plaque) */
  panels: { d: number; y: number; hx: number; hy: number; c: Rgb }[]
  /** a low round planter wall round it (Columbus): radii, top, the planted ground's colour */
  planter?: { r0: number; r1: number; top: number; soil: Rgb }
  top: number
  /** the footprint radius to look for the lowest ground under */
  foot: number
}

const GRANITE: Rgb = [0.74, 0.73, 0.7]
/** tunables, metres */
export const SF_FIGURE_PEDESTALS: Record<'mcallister' | 'marini' | 'columbus', Spec> = {
  mcallister: {
    bearing: 0,     // guess: to McAllister Street
    stone: GRANITE,
    profile: [[1.6, -0.4], [1.6, 0.28], [0.95, 0.28], [0.95, 0.48], [0.62, 0.82], [0.5, 0.95], [0.5, 2.8], [0.56, 2.84],
      [0.56, 2.98]],
    panels: [{ d: 0.5, y: 2.2, hx: 0.32, hy: 0.32, c: [0.62, 0.61, 0.58] }],
    top: 2.98, foot: 1.6,
  },
  marini: {
    bearing: 90,    // guess
    stone: [0.52, 0.52, 0.53],
    courses: [{ hx: 0.48, hz: 0.42, top: 0.12, c: [0.6, 0.6, 0.6] }, { hx: 0.36, hz: 0.3, top: 1.25 }, { hx: 0.38, hz: 0.32, top: 1.3 }],
    panels: [{ d: 0.3, y: 0.75, hx: 0.24, hy: 0.28, c: [0.26, 0.22, 0.16] }],
    top: 1.3, foot: 0.5,
  },
  columbus: {
    bearing: 327,   // away from Coit Tower (behind him in the photographs)
    stone: [0.7, 0.69, 0.66],
    profile: [[1.95, -0.4], [1.95, 0.25], [1.75, 0.35], [1.6, 0.45], [1.6, 1.25], [1.72, 1.3], [1.72, 1.42]],
    panels: [{ d: 1.6, y: 0.85, hx: 0.45, hy: 0.32, c: [0.3, 0.3, 0.28] }],
    planter: { r0: 4.4, r1: 4.8, top: 0.6, soil: [0.25, 0.33, 0.18] },
    top: 1.42, foot: 4.8,
  },
}

function pedestal(out: MeshBuilder, fit: Fit, P: Spec): void {
  const g = surfaceTag('granite')
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const lowest = Math.min(y0, ...Array.from({ length: 8 }, (_, i) => {
    const a = (i / 8) * Math.PI * 2
    return ground(P.foot * Math.sin(a), P.foot * Math.cos(a))
  }))
  const sink = lowest - y0 - 0.2
  const part = new MeshBuilder()
  if (P.profile) {
    const pr = P.profile.map(([r, y], i): [number, number] => [r, i === 0 ? Math.min(y, sink) : y])
    lathe(part, 0, 0, pr, 24, P.stone, g, { capTop: true })
  }
  if (P.courses) {
    let y = sink
    for (const c of P.courses) {
      box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.c ?? P.stone, g)
      y = c.top
    }
  }
  for (const p of P.panels) box(part, 0, p.y, p.d + 0.015, p.hx, p.hy, 0.02, p.c, g)
  if (P.planter) {
    const L = P.planter
    lathe(part, 0, 0, [[L.r1, sink], [L.r1, L.top], [L.r0, L.top], [L.r0, sink]], 40, P.stone, g)
    lathe(part, 0, 0, [[L.r0, L.top - 0.15], [0.01, L.top - 0.15]], 40, L.soil, surfaceTag('foliage'))
  }
  const m = new MeshBuilder()
  rotated(m, part, (P.bearing * Math.PI) / 180)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}

export function mcallisterPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, SF_FIGURE_PEDESTALS.mcallister) }
export function mariniPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, SF_FIGURE_PEDESTALS.marini) }
export function columbusPedestal(out: MeshBuilder, fit: Fit): void { pedestal(out, fit, SF_FIGURE_PEDESTALS.columbus) }

/**
 * The Doughboy (M. Earl Cummings, 1930, WWI memorial, Golden Gate Park near the Spreckels Temple of Music's west): the
 * bronze soldier stands on a rough boulder with a bronze plaque on its face (OSM n10098615547, direction 90), between
 * two white flagpoles (Commons Category:The Doughboy by Melvin Earl Cummings, DSC03639: sizes scaled off the ~2 m
 * figure, to ~20%). The figure is the Modly GLB sf-doughboy at DOUGHBOY.top.
 */
export const DOUGHBOY = {
  bearing: 90,      // the plaque faces east (OSM direction)
  rock: [[1.85, -0.5], [1.95, 0.5], [1.7, 1.6], [1.2, 2.35], [0.7, 2.7], [0, 2.78]] as [number, number][],
  depth: 0.75,      // the boulder's front-to-back ÷ its width
  jitter: 0.18,     // how lumpy, metres
  colour: [0.5, 0.45, 0.4] as Rgb,
  plaque: { y: 1.1, hx: 0.42, hy: 0.32, c: [0.22, 0.2, 0.15] as Rgb },
  top: 2.7,         // where his feet go (the boulder's flattened crown)
  /** off: OSM maps the two flagpoles (US and California, n-points 2.6 m N and S), and the game's flags draw them */
  poles: { draw: false, x: 3.2, h: 10, r: 0.07 },
}

export function doughboyRock(out: MeshBuilder, fit: Fit): void {
  const D = DOUGHBOY
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const sink = Math.min(y0, ground(-2, 0), ground(2, 0), ground(0, -2), ground(0, 2)) - y0 - 0.3
  const part = new MeshBuilder()
  const rock = new MeshBuilder()
  lathe(rock, 0, 0, D.rock.map(([r, y], i): [number, number] => [r, i === 0 ? Math.min(y, sink) : y]), 11, D.colour,
    surfaceTag('rock'), { hard: true })
  // lumps: push each vertex out or in by a fixed pseudo-random amount from its angle and height, and flatten front to back
  for (let i = 0; i < rock.positions.length; i += 3) {
    const x = rock.positions[i], y = rock.positions[i + 1], z = rock.positions[i + 2]
    const r = Math.hypot(x, z)
    if (r < 1e-3) continue
    const n = Math.sin(Math.atan2(x, z) * 3.7 + y * 2.3) * Math.cos(y * 1.7 - Math.atan2(x, z) * 2.1)
    const k = (r + D.jitter * n) / r
    rock.positions[i] = x * k
    rock.positions[i + 2] = z * k * D.depth
    if (y > D.top) rock.positions[i + 1] = D.top + (y - D.top) * 0.3
  }
  rotated(part, rock, 0)
  const P = D.plaque
  box(part, 0, P.y, 1.82 * D.depth, P.hx, P.hy, 0.16, P.c, surfaceTag('metal'))   // thick, so it shows through the lumps
  for (const s of D.poles.draw ? [1, -1] : []) {
    lathe(part, s * D.poles.x, 0, [[D.poles.r * 1.6, sink], [D.poles.r * 1.6, 0.4], [D.poles.r, 0.5], [D.poles.r * 0.6, D.poles.h]],
      8, [0.92, 0.92, 0.9], surfaceTag('metal'), { capTop: true })
    lathe(part, s * D.poles.x, 0, [[0.01, D.poles.h], [0.12, D.poles.h + 0.12], [0.01, D.poles.h + 0.24]], 8, [0.8, 0.65, 0.25],
      surfaceTag('metal'))
  }
  const m = new MeshBuilder()
  rotated(m, part, (D.bearing * Math.PI) / 180)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}
