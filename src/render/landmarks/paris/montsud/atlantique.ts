/**
 * The ring round the Jardin Atlantique over Gare Montparnasse, and Bofill's Place de Catalogne (2026-12-12, claude-opus-5-5).
 * Owner's street photos (userphotos 5–13); heights from the IGN lidar MNS (tools/ign-mns.ts). Generic modern buildings:
 * massing and facade character, not detail. Shared parametric builders, every number tunable at the top.
 *
 *   atlantiqueTwin    the two Bd Pasteur offices (r1666789 east, concave; w79687850 west, corner block a storey up):
 *                     ribbed pale spandrels over blue ribbon glass, recessed ground floor on red-granite columns, top steps back
 *   sncfCampus        r899534 (+ its court part w57959932): blue ribbon office, recessed grey lower floors on piers, stone foot, red SNCF
 *   mercureDrum       r1200137: white fins and tall glass, a white band with MERCURE over a dark recessed ground floor
 *   amundiVaugirard   w1078512495: the white-grid Dubuisson slab (batch11 DubuissonSlab) with the Amundi tower clipped off its SW end
 *   bofillCatalogne   r18110347 (+ dup way 79687439), w79687165, w79688233 (glazed variant): cream stone, giant engaged columns,
 *                     cornice, recessed attic, a tall portal toward the place; inner court faces get the same order
 */
import { capPolygonWithHoles, type MeshBuilder } from '../../../buildings.ts'
import { box, prism, type Rgb } from '../../../models.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { faceBand, towerRing, type Face } from '../../tower.ts'
import { signText } from '../../parts.ts'
import { vaugirardSlab } from '../batch11/buildings.ts'

type P2 = { x: number; z: number }

// ---------- shared helpers ----------
const area = (r: P2[]): number => r.reduce((a, p, i) => { const q = r[(i + 1) % r.length]; return a + p.x * q.z - q.x * p.z }, 0) / 2
const ccw = (r: P2[]): P2[] => (area(r) >= 0 ? r : [...r].reverse())
/** A true mitred offset (d > 0 inward for an anticlockwise ring); insetRing's pull-to-centroid bends crescents the wrong way. */
function offsetRing(r: P2[], d: number): P2[] {
  return r.map((p, i) => {
    const a = r[(i - 1 + r.length) % r.length], b = r[(i + 1) % r.length]
    const n1 = norm(-(p.z - a.z), p.x - a.x), n2 = norm(-(b.z - p.z), b.x - p.x)
    let mx = n1.x + n2.x, mz = n1.z + n2.z
    const ml = Math.hypot(mx, mz) || 1
    mx /= ml; mz /= ml
    const cos = Math.max(0.35, mx * n1.x + mz * n1.z)
    return { x: p.x + (mx * d) / cos, z: p.z + (mz * d) / cos }
  })
}
const norm = (x: number, z: number): P2 => { const l = Math.hypot(x, z) || 1; return { x: x / l, z: z / l } }
/** The rings to draw: the outline anticlockwise, courts clockwise (so faceBand's outward is into the court). */
function rings(fit: Fit): { outer: P2[]; holes: P2[][] } {
  const outer = towerRing(fit)
  const holes = (fit.holes ?? []).filter((h) => h.length >= 3 && Math.abs(area(h)) > 40).map((h) => [...ccw(towerRing({ ...fit, ring: h }))].reverse())
  return { outer, holes }
}
/** Every wall of outer + courts between y0 and y1, the outer drawn in by `inset` (courts out by it). */
// ---------- a real passage cut through the mass (set CUT for the length of one build) ----------
/** A straight strip through the building: from mouth `a` along unit `u` for `len` metres, half-width `w`, open up to `h`. */
type Strip = { a: P2; u: P2; v: P2; len: number; w: number; h: number; capped?: boolean }
let CUT: Strip | null = null
const st = (S: Strip, p: P2): { s: number; t: number } => ({ s: (p.x - S.a.x) * S.u.x + (p.z - S.a.z) * S.u.z, t: (p.x - S.a.x) * S.v.x + (p.z - S.a.z) * S.v.z })
const inStrip = (S: Strip, p: P2, pad = 0): boolean => { const q = st(S, p); return Math.abs(q.t) < S.w + pad && q.s > -3 && q.s < S.len + 3 }
/** The strip from edge i's point at `along`, straight in to the first wall it meets (a court or the far side). */
function stripFrom(r: P2[], hs: P2[][], i: number, along: number, w: number, h: number, maxDepth = Infinity): Strip {
  const A = r[i], B = r[(i + 1) % r.length]
  const L = Math.hypot(B.x - A.x, B.z - A.z), tx = (B.x - A.x) / L, tz = (B.z - A.z) / L
  const a = { x: A.x + tx * L * along, z: A.z + tz * L * along }, u = { x: -tz, z: tx }
  let len = Infinity
  for (const R of [r, ...hs]) for (let k = 0; k < R.length; k++) {
    const p = R[k], q = R[(k + 1) % R.length], ex = q.x - p.x, ez = q.z - p.z
    const den = u.x * ez - u.z * ex
    if (Math.abs(den) < 1e-9) continue
    const s = ((p.x - a.x) * ez - (p.z - a.z) * ex) / den, e = ((p.x - a.x) * u.z - (p.z - a.z) * u.x) / den
    if (s > 1 && e >= 0 && e <= 1) len = Math.min(len, s)
  }
  len = Number.isFinite(len) ? len : 20
  return { a, u, v: { x: u.z, z: -u.x }, len: Math.min(len, maxDepth), w, h, capped: len > maxDepth }
}
/** Ray hits (distance along d from o) on every edge of the rings. */
function hits(o: P2, d: P2, rs: P2[][]): number[] {
  const out: number[] = []
  for (const R of rs) for (let k = 0; k < R.length; k++) {
    const p = R[k], q = R[(k + 1) % R.length], ex = q.x - p.x, ez = q.z - p.z
    const den = d.x * ez - d.z * ex
    if (Math.abs(den) < 1e-9) continue
    const s = ((p.x - o.x) * ez - (p.z - o.z) * ex) / den, e = ((p.x - o.x) * d.z - (p.z - o.z) * d.x) / den
    if (s > 0 && e >= 0 && e <= 1) out.push(s)
  }
  return out.sort((x, y) => x - y)
}
/**
 * The strip aimed from a world point (a place's centre) at the footprint's centroid: it enters where that line first
 * meets the outline and leaves where it next does — through the arm facing the place into the court behind it.
 */
