/**
 * The pieces both Sciences Po builders share (sciences-po.ts): faces of a wall in its own frame, arches, windows with
 * their surrounds and balconies, two-pitch Paris mansards and their dormers, hipped roofs, convex prisms and flags.
 *
 * A FACE is a wall plane: `o` its left end on the ground, `t` the unit direction along it (left to right as seen from
 * outside), `n` its outward normal. `s` is the distance along, `d` the distance out of the wall (proud > 0). Windows
 * and doors are drawn a few centimetres proud of the wall, never cut into it.
 */
import { MeshBuilder } from '../../../buildings.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { hex, shade } from '../../kit.ts'

export type V3 = [number, number, number]
export type P = [number, number]
export type Face = { o: P; t: P; n: P }

export const STONE_T = surfaceTag('ashlar')
export const METAL_T = surfaceTag('metal')
export const GLASS_T = surfaceTag('glass')
export const LEAF_T = surfaceTag('foliage')
export const CONC_T = surfaceTag('concrete')
export const PLAIN = 0

export interface Palette {
  stone: Rgb; stoneL: Rgb; stoneD: Rgb
  slate: Rgb; slateHi: Rgb; zinc: Rgb
  glass: Rgb; iron: Rgb; door: Rgb; chimney: Rgb
}
export const palette = (stone: string, door: string): Palette => {
  const s = hex(stone)
  return {
    stone: s, stoneL: shade(s, 1.06), stoneD: shade(s, 0.86),
    slate: hex('#4a4e57'), slateHi: hex('#565b65'), zinc: hex('#666c73'),
    glass: [0.27, 0.31, 0.37], iron: [0.08, 0.08, 0.09], door: hex(door), chimney: hex('#c9bc9c'),
  }
}

const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
const sub = (a: V3, b: V3): V3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]]

/** the four faces of an axis-aligned rectangle, each read left to right from outside */
export const SOUTH = (x0: number, z0: number): Face => ({ o: [x0, z0], t: [1, 0], n: [0, -1] })
export const NORTH = (x1: number, z1: number): Face => ({ o: [x1, z1], t: [-1, 0], n: [0, 1] })
export const EAST = (x1: number, z0: number): Face => ({ o: [x1, z0], t: [0, 1], n: [1, 0] })
export const WEST = (x0: number, z1: number): Face => ({ o: [x0, z1], t: [0, -1], n: [-1, 0] })

export const at = (f: Face, s: number, y: number, d: number): V3 => [f.o[0] + f.t[0] * s + f.n[0] * d, y, f.o[1] + f.t[1] * s + f.n[1] * d]
const nrm = (f: Face): V3 => [f.n[0], 0, f.n[1]]

