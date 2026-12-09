/**
 * Art-deco apartments (OSM way 78006277, building:levels=11, Paris 18e).
 * Panoramax: a rounded corner block, white-rendered curved base with ribbon windows, red-brick upper
 * floors with white rounded balcony slabs and plain punched windows. Every number is a knob.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { simplifyRing, tower } from '../../tower.ts'

const STOREYS = 11
const BASE_H = 4.4           // shop + mezzanine, white render
const FLOOR_H = 3.0
const TOP_INSET = 1.6
const WHITE = '#cfcabd'
const BRICK = '#8c4a34'
const GLASS = '#4a5560'
const ROOF = '#7a7874'

const MAIN_H = BASE_H + (STOREYS - 2) * FLOOR_H
const HEIGHT = MAIN_H + FLOOR_H

const ROUND_R = 4.5          // fillet radius of the street corner, m
const ARC_STEP = 1.7         // arc point spacing (tower() drops ring points closer than 1.5 m)
const SLAB_T = 0.2           // balcony slab thickness
const SLAB_OUT = 0.9         // how far the slabs project
const SLAB_RUN = 5.0         // how far the slabs run along the two faces beside the curve
const STRIP_W = 16           // width of the tall building along the footprint's west edge (Rue des Poissonniers), m
const GARDEN_PODIUM_H = 3.5  // the rest of the footprint: a low garden podium
const GARDEN_GREEN = '#5e7a45'
const GARDEN_WALL = '#a8a294'
const SLAB_COLOUR = hex('#e4e0d4')

type P2 = { x: number, z: number }

/** The sharpest convex corner of an anticlockwise ring, filleted; returns the new ring and the arc (null if none). */
function fillet(ring: P2[], score?: (p: P2) => number): { ring: P2[], arc: P2[], iA: number } | null {
  const n = ring.length
  let best = -1
  let bestAng = Math.PI
  let bestScore = -Infinity
  for (let i = 0; i < n; i++) {
    const a = ring[(i + n - 1) % n], b = ring[i], c = ring[(i + 1) % n]
    const ux = a.x - b.x, uz = a.z - b.z, vx = c.x - b.x, vz = c.z - b.z
    const lu = Math.hypot(ux, uz), lv = Math.hypot(vx, vz)
    if (Math.min(lu, lv) < 2 * ROUND_R * 0.5) continue
    if (ux * vz - uz * vx > 0) continue   // reflex or straight in an anticlockwise ring
    const ang = Math.acos((ux * vx + uz * vz) / (lu * lv))
    if (ang <= 0.5 || ang >= 2.6) continue
    if (score) { const sc = score(b); if (sc > bestScore) { bestScore = sc; bestAng = ang; best = i } }
    else if (ang < bestAng) { bestAng = ang; best = i }
  }
  if (best < 0) return null
  const a = ring[(best + n - 1) % n], b = ring[best], c = ring[(best + 1) % n]
  const lu = Math.hypot(a.x - b.x, a.z - b.z), lv = Math.hypot(c.x - b.x, c.z - b.z)
  const ux = (a.x - b.x) / lu, uz = (a.z - b.z) / lu, vx = (c.x - b.x) / lv, vz = (c.z - b.z) / lv
  const t0 = ROUND_R / Math.tan(bestAng / 2)
  const t = Math.min(t0, 0.45 * Math.min(lu, lv))
  const r = t * Math.tan(bestAng / 2)
  const bx = ux + vx, bz = uz + vz, bl = Math.hypot(bx, bz)
  const h = r / Math.sin(bestAng / 2)
  const cx = b.x + bx / bl * h, cz = b.z + bz / bl * h
  const s = Math.atan2(b.z + uz * t - cz, b.x + ux * t - cx)
  let e = Math.atan2(b.z + vz * t - cz, b.x + vx * t - cx)
  let d = e - s
  while (d > Math.PI) d -= 2 * Math.PI
  while (d < -Math.PI) d += 2 * Math.PI
  const segs = Math.max(3, Math.round(Math.abs(d) * r / ARC_STEP))
  const arc: P2[] = []
  for (let k = 0; k <= segs; k++) { const an = s + d * k / segs; arc.push({ x: cx + Math.cos(an) * r, z: cz + Math.sin(an) * r }) }
  const out = [...ring.slice(0, best), ...arc, ...ring.slice(best + 1)]
  return { ring: out, arc, iA: best }
}

