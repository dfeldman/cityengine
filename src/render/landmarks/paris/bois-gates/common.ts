/**
 * Shared parts of the Bois de Boulogne's gates (2026-12-11, claude-opus-5-5): a two-sided sheet, wrought-iron railings with
 * spear tips, a dressed-stone pier with its cornice, and a standing draped figure for the piers' statues.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { box, lathe, prism, strut, FIXED, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

export type V3 = [number, number, number]
export const ASHLAR = surfaceTag('ashlar')
export const GLASS = surfaceTag('glass')
export const IRON: Rgb = [0.11, 0.17, 0.14]          // painted wrought iron, a very dark green
const IRON_DEFAULT = IRON
export const VERDIGRIS: Rgb = [0.17, 0.39, 0.37]    // Bagatelle's teal-green ironwork
export const GILT: Rgb = [0.83, 0.66, 0.26]
export const STONE: Rgb = [0.85, 0.81, 0.72]

/** a flat four-cornered sheet, drawn on both faces */
export function sheet(out: MeshBuilder, p: V3[], colour: Rgb, tag = FIXED): void {
  const u: V3 = [p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]]
  const v: V3 = [p[3][0] - p[0][0], p[3][1] - p[0][1], p[3][2] - p[0][2]]
  const n: V3 = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
  const l = Math.hypot(n[0], n[1], n[2]) || 1
  const N: V3 = [n[0] / l, n[1] / l, n[2] / l]
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  out.quad(p, N, uv, colour, tag)
  out.quad([p[3], p[2], p[1], p[0]], [-N[0], -N[1], -N[2]], uv, colour, tag)
}

/**
 * A railing from a to b at ground y0: bottom and top rails, a bar every `gap` m rising to `y1` with a spear tip (gilt when
 * `gilt`), and a third rail just under the tips. `IRON` repaints it.
 */
export function railing(out: MeshBuilder, a: [number, number], b: [number, number], y0: number, y1: number, gap: number, gilt = false, IRON: Rgb = IRON_DEFAULT): void {
  const P = (t: number, y: number): V3 => [a[0] + (b[0] - a[0]) * t, y, a[1] + (b[1] - a[1]) * t]
  const L = Math.hypot(b[0] - a[0], b[1] - a[1])
  strut(out, P(0, y0 + 0.12), P(1, y0 + 0.12), 0.05, 0.05, IRON)
  strut(out, P(0, y1 - 0.25), P(1, y1 - 0.25), 0.045, 0.045, IRON)
  strut(out, P(0, y1 - 0.45), P(1, y1 - 0.45), 0.035, 0.035, IRON)
  const n = Math.max(1, Math.round(L / gap))
  for (let i = 0; i <= n; i++) {
    const [x, , z] = P(i / n, 0)
    prism(out, x, z, y0, y1, 0.018, 4, IRON, FIXED)
    prism(out, x, z, y1, y1 + 0.13, 0.04, 4, gilt ? GILT : IRON, FIXED, 0.002)
  }
}

/** a square pier of dressed stone centred at (x, z), half-width h, with a plinth and a moulded cornice under a cap */
export function pier(out: MeshBuilder, x: number, z: number, h: number, top: number, colour = STONE): void {
  box(out, x, 0.2, z, h + 0.08, 0.5, h + 0.08, colour, ASHLAR)                  // plinth, sunk 0.3 m
  box(out, x, (0.7 + top - 0.35) / 2, z, h, (top - 0.35 - 0.7) / 2, h, colour, ASHLAR)
  box(out, x, top - 0.28, z, h + 0.1, 0.07, h + 0.1, colour, ASHLAR)            // cornice
  box(out, x, top - 0.1, z, h + 0.05, 0.11, h + 0.05, colour, ASHLAR)          // cap
}

/** a vase on a pier's cap at (x, y, z), about h tall */
export function urn(out: MeshBuilder, x: number, y: number, z: number, h: number, colour = STONE): void {
  lathe(out, x, z, [[0, y], [0.16 * h, y], [0.1 * h, y + 0.15 * h], [0.28 * h, y + 0.45 * h], [0.32 * h, y + 0.7 * h],
    [0.22 * h, y + 0.82 * h], [0.08 * h, y + 0.9 * h], [0.06 * h, y + h], [0, y + h]], 12, colour, FIXED)
}

/**
 * A standing draped figure, `h` tall, on (x, y, z) and facing −z turned by `turn` (radians): a skirt flaring to the feet, the
 * torso, a head, one arm raised holding a wreath and the other at her side. Stone-coloured, as the Muses on the piers.
 */