/** a quad whose normal is worked out from its corners, turned to face up (roofs, slopes, sills) */
export function sheet(q: MeshBuilder, p: [V3, V3, V3, V3], col: Rgb, k = METAL_T): void {
  const u = sub(p[1], p[0]), v = sub(p[3], p[0])
  let n: V3 = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
  const l = Math.hypot(...n) || 1
  n = [n[0] / l, n[1] / l, n[2] / l]
  if (n[1] < 0) n = [-n[0], -n[1], -n[2]]
  q.quad(p, n, UV, col, k)
}
export function rect(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, d: number, col: Rgb, k = STONE_T): void {
  q.quad([at(f, s0, y0, d), at(f, s1, y0, d), at(f, s1, y1, d), at(f, s0, y1, d)], nrm(f), UV, col, k)
}
export function tri(q: MeshBuilder, f: Face, a: P, b: P, c: P, d: number, col: Rgb, k = STONE_T): void {
  q.quad([at(f, a[0], a[1], d), at(f, b[0], b[1], d), at(f, c[0], c[1], d), at(f, c[0], c[1], d)], nrm(f), UV, col, k)
}
/** a box in the face's frame: s0..s1 along, y0..y1 up, d0..d1 out; no bottom */
export function obox(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, d0: number, d1: number, col: Rgb, k = STONE_T): void {
  rect(q, f, s0, s1, y0, y1, d1, col, k)
  const tN: V3 = [f.t[0], 0, f.t[1]]
  q.quad([at(f, s1, y0, d1), at(f, s1, y0, d0), at(f, s1, y1, d0), at(f, s1, y1, d1)], tN, UV, shade(col, 0.9), k)
  q.quad([at(f, s0, y0, d0), at(f, s0, y0, d1), at(f, s0, y1, d1), at(f, s0, y1, d0)], [-tN[0], 0, -tN[2]], UV, shade(col, 0.9), k)
  q.quad([at(f, s0, y1, d1), at(f, s1, y1, d1), at(f, s1, y1, d0), at(f, s0, y1, d0)], [0, 1, 0], UV, shade(col, 0.95), k)
}
/** an arch-headed panel: a rectangle to `spring`, a half-ellipse to `top` */
export function arch(q: MeshBuilder, f: Face, sc: number, w: number, y0: number, spring: number, top: number, d: number, col: Rgb, k = STONE_T, N = 8): void {
  if (spring > y0) rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col, k)
  const r = w / 2, h = top - spring
  for (let i = 0; i < N; i++) {
    const a0 = Math.PI * i / N, a1 = Math.PI * (i + 1) / N
    tri(q, f, [sc, spring], [sc - Math.cos(a0) * r, spring + Math.sin(a0) * h], [sc - Math.cos(a1) * r, spring + Math.sin(a1) * h], d, col, k)
  }
}
/** a moulded band round an arch head (an archivolt), `band` wide, from one springing to the other */
export function archBand(q: MeshBuilder, f: Face, sc: number, w: number, spring: number, top: number, band: number, d: number, col: Rgb, N = 8): void {
  const r = w / 2, h = top - spring
  const pt = (a: number, e: number): P => [sc - Math.cos(a) * (r + e), spring + Math.sin(a) * (h + e)]
  for (let i = 0; i < N; i++) {
    const a0 = Math.PI * i / N, a1 = Math.PI * (i + 1) / N
    const p = [pt(a0, 0), pt(a1, 0), pt(a1, band), pt(a0, band)]
    q.quad(p.map((c) => at(f, c[0], c[1], d)) as V3[], nrm(f), UV, col, STONE_T)
  }
}
/** a string course or cornice step: a proud face and its top */
export function ledge(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, out: number, col: Rgb): void {
  rect(q, f, s0, s1, y0, y1, out, col)
  sheet(q, [at(f, s0, y1, 0), at(f, s1, y1, 0), at(f, s1, y1, out), at(f, s0, y1, out)], shade(col, 0.94), STONE_T)
  // the underside, seen from the street below
  q.quad([at(f, s0, y0, out), at(f, s1, y0, out), at(f, s1, y0, 0), at(f, s0, y0, 0)], [0, -1, 0], UV, shade(col, 0.7), STONE_T)
}
/** a three-step classical cornice, with modillion blocks every `mod` metres when mod > 0 */
export function cornice(q: MeshBuilder, f: Face, s0: number, s1: number, y: number, pal: Palette, mod = 0): void {
  ledge(q, f, s0, s1, y, y + 0.22, 0.14, pal.stoneL)
  ledge(q, f, s0, s1, y + 0.22, y + 0.42, 0.3, pal.stone)
  ledge(q, f, s0, s1, y + 0.42, y + 0.62, 0.55, pal.stoneL)
  if (mod > 0) for (let s = s0 + mod / 2; s < s1 - 0.2; s += mod) obox(q, f, s - 0.09, s + 0.09, y + 0.22, y + 0.42, 0.3, 0.5, pal.stoneD)
}
export const bands = (q: MeshBuilder, f: Face, s0: number, s1: number, ys: number[], pal: Palette, out = 0.16, h = 0.22): void => {
  for (const y of ys) ledge(q, f, s0, s1, y - h, y, out, pal.stoneL)
}
/** horizontal joints of a rusticated ground floor */
export function rustic(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, pal: Palette, step = 0.55): void {
  for (let y = y0 + step; y < y1 - 0.1; y += step) rect(q, f, s0, s1, y, y + 0.06, 0.015, shade(pal.stone, 0.72))
}
/** long-and-short corner blocks running up an edge at `s`, `dir` +1 into the face, −1 back from its right end */
export function quoins(q: MeshBuilder, f: Face, s: number, dir: 1 | -1, y0: number, y1: number, pal: Palette, course = 0.55): void {
  let i = 0
  for (let y = y0; y < y1 - 0.1; y += course, i++) {
    const w = i % 2 ? 0.55 : 0.95
    const a = s, b = s + dir * w
    rect(q, f, Math.min(a, b), Math.max(a, b), y + 0.03, Math.min(y1, y + course) - 0.03, 0.06, pal.stoneL)
  }
}

