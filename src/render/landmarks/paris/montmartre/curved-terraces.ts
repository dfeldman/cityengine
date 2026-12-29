/**
 * Curved terrace block, Montmartre, Paris 18e (OSM way 77807494, apartments, 8 levels, ~3400 m2): a long arc-plan slab in
 * cream render. Every upper floor of the curved front carries a continuous balcony with a black railing, and the top
 * floors step back a little at a time so the balconies cascade as terraces. The ground floor is an arcade of piers over
 * dark shopfronts. Walls follow `fit.ring`, so the curve comes from the data; faces turned away from the front (local
 * -z) are plain punched-window walls. Flat roof with a parapet. Every number below is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { capPolygon } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { simplifyRing } from '../../tower.ts'

const FLOORS = 8              // storeys including the ground floor
const GROUND_H = 4.2          // arcade / shopfront storey
const FLOOR_H = 3.0           // each upper storey
const HEIGHT_TOL = 0.25       // fit.height is used when within this fraction of the nominal height

const MIN_EDGE = 3.0          // ring simplification: shortest wall run
const BEND = 0.02
/** a wall run at least this long carries the balconies and setbacks: the frame's -z was not the street side, so none had them */
const FRONT_MIN_LEN = 8
/** cream render, tagged so it is not laid in ashlar courses (untagged pale faces go stone) */
const STUCCO = surfaceTag('stucco')

const SETBACK_FLOORS = 3      // top storeys that step back
const SETBACK_STEP = 1.1      // each of them goes this much further in
const BALC_DEPTH = 1.5        // balcony slabs project this far from the lowest wall plane
const SLAB_T = 0.22
const SLAB_LIP = 0.05         // slab lip past the railing line
const RAIL_H = 1.05
const RAIL_POST = 0.05
const RAIL_PITCH = 1.0
const RAIL_BAR = 0.04
const RAIL_BARS = 3           // horizontal bars below the top rail

const ARCADE_DEPTH = 2.2      // shopfront set back behind the piers
const PIER_W = 0.7
const PIER_PITCH = 4.4
const SHOP_BAND = 0.35        // plinth under the shopfront glass
const SHOP_HEAD = 0.5         // dark head above the shopfront glass
const LINTEL_H = 0.35

const WIN_PITCH = 3.3
const WIN_W = 1.15
const WIN_H = 1.45
const WIN_SILL = 0.95
const DOOR_W = 1.35
const DOOR_H = 2.15
const GLASS_PROUD = 0.04
const FRAME = 0.07
const FRAME_PROUD = 0.07
const SILL_PROUD = 0.14
const SILL_H = 0.07
const MIN_BAY = 2.2           // no windows where a wall run is shorter

const PARAPET_H = 0.9
const PARAPET_T = 0.3
const CORNICE_H = 0.25
const CORNICE_PROUD = 0.2
const STRING_H = 0.18         // slim string course at each floor on the plain walls
const STRING_PROUD = 0.06

const CREAM = '#e0cfa4'
const CREAM_DARK = '#c9b78a'
const SLAB = '#d9ceb4'
const PIER = '#d6c7a0'
const RAILING = '#1f2124'
const GLASS = '#4a5864'
const SHOP_GLASS = '#2e3a44'
const SHOP_FRAME = '#26282b'
const FRAME_COL = '#efe8d8'
const ROOF = '#7a7a76'
const PARAPET = '#d8c9a0'

type P2 = { x: number; z: number }
type V3 = [number, number, number]
type Rgb = [number, number, number]
interface Edge { sx: number; sz: number; ux: number; uz: number; nx: number; nz: number; len: number; front: boolean }

const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