function stripAim(fit: Fit, r: P2[], hs: P2[][], wx: number, wz: number, w: number, h: number, maxDepth = Infinity): Strip | null {
  if (!fit.toLocal) return null
  const o = fit.toLocal(wx, wz)
  const c = r.reduce((m, p) => ({ x: m.x + p.x / r.length, z: m.z + p.z / r.length }), { x: 0, z: 0 })
  const d = norm(c.x - o.x, c.z - o.z)
  const t = hits(o, d, [r, ...hs])
  if (t.length < 2) return null
  const a = { x: o.x + d.x * t[0], z: o.z + d.z * t[0] }, len = t[1] - t[0]
  return { a, u: d, v: { x: d.z, z: -d.x }, len: Math.min(len, maxDepth), w, h, capped: len > maxDepth }
}
/** The ring with points added where it crosses the strip's sides, and which of its edges lie inside the strip. */
function splitRing(r: P2[], S: Strip): { ring: P2[]; gap: boolean[] } {
  const ring: P2[] = []
  for (let i = 0; i < r.length; i++) {
    const p = r[i], q = r[(i + 1) % r.length], tp = st(S, p).t, tq = st(S, q).t
    ring.push(p)
    const ts = [-S.w, S.w].map((T) => (T - tp) / (tq - tp)).filter((k) => k > 1e-4 && k < 1 - 1e-4).sort((x, y) => (tq > tp ? x - y : x - y))
    for (const k of ts) ring.push({ x: p.x + (q.x - p.x) * k, z: p.z + (q.z - p.z) * k })
  }
  const gap = ring.map((p, i) => { const q = ring[(i + 1) % ring.length]; return inStrip(S, { x: (p.x + q.x) / 2, z: (p.z + q.z) / 2 }) })
  return { ring, gap }
}
/** faceBand, with the strip's walls left open below its height. */
function band(out: MeshBuilder, r: P2[], y0: number, y1: number, f: Face): void {
  if (!CUT || y0 >= CUT.h) { faceBand(out, r, y0, y1, f); return }
  const { ring, gap } = splitRing(r, CUT)
  const solid = ring.map((_, i) => i).filter((i) => !gap[i]), open = ring.map((_, i) => i).filter((i) => gap[i])
  if (solid.length) faceBand(out, ring, y0, y1, f, solid)
  if (open.length && y1 > CUT.h) faceBand(out, ring, CUT.h, y1, f, open)
}
/** A model-frame point back in the city's frame (toLocal inverted), for the shot log. */
function toWorld(fit: Fit, p: P2): P2 | null {
  if (!fit.toLocal) return null
  const o = fit.toLocal(0, 0), ex = fit.toLocal(1, 0), ez = fit.toLocal(0, 1)
  const a = ex.x - o.x, b = ez.x - o.x, c = ex.z - o.z, d = ez.z - o.z, det = a * d - b * c
  const X = p.x - o.x, Z = p.z - o.z
  return { x: (d * X - b * Z) / det, z: (-c * X + a * Z) / det }
}
/** Each passage's mouth and outward normal in city x,z, on window.__passages (read with look-at --print). */
function logPassage(fit: Fit, name: string, S: Strip): void {
  const m = toWorld(fit, S.a), n = toWorld(fit, { x: S.a.x - S.u.x, z: S.a.z - S.u.z }), e = toWorld(fit, { x: S.a.x + S.u.x * S.len, z: S.a.z + S.u.z * S.len })
  if (!m || !n || !e) return
  const g = globalThis as unknown as { __passages?: object[] }
  ;(g.__passages ??= []).push({ name, mouth: [Math.round(m.x), Math.round(m.z)], normal: [+(n.x - m.x).toFixed(2), +(n.z - m.z).toFixed(2)], far: [Math.round(e.x), Math.round(e.z)], len: +S.len.toFixed(1) })
}
/** The passage itself: its two cheeks and the soffit over it. */
function passage(out: MeshBuilder, S: Strip, f: Face, soffit: Rgb): void {
  const P = (s: number, t: number): P2 => ({ x: S.a.x + S.u.x * s + S.v.x * t, z: S.a.z + S.u.z * s + S.v.z * t })
  faceBand(out, [P(-0.3, -S.w), P(S.len + 0.3, -S.w)], 0, S.h, f)
  faceBand(out, [P(S.len + 0.3, S.w), P(-0.3, S.w)], 0, S.h, f)
  capPolygonWithHoles(out, [ccw([P(-0.3, -S.w), P(S.len + 0.3, -S.w), P(S.len + 0.3, S.w), P(-0.3, S.w)])], S.h, soffit, 0)
  if (S.capped) faceBand(out, [P(S.len, S.w), P(S.len, -S.w)], 0, S.h, f)
}
/** Sutherland–Hodgman against one side of the strip (t < −w or t > w). */
function clipSide(r: P2[], S: Strip, side: 1 | -1): P2[] {
  const keep = (p: P2): boolean => side * st(S, p).t >= S.w
  const o: P2[] = []
  for (let i = 0; i < r.length; i++) {
    const a = r[i], b = r[(i + 1) % r.length]
    if (keep(a)) o.push(a)
    if (keep(a) !== keep(b)) { const ta = st(S, a).t, tb = st(S, b).t, k = (side * S.w - ta) / (tb - ta); o.push({ x: a.x + (b.x - a.x) * k, z: a.z + (b.z - a.z) * k }) }
  }
  return o
}
/** Every wall of outer + courts between y0 and y1, the outer drawn in by `inset` (courts out by it). */
function walls(out: MeshBuilder, o: P2[], hs: P2[][], y0: number, y1: number, f: Face, inset = 0): void {
  band(out, inset ? offsetRing(o, inset) : o, y0, y1, f)
  for (const h of hs) band(out, inset ? offsetRing(h, inset) : h, y0, y1, f)
}
const cap0 = (out: MeshBuilder, o: P2[], hs: P2[][], y: number, c: Rgb): void =>
  capPolygonWithHoles(out, [o, ...hs.map((h) => [...h].reverse())], y, c, 0)
