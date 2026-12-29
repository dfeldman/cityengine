import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { lathe } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED, UV } from '../common.ts'
import { G } from '../plaza-common.ts'
import { hoop, sweptTube } from './monument-kit.ts'

/*
 * LA BICYCLETTE ENSEVELIE (Claes Oldenburg & Coosje van Bruggen, 1990; Parc de la Villette, Jardin des Bambous side;
 * Wikidata Q3206679): a giant bicycle "buried" in the lawn, four parts showing, each its own manifest entry on its own
 * OSM node (n2353461268 saddle, n2353461269 pedal, n2353476034 handlebar + bell, n2353476941 wheel). Painted steel and
 * aluminium: navy saddle with white springs, white handlebar with black grip and a blue bell, a pedal of white frame,
 * orange-red panel and black rubber teeth, the wheel a navy tyre on a white rim with white spokes into the ground.
 * Procedural only (a modern work: owner's era rule). Frame per part: x along the part, y up from the ground (G), z across.
 * Dimensions read by eye off three Commons photos against the 1 m sign; not surveyed.
 */

type V3 = [number, number, number]
const SADDLE: Rgb = hex('#1c2333')
const WHITE: Rgb = hex('#e9e9e5')
const GREY: Rgb = hex('#cfd0cd')
const BLACK: Rgb = hex('#1b1b1c')
const BLUE: Rgb = hex('#2d62b5')
const ORANGE: Rgb = hex('#e2611e')
const TYRE: Rgb = hex('#1f2a3e')
const BURY = 0.35 // every part runs this far under the lawn so no gap shows on uneven ground

// ---------- the saddle (n2353461268) ----------
const S_LEN = 7.2, S_NOSE_H = 0.3, S_BACK_H = 3.0   // length along x; top height at the buried nose and at the back
const S_NOSE_W = 0.55, S_BACK_W = 1.75              // half-widths
const S_CROWN = 0.22                                // arch of the seat across
const SPRING_R = 0.42, SPRING_TUBE = 0.085, SPRING_LEN = 1.9, SPRING_TURNS = 3.2, SPRING_Y = 1.95, SPRING_Z = 0.85
export const SELLE_HX = S_LEN / 2 + SPRING_LEN / 2 + 0.3
export const SELLE_HZ = S_BACK_W + 0.2

function saddleTop(t: number): number { return S_NOSE_H + (S_BACK_H - S_NOSE_H) * (0.55 * t + 0.45 * t * t * t) }
function saddleW(t: number): number { return S_NOSE_W + (S_BACK_W - S_NOSE_W) * Math.pow(t, 1.4) }

function drawSelle(q: MeshBuilder): void {
  const N = 16, M = 10 // stations along, points across the crown
  const x0 = -SELLE_HX + 0.2
  const sect = (i: number): V3[] => {
    const t = i / N, x = x0 + t * S_LEN, w = saddleW(t), top = saddleTop(t)
    const pts: V3[] = [[x, G - BURY, -w]]
    for (let k = 0; k <= M; k++) {
      const s = -1 + (2 * k) / M
      const edge = Math.pow(Math.abs(s), 6) // rounded shoulder
      pts.push([x, G + top + S_CROWN * (1 - s * s) - 0.35 * edge, s * w * (1 - 0.04 * edge)])
    }
    pts.push([x, G - BURY, w])
    return pts
  }
  const rows = Array.from({ length: N + 1 }, (_, i) => sect(i))
  for (let i = 0; i < N; i++) {
    const A = rows[i], B = rows[i + 1]
    for (let k = 0; k + 1 < A.length; k++) {
      const a = A[k], b = A[k + 1], c = B[k + 1], d = B[k]
      const u: V3 = [c[0] - a[0], c[1] - a[1], c[2] - a[2]], v: V3 = [b[0] - d[0], b[1] - d[1], b[2] - d[2]]
      let n: V3 = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
      const mid = (a[2] + b[2]) / 2, up = (a[1] + b[1]) / 2 - G
      const want: V3 = [0, up > 0.2 ? 1 : 0, mid] // outward: up on the seat, sideways on the walls
      if (n[0] * want[0] + n[1] * want[1] + n[2] * want[2] < 0) n = [-n[0], -n[1], -n[2]]
      const l = Math.hypot(n[0], n[1], n[2]) || 1
      q.quad([a, d, c, b], [n[0] / l, n[1] / l, n[2] / l], UV, k === 0 || k === A.length - 2 ? shade(SADDLE, 0.85) : SADDLE, FIXED)
    }
  }
  // flat back and nose ends: quads between mirrored points
  for (const [row, sg] of [[rows[N], 1], [rows[0], -1]] as [V3[], number][]) {
    const L = row.length
    for (let k = 0; k < L / 2 - 1; k++) {
      const a = row[k], b = row[k + 1], c = row[L - 2 - k], d = row[L - 1 - k]
      q.quad([a, b, c, d], [sg, 0, 0], UV, shade(SADDLE, 0.9), FIXED)
    }
  }
  // two white coil springs out of the back face
  const xb = x0 + S_LEN
  for (const zs of [-SPRING_Z, SPRING_Z]) {
    const path: V3[] = []
    const n = Math.round(SPRING_TURNS * 18)
    for (let i = 0; i <= n; i++) {
      const a = (i / n) * SPRING_TURNS * Math.PI * 2
      path.push([xb - 0.1 + (i / n) * SPRING_LEN, G + SPRING_Y + SPRING_R * Math.sin(a), zs + SPRING_R * Math.cos(a)])
    }
    sweptTube(q, path, { r: SPRING_TUBE, sides: 8, c: WHITE })
  }
}

