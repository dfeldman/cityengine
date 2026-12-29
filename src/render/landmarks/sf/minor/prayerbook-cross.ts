/**
 * The Prayerbook Cross, Golden Gate Park (Ernest Coxhead, 1894; SF_MINOR_MONUMENTS.md A22, 2026-12-12): a Celtic cross of
 * grey sandstone 17 m high (OSM n1736642828 height 17, min_height 2.1: the stepped base) on its hill west of Rainbow
 * Falls, commemorating the first prayer-book service on the Pacific coast (Drake's chaplain, 1579). Procedural only.
 * Read from Commons "Prayerbook Cross - Golden Gate Park - San Francisco, CA.jpg" and its 2–5: a tapering square shaft
 * with carved panels up its front, arms with flared ends, the ring joining them, a short top arm with a cap. Widths
 * scaled off the 17 m height, to ~15%.
 * Frame: +x east, +z north; the cross's face (+z) turned to `bearing`; on fit.groundAt at the middle.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, tube, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

/** tunables, metres */
export const PRAYERBOOK_CROSS = {
  bearing: 90,      // guess: the inscribed face to the east, toward the drive
  stone: [0.55, 0.54, 0.5] as Rgb,      // weathered grey sandstone, lichen-dark
  panel: [0.47, 0.46, 0.42] as Rgb,
  steps: [[3.2, 0.55], [2.5, 1.1], [1.6, 2.1]] as [number, number][],   // half width, top
  shaft: { y0: 2.1, y1: 12.2, w0: 2.0, w1: 1.5, depth: 0.62 },          // widths across the face; depth: thickness ÷ width
  arms: { y: 13.0, span: 6.6, h: 1.4, d: 1.0, endH: 1.9, endW: 0.45 },
  upper: { y1: 16.4, w: 1.4, d: 0.95, capW: 1.65, capH: 0.6 },
  ring: { r: 2.35, t: 0.34 },
  /** carved panels up the face: [centre y, half height] */
  panels: [[3.4, 0.9], [5.5, 0.9], [7.6, 0.9], [9.6, 0.8], [11.4, 0.6]] as [number, number][],
}

export function prayerbookCross(out: MeshBuilder, fit: Fit): void {
  const P = PRAYERBOOK_CROSS
  const g = surfaceTag('ashlar')
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const h0 = P.steps[0][0]
  const lowest = Math.min(y0, ...[[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([a, b]) => ground(a * h0, b * h0)))
  const part = new MeshBuilder()
  let y = lowest - y0 - 0.3
  for (const [h, top] of P.steps) {
    box(part, 0, (y + top) / 2, 0, h, (top - y) / 2, h, P.stone, g)
    y = top
  }
  // the shaft: a four-sided lathe (square), then flattened front to back
  const S = P.shaft, sh = new MeshBuilder()
  const k = Math.SQRT1_2
  lathe(sh, 0, 0, [[S.w0 * k, S.y0], [S.w1 * k, S.y1 + 0.2]], 4, P.stone, g, { phase: Math.PI / 4, hard: true })
  for (let i = 2; i < sh.positions.length; i += 3) sh.positions[i] *= S.depth
  rotated(part, sh, 0)
  // the carved panels on the face and the back
  const halfW = (yy: number): number => (S.w0 + (S.w1 - S.w0) * ((yy - S.y0) / (S.y1 - S.y0))) / 2
  for (const [py, ph] of P.panels) {
    const hw = halfW(py), hd = hw * S.depth
    for (const s of [1, -1]) box(part, 0, py, s * (hd + 0.01), hw * 0.72, ph, 0.03, P.panel, g)
  }
  // the crossing: the arms with their flared ends, the top arm and its cap
  const A = P.arms, U = P.upper
  box(part, 0, A.y, 0, A.span / 2 - A.endW, A.h / 2, A.d / 2, P.stone, g)
  for (const s of [1, -1]) box(part, s * (A.span / 2 - A.endW / 2), A.y, 0, A.endW / 2, A.endH / 2, A.d / 2 + 0.03, P.stone, g)
  box(part, 0, (S.y1 + A.y) / 2, 0, S.w1 / 2, (A.y - S.y1) / 2 + 0.1, (S.w1 * S.depth) / 2, P.stone, g)
  box(part, 0, (A.y + U.y1) / 2, 0, U.w / 2, (U.y1 - A.y) / 2, U.d / 2, P.stone, g)
  box(part, 0, U.y1 + U.capH / 2, 0, U.capW / 2, U.capH / 2, U.d / 2 + 0.04, P.stone, g)
  // the boss at the crossing, on both faces
  for (const s of [1, -1]) box(part, 0, A.y, s * (A.d / 2 + 0.06), 0.35, 0.35, 0.08, P.panel, g)
  // the ring round the crossing, in the cross's plane
  const R = P.ring, n = 32
  const loop: [number, number, number][] = Array.from({ length: n + 2 }, (_, i) => {
    const a = (i / n) * Math.PI * 2
    return [R.r * Math.cos(a), A.y + R.r * Math.sin(a), 0]
  })
  tube(part, loop, R.t, 6, P.stone, g)
  const m = new MeshBuilder()
  rotated(m, part, (P.bearing * Math.PI) / 180)
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}
