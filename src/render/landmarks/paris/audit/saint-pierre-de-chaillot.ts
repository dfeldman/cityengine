/**
 * ÉGLISE SAINT-PIERRE-DE-CHAILLOT (16e, avenue Marceau / rue de Chaillot; Émile Bois 1932-38; OSM way/79276832). A
 * Romanesque-Byzantine church of reinforced concrete faced in grey-buff stone: a central drum under a low dome over a
 * Greek-cross plan of four gabled arms on a lower skirt, and a heavy square bell tower with round-arched belfry openings
 * on the avenue Marceau corner. OSM's outline takes in the presbytery and courts (62 x 52 m): only the church is drawn.
 * Measured from the IGN lidar MNS (docs/landmarks/MODEL-SPC.md): dome top 44 m, drum 38 m, arm ridges 26-29 m, skirt
 * 18-19 m, tower 46 m to a stepped cap at 51 m (the brief's "65 m" is not in the lidar). Photos (Commons, Panoramax) show the
 * tower's massing, grey-brown face and arched belfry; the arms' windows and gables are guessed.
 * Frame: the cross's centre (-5, +2 m of the outline's origin), axis 10 deg from east; u along the arm axis, v across.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

// ── tunables (metres) ───────────────────────────────────────────────────────────────────────────────────────────
const AXIS_DEG = 10
const CENTRE: P2 = [-5, 2]                        // cross centre in the outline's frame
const SKIRT = 13.2, SKIRT_H = 18.5                // half side of the square skirt, its parapet
const ARM_HALF = 5.6, ARM_LEN = 17, ARM_EAVE = 21, ARM_RIDGE = 26.5
const BASE_R = 9.6, BASE_TOP = 29, DRUM_R = 6.9, DRUM_TOP = 38, DOME_TOP = 44
const TOWER_C: P2 = [26, -12], TOWER_W = 4.6, TOWER_H = 46, TOWER_CAP = 51      // E/N in the outline's frame, half width
const CAP_BASE = 46.4, CAP_PEAK = TOWER_CAP + 2         // the steep pointed cap (photo); peak a little over the lidar 51 m
const STONE = '#b3a78f', TRIM = '#c2b79f', TOWER = '#a69b86', ROOF = '#6b665e', GLASS = '#2f343c', DOME = '#7c7a72'

export const RING: P2[] = ([[-2474.6, 822.9], [-2486.1, 808.3], [-2491.4, 801.4], [-2484.3, 795.7], [-2485.0, 794.7], [-2481.5, 791.5], [-2475.7, 786.5], [-2472.4, 790.0], [-2470.7, 788.7], [-2458.6, 778.5], [-2454.4, 774.9], [-2452.0, 778.4], [-2448.0, 775.1], [-2443.4, 780.3], [-2446.8, 784.0], [-2447.4, 787.9], [-2434.9, 790.5], [-2433.7, 784.4], [-2433.2, 782.5], [-2424.5, 784.4], [-2426.1, 792.3], [-2430.3, 813.8], [-2432.4, 824.4], [-2440.3, 823.6], [-2457.1, 820.5], [-2457.4, 822.5], [-2462.7, 825.6], [-2466.9, 824.4], [-2469.8, 820.4]] as P2[]).map(([x, z]) => [x + 2455, z - 800] as P2)

export function saintPierreDeChaillot(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(RING, fit), T = tools(out, F)
  const stone: Rgb = hex(STONE), trim: Rgb = hex(TRIM), tower: Rgb = hex(TOWER), roofC: Rgb = hex(ROOF), glass: Rgb = hex(GLASS), dome: Rgb = hex(DOME)
  const k = churchKit({ axisDeg: AXIS_DEG, T, roofC, stone, trim, discN: 12, corniceH: 0.6, corniceOut: 0.3 })
  const { en, P, round: arch } = k
  const C = (u: number, v: number): P2 => { const [e, n] = en(u, v); return [e + CENTRE[0], n + CENTRE[1]] }
  const sol = (u0: number, u1: number, v0: number, v1: number, y0: number, y1: number, side: Rgb, top: Rgb | null = side, mot = 3): void =>
    T.prism([C(u0, v0), C(u1, v0), C(u1, v1), C(u0, v1)], y0, y1, side, top, mot)
  const circ = (r: number, n = 28): P2[] => Array.from({ length: n }, (_, i) => C(r * Math.cos((i / n) * Math.PI * 2), r * Math.sin((i / n) * Math.PI * 2)))
  const dec = (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number, col: Rgb): void => {
    const [e, n] = en(u, v), [ne, nn] = en(nu, nv), [te, tn] = en(-nv, nu)
    T.poly(arch(t, y0, w, h).map(([tt, y]) => [e + CENTRE[0] + te * tt + ne * 0.06, n + CENTRE[1] + tn * tt + nn * 0.06, y] as V3), col, [ne, nn, 0] as V3)
  }
  void P

  // skirt and plinth
  sol(-SKIRT, SKIRT, -SKIRT, SKIRT, 0, SKIRT_H, stone, shade(roofC, 1.1), 3)
  sol(-SKIRT - 0.4, SKIRT + 0.4, -SKIRT - 0.4, SKIRT + 0.4, SKIRT_H - 0.6, SKIRT_H, trim, trim, 0)
  // four arms: gabled blocks, a round-headed window each side and a great arch window in the gable
  for (let q = 0; q < 4; q++) {
    const a = (q * Math.PI) / 2, cu = Math.cos(a), sv = Math.sin(a)
    const U = (u: number, v: number): [number, number] => [u * cu - v * sv, u * sv + v * cu]   // arm-local → cross frame
    const pts = (u0: number, u1: number, v0: number, v1: number): P2[] => [[u0, v0], [u1, v0], [u1, v1], [u0, v1]].map(([u, v]) => C(...U(u, v)))
    T.prism(pts(SKIRT - 1, ARM_LEN, -ARM_HALF, ARM_HALF), 0, ARM_EAVE, stone, null, 3)
    T.prism(pts(SKIRT - 1, ARM_LEN + 0.4, -ARM_HALF - 0.3, ARM_HALF + 0.3), ARM_EAVE - 0.7, ARM_EAVE, trim, trim, 0)
    const Q = (u: number, v: number, h: number): V3 => { const [x, y] = C(...U(u, v)); return [x, y, h] }
    for (const s of [-1, 1]) T.poly([Q(SKIRT - 1, s * (ARM_HALF + 0.4), ARM_EAVE - 0.3), Q(ARM_LEN + 0.4, s * (ARM_HALF + 0.4), ARM_EAVE - 0.3), Q(ARM_LEN + 0.4, 0, ARM_RIDGE), Q(SKIRT - 1, 0, ARM_RIDGE)], roofC, [...en(...U(0, s)), 1] as V3)
    T.poly([Q(ARM_LEN, -ARM_HALF - 0.3, ARM_EAVE), Q(ARM_LEN, ARM_HALF + 0.3, ARM_EAVE), Q(ARM_LEN, 0, ARM_RIDGE)], stone, [...en(...U(1, 0)), 0] as V3)
    const [gu, gv] = U(ARM_LEN + 0.05, 0), [nu, nv] = U(1, 0)
    dec(gu, gv, nu, nv, 0, 8.2, 3.2, 10.5, trim); dec(gu, gv, nu, nv, 0, 8.6, 2.5, 9.7, glass)
    for (const t of [-3.2, 3.2]) { const [su, sv2] = U(ARM_LEN + 0.05, t); dec(su, sv2, nu, nv, 0, 5, 1.4, 5, glass) }
    for (const s of [-1, 1]) for (const m of [0.3, 0.62]) {                         // side lights along the arm
      const [wu, wv] = U(SKIRT - 1 + (ARM_LEN - SKIRT + 1) * m + 2, s * (ARM_HALF + 0.05)), [su2, sv3] = U(0, s)
      dec(wu, wv, su2, sv3, 0, 7, 1.6, 6.5, glass)
    }
  }
  // central base, drum with arched windows, low dome
  T.prism(circ(BASE_R), SKIRT_H - 1, BASE_TOP, stone, trim, 2)
  T.prism(circ(BASE_R + 0.45, 28), BASE_TOP - 0.7, BASE_TOP, trim, trim, 0)
  T.prism(circ(DRUM_R), BASE_TOP, DRUM_TOP, stone, null, 2)
  for (let i = 0; i < 12; i++) { const a = (i / 12) * Math.PI * 2, c = Math.cos(a), s = Math.sin(a); dec(DRUM_R * c, DRUM_R * s, c, s, 0, BASE_TOP + 1.8, 1.7, 5.2, glass) }
  T.prism(circ(DRUM_R + 0.4), DRUM_TOP - 0.6, DRUM_TOP, trim, trim, 0)
  const rings = [[DRUM_R + 0.2, DRUM_TOP], [DRUM_R * 0.82, DRUM_TOP + (DOME_TOP - DRUM_TOP) * 0.38], [DRUM_R * 0.45, DRUM_TOP + (DOME_TOP - DRUM_TOP) * 0.8], [0.01, DOME_TOP]]
  for (let j = 0; j + 1 < rings.length; j++) for (let i = 0; i < 24; i++) {
    const a0 = (i / 24) * Math.PI * 2, a1 = ((i + 1) / 24) * Math.PI * 2, [r0, h0] = rings[j], [r1, h1] = rings[j + 1], am = (a0 + a1) / 2
    const p = (r: number, a: number, h: number): V3 => { const [e, n] = C(r * Math.cos(a), r * Math.sin(a)); return [e, n, h] }
    T.poly([p(r0, a0, h0), p(r0, a1, h0), p(r1, a1, h1), p(r1, a0, h1)], dome, [...en(Math.cos(am), Math.sin(am)), 0.8] as V3)
  }
  // ── bell tower: massive, plain, round-arched belfry, stepped cap ──
  const [te, tn] = TOWER_C, tw = TOWER_W
  const tq = (dx: number, dy: number): P2 => [te + dx, tn + dy]
  T.prism([tq(-tw, -tw * 1.15), tq(tw, -tw * 1.15), tq(tw, tw * 1.15), tq(-tw, tw * 1.15)], 0, TOWER_H, tower, null, 4)
  T.prism([tq(-tw - 0.35, -tw * 1.15 - 0.35), tq(tw + 0.35, -tw * 1.15 - 0.35), tq(tw + 0.35, tw * 1.15 + 0.35), tq(-tw - 0.35, tw * 1.15 + 0.35)], TOWER_H - 0.9, TOWER_H, shade(tower, 1.12), shade(tower, 1.12), 0)
  T.prism([tq(-tw + 0.5, -tw * 1.15 + 0.5), tq(tw - 0.5, -tw * 1.15 + 0.5), tq(tw - 0.5, tw * 1.15 - 0.5), tq(-tw + 0.5, tw * 1.15 - 0.5)], TOWER_H, CAP_BASE, shade(tower, 0.97), roofC, 2)
  T.poly([[te - tw + 0.5, tn - tw * 1.15 + 0.5, CAP_BASE] as V3, [te + tw - 0.5, tn - tw * 1.15 + 0.5, CAP_BASE] as V3, [te, tn, CAP_PEAK] as V3], roofC, [0, -1, 0.5] as V3)
  T.poly([[te - tw + 0.5, tn + tw * 1.15 - 0.5, CAP_BASE] as V3, [te + tw - 0.5, tn + tw * 1.15 - 0.5, CAP_BASE] as V3, [te, tn, CAP_PEAK] as V3], roofC, [0, 1, 0.5] as V3)
  T.poly([[te - tw + 0.5, tn - tw * 1.15 + 0.5, CAP_BASE] as V3, [te - tw + 0.5, tn + tw * 1.15 - 0.5, CAP_BASE] as V3, [te, tn, CAP_PEAK] as V3], roofC, [-1, 0, 0.5] as V3)
  T.poly([[te + tw - 0.5, tn - tw * 1.15 + 0.5, CAP_BASE] as V3, [te + tw - 0.5, tn + tw * 1.15 - 0.5, CAP_BASE] as V3, [te, tn, CAP_PEAK] as V3], roofC, [1, 0, 0.5] as V3)
  const flat = (cx: number, cy: number, nx: number, ny: number, off: number, ts: number[], y0: number, w: number, h: number, col: Rgb): void => {
    for (const t of ts) T.poly(arch(t, y0, w, h).map(([tt, y]) => [cx + (-ny) * tt + nx * off, cy + nx * tt + ny * off, y] as V3), col, [nx, ny, 0] as V3)
  }
  for (const [nx, ny, hw] of [[1, 0, tw * 1.15], [-1, 0, tw * 1.15], [0, 1, tw], [0, -1, tw]] as [number, number, number][]) {
    flat(te + nx * tw * (nx ? 1 : 0), tn + ny * tw * 1.15 * (ny ? 1 : 0), nx, ny, 0.05, [-hw * 0.38, hw * 0.38], TOWER_H - 8.5, 1.8, 6.2, glass)    // paired belfry openings
    flat(te + nx * tw * (nx ? 1 : 0), tn + ny * tw * 1.15 * (ny ? 1 : 0), nx, ny, 0.05, [0], 10, 1.2, 4.2, glass)
  }
}
