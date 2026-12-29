import type { MeshBuilder } from '../../buildings.ts'
import { type Rgb } from '../../models.ts'
import { prism } from '../kit.ts'

/**
 * The round fountain in the middle of the Cour Carrée (OSM amenity=fountain, a ring of radius ~9 m; Commons "Louvre Cour
 * Carree.jpg"): a broad, low stone rim the visitors sit on, the water nearly up to it, and a cluster of jets in the middle.
 * The bed is levelled to the court (regions.json terrainTweaks) and the baked water retyped to paving (retypeAreas), so the
 * only water is this builder's.
 *
 * Entry: procedural `courCarreeFountain` at the ring's centre, baseY the court (+2.4). Metres from the centre, +z north.
 */

// ---- tunables
/** the rim's inner and outer radius, and its top above the court, m */
const R_IN = 8.4
const R_OUT = 9.4
const RIM_TOP = 0.45
/** the rim's top is rounded off on the outside: the outer face stops this far under the top, a sloped band above it */
const RIM_BEVEL = 0.12
/** segments round the circle */
const SEGS = 64
/** the water, m above the court */
const WATER_Y = 0.33
/** the jets: the middle one's height, the ring of lesser ones round it (count, radius, height, lean outward m/s) */
const JET_H = 3.2
const RING_N = 8
const RING_R = 0.9
const RING_H = 1.7
const RING_LEAN = 0.6
/** the low plinth the jets rise from */
const PLINTH_R = 1.3
const PLINTH_H = 0.42
const STONE: Rgb = [0.64, 0.61, 0.55]
const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
const FIXED = 0

export function courCarreeFountain(out: MeshBuilder): void {
  const pt = (r: number, i: number): [number, number] => [Math.cos((i / SEGS) * Math.PI * 2) * r, Math.sin((i / SEGS) * Math.PI * 2) * r]
  for (let i = 0; i < SEGS; i++) {
    const [ax, az] = pt(R_OUT, i), [bx, bz] = pt(R_OUT, i + 1)
    const [cx, cz] = pt(R_IN, i), [dx, dz] = pt(R_IN, i + 1)
    const [ex, ez] = pt(R_OUT - 0.18, i), [fx, fz] = pt(R_OUT - 0.18, i + 1)
    const m = ((i + 0.5) / SEGS) * Math.PI * 2, nx = Math.cos(m), nz = Math.sin(m)
    const y0 = -0.1, yb = RIM_TOP - RIM_BEVEL
    // the outer face, the bevel, the flat top, the inner face down into the water
    out.quad([[bx, y0, bz], [ax, y0, az], [ax, yb, az], [bx, yb, bz]], [nx, 0, nz], UV, STONE, FIXED)
    out.quad([[bx, yb, bz], [ax, yb, az], [ex, RIM_TOP, ez], [fx, RIM_TOP, fz]], [nx * 0.6, 0.8, nz * 0.6], UV, STONE, FIXED)
    out.quad([[fx, RIM_TOP, fz], [ex, RIM_TOP, ez], [cx, RIM_TOP, cz], [dx, RIM_TOP, dz]], [0, 1, 0], UV, STONE, FIXED)
    out.quad([[cx, y0, cz], [dx, y0, dz], [dx, RIM_TOP, dz], [cx, RIM_TOP, cz]], [-nx, 0, -nz], UV, STONE, FIXED)
  }
  const ring: { x: number; z: number }[] = []
  for (let i = 0; i < SEGS; i++) { const [x, z] = pt(R_IN + 0.05, i); ring.push({ x, z }) }
  out.water.push({ kind: 'pool', ring, y: WATER_Y })
  // the jets' plinth, just awash, and the jets: one tall in the middle, a ring of lesser ones leaning out
  prism(out, 0, 0, -0.1, PLINTH_H, PLINTH_R, 24, STONE, FIXED, PLINTH_R * 0.85)
  const v = (h: number) => Math.sqrt(2 * 9.81 * h)
  out.water.push({ kind: 'jet', at: [0, PLINTH_H, 0], v: [0, v(JET_H), 0], width: 0.12 })
  for (let i = 0; i < RING_N; i++) {
    const a = (i / RING_N) * Math.PI * 2, c = Math.cos(a), s = Math.sin(a)
    out.water.push({ kind: 'jet', at: [c * RING_R, PLINTH_H, s * RING_R], v: [c * RING_LEAN, v(RING_H), s * RING_LEAN], width: 0.07 })
  }
}
