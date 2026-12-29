/**
 * GUIMARD'S ÉDICULE AT PORTE DAUPHINE (1900; MH), the one glass-roofed 'type B' entrance left where it was built: an iron
 * frame on a stone kerb, enamelled lava panels low round the sides and the rounded back, a glazed frieze over them, a glass
 * roof, and at the open front the projecting fan-shaped awning ('libellule', the dragonfly) with Guimard's stems and lamps.
 *
 * Placed on OSM way 999482346 (building=roof, its outline: 10.4 × 5.6 m with rounded ends, the long axis at 98°/278°); the
 * stair (way 999482347) climbs to the west end, so that is the open front (bearing 278). Heights are estimates from the
 * Commons photographs (EdiculePorteDauphine.jpg) and the IGN lidar MNS (a ~3 m return over the glass): not surveyed.
 * Frame: −z the front, x across. The street furniture's open Guimard railing is not drawn here (guimard-sites.ts).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, prism, strut, EMIT, FIXED, type Rgb } from '../../../models.ts'
import { hex } from '../../kit.ts'
import { GLASS, IRON, STONE, sheet, type V3 } from './common.ts'

const K = {
  halfW: 2.8,          // half the width (m)
  halfL: 5.2,          // half the length, front to the back of the apse (m)
  kerb: 0.3,           // the stone kerb's height over the ground
  panel: 1.45,         // top of the lava panels
  frieze: 2.55,        // top of the glazed frieze (the eaves)
  ridge: 3.25,         // the roof's ridge
  awning: 1.7,         // how far the awning projects past the front (m)
  wing: 4.0,           // the awning's raised outer tips
  flare: 0.4,          // how far the tips reach past the sides (m)
  postGap: 1.3,        // iron posts along the sides (m)
}
const LAVA: Rgb = hex('#c98a3e')         // enamelled lava, ochre
const LAVA_DARK: Rgb = hex('#8e5a2a')
const PANE: Rgb = [0.55, 0.68, 0.66]
const DARK: Rgb = [0.05, 0.05, 0.06]

export function ediculeDauphine(out: MeshBuilder, _fit: Fit): void {
  const W = K.halfW, L = K.halfL, R = W, zApse = L - R
  // the outline from the front left, down the left side, round the apse, back up the right side
  const ring: [number, number][] = [[-W, -L]]
  for (let z = -L + K.postGap; z < zApse - 0.2; z += K.postGap) ring.push([-W, z])
  const nA = 8
  for (let i = 0; i <= nA; i++) { const a = Math.PI + (i / nA) * Math.PI; ring.push([Math.cos(a) * R, zApse - Math.sin(a) * R]) }
  for (let z = zApse - K.postGap; z > -L + 0.2; z -= K.postGap) ring.push([W, z])
  ring.push([W, -L])
  // the stairwell under it and the kerb round it
  box(out, 0, 0.06, 0, W - 0.25, 0.01, L - 0.3, DARK, FIXED)
  for (let i = 1; i < ring.length; i++) {
    const [ax, az] = ring[i - 1], [bx, bz] = ring[i]
    const a: V3 = [ax, 0, az], b: V3 = [bx, 0, bz]
    strut(out, [ax, -0.15, az], [bx, -0.15, bz], 0.18, 0.3 + 0.15, STONE)
    // the lava panel and its dark frame band
    sheet(out, [[a[0], K.kerb, a[2]], [b[0], K.kerb, b[2]], [b[0], K.panel, b[2]], [a[0], K.panel, a[2]]], LAVA)
    strut(out, [ax, K.panel, az], [bx, K.panel, bz], 0.06, 0.08, LAVA_DARK)
    strut(out, [ax, K.kerb + 0.35, az], [bx, K.kerb + 0.35, bz], 0.03, 0.03, LAVA_DARK)
    // the glazed frieze
    sheet(out, [[a[0], K.panel, a[2]], [b[0], K.panel, b[2]], [b[0], K.frieze, b[2]], [a[0], K.frieze, a[2]]], PANE, GLASS)
    strut(out, [ax, K.frieze, az], [bx, K.frieze, bz], 0.1, 0.14, IRON)                    // the eaves beam
    prism(out, ax, az, 0, K.frieze + 0.1, 0.06, 6, IRON, FIXED)                           // a post
  }
  prism(out, W, -L, 0, K.frieze + 0.1, 0.06, 6, IRON, FIXED)
  // the roof: two glass slopes to the ridge on x = 0, ribbed, and a half cone over the apse
  const ribs = Math.round((zApse + L) / K.postGap)
  for (let i = 0; i < ribs; i++) {
    const z0 = -L + (i / ribs) * (zApse + L), z1 = -L + ((i + 1) / ribs) * (zApse + L)
    for (const s of [-1, 1]) sheet(out, [[s * W, K.frieze, z0], [0, K.ridge, z0], [0, K.ridge, z1], [s * W, K.frieze, z1]], PANE, GLASS)
    for (const s of [-1, 1]) strut(out, [s * W, K.frieze, z0], [0, K.ridge, z0], 0.05, 0.05, IRON)
  }
  strut(out, [0, K.ridge, -L], [0, K.ridge, zApse], 0.07, 0.07, IRON)
  for (let i = 0; i < nA; i++) {
    const a0 = Math.PI + (i / nA) * Math.PI, a1 = Math.PI + ((i + 1) / nA) * Math.PI
    const p0: V3 = [Math.cos(a0) * R, K.frieze, zApse - Math.sin(a0) * R], p1: V3 = [Math.cos(a1) * R, K.frieze, zApse - Math.sin(a1) * R]
    const top: V3 = [0, K.ridge, zApse]
    sheet(out, [p0, p1, top, top], PANE, GLASS)
    strut(out, p0, top, 0.04, 0.04, IRON)
  }
  // THE AWNING: from the front eaves, two glass wings fanning forward and up to the raised tips, ribs radiating from the middle
  const F = -L - K.awning, nF = 5
  const edge = (t: number): V3 => {                       // the awning's outer edge, t from −1 (left tip) to 1 (right tip)
    const u = Math.abs(t)
    return [t * (W + K.flare), K.ridge + 0.1 + (K.wing - K.ridge - 0.1) * u ** 1.5, F + 0.4 * u * u]
  }
  const root: V3 = [0, K.frieze + 0.2, -L]
  for (let i = -nF; i < nF; i++) {
    const a = edge(i / nF), b = edge((i + 1) / nF)
    sheet(out, [root, a, b, root], PANE, GLASS)
    strut(out, root, a, 0.045, 0.045, IRON)
    strut(out, a, b, 0.06, 0.06, IRON)
  }
  strut(out, root, edge(1), 0.045, 0.045, IRON)
  for (const s of [-1, 1]) strut(out, [s * W, K.frieze, -L], edge(s), 0.07, 0.07, IRON)   // the wing's struts off the corner posts
  // the front: Guimard's two stems rising from the kerb ends, curving in to hold the red lamps, the amber board between them
  for (const s of [-1, 1]) {
    const path: [number, number][] = [[W - 0.2, 0], [W - 0.2, 1.4], [W - 0.25, 2.2], [W - 0.4, 2.75], [W - 0.62, 3.0], [W - 0.85, 2.95]]
    for (let i = 0; i + 1 < path.length; i++) {
      const w = 0.08 - i * 0.008
      strut(out, [s * path[i][0], path[i][1], -L - 0.1], [s * path[i + 1][0], path[i + 1][1], -L - 0.1], w, w, IRON)
    }
    prism(out, s * (W - 0.85), -L - 0.1, 2.6, 2.88, 0.07, 6, IRON, FIXED, 0.11)
    prism(out, s * (W - 0.85), -L - 0.1, 2.5, 2.78, 0.06, 8, [0.95, 0.12, 0.08], EMIT, 0.1)
  }
  box(out, 0, 2.3, -L - 0.12, 1.32, 0.16, 0.015, [0.86, 0.79, 0.5], FIXED)                 // METROPOLITAIN, on its iron frame
  box(out, 0, 2.3, -L - 0.06, 1.42, 0.22, 0.03, IRON, FIXED)
}