export function curvedTerraces(out: MeshBuilder, fit: Fit): void {
  const cream = hex(CREAM), creamDark = hex(CREAM_DARK), slabCol = hex(SLAB), pierCol = hex(PIER)
  const rail = hex(RAILING), glass = hex(GLASS), shop = hex(SHOP_GLASS), shopFrame = hex(SHOP_FRAME)
  const frameCol = hex(FRAME_COL), roofCol = hex(ROOF), parCol = hex(PARAPET)

  let ring: P2[] = fit.ring && fit.ring.length >= 3
    ? simplifyRing(fit.ring, MIN_EDGE, BEND)
    : [{ x: -fit.hx, z: -fit.hz }, { x: fit.hx, z: -fit.hz }, { x: fit.hx, z: fit.hz }, { x: -fit.hx, z: fit.hz }]
  let area = 0
  for (let i = 0; i < ring.length; i++) { const a = ring[i], b = ring[(i + 1) % ring.length]; area += a.x * b.z - b.x * a.z }
  if (area < 0) ring = [...ring].reverse()      // anticlockwise: an edge's (dz, -dx) is outward
  const n = ring.length

  const nominal = GROUND_H + (FLOORS - 1) * FLOOR_H
  const H = fit.height > nominal * (1 - HEIGHT_TOL) && fit.height < nominal * (1 + HEIGHT_TOL) ? fit.height : nominal
  const upperH = (H - GROUND_H) / (FLOORS - 1)
  const floorY = (k: number): number => (k === 0 ? 0 : GROUND_H + (k - 1) * upperH)   // base of storey k
  /** How far storey k's wall steps back on the terraced front. */
  const setback = (k: number): number => Math.max(0, k - (FLOORS - SETBACK_FLOORS)) * SETBACK_STEP

  // edges: u x up = outward normal, so quads wind outward
  const edges: Edge[] = ring.map((a, i) => {
    const b = ring[(i + 1) % n]
    const dx = b.x - a.x, dz = b.z - a.z
    const len = Math.hypot(dx, dz) || 1
    const ux = dx / len, uz = dz / len
    const nx = uz, nz = -ux
    return { sx: a.x, sz: a.z, ux, uz, nx, nz, len, front: len >= FRONT_MIN_LEN }
  })

  const P = (e: Edge, t: number, y: number, o: number): V3 => [e.sx + e.ux * t + e.nx * o, y, e.sz + e.uz * t + e.nz * o]
  /** a flat rectangle on an edge at offset o, facing out */
  const rect = (e: Edge, t0: number, t1: number, y0: number, y1: number, o: number, col: Rgb): void => {
    if (t1 - t0 < 1e-3 || y1 - y0 < 1e-3) return
    out.quad([P(e, t0, y0, o), P(e, t1, y0, o), P(e, t1, y1, o), P(e, t0, y1, o)], [e.nx, 0, e.nz], UV, col, STUCCO)
  }
  /** a box between offsets o0 < o1: front, top, underside and both ends (the back is never seen) */
  const ebox = (e: Edge, t0: number, t1: number, y0: number, y1: number, o0: number, o1: number, col: Rgb): void => {
    if (t1 - t0 < 1e-3 || y1 - y0 < 1e-3) return
    rect(e, t0, t1, y0, y1, o1, col)
    out.quad([P(e, t0, y1, o0), P(e, t0, y1, o1), P(e, t1, y1, o1), P(e, t1, y1, o0)], [0, 1, 0], UV, shade(col, 1.08), STUCCO)
    out.quad([P(e, t0, y0, o0), P(e, t1, y0, o0), P(e, t1, y0, o1), P(e, t0, y0, o1)], [0, -1, 0], UV, shade(col, 0.7), STUCCO)
    out.quad([P(e, t1, y0, o1), P(e, t1, y0, o0), P(e, t1, y1, o0), P(e, t1, y1, o1)], [e.ux, 0, e.uz], UV, shade(col, 0.88), STUCCO)
    out.quad([P(e, t0, y0, o0), P(e, t0, y0, o1), P(e, t0, y1, o1), P(e, t0, y1, o0)], [-e.ux, 0, -e.uz], UV, shade(col, 0.88), STUCCO)
  }
  /** a framed window or door: frame, dark glass, sill */
  const opening = (e: Edge, tc: number, w: number, y0: number, h: number, o: number, sill: boolean): void => {
    const t0 = tc - w / 2, t1 = tc + w / 2
    rect(e, t0 - FRAME, t1 + FRAME, y0 - FRAME, y0 + h + FRAME, o + FRAME_PROUD, frameCol)
    rect(e, t0, t1, y0, y0 + h, o + FRAME_PROUD + GLASS_PROUD, glass)
    rect(e, tc - FRAME / 2, tc + FRAME / 2, y0, y0 + h, o + FRAME_PROUD + GLASS_PROUD * 1.5, frameCol)
    if (sill) ebox(e, t0 - 0.12, t1 + 0.12, y0 - FRAME - SILL_H, y0 - FRAME, o, o + SILL_PROUD, frameCol)
  }

  // ---- walls, storey by storey
  const topInset: number[] = edges.map(e => (e.front ? setback(FLOORS - 1) : 0))
  edges.forEach((e, i) => {
    const prev = edges[(i - 1 + n) % n], next = edges[(i + 1) % n]
    const bays = Math.max(1, Math.round(e.len / WIN_PITCH))
    const pitch = e.len / bays
    for (let k = 0; k < FLOORS; k++) {
      const y0 = floorY(k), y1 = k === FLOORS - 1 ? H : floorY(k + 1)
      if (k === 0) {
        if (e.front) {
          // arcade: shopfront behind piers, a dark head, a soffit above
          const o = -ARCADE_DEPTH
          rect(e, 0, e.len, y0, y0 + SHOP_BAND, o, creamDark)
          rect(e, 0, e.len, y0 + SHOP_BAND, y1 - SHOP_HEAD, o + 0.03, shop)
          rect(e, 0, e.len, y1 - SHOP_HEAD, y1, o, shopFrame)
          const nb = Math.max(1, Math.round(e.len / PIER_PITCH))
          const sp = e.len / nb
          for (let j = 0; j <= nb; j++) {
            const t = j * sp
            ebox(e, Math.max(0, t - PIER_W / 2), Math.min(e.len, t + PIER_W / 2), y0, y1 - LINTEL_H, o, 0, pierCol)
            if (j < nb) rect(e, t + PIER_W / 2, t + sp - PIER_W / 2, y0 + SHOP_BAND, y1 - SHOP_HEAD, o + 0.1, shopFrame)   // mullion line
          }
          ebox(e, 0, e.len, y1 - LINTEL_H, y1, o, 0, creamDark)
        } else {
          rect(e, 0, e.len, y0, y1, 0, cream)
          rect(e, 0, e.len, y0 + SHOP_BAND, y1 - SHOP_HEAD, GLASS_PROUD, shop)
          rect(e, 0, e.len, y1 - SHOP_HEAD, y1, 0.02, shopFrame)
        }
        continue
      }
      const d = e.front ? setback(k) : 0
      rect(e, 0, e.len, y0, y1, -d, cream)
      // close the cut where a stepped-back run meets a plain wall
      if (d > 0) {
        if (!prev.front) out.quad([P(e, 0, y0, 0), P(e, 0, y0, -d), P(e, 0, y1, -d), P(e, 0, y1, 0)], [-e.ux, 0, -e.uz], UV, shade(cream, 0.88), STUCCO)
        if (!next.front) out.quad([P(e, e.len, y0, -d), P(e, e.len, y0, 0), P(e, e.len, y1, 0), P(e, e.len, y1, -d)], [e.ux, 0, e.uz], UV, shade(cream, 0.88), STUCCO)
      }
      if (!e.front && k > 1) ebox(e, 0, e.len, y0 - STRING_H / 2, y0 + STRING_H / 2, 0, STRING_PROUD, creamDark)
      if (e.len < MIN_BAY) continue
      for (let j = 0; j < bays; j++) {
        const tc = (j + 0.5) * pitch
        if (e.front && (j % 2 === 0)) opening(e, tc, DOOR_W, y0 + 0.05, DOOR_H, -d, false)    // balcony door
        else opening(e, tc, WIN_W, y0 + WIN_SILL, WIN_H, -d, true)
      }
    }
    // ---- balconies: a continuous slab and railing at every upper floor of the front
    if (e.front) {
      for (let k = 1; k < FLOORS; k++) {
        const y0 = floorY(k)
        const d = setback(k)
        const outer = BALC_DEPTH
        ebox(e, 0, e.len, y0 - SLAB_T, y0, -d, outer + SLAB_LIP, slabCol)
        const ry = y0
        const o = outer
        ebox(e, 0, e.len, ry + RAIL_H - RAIL_POST, ry + RAIL_H, o - RAIL_POST, o, rail)             // top rail
        for (let b = 0; b < RAIL_BARS; b++) {
          const y = ry + 0.12 + (b * (RAIL_H - 0.3)) / Math.max(1, RAIL_BARS)
          ebox(e, 0, e.len, y, y + RAIL_BAR, o - RAIL_BAR, o, rail)
        }
        const np = Math.max(1, Math.round(e.len / RAIL_PITCH))
        for (let j = 0; j <= np; j++) {
          const t = (j * e.len) / np
          ebox(e, Math.max(0, t - RAIL_POST / 2), Math.min(e.len, t + RAIL_POST / 2), ry, ry + RAIL_H, o - RAIL_POST, o, rail)
        }
        // side screens where the balcony meets a plain wall
        if (!prev.front) ebox(e, 0, RAIL_POST, ry, ry + RAIL_H, -d, o, rail)
        if (!next.front) ebox(e, e.len - RAIL_POST, e.len, ry, ry + RAIL_H, -d, o, rail)
      }
    }
    // ---- cornice and parapet on the roof line (the parapet follows the stepped-back top wall)
    const top = topInset[i]
    ebox(e, 0, e.len, H - CORNICE_H, H, -top, -top + CORNICE_PROUD, creamDark)
    ebox(e, 0, e.len, H, H + PARAPET_H, -top - PARAPET_T, -top, parCol)
  })

  // ---- flat roof: the ring with its front pulled in by the top setback
  const roofRing: P2[] = ring.map((p, i) => {
    const a = edges[(i - 1 + n) % n], b = edges[i]
    const da = topInset[(i - 1 + n) % n], db = topInset[i]
    const mx = a.nx + b.nx, mz = a.nz + b.nz
    const k = 1 + a.nx * b.nx + a.nz * b.nz
    const f = (da + db) / 2 / (k || 1)
    return { x: p.x - mx * f, z: p.z - mz * f }
  })
  capPolygon(out, roofRing, H + 0.02, roofCol, 0)
}