export interface Win {
  w: number
  /** 'rect' flat head, 'round' semicircular, 'seg' segmental */
  head?: 'rect' | 'round' | 'seg'
  /** a stone frame round it */
  surround?: boolean
  /** an iron balcony on its own slab, a plain rail across the opening, or bars over a ground-floor window */
  balcony?: 'slab' | 'rail' | 'grille'
  /** glazing bars: rows of panes */
  panes?: number
  shutters?: Rgb
}
/** a window from sill y0 to head y1 centred at s */
export function window(q: MeshBuilder, f: Face, s: number, y0: number, y1: number, o: Win, pal: Palette, d = 0): void {
  const w = o.w, head = o.head ?? 'rect'
  const spring = head === 'round' ? y1 - w / 2 : head === 'seg' ? y1 - w * 0.18 : y1
  if (o.surround !== false) {
    if (head === 'rect') rect(q, f, s - w / 2 - 0.18, s + w / 2 + 0.18, y0 - 0.1, y1 + 0.2, d + 0.03, pal.stoneL)
    else archBand(q, f, s, w, spring, y1, 0.2, d + 0.03, pal.stoneL, 6)
    if (head !== 'rect') { rect(q, f, s - w / 2 - 0.2, s - w / 2, y0 - 0.1, spring, d + 0.03, pal.stoneL); rect(q, f, s + w / 2, s + w / 2 + 0.2, y0 - 0.1, spring, d + 0.03, pal.stoneL) }
    if (head !== 'rect') obox(q, f, s - 0.14, s + 0.14, y1 - 0.08, y1 + 0.3, d, d + 0.1, pal.stoneL)   // keystone
  }
  if (head === 'rect') rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.06, pal.glass, GLASS_T)
  else arch(q, f, s, w, y0, spring, y1, d + 0.06, pal.glass, GLASS_T, 6)
  // casement frames: the meeting stile and the transom, in white paint
  const frame: Rgb = [0.88, 0.87, 0.83]
  rect(q, f, s - 0.03, s + 0.03, y0, spring, d + 0.08, frame, PLAIN)
  const rows = o.panes ?? 3
  for (let r = 1; r < rows; r++) { const y = y0 + (spring - y0) * r / rows; rect(q, f, s - w / 2, s + w / 2, y - 0.025, y + 0.025, d + 0.08, frame, PLAIN) }
  ledge(q, f, s - w / 2 - 0.25, s + w / 2 + 0.25, y0 - 0.16, y0 - 0.04, d + 0.12, pal.stoneL)
  if (o.shutters) for (const sg of [-1, 1]) rect(q, f, s + sg * (w / 2 + 0.02), s + sg * (w + 0.02), y0, spring, d + 0.1, o.shutters, PLAIN)
  if (o.balcony === 'slab') {
    obox(q, f, s - w / 2 - 0.35, s + w / 2 + 0.35, y0 - 0.18, y0 - 0.02, 0, 0.55, pal.stoneL)
    railing(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y0, y0 + 0.95, 0.52, pal)
  } else if (o.balcony === 'rail') railing(q, f, s - w / 2, s + w / 2, y0, y0 + 0.9, d + 0.14, pal)
  else if (o.balcony === 'grille') {
    for (let x = s - w / 2 + 0.12; x < s + w / 2 - 0.05; x += 0.16) rect(q, f, x - 0.018, x + 0.018, y0, spring, d + 0.14, pal.iron, PLAIN)
    for (const y of [y0 + 0.15, (y0 + spring) / 2, spring - 0.1]) rect(q, f, s - w / 2, s + w / 2, y - 0.03, y + 0.03, d + 0.15, pal.iron, PLAIN)
  }
}
/** a wrought-iron rail: top and bottom bars, balusters, and a row of scrolls (small lozenges) between */
export function railing(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, d: number, pal: Palette): void {
  rect(q, f, s0, s1, y1 - 0.06, y1, d, pal.iron, PLAIN)
  rect(q, f, s0, s1, y0, y0 + 0.05, d, pal.iron, PLAIN)
  rect(q, f, s0, s1, y0 + 0.25, y0 + 0.28, d, pal.iron, PLAIN)
  for (let s = s0; s <= s1 + 0.01; s += 0.13) rect(q, f, s - 0.014, s + 0.014, y0, y1, d, pal.iron, PLAIN)
  const ym = (y0 + 0.28 + y1) / 2, r = (y1 - y0) * 0.22
  for (let s = s0 + 0.32; s < s1 - 0.2; s += 0.42) {
    q.quad([at(f, s, ym - r, d + 0.01), at(f, s + r * 0.8, ym, d + 0.01), at(f, s, ym + r, d + 0.01), at(f, s - r * 0.8, ym, d + 0.01)], nrm(f), UV, pal.iron, PLAIN)
  }
}
/** evenly spaced bay centres over s0..s1 at about `pitch` */
export function bays(s0: number, s1: number, pitch: number): number[] {
  const n = Math.max(1, Math.round((s1 - s0) / pitch))
  const p = (s1 - s0) / n
  return Array.from({ length: n }, (_, i) => s0 + p * (i + 0.5))
}
/** the wall itself, from below ground to y1 */
export const wall = (q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, col: Rgb): void => rect(q, f, s0, s1, y0, y1, 0, col)