/** A roof or soffit; below the passage's head it is two pieces, one each side of it. */
function cap(out: MeshBuilder, o: P2[], hs: P2[][], y: number, c: Rgb): void {
  if (!CUT || y >= CUT.h) { cap0(out, o, hs, y, c); return }
  for (const side of [1, -1] as const) {
    const r = clipSide(o, CUT, side)
    if (r.length >= 3 && Math.abs(area(r)) > 1) cap0(out, ccw(r), hs.filter((h) => h.every((p) => side * st(CUT!, p).t >= CUT!.w)), y, c)
  }
}
/** A ledge `d` proud, `h` deep, its top at y. */
function ledge(out: MeshBuilder, o: P2[], hs: P2[][], y: number, d: number, h: number, c: Rgb): void {
  const O = offsetRing(o, -d), H = hs.map((r) => offsetRing(r, -d))
  walls(out, O, H, y - h, y, { kind: 'blank', wall: c })
  cap(out, O, H, y, c); cap(out, O, H, y - h, c)
}
/** Round (or square, sides 4) columns under the outline's edges, `pitch` apart, set `back` in from the face. */
function colonnade(out: MeshBuilder, r: P2[], y0: number, y1: number, rad: number, pitch: number, c: Rgb, sides = 12, back = 0, block?: { h: number; c: Rgb }): void {
  for (let i = 0; i < r.length; i++) {
    const a = r[i], b = r[(i + 1) % r.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < pitch * 0.6) continue
    const tx = (b.x - a.x) / L, tz = (b.z - a.z) / L
    const n = Math.max(1, Math.round(L / pitch))
    for (let k = 0; k < n; k++) {
      const u = (k + 0.5) * (L / n)
      const x = a.x + tx * u - tz * (rad + back), z = a.z + tz * u + tx * (rad + back)
      if (CUT && y0 < CUT.h && inStrip(CUT, { x, z }, rad + 0.3)) continue
      prism(out, x, z, y0, y1, rad, sides, c, undefined, rad, true, sides === 4 ? Math.atan2(tx, tz) + Math.PI / 4 : 0)
      if (block) box(out, x, y1 - block.h / 2, z, rad * 1.25, block.h / 2, rad * 1.25, block.c)
    }
  }
}
/** The edge whose outward normal best faces world bearing `deg` (0 north, 90 east), weighted to long edges. */
function edgeToward(fit: Fit, r: P2[], deg: number): number {
  const b = (deg * Math.PI) / 180
  let dx = Math.sin(b), dz = Math.cos(b)
  if (fit.toLocal) {
    const o = fit.toLocal(0, 0), p = fit.toLocal(dx, dz)
    dx = p.x - o.x; dz = p.z - o.z
  }
  let best = 0, score = -Infinity
  for (let i = 0; i < r.length; i++) {
    const a = r[i], c = r[(i + 1) % r.length]
    const L = Math.hypot(c.x - a.x, c.z - a.z)
    const s = (((c.z - a.z) / L) * dx - ((c.x - a.x) / L) * dz) * Math.min(1, L / 12)
    if (s > score) { score = s; best = i }
  }
  return best
}
/** A sign centred on edge i, `out` metres proud, centre y, letters h tall. */
function signOn(out: MeshBuilder, r: P2[], i: number, text: string, y: number, h: number, c: Rgb, proud = 0.15): void {
  const a = r[i], b = r[(i + 1) % r.length]
  const L = Math.hypot(b.x - a.x, b.z - a.z), tx = (b.x - a.x) / L, tz = (b.z - a.z) / L
  // rotate the sign's (cx, z) into place: signText draws at (cx, cy, z) facing `heading`
  const mx = (a.x + b.x) / 2 + tz * proud, mz = (a.z + b.z) / 2 - tx * proud
  signText(out, text, mx, y, mz, h, c, { heading: Math.atan2(tz, -tx), lit: true })
}
const face = (kind: Face['kind'], wall: string, glass: string, floor: number, pitch: number, solid: number, material: Face['material'], depth = 0.25, continuous = false): Face =>
  ({ kind, wall: hex(wall), glass: hex(glass), floor, pitch, solid, depth, material, continuous })
