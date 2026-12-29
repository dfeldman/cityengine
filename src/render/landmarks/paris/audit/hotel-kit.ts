/**
 * Plan-frame helpers for the audit's hôtels (soubise.ts, matignon.ts): polygons in metres (x east, z north), walls with
 * bays of windows, a mansard mass, a roof round courts. Adapted from hotel-rohan.ts (whose own helpers are private).
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Rgb } from '../../../models.ts'
import { buildRoof, buildRoofAroundCourts, safeInset, type Pt } from '../../../roofs.ts'
import { block, hex, shade } from '../../kit.ts'

export type P = [number, number]
type V3 = [number, number, number]
export type Face = { o: P; t: P; n: P; len: number }
const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

export const STONE: Rgb = hex('#cdc4ae')
export const STONE_D: Rgb = hex('#b3aa94')
export const STONE_L: Rgb = hex('#ded7c6')
export const SLATE: Rgb = hex('#474f60')
export const SLATE_HI: Rgb = hex('#586278')
export const GLASS: Rgb = [0.13, 0.16, 0.2]
export const IRON: Rgb = [0.06, 0.06, 0.07]
export const CHIMNEY: Rgb = hex('#cabd9f')

export const toPts = (poly: P[]): Pt[] => poly.map(([x, z]) => ({ x, z }))
export const area2 = (p: P[]): number => p.reduce((s, a, i) => s + a[0] * p[(i + 1) % p.length][1] - p[(i + 1) % p.length][0] * a[1], 0)
/** counter-clockwise (x east, z north) */
export const ccw = (p: P[]): P[] => (area2(p) < 0 ? [...p].reverse() : p)

function sheet(q: MeshBuilder, p: [V3, V3, V3, V3], col: Rgb): void {
  const u: V3 = [p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]]
  const v: V3 = [p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]]
  let n: V3 = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
  const l = Math.hypot(...n) || 1
  n = [n[0] / l, n[1] / l, n[2] / l]
  if (n[1] < 0) n = [-n[0], -n[1], -n[2]]
  q.quad(p, n, UV, col, 0)
}

/** The face on edge i→i+1 of a counter-clockwise polygon (a hole too: its normal then points into the court). */
export function faceOf(poly: P[], i: number): Face {
  const a = poly[i], b = poly[(i + 1) % poly.length]
  const dx = b[0] - a[0], dz = b[1] - a[1], len = Math.hypot(dx, dz) || 1e-6
  const t: P = [dx / len, dz / len]
  return { o: a, t, n: [t[1], -t[0]], len }
}
export const at = (f: Face, s: number, y: number, d: number): V3 => [f.o[0] + f.t[0] * s + f.n[0] * d, y, f.o[1] + f.t[1] * s + f.n[1] * d]
const nrm = (f: Face): V3 => [f.n[0], 0, f.n[1]]
export function rect(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, d: number, col: Rgb): void {
  q.quad([at(f, s0, y0, d), at(f, s1, y0, d), at(f, s1, y1, d), at(f, s0, y1, d)], nrm(f), UV, col, 0)
}
export function tri(q: MeshBuilder, f: Face, a: P, b: P, c: P, d: number, col: Rgb): void {
  q.quad([at(f, a[0], a[1], d), at(f, b[0], b[1], d), at(f, c[0], c[1], d), at(f, c[0], c[1], d)], nrm(f), UV, col, 0)
}
export function arch(q: MeshBuilder, f: Face, sc: number, w: number, y0: number, spring: number, top: number, d: number, col: Rgb): void {
  rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col)
  const r = w / 2, h = top - spring, N = 8
  for (let i = 0; i < N; i++) {
    const a0 = Math.PI * i / N, a1 = Math.PI * (i + 1) / N
    tri(q, f, [sc, spring], [sc - Math.cos(a0) * r, spring + Math.sin(a0) * h], [sc - Math.cos(a1) * r, spring + Math.sin(a1) * h], d, col)
  }
}
/** A projecting moulding: its face, and its top where it meets the wall. */
export function ledge(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, out: number, col: Rgb): void {
  rect(q, f, s0, s1, y0, y1, out, col)
  sheet(q, [at(f, s0, y1, 0), at(f, s1, y1, 0), at(f, s1, y1, out), at(f, s0, y1, out)], shade(col, 0.92))
}
/** An oriented box on a face: s0..s1 along, y0..y1 up, d0..d1 out. */
export function obox(q: MeshBuilder, f: Face, s0: number, s1: number, y0: number, y1: number, d0: number, d1: number, col: Rgb): void {
  rect(q, f, s0, s1, y0, y1, d1, col)
  sheet(q, [at(f, s0, y1, d0), at(f, s1, y1, d0), at(f, s1, y1, d1), at(f, s0, y1, d1)], shade(col, 1.04))
  for (const [s, sg] of [[s0, -1], [s1, 1]] as [number, number][]) {
    const n: V3 = [f.t[0] * sg, 0, f.t[1] * sg]
    q.quad([at(f, s, y0, d0), at(f, s, y0, d1), at(f, s, y1, d1), at(f, s, y1, d0)], n, UV, shade(col, 0.9), 0)
  }
}
/** A pediment on a face: base s0..s1 at y, rising `h`, standing `d` out. */
export function gable(q: MeshBuilder, f: Face, s0: number, s1: number, y: number, h: number, d: number, col: Rgb): void {
  tri(q, f, [s0, y], [s1, y], [(s0 + s1) / 2, y + h], d, col)
  ledge(q, f, s0, s1, y - 0.3, y, d + 0.2, col)
}

