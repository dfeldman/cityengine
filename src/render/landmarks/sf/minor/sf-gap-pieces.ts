/**
 * Two SF_STATUE_GAPS.md rows, procedural only (2026-12-13):
 * - Phoebe Hearst Fountain, Golden Gate Park (Wikidata Q76888120; Commons USA-San Francisco-Phoebe Hearst Fountain-1.jpg):
 *   a tiered pale stone fountain: an octagonal pool, a fluted pedestal, a wide shell bowl, a column, a small top bowl and
 *   finial. Lathed; sizes estimated from the photograph against the bench rail, to ~20%. Water not drawn.
 * - Pink Triangle Park and Memorial, Castro (Q1893618; Commons Pink Triangle Park and Memorial.jpg, Pink triangle
 *   park.jpg): fifteen grey granite pylons, each with a pink triangle on its face, standing in two rows on the slope round
 *   a pink stone triangle. Pylon sizes and the layout estimated.
 * Frame: +x east, +z north; turned to `bearing`; on fit.groundAt (pylons each on their own ground).
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

/** tunables, metres: (radius, y) outlines, lathed */
export const HEARST_FOUNTAIN = {
  stone: [0.8, 0.74, 0.64] as Rgb,
  water: [0.32, 0.42, 0.45] as Rgb,
  pool: { r: 2.3, rim: 0.55, wall: 0.25, water: 0.4 },      // octagonal pool: outer radius, rim top, wall thickness
  body: [[0.75, 0], [0.75, 0.25], [0.55, 0.4], [0.42, 0.6], [0.38, 1.3], [0.5, 1.45], [0.9, 1.55], [1.45, 1.75], [1.5, 1.95],
    [1.35, 1.98], [0.3, 1.9], [0.22, 2.05], [0.2, 2.85], [0.28, 2.95], [0.62, 3.05], [0.64, 3.2], [0.5, 3.2], [0.14, 3.15],
    [0.12, 3.6], [0.22, 3.75], [0.1, 4.05], [0.04, 4.3], [0, 4.35]] as [number, number][],
}

export function hearstFountain(out: MeshBuilder, fit: Fit): void {
  const F = HEARST_FOUNTAIN, P = F.pool
  const g = surfaceTag('ashlar')
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const sink = Math.min(y0, ground(P.r, 0), ground(-P.r, 0), ground(0, P.r), ground(0, -P.r)) - y0 - 0.3
  const part = new MeshBuilder()
  // the octagonal pool: its wall, then the water inside
  lathe(part, 0, 0, [[P.r, sink], [P.r, P.rim], [P.r - P.wall, P.rim], [P.r - P.wall, 0.05]], 8, F.stone, g,
    { phase: Math.PI / 8, hard: true })
  lathe(part, 0, 0, [[P.r - P.wall, P.water], [0.01, P.water]], 8, F.water, surfaceTag('glass'), { phase: Math.PI / 8 })
  lathe(part, 0, 0, [[P.r - P.wall, sink], [P.r - P.wall, 0.05], [0.01, 0.05]], 8, F.stone, g, { phase: Math.PI / 8 })
  lathe(part, 0, 0, F.body, 20, F.stone, g)
  const m = new MeshBuilder()
  rotated(m, part, 0)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}

export const PINK_TRIANGLE = {
  bearing: 0,       // the rows run east-west across the slope (guess)
  granite: [0.55, 0.55, 0.56] as Rgb,
  pink: [0.86, 0.42, 0.6] as Rgb,
  gravel: [0.85, 0.62, 0.68] as Rgb,
  /** pylon: half width, half depth, height; the triangle on its face: half width, height, centre from the top */
  pylon: { hx: 0.16, hz: 0.12, h: 1.5, tri: 0.12, triH: 0.2, triY: 0.25 },
  /** two rows: z, x from, x to, count (8 + 7 = 15) */
  rows: [[-3.5, -8, 8, 8], [3.5, -7, 7, 7]] as [number, number, number, number][],
  /** the pink stone triangle between the rows: half base, height (pointing +z) */
  triangle: { hb: 3.2, h: 4.2 },
}

export function pinkTriangleMemorial(out: MeshBuilder, fit: Fit): void {
  const T = PINK_TRIANGLE, Y = T.pylon
  const b = (T.bearing * Math.PI) / 180
  const ground = (x: number, z: number): number => {
    // pylons stand on the ground under their own feet: local → world offset by the bearing
    const wx = x * Math.cos(b) + z * Math.sin(b), wz = -x * Math.sin(b) + z * Math.cos(b)
    return fit.groundAt?.(wx, wz) ?? 0
  }
  const g = surfaceTag('granite')
  const part = new MeshBuilder()
  for (const [z, x0, x1, n] of T.rows) {
    for (let k = 0; k < n; k++) {
      const x = x0 + ((x1 - x0) * k) / (n - 1)
      const y = ground(x, z)
      box(part, x, y + (Y.h - 0.3) / 2, z, Y.hx, (Y.h + 0.3) / 2, Y.hz, T.granite, g)
      // the pink triangle on the face toward the middle, point down
      const s = z < 0 ? 1 : -1
      const fz = z + s * (Y.hz + 0.01), ty = y + Y.h - Y.triY
      const tri = new MeshBuilder()
      box(tri, 0, 0, 0, Y.tri, Y.triH / 4, 0.01, T.pink, g)
      box(tri, 0, -Y.triH / 2, 0, Y.tri / 2, Y.triH / 4, 0.01, T.pink, g)
      for (let i = 0; i < tri.positions.length; i += 3) {
        tri.positions[i] += x; tri.positions[i + 1] += ty; tri.positions[i + 2] += fz
      }
      rotated(part, tri, 0)
    }
  }
  // the pink stone triangle: thin slabs stepping in, following the ground at the middle
  const TR = T.triangle, steps = 6, yc = ground(0, 0)
  for (let k = 0; k < steps; k++) {
    const z0 = -TR.h / 2 + (TR.h * k) / steps, z1 = z0 + TR.h / steps
    const hw = TR.hb * (1 - (k + 0.5) / steps)
    box(part, 0, yc + 0.03, (z0 + z1) / 2, hw, 0.08, (z1 - z0) / 2, T.gravel, surfaceTag('setts'))
  }
  rotated(out, part, b)
}