export interface Row { y0: number; y1: number; win: Win }
/** a plain façade: the wall, its storeys of windows over `bays`, string courses at each row's sill */
export function rows(q: MeshBuilder, f: Face, s0: number, s1: number, centres: number[], rs: Row[], pal: Palette, skip?: (s: number, row: number) => boolean): void {
  rs.forEach((r, i) => { for (const s of centres) if (!skip?.(s, i)) window(q, f, s, r.y0, r.y1, r.win, pal) })
  void s0; void s1
}

/**
 * A Paris mansard over a rectangle: the steep brisis from the eave to `brisTop` (inset `ib`), the shallow terrasson
 * to a flat `top` (inset `it`), all four sides. Returns nothing; dormers go on with `dormer`.
 */
export function mansard(q: MeshBuilder, x0: number, x1: number, z0: number, z1: number, eave: number, brisTop: number, top: number, ib: number, it: number, pal: Palette): void {
  const half = Math.min(x1 - x0, z1 - z0) / 2 - 0.05
  const i1 = Math.min(ib, half), i2 = Math.min(it, half)
  const ring = (i: number, y: number): V3[] => [[x0 + i, y, z0 + i], [x1 - i, y, z0 + i], [x1 - i, y, z1 - i], [x0 + i, y, z1 - i]]
  const r0 = ring(-0.05, eave), r1 = ring(i1, brisTop), r2 = ring(i2, top)
  for (let i = 0; i < 4; i++) {
    const j = (i + 1) % 4
    sheet(q, [r0[i], r0[j], r1[j], r1[i]], pal.slate)
    if (i2 > i1 + 0.01) sheet(q, [r1[i], r1[j], r2[j], r2[i]], pal.slateHi)
    // the zinc roll at the break
    sheet(q, [r1[i], r1[j], [r1[j][0], brisTop + 0.08, r1[j][2]], [r1[i][0], brisTop + 0.08, r1[i][2]]], pal.zinc)
  }
  if (i2 < half) sheet(q, [r2[0], r2[1], r2[2], r2[3]], pal.slateHi)
}
/** a hipped roof over a rectangle, the ridge along its longer side */
export function hipped(q: MeshBuilder, x0: number, x1: number, z0: number, z1: number, eave: number, rise: number, pal: Palette, col?: Rgb): void {
  const c = col ?? pal.slate
  const along = x1 - x0 >= z1 - z0, h = Math.min(x1 - x0, z1 - z0) / 2
  const e = -0.25
  const r0: V3[] = [[x0 + e, eave, z0 + e], [x1 - e, eave, z0 + e], [x1 - e, eave, z1 - e], [x0 + e, eave, z1 - e]]
  const ry = eave + rise
  const a: V3 = along ? [x0 + h, ry, (z0 + z1) / 2] : [(x0 + x1) / 2, ry, z0 + h]
  const b: V3 = along ? [x1 - h, ry, (z0 + z1) / 2] : [(x0 + x1) / 2, ry, z1 - h]
  if (along) {
    sheet(q, [r0[0], r0[1], b, a], c); sheet(q, [r0[2], r0[3], a, b], c)
    sheet(q, [r0[1], r0[2], b, b], shade(c, 0.95)); sheet(q, [r0[3], r0[0], a, a], shade(c, 0.95))
  } else {
    sheet(q, [r0[1], r0[2], b, a], c); sheet(q, [r0[3], r0[0], a, b], c)
    sheet(q, [r0[0], r0[1], a, a], shade(c, 0.95)); sheet(q, [r0[2], r0[3], b, b], shade(c, 0.95))
  }
}
/**
 * A dormer on a mansard's brisis above wall face `f`: the eave at `eave`, the brisis rising to `brisTop` over `ib`
 * metres inward. `kind` is its head: a triangular pediment, a segmental one, or an oval œil-de-bœuf.
 */