/** A square window: stone surround, glass, a sill. */
export function sqWin(q: MeshBuilder, f: Face, s: number, y0: number, y1: number, w: number, d: number): void {
  rect(q, f, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.12, y1 + 0.22, d + 0.03, STONE_L)
  rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.08, GLASS)
  rect(q, f, s - 0.025, s + 0.025, y0, y1, d + 0.1, STONE_L)
  const ym = y0 + (y1 - y0) * 0.62
  rect(q, f, s - w / 2, s + w / 2, ym - 0.025, ym + 0.025, d + 0.1, STONE_L)
}
export function archWin(q: MeshBuilder, f: Face, s: number, y0: number, spring: number, top: number, w: number, d: number): void {
  arch(q, f, s, w + 0.5, y0 - 0.05, spring, top + 0.25, d + 0.03, STONE_L)
  arch(q, f, s, w, y0, spring, top, d + 0.08, GLASS)
  rect(q, f, s - 0.025, s + 0.025, y0, spring, d + 0.1, STONE_L)
  rect(q, f, s - w / 2, s + w / 2, spring - 0.03, spring + 0.03, d + 0.1, STONE_L)
}
export function cornice(q: MeshBuilder, f: Face, y: number, out = 0.5): void {
  ledge(q, f, 0, f.len, y - 0.55, y + 0.05, out, STONE_L)
  rect(q, f, 0, f.len, y - 1.05, y - 0.55, 0.05, STONE_D)
}

/**
 * A face's bays of windows. `rows` are [y0, y1, width] per storey; `arched` makes the first two storeys round-headed;
 * `skip(s)` leaves a bay empty (where a portal or a frontispiece stands). Faces shorter than `minLen` get none.
 */