const H = (fit: Fit, d: number): number => (fit.height > 0.6 * d && fit.height < 1.6 * d ? fit.height : d)

// ---------- the Bd Pasteur twins (photos 11, 12, 13) ----------
type Twin = { height: number; base: number; floor: number; solid: number; recess: number; colR: number; colPitch: number
  steps: number[]; wall: string; glass: string; granite: string; block: string; shop: string; roof: string
  corner?: { bearing: number; size: number; up: number }
  /** the tall open passage through the middle: the street side it opens on, its width and its head */
  passage?: { bearing: number; along: number; w: number; h: number; maxDepth?: number } }
const TWIN_E: Twin = { height: 38, base: 5.2, floor: 3.25, solid: 0.5, recess: 2.6, colR: 0.55, colPitch: 7.5, steps: [2.5, 2.5],
  wall: '#b4b7b6', glass: '#4a78a6', granite: '#8a3a32', block: '#d9d5cc', shop: '#2c3238', roof: '#8b8c8a',
  passage: { bearing: 235, along: 0.5, w: 4.5, h: 11.7, maxDepth: 24 } }
const TWIN_W: Twin = { ...TWIN_E, height: 37, passage: { bearing: 55, along: 0.5, w: 4.5, h: 11.7 }, corner: { bearing: 200, size: 18, up: 3.3 } }
const twin = (P: Twin) => (out: MeshBuilder, fit: Fit): void => {
  const h = H(fit, P.height)
  const { outer, holes } = rings(fit)
  const bands = face('bands', P.wall, P.glass, P.floor, 3, P.solid, 'panel')
  if (P.passage) {
    CUT = stripFrom(outer, holes, edgeToward(fit, outer, P.passage.bearing), P.passage.along, P.passage.w, P.passage.h, P.passage.maxDepth)
    logPassage(fit, `twin ${P.passage.bearing}`, CUT)
    passage(out, CUT, face('curtain', P.shop, '#33414c', P.base, 2.4, 0.15, 'metal'), hex(P.wall))
    // red granite columns standing at the passage's four corners
    for (const s of [0.9, CUT.len - 0.9]) for (const t of [-1, 1]) {
      const x = CUT.a.x + CUT.u.x * s + CUT.v.x * t * (CUT.w - 0.9), z = CUT.a.z + CUT.u.z * s + CUT.v.z * t * (CUT.w - 0.9)
      prism(out, x, z, 0, CUT.h, P.colR, 14, hex(P.granite))
      box(out, x, CUT.h - 0.45, z, P.colR * 1.25, 0.45, P.colR * 1.25, hex(P.block))
    }
  }
  // recessed ground floor: shopfronts drawn in, red granite columns under the face, pale blocks on some
  walls(out, outer, [], 0, P.base, face('curtain', P.shop, '#33414c', P.base, 2.4, 0.15, 'metal'), P.recess)
  for (const r of holes) band(out, r, 0, P.base, bands)
  colonnade(out, outer, 0, P.base, P.colR, P.colPitch, hex(P.granite), 14, 0.15, { h: 0.9, c: hex(P.block) })
  cap(out, outer, holes, P.base, hex(P.wall))
  let y = P.base, ring = outer
  const top = h - P.steps.length * P.floor
  walls(out, ring, holes, y, top, bands)
  y = top
  for (const s of P.steps) {
    cap(out, ring, holes, y, hex(P.roof))
    ring = offsetRing(ring, s)
    walls(out, ring, [], y, y + P.floor, bands)
    y += P.floor
  }
  cap(out, ring, holes, y, hex(P.roof))
  if (P.corner) {
    // the squarer corner block, a storey up (13.webp): a square on the outline's vertex toward the bearing
    const b = (P.corner.bearing * Math.PI) / 180
    let dx = Math.sin(b), dz = Math.cos(b)
    if (fit.toLocal) { const o = fit.toLocal(0, 0), p = fit.toLocal(dx, dz); dx = p.x - o.x; dz = p.z - o.z }
    const v = outer.reduce((m, p) => (p.x * dx + p.z * dz > m.x * dx + m.z * dz ? p : m), outer[0])
    const s = P.corner.size / 2, cx = v.x - dx * s * 1.05, cz = v.z - dz * s * 1.05
    const t = Math.atan2(dz, dx)
    const sq = [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([u, w]) => ({ x: cx + (u * Math.cos(t) - w * Math.sin(t)) * s, z: cz + (u * Math.sin(t) + w * Math.cos(t)) * s }))
    faceBand(out, ccw(sq), top - P.floor, h + P.corner.up, bands)
    capPolygonWithHoles(out, [ccw(sq)], h + P.corner.up, hex(P.roof), 0)
  }
  CUT = null
}
export const atlantiqueTwinEast = twin(TWIN_E)
export const atlantiqueTwinWest = twin(TWIN_W)