// ---------- the pedal (n2353461269) ----------
const P_W = 2.6, P_D = 1.2, P_Y0 = 1.55, P_Y1 = 6.1  // pedal body: width (x), depth (z), bottom and top
const P_RAIL = 0.3, P_TEETH = 7, P_TOOTH = 0.32       // side rails; black rubber teeth down each side
const P_BASE_W = 1.9, P_BASE_D = 1.6, P_BASE_H = 1.05 // white crank block on the lawn
export const PEDALE_HX = P_W / 2 + P_TOOTH + 0.2
export const PEDALE_HZ = P_BASE_D / 2 + 0.2

function drawPedale(q: MeshBuilder): void {
  const y = (v: number): number => G + v
  const hw = P_W / 2, hd = P_D / 2
  block(q, -P_BASE_W / 2, P_BASE_W / 2, -P_BASE_D / 2, P_BASE_D / 2, y(-BURY), y(P_BASE_H), WHITE)
  block(q, -0.45, 0.45, -0.4, 0.4, y(P_BASE_H), y(P_Y0), GREY) // the spindle stub
  // orange-red panel in the middle plane, a dark slot down it
  block(q, -hw + P_RAIL, hw - P_RAIL, -0.22, 0.22, y(P_Y0 + 0.1), y(P_Y1 - 0.1), ORANGE)
  for (const zs of [-1, 1]) block(q, -0.75, -0.45, zs * 0.22 - 0.01, zs * 0.22 + 0.01, y(P_Y0 + 0.6), y(P_Y1 - 0.6), shade(ORANGE, 0.35))
  // the cage: front and back frames of rails and bars
  for (const zs of [-1, 1]) {
    const z0 = zs > 0 ? hd - 0.25 : -hd, z1 = zs > 0 ? hd : -hd + 0.25
    for (const xs of [-1, 1]) block(q, xs > 0 ? hw - P_RAIL : -hw, xs > 0 ? hw : -hw + P_RAIL, z0, z1, y(P_Y0), y(P_Y1), GREY)
    block(q, -hw, hw, z0, z1, y(P_Y0), y(P_Y0 + 0.3), GREY)
    block(q, -hw, hw, z0, z1, y(P_Y1 - 0.3), y(P_Y1), GREY)
  }
  // the spindle, a round bar up the front with a domed top
  lathe(q, 0.55, -hd - 0.25, [[0.32, y(P_Y0)], [0.32, y(P_Y1 - 0.2)], [0.22, y(P_Y1 + 0.05)], [0, y(P_Y1 + 0.12)]], 14, WHITE, FIXED, { capBottom: true })
  // rubber teeth down both sides
  const step = (P_Y1 - P_Y0) / P_TEETH
  for (const xs of [-1, 1]) {
    block(q, xs > 0 ? hw : -hw - 0.12, xs > 0 ? hw + 0.12 : -hw, -hd, hd, y(P_Y0), y(P_Y1), BLACK)
    for (let i = 0; i < P_TEETH; i++) {
      const yb = P_Y0 + i * step + step * 0.2
      block(q, xs > 0 ? hw + 0.12 : -hw - P_TOOTH, xs > 0 ? hw + P_TOOTH : -hw - 0.12, -hd, hd, y(yb), y(yb + step * 0.6), BLACK)
    }
  }
}

// ---------- the handlebar and bell (n2353476034) ----------
const H_TUBE = 0.36, H_GRIP_R = 0.44, H_GRIP_Y = 4.9, H_GRIP_X0 = -1.1, H_GRIP_X1 = -4.0
const BELL_R = 0.95, BELL_H = 0.75, BELL_X = 0.35, BELL_Y = 5.35
export const GUIDON_HX = 4.4
export const GUIDON_HZ = 1.2

