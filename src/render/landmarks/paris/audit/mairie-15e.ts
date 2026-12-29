/**
 * LA MAIRIE DU 15e (31 rue Péclet; OSM way/14334969): Salleron's town hall of 1876 (Third Republic). A long cream-stone
 * front (63 m on the OSM outline): rusticated, arcaded ground storey, two storeys of tall windows, a cornice, and a
 * slate mansard with pedimented dormers; the central pavilion stands forward, with the entrance's three arches, a
 * balcony and tall first-floor windows, a pediment with the clock, and a steep slate pyramid roof carrying a small
 * lantern campanile. Sources: Commons photos (the Place Adolphe-Chérioux front; an old postcard); the OSM outline
 * (front = the long edge facing bearing 66, the model's local −z). Eaves ~16 m, pavilion top ~21 m, campanile ~37 m
 * (estimated from the photos; not measured). Wings behind are drawn plain on the OSM ring's remaining edges.
 *
 *   mairie15e   way/14334969
 */
import { MeshBuilder } from '../../../buildings.ts'
import { box, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { boxAlong, edgeAt } from '../../parts.ts'
import { band3, cap, inset, type P2 } from './evolution.ts'
import { buildRoof, buildRoofAroundCourts } from '../../../roofs.ts'

const T = {
  rust: 4.6, floor2: 5.0, eaves: 15.4,        // ground (arcaded), two floors at 5.0 each, cornice line
  mansardRise: 5.0, mansardInset: 4.2,          // slate mansard
  frontDepth: 14.5,                             // the front block's depth behind the facade
  bay: 3.7, winW: 1.3, winH: 2.7,
  pavW: 14.0, pavProj: 1.8, pavTop: 20.5, pedRise: 2.4,
  pyrRise: 8.5, pyrInset: 1.4, lanternH: 5.0, lanternR: 1.35, capH: 2.2,
  wingEaves: 15.4, wingRoofRise: 4.6, wingInset: 4.0,
}
const STONE: Rgb = [0.84, 0.79, 0.67], TRIM: Rgb = [0.88, 0.84, 0.74], SLATE: Rgb = [0.27, 0.3, 0.33]
const GLASS: Rgb = [0.17, 0.2, 0.24], DARKR: Rgb = [0.2, 0.22, 0.25], GOLD: Rgb = [0.72, 0.6, 0.25], CLOCK: Rgb = [0.93, 0.92, 0.85]
const GLASSY = surfaceTag('glass'), STUCCO = surfaceTag('stucco'), METAL = surfaceTag('metal')

function obox(out: MeshBuilder, cx: number, cy: number, cz: number, hx: number, hy: number, hz: number, t: P2, col: Rgb, tag = 0): void {
  boxAlong(out, cx, cy, cz, hx, hy, hz, Math.atan2(-t.z, t.x), col, tag)
}

export function mairie15e(out: MeshBuilder, fit: Fit): void {
  const ring: P2[] = fit.ring ?? [{ x: -fit.hx, z: -fit.hz }, { x: fit.hx, z: -fit.hz }, { x: fit.hx, z: fit.hz }, { x: -fit.hx, z: fit.hz }]
  // the front: points of the ring within a few metres of the front line (local z = min z); its run along x
  const zMin = Math.min(...ring.map((p) => p.z))
  const near = ring.filter((p) => p.z < zMin + 3.2)
  const xa = Math.min(...near.map((p) => p.x)), xb = Math.max(...near.map((p) => p.x))
  const zf = near.reduce((s, p) => s + p.z, 0) / near.length
  const t: P2 = { x: 1, z: 0 }
  const cx = (xa + xb) / 2, hxF = (xb - xa) / 2
  const D = Math.min(T.frontDepth, fit.hz * 2 - 2)

  // ---- the front block: ground storey, two floors, cornice, mansard
  const topY = T.rust + 2 * T.floor2
  obox(out, cx, T.rust / 2, zf + D / 2, hxF, T.rust / 2, D / 2, t, [0.8, 0.76, 0.66])
  obox(out, cx, T.rust + T.floor2, zf + D / 2, hxF, T.floor2, D / 2, t, STONE)
  obox(out, cx, topY + 0.35, zf + D / 2, hxF + 0.35, 0.35, D / 2 + 0.35, t, TRIM)

  // ---- bays: arched ground windows, tall windows on the two floors, dormers in the mansard
  const nb = Math.max(4, Math.round((hxF * 2 - 2) / T.bay))
  const step = (hxF * 2 - 2) / nb
  for (let i = 0; i < nb; i++) {
    const x = cx - hxF + 1 + step * (i + 0.5)
    if (Math.abs(x - cx) < T.pavW / 2) continue
    const zz = zf - 0.04
    // ground-storey arch (a dark opening with a pale surround)
    obox(out, x, 1.9, zz, 0.75, 1.9, 0.05, t, GLASS, GLASSY)
    prism(out, x, zz - 0.02, 3.8, 3.82, 0.75, 8, GLASS, 0, 0.75, false)
    for (let f = 0; f < 2; f++) {
      const y = T.rust + f * T.floor2 + 0.9 + T.winH / 2
      obox(out, x, y, zz - 0.02, T.winW / 2 + 0.2, T.winH / 2 + 0.2, 0.05, t, TRIM)
      obox(out, x, y, zz - 0.06, T.winW / 2, T.winH / 2, 0.05, t, GLASS, GLASSY)
    }
    // dormer
    const dy = topY + 0.7 + 1.3
    const dz = zf + T.mansardInset * 0.28
    obox(out, x, dy, dz, 0.75, 1.0, 0.7, t, TRIM)
    obox(out, x, dy + 1.05, dz, 0.9, 0.12, 0.85, t, SLATE, STUCCO)
    obox(out, x, dy, dz - 0.72, 0.5, 0.65, 0.04, t, GLASS, GLASSY)
  }
  // chimneys on the ridge line
  for (let i = 0; i < 8; i++) obox(out, cx - hxF + 6 + (hxF * 2 - 12) * (i / 7), topY + 0.7 + T.mansardRise + 0.9, zf + D / 2, 0.5, 1.3, 0.5, t, [0.55, 0.38, 0.32])

  // ---- the central pavilion: forward, taller, three arches, balcony, pediment with clock, pyramid, campanile
  const pw = T.pavW / 2
  obox(out, cx, T.rust / 2, zf + D / 2 - T.pavProj / 2, pw, T.rust / 2, D / 2 + T.pavProj / 2, t, [0.8, 0.76, 0.66])
  obox(out, cx, T.rust + T.floor2, zf + D / 2 - T.pavProj / 2, pw, T.floor2, D / 2 + T.pavProj / 2, t, STONE)
  const pTop = T.pavTop
  obox(out, cx, topY + (pTop - topY) / 2, zf + D / 2 - T.pavProj / 2, pw, (pTop - topY) / 2 + 0.01, D / 2 + T.pavProj / 2, t, STONE)
  const fz = zf - T.pavProj
  // entrance: three arches, a balcony band, three tall windows, a clock under the pediment
  for (const dx of [-3.8, 0, 3.8]) {
    obox(out, cx + dx, 2.4, fz - 0.03, dx === 0 ? 1.7 : 1.25, 2.4, 0.06, t, DARKR, GLASSY)
    obox(out, cx + dx, T.rust + 0.9 + 2.2, fz - 0.03, dx === 0 ? 1.45 : 1.0, 2.6, 0.06, t, GLASS, GLASSY)
  }
  obox(out, cx, T.rust + 0.5, fz - 0.4, pw + 0.3, 0.3, 0.45, t, TRIM)
  for (const dx of [-5.6, 5.6]) obox(out, cx + dx, T.rust + T.floor2 + 0.1, fz - 0.05, 0.55, 2.4, 0.5, t, TRIM)
  for (const dx of [-3.2, 3.2]) obox(out, cx + dx, topY - 1.9, fz - 0.03, 0.6, 1.4, 0.06, t, GLASS, GLASSY)
  prism(out, cx, fz - 0.1, topY - 1.9 - 0.9, topY - 1.9 + 0.9, 0.95, 12, CLOCK, METAL, 0.95, false)
  // pediment (a triangle of stone) over the pavilion front
  const py0 = pTop, hw = pw + 0.5
  out.quad([[cx - hw, py0, fz - 0.6], [cx + hw, py0, fz - 0.6], [cx + 0.0, py0 + T.pedRise, fz - 0.6], [cx - 0.0, py0 + T.pedRise, fz - 0.6]], [0, 0, -1], [[0, 0], [1, 0], [1, 1], [0, 1]], TRIM, 0)
  obox(out, cx, py0 + 0.25, fz - 0.3, hw, 0.25, 0.7, t, TRIM)
  // pyramid roof: two stages (steep, then a drum with lantern)
  const PR: P2[] = [{ x: cx - pw, z: zf - T.pavProj + 0.2 }, { x: cx + pw, z: zf - T.pavProj + 0.2 }, { x: cx + pw, z: zf + D }, { x: cx - pw, z: zf + D }]
  const PR2 = inset(PR, pw - 2.6)
  band3(out, PR, pTop + 0.4, PR2, pTop + 0.4 + T.pyrRise, SLATE, STUCCO)
  const ty = pTop + 0.4 + T.pyrRise
  cap(out, PR2, ty, SLATE, STUCCO)
  const lx = cx, lz = (PR2[0].z + PR2[2].z) / 2
  box(out, lx, ty + 0.4, lz, 2.7, 0.4, 2.7, TRIM)
  prism(out, lx, lz, ty + 0.8, ty + 0.8 + T.lanternH, T.lanternR, 8, TRIM, 0, T.lanternR, true, Math.PI / 8)
  for (let i = 0; i < 4; i++) {
    const a = (i * Math.PI) / 2
    obox(out, lx + Math.sin(a) * (T.lanternR + 0.02), ty + 0.8 + T.lanternH * 0.55, lz + Math.cos(a) * (T.lanternR + 0.02), 0.45, 1.0, 0.05, { x: Math.cos(a), z: -Math.sin(a) }, GLASS, GLASSY)
  }
  prism(out, lx, lz, ty + 0.8 + T.lanternH, ty + 0.8 + T.lanternH + T.capH, T.lanternR + 0.25, 8, SLATE, 0, 0.05, true, Math.PI / 8)
  box(out, lx, ty + 0.8 + T.lanternH + T.capH + 1.0, lz, 0.05, 1.0, 0.05, GOLD)

  // ---- the whole outline: stone walls to the eaves (the front's detail stands proud of them) and a hipped slate roof
  const n = ring.length
  let area = 0
  for (let i = 0; i < n; i++) { const j = (i + 1) % n; area += ring[i].x * ring[j].z - ring[j].x * ring[i].z }
  const s = area > 0 ? 1 : -1
  for (let i = 0; i < n; i++) {
    const e = edgeAt(ring, i)
    if (e.L < 0.5) continue
    const nx = e.nx * s, nz = e.nz * s
    out.quad([[e.a.x, 0, e.a.z], [e.b.x, 0, e.b.z], [e.b.x, T.wingEaves, e.b.z], [e.a.x, T.wingEaves, e.a.z]], [nx, 0, nz], [[0, 0], [e.L / 3, 0], [e.L / 3, 1], [0, 1]], STONE, 0)
  }
  const holes = (fit.holes ?? []).map((h) => [...h].reverse())
  if (holes.length) buildRoofAroundCourts(out, ring, holes, { shape: 'hipped', y: T.wingEaves, height: T.wingRoofRise, colour: SLATE })
  else buildRoof(out, ring, { shape: 'hipped', y: T.wingEaves, height: T.wingRoofRise, colour: SLATE })
}