// ---------- SNCF Campus Île-de-France (photos 7, 8) ----------
const SNCF = { height: 58, foot: 4.5, recessTop: 12.5, recess: 2.4, pierPitch: 8.4, pierR: 0.7, floor: 3.2, solid: 0.42,
  stone: '#d8d2c4', concrete: '#7c8084', glass: '#3f78b8', band: '#b9bec2', roof: '#86888a', red: '#d0202a', signH: 3.2, signBearing: 135 }
const sncf = (sign: boolean) => (out: MeshBuilder, fit: Fit): void => {
  const h = H(fit, sign ? SNCF.height : 34)
  const { outer, holes } = rings(fit)
  const blue = face('bands', SNCF.band, SNCF.glass, SNCF.floor, 3, SNCF.solid, 'metal')
  walls(out, outer, [], 0, SNCF.foot, face('punched', SNCF.stone, '#3a4048', SNCF.foot, 4.2, 0.35, 'ashlar'), SNCF.recess)
  walls(out, outer, [], SNCF.foot, SNCF.recessTop, face('bands', SNCF.concrete, '#2e3338', SNCF.floor, 3, 0.55, 'concrete'), SNCF.recess)
  colonnade(out, outer, 0, SNCF.recessTop, SNCF.pierR, SNCF.pierPitch, hex(SNCF.concrete), 4, 0.1)
  for (const r of holes) faceBand(out, r, 0, h, blue)
  cap(out, outer, holes, SNCF.recessTop, hex(SNCF.concrete))
  walls(out, outer, [], SNCF.recessTop, h, blue)
  ledge(out, outer, [], h + 0.9, 0.05, 0.9, hex(SNCF.band))
  cap(out, outer, holes, h, hex(SNCF.roof))
  if (sign) {
    signOn(out, outer, edgeToward(fit, outer, SNCF.signBearing), 'SNCF', h - 2.2, SNCF.signH, hex(SNCF.red))
    signOn(out, outer, edgeToward(fit, outer, SNCF.signBearing - 180), 'SNCF', h - 2.2, SNCF.signH, hex(SNCF.red))
    signOn(out, outer, edgeToward(fit, outer, SNCF.signBearing), 'SNCF', SNCF.foot - 1.2, 0.9, hex(SNCF.red), 2.6)
  }
}
export const sncfCampus = sncf(true)
export const sncfCampusCourt = sncf(false)