/** White balcony slabs every floor along the curve and SLAB_RUN of the faces either side. */
function slabs(out: MeshBuilder, ring: P2[], arc: P2[], iA: number): void {
  const n = ring.length
  const k = arc.length
  const prev = ring[(iA + n - 1) % n], next = ring[(iA + k) % n]
  const walk = (from: P2, to: P2, dist: number): P2 => {
    const l = Math.hypot(to.x - from.x, to.z - from.z)
    const f = Math.min(1, dist / l)
    return { x: from.x + (to.x - from.x) * f, z: from.z + (to.z - from.z) * f }
  }
  const pts = [walk(arc[0], prev, SLAB_RUN), ...arc, walk(arc[k - 1], next, SLAB_RUN)]
  const m = pts.length
  const outer = pts.map((p, i) => {
    const a = pts[Math.max(0, i - 1)], b = pts[Math.min(m - 1, i + 1)]
    const dx = b.x - a.x, dz = b.z - a.z, l = Math.hypot(dx, dz)
    return { x: p.x + dz / l * SLAB_OUT, z: p.z - dx / l * SLAB_OUT }
  })
  for (let f = 0; f < STOREYS - 1; f++) {
    const y1 = BASE_H + f * FLOOR_H + 0.15, y0 = y1 - SLAB_T
    for (let i = 0; i < m - 1; i++) {
      const a = pts[i], b = pts[i + 1], A = outer[i], B = outer[i + 1]
      out.quad([[a.x, y1, a.z], [b.x, y1, b.z], [B.x, y1, B.z], [A.x, y1, A.z]], [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], SLAB_COLOUR, 0)
      out.quad([[A.x, y0, A.z], [B.x, y0, B.z], [b.x, y0, b.z], [a.x, y0, a.z]], [0, -1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], SLAB_COLOUR, 0)
      const dx = B.x - A.x, dz = B.z - A.z, l = Math.hypot(dx, dz)
      out.quad([[A.x, y0, A.z], [B.x, y0, B.z], [B.x, y1, B.z], [A.x, y1, A.z]], [dz / l, 0, -dx / l], [[0, 0], [1, 0], [1, 1], [0, 1]], SLAB_COLOUR, 0)
    }
    // the slab's two ends, closed
    for (const [q, Q, sgn] of [[pts[0], outer[0], -1], [pts[m - 1], outer[m - 1], 1]] as [P2, P2, number][]) {
      const a = sgn < 0 ? pts[1] : pts[m - 2]
      const dx = q.x - a.x, dz = q.z - a.z, l = Math.hypot(dx, dz)
      out.quad([[q.x, y0, q.z], [Q.x, y0, Q.z], [Q.x, y1, Q.z], [q.x, y1, q.z]], [dx / l, 0, dz / l], [[0, 0], [1, 0], [1, 1], [0, 1]], SLAB_COLOUR, 0)
    }
  }
}

/** clip a ring to the half-plane d(p) <= 0 (Sutherland-Hodgman) */
function clipRing(ring: P2[], d: (p: P2) => number): P2[] {
  const out: P2[] = []
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length], da = d(a), db = d(b)
    if (da <= 0) out.push(a)
    if ((da < 0 && db > 0) || (da > 0 && db < 0)) { const t = da / (da - db); out.push({ x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }) }
  }
  return out
}

export const artDecoApartments78006277 = (out: MeshBuilder, fit0: Fit): void => {
  let fit = fit0
  let round: ReturnType<typeof fillet> = null
  if (fit0.ring && fit0.ring.length >= 3) {
    let ring = simplifyRing(fit0.ring)
    let area = 0
    for (let i = 0; i < ring.length; i++) { const a = ring[i], b = ring[(i + 1) % ring.length]; area += a.x * b.z - b.x * a.z }
    if (area < 0) ring = [...ring].reverse()
    let score: ((p: P2) => number) | undefined
    if (fit0.toLocal) {
      // east/north in the model's own frame (fit.toLocal maps city x (east) and z (north) into it)
      const o = fit0.toLocal(0, 0), ex = fit0.toLocal(1, 0), nz = fit0.toLocal(0, 1)
      const a = ex.x - o.x, d = ex.z - o.z, b = nz.x - o.x, f = nz.z - o.z
      const E = (p: P2): number => a * p.x + d * p.z
      const N = (p: P2): number => b * p.x + f * p.z
      const e0 = Math.min(...ring.map(E))
      const cut = e0 + STRIP_W
      const strip = clipRing(ring, (p) => E(p) - cut)
      const rest = clipRing(ring, (p) => cut - E(p))
      if (strip.length >= 3 && rest.length >= 3) {
        ring = strip
        score = (p) => N(p) - E(p)   // north-west corner
        const low = rest.map((p) => ({ x: p.x, z: p.z }))
        tower(out, { ...fit0, ring: low }, { height: GARDEN_PODIUM_H, roof: hex(GARDEN_GREEN), base: { height: GARDEN_PODIUM_H, face: { kind: 'bands', wall: hex(GARDEN_WALL), glass: hex(GLASS), pitch: 3.0, solid: 0.9, floor: GARDEN_PODIUM_H } }, tiers: [] })
      }
    }
    round = fillet(ring, score)
    fit = { ...fit0, ring: round ? round.ring : ring }
  }
  buildTower(out, fit)
  if (round) slabs(out, round.ring, round.arc, round.iA)
}

const buildTower = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: HEIGHT,
  roof: hex(ROOF),
  base: { height: BASE_H, face: { kind: 'bands', wall: hex(WHITE), glass: hex(GLASS), pitch: 3.0, solid: 0.4, floor: BASE_H / 2 } },
  tiers: [
    { to: MAIN_H, face: { kind: 'punched', material: 'brick', wall: hex(BRICK), glass: hex(GLASS), pitch: 3.0, solid: 0.55, floor: FLOOR_H },
      cornice: { depth: 0.45, height: 0.3 } },
    { to: HEIGHT, inset: TOP_INSET, face: { kind: 'punched', material: 'brick', wall: hex(BRICK), glass: hex(GLASS), pitch: 3.0, solid: 0.55, floor: FLOOR_H } },
  ],
  crown: { kind: 'parapet', height: 0.5, colour: hex(WHITE) },
})