export function windowFace(q: MeshBuilder, f: Face, eave: number, bay: number, rows: [number, number, number][],
                           o: { arched?: number; skip?: (s: number) => boolean; minLen?: number } = {}): void {
  if (f.len < (o.minLen ?? 4.5)) return
  cornice(q, f, eave, 0.4)
  const nb = Math.max(1, Math.round(f.len / bay)), b = f.len / nb
  for (let i = 0; i < nb; i++) {
    const s = (i + 0.5) * b
    if (o.skip?.(s)) continue
    rows.forEach(([y0, y1, w], r) => {
      if (r < (o.arched ?? 0)) archWin(q, f, s, y0, y1 - 1.0, y1, w, 0.04)
      else sqWin(q, f, s, y0, y1, w, 0.04)
    })
  }
}
/** Three storeys of windows under an eave of `eave` metres: [ground, piano nobile, attic]. */
export function storeyRows(eave: number): [number, number, number][] {
  const sh = eave / 3
  return [[0.7, sh + 0.2, 1.3], [sh + 1.0, 2 * sh - 0.1, 1.3], [2 * sh + 1.0, eave - 1.5, 1.0]]
}

function skirt(q: MeshBuilder, lower: Pt[], upper: Pt[], y0: number, y1: number, col: Rgb): void {
  const n = lower.length
  for (let i = 0; i < n; i++) {
    const a = lower[i], b = lower[(i + 1) % n], c = upper[(i + 1) % n], d = upper[i]
    sheet(q, [[a.x, y0, a.z], [b.x, y0, b.z], [c.x, y1, c.z], [d.x, y1, d.z]], col)
  }
}
/** Walls from the ground to `eave`, a plinth, and a mansard (steep slope `steep` m in, deck `deck` m further) to `top`. */
export function mass(q: MeshBuilder, poly: P[], eave: number, top: number, o: { steep?: number; deck?: number; wallsOnly?: boolean } = {}): void {
  const n = poly.length
  for (let i = 0; i < n; i++) {
    const f = faceOf(poly, i)
    rect(q, f, 0, f.len, 0, eave, 0, STONE)
    rect(q, f, 0, f.len, 0, 0.6, 0.04, STONE_D)
  }
  if (o.wallsOnly) return
  const ring = toPts(poly)
  const steep = safeInset(ring, o.steep ?? 2.4)
  if (!steep) { buildRoof(q, ring, { shape: 'flat', y: eave, height: 0, colour: SLATE }); return }
  const yMid = eave + (top - eave) * 0.78
  skirt(q, ring, steep, eave, yMid, SLATE)
  const deck = safeInset(steep, o.deck ?? 1.8)
  if (!deck) { buildRoof(q, steep, { shape: 'flat', y: yMid, height: 0, colour: SLATE_HI }); return }
  skirt(q, steep, deck, yMid, top, SLATE_HI)
  buildRoof(q, deck, { shape: 'flat', y: top, height: 0, colour: SLATE_HI })
}
/** A building ring with its courts: walls, a slate roof round the courts. */
export function ringMass(q: MeshBuilder, outer: P[], holes: P[][], eave: number, roofH: number): void {
  for (const poly of [outer, ...holes]) for (let i = 0; i < poly.length; i++) {
    const f = faceOf(poly, i)
    rect(q, f, 0, f.len, 0, eave, 0, STONE)
    rect(q, f, 0, f.len, 0, 0.6, 0.04, STONE_D)
  }
  buildRoofAroundCourts(q, toPts(outer), holes.map((h) => toPts([...h].reverse())), { shape: 'hipped', y: eave, height: roofH, colour: SLATE })
}
export const chimney = (q: MeshBuilder, x: number, z: number, y: number, h = 2.3): void => {
  block(q, x - 0.55, x + 0.55, z - 0.45, z + 0.45, y - 0.3, y + h, CHIMNEY)
  block(q, x - 0.7, x + 0.7, z - 0.6, z + 0.6, y + h, y + h + 0.22, STONE_D)
}
/** Lift a builder's new vertices by `dy` (the Paris hôtels stand 0.5 m above their lowest ground). */
export function lifted(out: MeshBuilder, dy: number, draw: () => void): void {
  const first = out.positions.length / 3
  draw()
  for (let i = first; i < out.positions.length / 3; i++) out.positions[i * 3 + 1] += dy
}