// ---------- Mercure Paris Gare Montparnasse (photo 9) ----------
const MERCURE = { height: 27, foot: 4.4, recess: 2.2, pierPitch: 6, pierR: 0.45, band: 2.4, finPitch: 2.4, finSolid: 0.3, floor: 3.1,
  white: '#eeeeea', glass: '#5d7590', dark: '#2a2e33', roof: '#8d8e8c', signH: 1.5, signBearing: 225 }
export const mercureDrum = (out: MeshBuilder, fit: Fit): void => {
  const h = H(fit, MERCURE.height)
  const { outer, holes } = rings(fit)
  walls(out, outer, [], 0, MERCURE.foot, face('curtain', MERCURE.dark, '#28323b', MERCURE.foot, 2, 0.12, 'metal'), MERCURE.recess)
  colonnade(out, outer, 0, MERCURE.foot, MERCURE.pierR, MERCURE.pierPitch, hex(MERCURE.dark), 10, 0.1)
  cap(out, outer, holes, MERCURE.foot, hex(MERCURE.white))
  const y1 = MERCURE.foot + MERCURE.band
  walls(out, outer, holes, MERCURE.foot, y1, { kind: 'blank', wall: hex(MERCURE.white), material: 'stucco' })
  walls(out, outer, holes, y1, h - 1.2, face('fins', MERCURE.white, MERCURE.glass, MERCURE.floor, MERCURE.finPitch, MERCURE.finSolid, 'concrete', 0.45, true))
  walls(out, outer, holes, h - 1.2, h, { kind: 'blank', wall: hex(MERCURE.white), material: 'stucco' })
  cap(out, outer, holes, h, hex(MERCURE.roof))
  signOn(out, outer, edgeToward(fit, outer, MERCURE.signBearing), 'MERCURE', MERCURE.foot + MERCURE.band / 2, MERCURE.signH, hex('#1d2a44'), 0.06)
  signOn(out, outer, edgeToward(fit, outer, MERCURE.signBearing - 90), 'MERCURE', MERCURE.foot + MERCURE.band / 2, MERCURE.signH, hex('#1d2a44'), 0.06)
}

// ---------- the Vaugirard slab with the Amundi tower (photo 6) ----------
const AMUNDI = { len: 30, bearing: 225, height: 60, foot: 7, stone: '#ddd6c8', glass: '#4f8086', glassMid: '#6f9aa0', floor: 3.3,
  boxes: 3, boxH: 6.6, boxOut: 1.6, boxFrom: 0.72, signH: 2.6, roof: '#8a8a86' }
