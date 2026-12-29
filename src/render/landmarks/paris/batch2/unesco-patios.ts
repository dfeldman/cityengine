/**
 * UNESCO'S SUNKEN PATIOS (Bernard Zehrfuss, the Fontenoy offices under the lawn, 1965): six courts let into the great lawn
 * west of the Y, in a 3 × 2 grid turned 45° about Erik Reitzel's globe, each lighting two floors of offices below, framed
 * by a clipped hedge at the lip, with a paved floor, an L of blue pool, a raised bed with a small tree and a vent stack
 * (owner, 2026-12-11: "6 sunken gardens around the wire globe"). Plan read off the IGN ortho (0.2 m), registered on the
 * Y's arm ends and the globe. OSM maps none of it. x east, z north about the grid's middle.
 *
 * The ground mesh cannot be cut (buren-columns.ts), so the courts are drawn at the lawn's level with PATIO_DEPTH 0;
 * their inner office walls are ready for the day the ground is cut, drawn only when PATIO_DEPTH > 0.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { topiaryBox, topiaryStandard } from '../../../topiary.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade, type Rgb } from '../../kit.ts'

/** the grid: column offsets along a (north-east) and row offsets along b (north-west), metres from the middle */
const COLS = [27.9, -0.5, -28.9], ROWS = [19.2, -21.0]
/** one court: across (along a), long (along b), the hedge's width and height, how deep the floor lies (the lidar, 2026-12-11:
 *  6.8 m, floors at 31.3 m NGF under a lawn at 38.1 m; 0 until the ground can be cut) */
const PA = 15, PB = 25, HEDGE_W = 1.0, HEDGE_H = 1.1, PATIO_DEPTH = 0
/** the hedges' heading: a box's w (x) axis turned onto the court's a axis */
const HEADING_A = -Math.PI / 4

const PAVE: Rgb = hex('#9c9890'), PAVE_LT: Rgb = hex('#cfcac0'), POOL: Rgb = hex('#3f9fd0'), COPING: Rgb = hex('#e3e0d8')
const HEDGE: Rgb = hex('#2f4a2a'), BED: Rgb = hex('#4f6e34'), LEAF: Rgb = hex('#5d7d3a'), TRUNK: Rgb = hex('#5a4634')
const CONC: Rgb = hex('#a9a598'), WIN: Rgb = hex('#6f8792')
const R = Math.SQRT1_2
const UVQ: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