export function dormer(q: MeshBuilder, f: Face, s: number, eave: number, brisTop: number, ib: number, pal: Palette, kind: 'tri' | 'seg' | 'oval' = 'tri', w = 1.25): void {
  const slope = ib / (brisTop - eave)             // metres in per metre up
  const y0 = eave + 0.35, dF = -0.25 - 0.35 * slope
  if (kind === 'oval') {
    const yc = eave + (brisTop - eave) * 0.5, dc = -(yc - eave) * slope + 0.05
    obox(q, f, s - 0.55, s + 0.55, yc - 0.65, yc + 0.65, dc - 0.6, dc, pal.stoneL)
    arch(q, f, s, 0.7, yc - 0.1, yc, yc + 0.42, dc + 0.02, pal.glass, GLASS_T, 6)
    arch(q, f, s, 0.7, yc + 0.1, yc, yc - 0.32, dc + 0.02, pal.glass, GLASS_T, 6)
    return
  }
  const h = Math.min(2.3, (brisTop - eave) * 0.62)
  const y1 = y0 + h, dB = -(y1 + 0.6 - eave) * slope - 0.2
  obox(q, f, s - w / 2 - 0.18, s + w / 2 + 0.18, y0, y1, dB, dF, pal.stoneL)
  window(q, f, s, y0 + 0.2, y1 - 0.12, { w, head: kind === 'seg' ? 'seg' : 'rect', surround: false, panes: 3 }, pal, dF)
  const ph = 0.62, sL = s - w / 2 - 0.3, sR = s + w / 2 + 0.3
  if (kind === 'tri') {
    tri(q, f, [sL, y1], [sR, y1], [s, y1 + ph], dF + 0.04, pal.stoneL)
    sheet(q, [at(f, sL, y1, dF + 0.1), at(f, s, y1 + ph, dF + 0.1), at(f, s, y1 + ph, dB), at(f, sL, y1, dB)], pal.slate)
    sheet(q, [at(f, s, y1 + ph, dF + 0.1), at(f, sR, y1, dF + 0.1), at(f, sR, y1, dB), at(f, s, y1 + ph, dB)], pal.slate)
  } else {
    arch(q, f, s, sR - sL, y1, y1, y1 + ph * 0.8, dF + 0.04, pal.stoneL, STONE_T, 6)
    for (let i = 0; i < 6; i++) {
      const a0 = Math.PI * i / 6, a1 = Math.PI * (i + 1) / 6, r = (sR - sL) / 2
      const p = (a: number, d: number): V3 => at(f, s - Math.cos(a) * r, y1 + Math.sin(a) * ph * 0.8, d)
      sheet(q, [p(a0, dF + 0.1), p(a1, dF + 0.1), p(a1, dB), p(a0, dB)], pal.slate)
    }
  }
}
export function chimney(q: MeshBuilder, x: number, z: number, y: number, pal: Palette, w = 1.4, dd = 0.7, h = 1.9): void {
  box(q, x, y + h / 2 - 0.3, z, w / 2, h / 2 + 0.3, dd / 2, pal.chimney, STONE_T)
  box(q, x, y + h + 0.08, z, w / 2 + 0.08, 0.1, dd / 2 + 0.08, pal.stoneD, STONE_T)
  for (let i = 0; i < Math.max(1, Math.round(w / 0.45)); i++) box(q, x - w / 2 + 0.25 + i * 0.45, y + h + 0.38, z, 0.1, 0.2, 0.1, hex('#9b6a52'), PLAIN)
}
/** walls round a counter-clockwise convex ring from y0 to y1, and a flat cap */
export function prism(q: MeshBuilder, ring: P[], y0: number, y1: number, col: Rgb, capCol: Rgb, k = STONE_T): void {
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length]
    const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1
    q.quad([[a[0], y0, a[1]], [b[0], y0, b[1]], [b[0], y1, b[1]], [a[0], y1, a[1]]], [dz / l, 0, -dx / l], UV, col, k)
  }
  for (let i = 1; i < ring.length - 1; i++) {
    const p = (r: P): V3 => [r[0], y1, r[1]]
    sheet(q, [p(ring[0]), p(ring[i]), p(ring[i + 1]), p(ring[i + 1])], capCol, METAL_T)
  }
}
/** the face of edge i of a counter-clockwise ring, read from outside */
export function edgeFace(ring: P[], i: number): { f: Face; len: number } {
  const a = ring[i], b = ring[(i + 1) % ring.length]
  const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1
  return { f: { o: a, t: [dx / l, dz / l], n: [dz / l, -dx / l] }, len: l }
}
/** a flag on a pole slanting out from the wall at s, its cloth in vertical bands */
export function flag(q: MeshBuilder, f: Face, s: number, y: number, colours: Rgb[], pal: Palette, len = 1.5, h = 1.0): void {
  const tipD = 1.5, tipY = y + 1.5
  // the pole, as a thin square rod from the wall to its tip
  const steps = 3
  for (let i = 0; i < steps; i++) {
    const t0 = i / steps, t1 = (i + 1) / steps
    obox(q, f, s - 0.03, s + 0.03, y + (tipY - y) * t0, y + (tipY - y) * t1 + 0.05, tipD * t0 - 0.03, tipD * t0 + 0.05, pal.iron, PLAIN)
    void t1
  }
  obox(q, f, s - 0.05, s + 0.05, tipY, tipY + 0.12, tipD - 0.05, tipD + 0.05, [0.75, 0.62, 0.25], PLAIN)
  // the cloth hangs from the pole's upper half, edge-on to the street so both sides read
  const n = colours.length
  colours.forEach((c, i) => {
    const d0 = tipD * 0.35 + (tipD * 0.62) * (i / n), d1 = tipD * 0.35 + (tipD * 0.62) * ((i + 1) / n)
    const yTop = (dd: number): number => y + (tipY - y) * (dd / tipD) - 0.05
    const side: Face = { o: at(f, s, 0, 0).filter((_, j) => j !== 1) as P, t: [f.n[0], f.n[1]], n: [-f.t[0], -f.t[1]] }
    const pq: V3[] = [at(side, d0, yTop(d0) - h, 0), at(side, d1, yTop(d1) - h, 0), at(side, d1, yTop(d1), 0), at(side, d0, yTop(d0), 0)]
    q.quad(pq, [-f.t[0], 0, -f.t[1]], UV, c, PLAIN)
    q.quad([pq[1], pq[0], pq[3], pq[2]], [f.t[0], 0, f.t[1]], UV, c, PLAIN)
  })
  void len
}
export const TRICOLORE: Rgb[] = [[0.05, 0.18, 0.5], [0.95, 0.95, 0.93], [0.82, 0.12, 0.14]]
export const EUROPE: Rgb[] = [[0.1, 0.2, 0.55], [0.1, 0.2, 0.55], [0.1, 0.2, 0.55]]
export const SCPO_RED: Rgb[] = [[0.78, 0.1, 0.14], [0.78, 0.1, 0.14], [0.78, 0.1, 0.14]]