function drawGuidon(q: MeshBuilder): void {
  const y = (v: number): number => G + v
  // white bar out of the lawn, bending over to the horizontal
  const bar: V3[] = []
  const pts: [number, number][] = [[2.0, -BURY], [1.9, 1.0], [1.7, 2.3], [1.35, 3.4], [0.85, 4.3], [0.2, 4.78], [-0.5, 4.9], [H_GRIP_X0 + 0.05, H_GRIP_Y]]
  for (const [x, yy] of pts) bar.push([x, y(yy), 0])
  sweptTube(q, bar, { r: H_TUBE, sides: 14, c: WHITE })
  // black grip with ribs and a rounded end
  sweptTube(q, [[H_GRIP_X0, y(H_GRIP_Y), 0], [H_GRIP_X1, y(H_GRIP_Y + 0.05), 0]], { r: H_GRIP_R, sides: 14, c: BLACK })
  for (let i = 1; i < 9; i++) {
    const x = H_GRIP_X0 + ((H_GRIP_X1 - H_GRIP_X0) * i) / 9
    hoop(q, [x, y(H_GRIP_Y + 0.05 * (i / 9)), 0], [1, 0, 0], H_GRIP_R + 0.02, 0.05, shade(BLACK, 1.3), 12)
  }
  // the bell: a blue dome on a short stalk over the bend, its thumb lever sticking out
  sweptTube(q, [[0.55, y(4.9), 0], [BELL_X, y(BELL_Y - 0.05), 0]], { r: 0.12, sides: 8, c: GREY })
  lathe(q, BELL_X, 0, [[BELL_R, y(BELL_Y)], [BELL_R * 0.98, y(BELL_Y + BELL_H * 0.35)], [BELL_R * 0.8, y(BELL_Y + BELL_H * 0.75)], [BELL_R * 0.4, y(BELL_Y + BELL_H)], [0, y(BELL_Y + BELL_H + 0.04)]], 18, BLUE, FIXED, { capBottom: true })
  lathe(q, BELL_X, 0, [[0.18, y(BELL_Y + BELL_H)], [0.14, y(BELL_Y + BELL_H + 0.18)], [0, y(BELL_Y + BELL_H + 0.22)]], 10, GREY)
  sweptTube(q, [[BELL_X - 0.3, y(BELL_Y + 0.25), 0.4], [BELL_X - 0.9, y(BELL_Y + 0.55), 0.9], [BELL_X - 1.25, y(BELL_Y + 0.85), 1.0]], { r: (t) => 0.1 + 0.12 * t, sides: 8, c: BLUE })
}

// ---------- the wheel (n2353476941) ----------
const W_CHORD = 14, W_RISE = 2.8          // the arc's length on the lawn and its height to the tyre's crown
const W_TYRE = 0.42, W_RIM = 0.3, W_SPOKES = 22, W_SPOKE_R = 0.055, W_HUB = 0.9
export const ROUE_HX = W_CHORD / 2 + 1
export const ROUE_HZ = 1.2

function drawRoue(q: MeshBuilder): void {
  const R = (W_CHORD * W_CHORD / 4 + W_RISE * W_RISE) / (2 * W_RISE)
  const cy = G + W_RISE - R // the hub, deep under the lawn
  const a0 = Math.asin((W_CHORD / 2 + 0.6) / R) // run each ring a little past the lawn line
  const ring = (r: number, z: number): V3[] => {
    const p: V3[] = []
    for (let i = 0; i <= 40; i++) {
      const a = -a0 + (2 * a0 * i) / 40
      p.push([r * Math.sin(a), cy + r * Math.cos(a), z])
    }
    return p
  }
  sweptTube(q, ring(R - W_TYRE, 0), { r: W_TYRE, sides: 14, c: TYRE })
  const rimC = R - 2 * W_TYRE - W_RIM * 0.6
  sweptTube(q, ring(rimC, 0), { r: W_RIM, sides: 10, c: WHITE })
  // tangent-laced spokes from the rim toward a hub flange, cut at the lawn
  const rr = rimC - W_RIM * 0.8
  for (let i = 0; i < W_SPOKES; i++) {
    const a = -a0 + (2 * a0 * (i + 0.5)) / W_SPOKES
    const p: V3 = [rr * Math.sin(a), cy + rr * Math.cos(a), i % 2 ? 0.12 : -0.12]
    const b = a + (i % 2 ? 1 : -1) * Math.PI / 2
    const h: V3 = [W_HUB * Math.sin(b), cy + W_HUB * Math.cos(b), i % 2 ? 0.35 : -0.35]
    const tCut = (p[1] - (G - BURY)) / (p[1] - h[1]) // where the spoke meets the buried line
    if (tCut <= 0) continue
    const e: V3 = [p[0] + (h[0] - p[0]) * tCut, G - BURY, p[2] + (h[2] - p[2]) * tCut]
    sweptTube(q, [p, e], { r: W_SPOKE_R, sides: 6, c: GREY })
  }
}

export function bicycletteSelle(out: MeshBuilder, fit: Fit): void { fitted(out, fit, SELLE_HX, SELLE_HZ, drawSelle) }
export function bicyclettePedale(out: MeshBuilder, fit: Fit): void { fitted(out, fit, PEDALE_HX, PEDALE_HZ, drawPedale) }
export function bicycletteGuidon(out: MeshBuilder, fit: Fit): void { fitted(out, fit, GUIDON_HX, GUIDON_HZ, drawGuidon) }
export function bicycletteRoue(out: MeshBuilder, fit: Fit): void { fitted(out, fit, ROUE_HX, ROUE_HZ, drawRoue) }
