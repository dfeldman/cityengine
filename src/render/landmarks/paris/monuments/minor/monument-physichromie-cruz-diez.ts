import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { hex, shade } from '../../../kit.ts'
import { FIXED, UV } from '../common.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { G } from '../plaza-common.ts'

/*
 * PHYSICHROMIE DOUBLE FACE (Carlos Cruz-Diez, place du Venezuela, Paris 16e; Wikidata Q23593649): a long curved screen of
 * close vertical colour fins standing on the north rim of the round place, its colour shifting from rust-orange through
 * red and pink to grey-blue as one rides past; both faces are worked. Plan from OSM's barrier=wall way on the rim (an arc
 * of ~7.9 m radius about the place's centre, ~17 m long). Height ~2.6 m and the colour sequence are by eye off Commons
 * "Place Vénézuela - Paris XVI - 2021-08-17 - 1/2" and "Place du Venezuela Paris". Procedural only (thin plates: a
 * builder, never Modly). Frame: origin at the round place's centre, x east, z north (rotateDeg 0), the screen's concave
 * face toward −z (south).
 */
export const HX = 8.6
export const HZ = 8.6

const ARC_R = 7.9, ARC_A0 = 27, ARC_A1 = 154      // radius and the arc's ends, degrees from +x toward +z
const H = 2.6, CORE_T = 0.08, FOOT_H = 0.18       // fin height, the core plate's thickness, a dark steel foot rail
const FIN_PITCH = 0.11, FIN_DEPTH = 0.12, FIN_T = 0.02
const FRAME: Rgb = hex('#3c3d40')
// colour runs along the screen, from its west end to its east end, per face (south face, north face)
const SOUTH: Rgb[] = ['#b8583a', '#c86a46', '#d0705c', '#c9867f', '#b79ea4', '#94a0b4', '#8895a8'].map(hex)
const NORTH: Rgb[] = ['#5f7fa6', '#6e98b0', '#8fb4a8', '#c8b25c', '#d58c42', '#c75b3a', '#a6443a'].map(hex)
const ACCENT: Rgb[] = ['#f2efe6', '#1f2a44', '#e2c33c'].map(hex)   // thin plain fins every few, as the work's inserted strips

function along(list: Rgb[], t: number): Rgb {
  const f = t * (list.length - 1), i = Math.min(list.length - 2, Math.floor(f)), u = f - i
  const a = list[i], b = list[i + 1]
  return [a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, a[2] + (b[2] - a[2]) * u]
}

/** A thin upright box centred at (cx, cz), its local x along the direction `a` (radians from +x toward +z): four sides and a top. */
function finBox(q: MeshBuilder, cx: number, cz: number, a: number, hw: number, hd: number, y0: number, y1: number, c: Rgb): void {
  const t = [Math.cos(a), Math.sin(a)], n = [-Math.sin(a), Math.cos(a)]
  const P = ([u, v]: number[], y: number): [number, number, number] => [cx + t[0] * u + n[0] * v, y, cz + t[1] * u + n[1] * v]
  const ring = [[-hw, -hd], [hw, -hd], [hw, hd], [-hw, hd]]
  const norms: [number, number, number][] = [[-n[0], 0, -n[1]], [t[0], 0, t[1]], [n[0], 0, n[1]], [-t[0], 0, -t[1]]]
  for (let i = 0; i < 4; i++) {
    const p = ring[i], r = ring[(i + 1) % 4]
    q.quad([P(p, y0), P(r, y0), P(r, y1), P(p, y1)], norms[i], UV, c, FIXED)
  }
  q.quad(ring.map((p) => P(p, y1)), [0, 1, 0], UV, c, FIXED)
}

function draw(q: MeshBuilder): void {
  const a0 = (ARC_A0 * Math.PI) / 180, a1 = (ARC_A1 * Math.PI) / 180
  const len = ARC_R * (a1 - a0), n = Math.round(len / FIN_PITCH)
  for (let i = 0; i <= n; i++) {
    const s = i / n, a = a1 - s * (a1 - a0)                // s = 0 at the west end
    const x = ARC_R * Math.cos(a), z = ARC_R * Math.sin(a)
    const tang = a - Math.PI / 2
    const acc = i % 9 === 4 ? ACCENT[(i / 9 | 0) % ACCENT.length] : null
    // the core plate segment, then a fin each side (radially in toward the place = south face, out = north face)
    finBox(q, x, z, tang, FIN_PITCH / 2 + 0.004, CORE_T / 2, G + FOOT_H, G + H, shade(FRAME, 1.3))
    const off = CORE_T / 2 + FIN_DEPTH / 2
    finBox(q, x - Math.cos(a) * off, z - Math.sin(a) * off, a, FIN_DEPTH / 2, FIN_T / 2, G + FOOT_H, G + H, acc ?? along(SOUTH, s))
    finBox(q, x + Math.cos(a) * off, z + Math.sin(a) * off, a, FIN_DEPTH / 2, FIN_T / 2, G + FOOT_H, G + H, acc ?? along(NORTH, s))
    // foot rail and top cap
    if (i % 2 === 0) {
      finBox(q, x, z, tang, FIN_PITCH + 0.01, CORE_T / 2 + FIN_DEPTH + 0.02, G, G + FOOT_H, FRAME)
      finBox(q, x, z, tang, FIN_PITCH + 0.01, CORE_T / 2 + FIN_DEPTH + 0.01, G + H, G + H + 0.05, FRAME)
    }
  }
}

export function monumentPhysichromieCruzDiez(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