export function unescoPatios(out: MeshBuilder, fit: Fit): void {
  // (the entry is draped: every vertex is lifted by the ground under it, so the lawn is y = 0 here, not the grade)
  void fit
  const y = 0
  const stone = surfaceTag('concrete'), tile = surfaceTag('tile'), leaf = surfaceTag('foliage'), glass = surfaceTag('glass')
  let n = 0
  for (const ca of COLS) for (const cb of ROWS) {
    const i = n++
    // the court's own axes: p along a, q along b; alternate courts mirrored so no two read the same
    const fp = i % 2 ? -1 : 1, fq = i >= 3 ? -1 : 1
    const W = (p: number, q: number, h: number): [number, number, number] => {
      const a = ca + p * fp, b = cb + q * fq
      return [(a - b) * R, h, (a + b) * R]
    }
    /** a box in the court's axes, p0..p1 × q0..q1, y0..y1: its top and four sides */
    const box = (p0: number, p1: number, q0: number, q1: number, y0: number, y1: number, c: Rgb, tag: number): void => {
      const A = W(p0, q0, 0), B = W(p1, q0, 0), C = W(p1, q1, 0), D = W(p0, q1, 0)
      const at = (P: [number, number, number], h: number): [number, number, number] => [P[0], h, P[2]]
      out.quad([at(A, y1), at(B, y1), at(C, y1), at(D, y1)], [0, 1, 0], UVQ, c, tag)
      for (const [P, Q] of [[A, B], [B, C], [C, D], [D, A]] as const) {
        const dx = Q[0] - P[0], dz = Q[2] - P[2], L = Math.hypot(dx, dz) || 1
        const mx = (P[0] + Q[0]) / 2 - (A[0] + C[0]) / 2, mz = (P[2] + Q[2]) / 2 - (A[2] + C[2]) / 2
        let nx = dz / L, nz = -dx / L
        if (nx * mx + nz * mz < 0) { nx = -nx; nz = -nz }
        out.quad([at(P, y0), at(Q, y0), at(Q, y1), at(P, y1)], [nx, 0, nz], UVQ, shade(c, 0.9), tag)
      }
    }
    const fl = y - PATIO_DEPTH, ha = PA / 2, hb = PB / 2
    // the floor, paved, and a paler terrace at one end
    box(-ha, ha, -hb, hb, fl - 0.1, fl + 0.04, PAVE, stone)
    box(-ha + 0.4, 0, hb - 5.5, hb - 0.4, fl + 0.04, fl + 0.08, PAVE_LT, stone)
    // the L of pool, in a white coping
    box(-ha + 1.2, -1.2, -hb + 1.2, 3, fl + 0.04, fl + 0.2, COPING, stone)
    box(-ha + 1.2, ha - 4.5, -hb + 1.2, -hb + 4.6, fl + 0.04, fl + 0.2, COPING, stone)
    box(-ha + 1.5, -1.5, -hb + 1.5, 2.7, fl + 0.2, fl + 0.22, POOL, tile)
    box(-ha + 1.5, ha - 4.8, -hb + 1.5, -hb + 4.3, fl + 0.2, fl + 0.22, POOL, tile)
    // the raised bed, its small tree, and the vent stack in the far corner
    box(0.4, ha - 1.0, -1.5, hb - 6.5, fl + 0.04, fl + 0.55, BED, leaf)
    const T = W(ha / 2, (hb - 8) / 2, 0)
    topiaryStandard(out, T[0], fl + 0.55, T[2], 1.8, 1.4, LEAF, TRUNK, { seed: 31 + i, sink: 0 })
    box(ha - 3.0, ha - 1.2, -hb + 1.2, -hb + 3.0, fl + 0.04, fl + 2.6, CONC, stone)
    // the clipped hedge round the lip: two long runs along b, two short along a, as watertight clipped boxes
    for (const s of [-1, 1]) {
      const L = W(s * (ha + HEDGE_W / 2), 0, 0)
      topiaryBox(out, L[0], y, L[2], HEDGE_W, PB + 2 * HEDGE_W, HEDGE_H, HEDGE, { heading: HEADING_A, seed: 7 * i + s })
      const S = W(0, s * (hb + HEDGE_W / 2), 0)
      topiaryBox(out, S[0], y, S[2], PA, HEDGE_W, HEDGE_H, HEDGE, { heading: HEADING_A, seed: 7 * i + s + 3 })
    }
    // the office walls of the two floors below, for when the court is really sunk: ribbon windows between concrete bands
    if (PATIO_DEPTH > 0) {
      for (const [p0, q0, p1, q1] of [[-ha, -hb, ha, -hb], [ha, -hb, ha, hb], [ha, hb, -ha, hb], [-ha, hb, -ha, -hb]] as const) {
        const A = W(p0, q0, 0), B = W(p1, q1, 0), C = W(0, 0, 0)
        const mx = (A[0] + B[0]) / 2 - C[0], mz = (A[2] + B[2]) / 2 - C[2], L = Math.hypot(mx, mz) || 1
        const nn: [number, number, number] = [-mx / L, 0, -mz / L]
        const floors = Math.max(1, Math.round(PATIO_DEPTH / 3.3))
        for (let f = 0; f < floors; f++) {
          const h0 = fl + (PATIO_DEPTH * f) / floors, h1 = fl + (PATIO_DEPTH * (f + 1)) / floors
          out.quad([[A[0], h0, A[2]], [B[0], h0, B[2]], [B[0], h0 + 0.9, B[2]], [A[0], h0 + 0.9, A[2]]], nn, UVQ, CONC, stone)
          out.quad([[A[0], h0 + 0.9, A[2]], [B[0], h0 + 0.9, B[2]], [B[0], h1 - 0.5, B[2]], [A[0], h1 - 0.5, A[2]]], nn, UVQ, WIN, glass)
          out.quad([[A[0], h1 - 0.5, A[2]], [B[0], h1 - 0.5, B[2]], [B[0], h1, B[2]], [A[0], h1, A[2]]], nn, UVQ, CONC, stone)
        }
      }
    }
  }
}