export function figure(out: MeshBuilder, x: number, y: number, z: number, h: number, turn = 0, colour = STONE): void {
  const s = h / 2.2
  lathe(out, x, z, [[0, y], [0.36 * s, y], [0.34 * s, y + 0.15 * s], [0.26 * s, y + 0.7 * s], [0.2 * s, y + 1.05 * s],
    [0.21 * s, y + 1.3 * s], [0.25 * s, y + 1.55 * s], [0.2 * s, y + 1.68 * s], [0.08 * s, y + 1.74 * s], [0, y + 1.74 * s]], 10, colour, FIXED)
  lathe(out, x, z, [[0, y + 1.74 * s], [0.07 * s, y + 1.76 * s], [0.12 * s, y + 1.86 * s], [0.12 * s, y + 1.98 * s],
    [0.08 * s, y + 2.08 * s], [0, y + 2.1 * s]], 8, colour, FIXED)
  const c = Math.cos(turn), sn = Math.sin(turn)
  const R = (dx: number, dy: number, dz: number): V3 => [x + dx * c + dz * sn, y + dy * s, z - dx * sn + dz * c]
  strut(out, R(0.22 * s, 1.62, 0), R(0.3 * s, 1.95, -0.1 * s), 0.07 * s, 0.07 * s, colour)       // the raised arm
  strut(out, R(0.3 * s, 1.95, -0.1 * s), R(0.32 * s, 2.25, -0.12 * s), 0.06 * s, 0.06 * s, colour)
  const n = 8
  for (let i = 0; i < n; i++) {                                                                 // the wreath
    const a0 = (i / n) * Math.PI * 2, a1 = ((i + 1) / n) * Math.PI * 2
    strut(out, R(0.32 * s + Math.cos(a0) * 0.13 * s, 2.36 + Math.sin(a0) * 0.13, -0.12 * s), R(0.32 * s + Math.cos(a1) * 0.13 * s, 2.36 + Math.sin(a1) * 0.13, -0.12 * s), 0.04 * s, 0.04 * s, colour)
  }
  strut(out, R(-0.22 * s, 1.62, 0), R(-0.27 * s, 1.05, -0.05 * s), 0.07 * s, 0.07 * s, colour)  // the lowered arm
}

/**
 * A gate leaf hinged at (hx, hz), `w` wide, swung open by `swing` radians from closed along +x (positive turns it toward
 * +z): rails, bars with gilt tips, an arched top `arch` m above the corners, and a scroll panel low down.
 */
export function leaf(out: MeshBuilder, hx: number, hz: number, w: number, y0: number, y1: number, arch: number, swing: number, dir: 1 | -1, IRON: Rgb = IRON_DEFAULT): void {
  const ax = Math.cos(swing) * dir, az = Math.sin(swing)
  const P = (t: number, y: number): V3 => [hx + ax * w * t, y, hz + az * w * t]
  const topAt = (t: number): number => y1 + arch * Math.sin(((dir > 0 ? t : 1 - t) * Math.PI) / 2)
  prism(out, hx, hz, y0, topAt(0) + 0.1, 0.05, 4, IRON, FIXED)                      // the hinge stile
  const [ex, , ez] = P(1, 0)
  prism(out, ex, ez, y0, topAt(1) + 0.1, 0.04, 4, IRON, FIXED)                      // the meeting stile
  for (const y of [y0 + 0.15, y0 + 0.9, y1 - 0.35]) strut(out, P(0, y), P(1, y), 0.05, 0.05, IRON)
  const nTop = 6
  for (let i = 0; i < nTop; i++) strut(out, P(i / nTop, topAt(i / nTop)), P((i + 1) / nTop, topAt((i + 1) / nTop)), 0.05, 0.05, IRON)
  const n = Math.max(3, Math.round(w / 0.13))
  for (let i = 1; i < n; i++) {
    const t = i / n, [x, , z] = P(t, 0)
    prism(out, x, z, y0, topAt(t), 0.016, 4, IRON, FIXED)
    prism(out, x, z, topAt(t), topAt(t) + 0.14, 0.035, 4, GILT, FIXED, 0.002)
  }
  // the scroll panel between the low rails: two loops a leaf
  for (const t0 of [0.25, 0.75]) {
    const m = 8
    for (let i = 0; i < m; i++) {
      const a0 = (i / m) * Math.PI * 2, a1 = ((i + 1) / m) * Math.PI * 2
      const r = Math.min(0.3, w * 0.2)
      strut(out, P(t0 + (Math.cos(a0) * r) / w, y0 + 0.52 + Math.sin(a0) * 0.3), P(t0 + (Math.cos(a1) * r) / w, y0 + 0.52 + Math.sin(a1) * 0.3), 0.03, 0.03, IRON)
    }
  }
}