/** Sutherland–Hodgman: the part of a ring with s·x (along the local long axis) beyond c. */
function clipX(r: P2[], c: number, s: 1 | -1): P2[] {
  const inside = (p: P2): boolean => s * p.x >= s * c
  const o: P2[] = []
  for (let i = 0; i < r.length; i++) {
    const a = r[i], b = r[(i + 1) % r.length]
    if (inside(a)) o.push(a)
    if (inside(a) !== inside(b)) { const t = (c - a.x) / (b.x - a.x); o.push({ x: c, z: a.z + (b.z - a.z) * t }) }
  }
  return o
}
export const amundiVaugirard = (out: MeshBuilder, fit: Fit): void => {
  const ring = towerRing(fit)
  // which end is south-west, in the model's frame
  const b = (AMUNDI.bearing * Math.PI) / 180
  let dx = Math.sin(b)
  if (fit.toLocal) { const o = fit.toLocal(0, 0), p = fit.toLocal(Math.sin(b), Math.cos(b)); dx = p.x - o.x }
  const s: 1 | -1 = dx < 0 ? -1 : 1
  const xs = ring.map((p) => p.x)
  const end = s > 0 ? Math.max(...xs) : Math.min(...xs)
  const cut = end - s * AMUNDI.len
  vaugirardSlab(out, { ...fit, ring: clipX(ring, cut, (-s) as 1 | -1) })
  const am = ccw(clipX(ring, cut, s))
  if (am.length < 3) return
  const h = Math.max(fit.height, AMUNDI.height)
  const frame = face('fins', AMUNDI.stone, AMUNDI.glass, AMUNDI.floor, 3.6, 0.22, 'ashlar', 0.4)
  faceBand(out, am, 0, AMUNDI.foot, face('curtain', AMUNDI.stone, '#3d4c52', AMUNDI.foot, 3.6, 0.3, 'ashlar'))
  faceBand(out, am, AMUNDI.foot, h * 0.45, frame)
  faceBand(out, am, h * 0.45, h * AMUNDI.boxFrom, face('curtain', AMUNDI.stone, AMUNDI.glassMid, AMUNDI.floor, 1.8, 0.12, 'glass'))
  faceBand(out, am, h * AMUNDI.boxFrom, h, frame)
  capPolygonWithHoles(out, [am], h, hex(AMUNDI.roof), 0)
  // the stepped glass boxes cantilevered off the Pasteur face, each one stepping further out
  const i = edgeToward(fit, am, AMUNDI.bearing)
  const a = am[i], c = am[(i + 1) % am.length]
  const L = Math.hypot(c.x - a.x, c.z - a.z), tx = (c.x - a.x) / L, tz = (c.z - a.z) / L
  for (let k = 0; k < AMUNDI.boxes; k++) {
    const y0 = h * AMUNDI.boxFrom + k * AMUNDI.boxH, out1 = AMUNDI.boxOut * (k + 1)
    const u0 = L * (0.15 + 0.12 * k), u1 = L * (0.75 + 0.05 * k)
    const sq: P2[] = [[u0, 0], [u1, 0], [u1, out1], [u0, out1]].map(([u, w]) => ({ x: a.x + tx * u + tz * w, z: a.z + tz * u - tx * w }))
    faceBand(out, ccw(sq), y0, Math.min(h, y0 + AMUNDI.boxH - 0.4), face('curtain', '#c9d2d2', AMUNDI.glass, AMUNDI.floor, 1.6, 0.1, 'glass'))
    capPolygonWithHoles(out, [ccw(sq)], Math.min(h, y0 + AMUNDI.boxH - 0.4), hex('#c9d2d2'), 0)
    capPolygonWithHoles(out, [ccw(sq)], y0, hex('#c9d2d2'), 0)
  }
  signOn(out, am, i, 'Amundi', h - 1.8, AMUNDI.signH, hex('#f4f4f2'), 0.2)
}

// ---------- Bofill, Les Échelles du Baroque, Place de Catalogne (photo 10) ----------
/** Place de Catalogne's centre in paris-centre's frame (the middle of its OSM ring road) */
const PLACE_CATALOGNE: [number, number] = [-980, -2588]
type Bofill = { height: number; base: number; attic: number; atticBack: number; floor: number; pitch: number; solid: number
  colPitch: number; colR: number; cornice: number; stone: string; glass: string; roof: string; glazed: boolean
  portal?: { bearing: number; w: number; place?: [number, number] } }
