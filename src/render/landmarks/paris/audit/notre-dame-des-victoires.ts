/**
 * BASILIQUE NOTRE-DAME-DES-VICTOIRES (2e, place des Petits-Pères; Pierre Le Muet 1629-1666; OSM way/54661742). A
 * honey-limestone Counter-Reformation church: a two-order facade (lower order of paired pilasters with three red-doored
 * arches, an upper order half as wide with an arched louvred window, a clock and a pedimented top under a cross),
 * scrolled buttress walls ending in obelisk pinnacles, a nave under a slate gable, a transept and a flat choir end.
 * Measured: the OSM outline (24 x 58-62 m, axis 75.5 deg from east) and the IGN lidar MNS (nave ridge about 28 m,
 * transept about 26 m, side chapels about 17 m, a small flèche about 34 m over the choir). The facade's order
 * heights, pilasters and doors are drawn from Commons photos (docs/landmarks/MODEL-NDV.md).
 * Church (u, v) frame: u from the facade toward the choir, v across; origin = facade, 0.6 m off the outline's centre.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

// ── tunables (metres, church frame) ────────────────────────────────────────────────────────────────────────────
const AXIS_DEG = 75.5
const V0 = -11.4, V1 = 12.6, VC = 0.6              // outline's width, its centre
const U_END = 58                                  // choir end
const LOW_H = 12.4                                // lower order's entablature top
const UP_HALF = 6.6, UP_H = 21.6, PED_RISE = 4.2   // upper order: half width, top of its entablature, pediment rise
const NAVE_HALF = 6.8, NAVE_EAVE = 22, NAVE_RIDGE = 28.2
const CHAP_H = 14.5                               // side chapels' parapet
const TR_U0 = 27.5, TR_U1 = 35, TR_EAVE = 20, TR_RIDGE = 26
const FLECHE_U = 51.4, FLECHE_H = 33.5
const PIL_W = 0.9
const STONE = '#c8aa7e', TRIM = '#d4bb90', ROOF = '#4f535b', GLASS = '#2f3440', DOOR = '#9a3b36', LOUVRE = '#3a3a3c'

export const RING: P2[] = ([[661.0, 667.0], [656.2, 668.4], [642.3, 672.1], [637.8, 673.1], [638.6, 675.9], [644.4, 698.0], [652.7, 728.6], [655.0, 729.9], [658.7, 727.9], [662.3, 729.9], [667.8, 729.7], [670.1, 724.9], [675.8, 722.9], [668.0, 693.5]] as P2[]).map(([x, z]) => [x - 650, z - 670] as P2)

export function notreDameDesVictoires(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(RING, fit), T = tools(out, F)
  const stone: Rgb = hex(STONE), trim: Rgb = hex(TRIM), roofC: Rgb = hex(ROOF), glass: Rgb = hex(GLASS), door: Rgb = hex(DOOR), louvre: Rgb = hex(LOUVRE)
  const { en, P, solid, decal, round: arch, cornice, ridge, gable } = churchKit({ axisDeg: AXIS_DEG, T, roofC, stone, trim, corniceH: 0.7, corniceOut: 0.35 })
  const rectd = (t: number, y0: number, w: number, h: number): [number, number][] => [[t - w / 2, y0], [t + w / 2, y0], [t + w / 2, y0 + h], [t - w / 2, y0 + h]]
  const FACE = -1  // the facade looks toward -u
  const fd = (off: number, pts: [number, number][], col: Rgb): void => decal(0, VC, FACE, 0, off, pts.map(([t, y]) => [-t, y] as [number, number]), col)

  // ── side chapels and nave body ──
  solid(0, U_END, V0, V1, 0, CHAP_H, stone, shade(stone, 0.7), 3)
  solid(-0.15, U_END + 0.15, V0 - 0.15, V1 + 0.15, 0, 1.1, shade(stone, 0.9), shade(stone, 0.9), 2)   // plinth
  cornice(0, U_END, V0, V1, CHAP_H, 0.8, 0.4)
  solid(0, U_END, -NAVE_HALF, NAVE_HALF, CHAP_H, NAVE_EAVE, stone, null, 3)
  cornice(0, U_END, -NAVE_HALF, NAVE_HALF, NAVE_EAVE, 0.8, 0.4)
  ridge('u', 0, U_END, 0, NAVE_HALF + 0.3, NAVE_EAVE, NAVE_RIDGE, 0.4)
  // transept
  solid(TR_U0, TR_U1, V0, V1, CHAP_H, TR_EAVE, stone, null, 3)
  cornice(TR_U0, TR_U1, V0, V1, TR_EAVE, 0.8, 0.4)
  // transept gable roof: ridge along v
  const uc = (TR_U0 + TR_U1) / 2, half = (TR_U1 - TR_U0) / 2
  for (const s of [-1, 1]) T.poly([P(uc + s * (half + 0.4), V0 - 0.4, TR_EAVE - 0.3), P(uc + s * (half + 0.4), V1 + 0.4, TR_EAVE - 0.3), P(uc, V1 + 0.4, TR_RIDGE), P(uc, V0 - 0.4, TR_RIDGE)], roofC, [...en(s, 0), 1] as V3)
  for (const [v, o] of [[V1, 1], [V0, -1]] as [number, 1 | -1][]) gable('v', v, uc, half + 0.4, TR_EAVE, TR_RIDGE, o, stone)
  // choir end gable and the little flèche over the choir
  gable('u', U_END, 0, NAVE_HALF + 0.3, NAVE_EAVE, NAVE_RIDGE, 1, stone)
  T.prism([en(FLECHE_U - 1.1, -1.1), en(FLECHE_U + 1.1, -1.1), en(FLECHE_U + 1.1, 1.1), en(FLECHE_U - 1.1, 1.1)], NAVE_RIDGE - 0.5, FLECHE_H - 3.5, stone, roofC, 1)
  const spire: [number, number][] = [[-1.3, -1.3], [1.3, -1.3], [1.3, 1.3], [-1.3, 1.3]]
  for (let i = 0; i < 4; i++) {
    const [a0, b0] = spire[i], [a1, b1] = spire[(i + 1) % 4]
    T.poly([P(FLECHE_U + a0, b0, FLECHE_H - 3.5), P(FLECHE_U + a1, b1, FLECHE_H - 3.5), P(FLECHE_U, 0, FLECHE_H + 3)], roofC, [...en((a0 + a1), (b0 + b1)), 0.3] as V3)
  }

  // ── side walls: round-headed chapel windows and a string course ──
  const nb = 8, bay = (U_END - 6) / nb
  for (let i = 0; i < nb; i++) {
    const u = 4 + (i + 0.5) * bay
    for (const s of [-1, 1]) {
      const v = s > 0 ? V1 : V0
      decal(u, v, 0, s, 0.05, arch(0, 4.2, 2.2, 5.4), trim)
      decal(u, v, 0, s, 0.1, arch(0, 4.4, 1.7, 5.0), glass)
      decal(u, v, 0, s, 0.05, rectd(0, 8.9, 2.4, 2.0).map(([t, y]) => [t, y] as [number, number]), shade(stone, 0.9))
    }
  }
  for (let i = 0; i <= nb; i++) for (const s of [-1, 1]) {
    const u = 4 + i * bay, v = s > 0 ? V1 : V0
    solid(u - 0.35, u + 0.35, s > 0 ? v : v - 0.14, s > 0 ? v + 0.14 : v, 1.1, CHAP_H, shade(stone, 1.03), null, 0)
  }
  for (const s of [-1, 1]) {                       // nave clerestory windows
    for (let i = 0; i < 6; i++) {
      const u = 8 + i * 8, v = s * NAVE_HALF
      decal(u, v, 0, s, 0.05, arch(0, 16.5, 1.8, 4.2), glass)
    }
  }

  // ── facade: lower order ──
  solid(-0.55, 0.05, V0 + 0.2, V1 - 0.2, 0, LOW_H, shade(stone, 1.02), null, 3)
  // pilasters: pairs at the corners and either side of the centre door
  const pil = (t: number): void => solid(-0.9, -0.5, VC + t - PIL_W / 2, VC + t + PIL_W / 2, 1.1, LOW_H - 0.9, shade(trim, 1.0), shade(trim, 0.95), 0)
  for (const t of [-11.3, -10.1, -3.0, -1.9, 1.9, 3.0, 10.1, 11.3]) pil(t)
  solid(-0.95, -0.5, V0 + 0.1, V1 - 0.1, LOW_H - 0.9, LOW_H, trim, trim, 0)       // entablature
  solid(-1.25, -0.4, V0 + 0.0, V1 - 0.0, LOW_H, LOW_H + 0.6, trim, trim, 0)       // cornice
  // doors: centre arch with a pediment head, two side arches
  fd(0.62, arch(0, 0, 4.0, 7.4), trim); fd(0.68, arch(0, 0, 3.2, 6.8), door)
  for (const t of [-8, 8]) { fd(0.62, arch(t, 0, 3.0, 5.6), trim); fd(0.68, arch(t, 0, 2.3, 5.1), door) }
  for (const t of [-6.3, 6.3]) { fd(0.6, rectd(t, 3.8, 1.5, 3.2), shade(stone, 0.88)); fd(0.66, rectd(t, 4.0, 1.1, 2.8), shade(stone, 0.8)) }   // blind panels
  // steps
  solid(-1.6, -0.5, VC - 3, VC + 3, 0, 0.35, shade(stone, 0.9), shade(stone, 0.85), 0)
  // ── scrolled buttress walls up to the upper order ──
  for (const s of [-1, 1]) {
    const steps = 5
    for (let k = 0; k < steps; k++) {
      const f0 = k / steps, f1 = (k + 1) / steps
      const vOut = VC + s * (UP_HALF + (V1 - VC - UP_HALF - 0.3) * (1 - Math.pow(f0, 0.9)))
      const vIn = VC + s * UP_HALF
      const y1 = LOW_H + 0.6 + (UP_H - LOW_H - 4) * Math.pow(f1, 0.8) + 0.2
      solid(-0.1, 2.4, Math.min(vOut, vIn), Math.max(vOut, vIn), LOW_H, y1, stone, shade(stone, 0.8), 2)
    }
    // obelisk pinnacle on the buttress
    const pv = VC + s * (UP_HALF + 1.0)
    solid(-0.3, 0.9, pv - 0.6, pv + 0.6, UP_H - 3.4, UP_H - 2.4, trim, trim, 0)
    T.prism([en(0.0, pv - 0.4), en(0.8, pv - 0.4), en(0.8, pv + 0.4), en(0.0, pv + 0.4)], UP_H - 2.4, UP_H + 1.0, stone, trim, 1)
    for (let q = 0; q < 4; q++) { const [a0, b0] = [[0, -0.4], [0.8, -0.4], [0.8, 0.4], [0, 0.4]][q], [a1, b1] = [[0, -0.4], [0.8, -0.4], [0.8, 0.4], [0, 0.4]][(q + 1) % 4]; T.poly([P(a0, pv + b0, UP_H + 1.0), P(a1, pv + b1, UP_H + 1.0), P(0.4, pv, UP_H + 2.6)], stone, [...en(a0 + a1 - 0.8, b0 + b1), 0.5] as V3) }
  }
  // ── upper order ──
  solid(-0.3, 2.4, VC - UP_HALF, VC + UP_HALF, LOW_H, UP_H, stone, null, 3)
  solid(-0.9, -0.2, VC - UP_HALF - 0.1, VC + UP_HALF + 0.1, LOW_H, LOW_H + 0.5, trim, trim, 0)
  for (const t of [-UP_HALF + 0.5, -2.2, 2.2, UP_HALF - 0.5]) solid(-0.75, -0.25, VC + t - 0.45, VC + t + 0.45, LOW_H + 0.5, UP_H - 0.9, shade(trim, 1.0), shade(trim, 0.95), 0)
  solid(-0.85, -0.2, VC - UP_HALF - 0.1, VC + UP_HALF + 0.1, UP_H - 0.9, UP_H, trim, trim, 0)
  fd(0.35, arch(0, 15.4, 3.4, 5.6), trim); fd(0.4, arch(0, 15.6, 2.6, 5.2), louvre)
  const clock = Array.from({ length: 16 }, (_, i) => [Math.cos((i / 16) * Math.PI * 2) * 0.8, 13.6 + Math.sin((i / 16) * Math.PI * 2) * 0.8] as [number, number])
  fd(0.5, clock, shade(trim, 1.1)); fd(0.55, clock.map(([t, y]) => [t * 0.82, 13.6 + (y - 13.6) * 0.82] as [number, number]), shade(stone, 1.25))
  // pediment
  solid(-1.05, 2.4, VC - UP_HALF - 0.2, VC + UP_HALF + 0.2, UP_H, UP_H + 0.5, trim, trim, 0)
  for (const s of [-1, 1]) T.poly([P(-1.05, VC + s * (UP_HALF + 0.2), UP_H + 0.5), P(2.4, VC + s * (UP_HALF + 0.2), UP_H + 0.5), P(2.4, VC, UP_H + 0.5 + PED_RISE), P(-1.05, VC, UP_H + 0.5 + PED_RISE)], roofC, [...en(0, s), 1] as V3)
  decal(-1.05, VC, FACE, 0, 0.0, [[-UP_HALF - 0.2, UP_H + 0.5], [UP_HALF + 0.2, UP_H + 0.5], [0, UP_H + 0.5 + PED_RISE]], shade(stone, 1.0))
  decal(-1.05, VC, FACE, 0, 0.04, [[-UP_HALF * 0.6, UP_H + 0.9], [UP_HALF * 0.6, UP_H + 0.9], [0, UP_H + 0.5 + PED_RISE * 0.62]], shade(stone, 0.88))
  // cross
  const cu = 0.7, cv = VC, cy = UP_H + 0.5 + PED_RISE
  solid(cu - 0.1, cu + 0.1, cv - 0.1, cv + 0.1, cy, cy + 2.2, trim, trim, 0)
  solid(cu - 0.1, cu + 0.1, cv - 0.5, cv + 0.5, cy + 1.3, cy + 1.6, trim, trim, 0)
}