const BOFILL: Bofill = { height: 24, base: 3.6, attic: 3.4, atticBack: 1.6, floor: 2.95, pitch: 2.2, solid: 0.45, colPitch: 6.4, colR: 0.62,
  cornice: 0.9, stone: '#e2d7bf', glass: '#3c4651', roof: '#8e8a82', glazed: false, portal: { bearing: 78, w: 7, place: PLACE_CATALOGNE } }
const BOFILL_SOUTH: Bofill = { ...BOFILL, portal: { bearing: 11, w: 7, place: PLACE_CATALOGNE } }
const BOFILL_GLAZED: Bofill = { ...BOFILL, solid: 0.22, pitch: 3.2, glass: '#46607a', glazed: true, portal: undefined }
const bofill = (P: Bofill) => (out: MeshBuilder, fit: Fit): void => {
  const h = H(fit, P.height)
  const { outer, holes } = rings(fit)
  const stone = hex(P.stone)
  const top = h - P.attic
  if (P.portal) {
    // the tall colonnaded opening through to the round court, open the full height of the giant order
    CUT = (P.portal.place && stripAim(fit, outer, holes, P.portal.place[0], P.portal.place[1], P.portal.w / 2, top - P.cornice))
      || stripFrom(outer, holes, edgeToward(fit, outer, P.portal.bearing), 0.5, P.portal.w / 2, top - P.cornice)
    logPassage(fit, `bofill ${P.portal.bearing}`, CUT)
    passage(out, CUT, face('punched', P.stone, P.glass, P.floor, P.pitch, 0.7, 'ashlar'), shade(stone, 0.9))
    // free-standing columns in the opening, at both mouths, and the lintel over each mouth
    for (const s of [1.2, CUT.len - 1.2]) for (const t of [-1 / 3, 1 / 3]) {
      prism(out, CUT.a.x + CUT.u.x * s + CUT.v.x * t * CUT.w * 2, CUT.a.z + CUT.u.z * s + CUT.v.z * t * CUT.w * 2, 0, CUT.h, P.colR, 14, shade(stone, 1.04))
    }
    for (const s of [0, CUT.len]) {
      const P0 = { x: CUT.a.x + CUT.u.x * s, z: CUT.a.z + CUT.u.z * s }
      box(out, P0.x, CUT.h - 0.5, P0.z, Math.abs(CUT.v.x) * CUT.w + Math.abs(CUT.u.x) * 0.5 + 0.1, 0.5, Math.abs(CUT.v.z) * CUT.w + Math.abs(CUT.u.z) * 0.5 + 0.1, shade(stone, 0.95))
    }
  }
  walls(out, outer, holes, 0, P.base, face('punched', P.stone, '#2c3036', P.base, P.colPitch / 2, 0.45, 'ashlar'))
  ledge(out, outer, holes, P.base + 0.4, 0.25, 0.4, shade(stone, 0.95))
  walls(out, outer, holes, P.base, top, P.glazed
    ? face('curtain', P.stone, P.glass, P.floor, P.pitch, P.solid, 'ashlar')
    : face('punched', P.stone, P.glass, P.floor, P.pitch, P.solid, 'ashlar'))
  // the giant order: engaged columns (real geometry), on the outer faces and round the courts
  for (const r of [outer, ...holes]) colonnade(out, r, P.base + 0.4, top - P.cornice, P.colR, P.colPitch, shade(stone, 1.04), P.glazed ? 4 : 14, -P.colR * 0.45, { h: 0.7, c: stone })
  ledge(out, outer, holes, top, P.cornice, P.cornice, shade(stone, 0.92))
  cap(out, outer, holes, top, hex(P.roof))
  const ao = offsetRing(outer, P.atticBack), ah = holes.map((r) => offsetRing(r, P.atticBack))
  walls(out, ao, ah, top, h, face('punched', P.stone, P.glass, P.attic, P.pitch, 0.55, 'ashlar'))
  cap(out, ao, ah, h, hex(P.roof))
  CUT = null
}
export const bofillCatalogne = bofill(BOFILL)
export const bofillCatalogneSouth = bofill(BOFILL_SOUTH)
export const bofillCatalogneGlazed = bofill(BOFILL_GLAZED)
