/**
 * Gare du Pont de l'Alma (RER C), quai Branly: the two 2021 street pavilions over the station. Each is a thin flat
 * concrete roof (two plates, one stepped above the other) on slim steel posts, with a low box under one long side
 * and a stair down to the platforms in the open part. APUR measures them at 4.3 m and 3.9 m. OSM maps each roof as a
 * `building:part=roof` multipolygon round its box, and the city drew them as 28 m Haussmann blocks (owner, 2026-12-04,
 * with two Street View photos: "they're not important but extremely prominent").
 *   river pavilion (way/69045395): a glazed café at the east end (dark frames, a black fascia), a grey clad ticket box at
 *     the west, a strip of timber slats between them.
 *   street pavilion (way/1032584249): a timber-slatted ticket office with a clerestory band and a stone pier at one end.
 * Frame: the entries turn local −z north (the river); +x is east along the roof.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box } from '../../../models.ts'
import { hex, type Rgb } from '../../kit.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

const CONCRETE = surfaceTag('concrete'), METAL = surfaceTag('metal'), GLASS = surfaceTag('glass')
const PLANKS = surfaceTag('planks'), ASHLAR = surfaceTag('ashlar'), PANEL = surfaceTag('panel')

/** tunables */
const A = {
  slab: 0.32,          // roof plate thickness
  step: 0.3,           // the second plate stands this much above the first
  split: 0.52,         // where the plates meet, as a fraction of the length from the west end
  stagger: 0.7,        // the second plate is pushed this far south
  post: 0.09,          // steel post half-width
  postEvery: 6.5,      // spacing along the open side
  slat: 0.05, slatEvery: 0.22, slatDepth: 0.06,
  mullion: 1.35,       // café glazing bay
  rail: 1.05,          // stair balustrade height
}
const C = {
  slab: hex('#d9d7d0'), soffit: hex('#c9c6be'), steel: hex('#3d4044'), wood: hex('#a8683a'), woodDark: hex('#5a3a22'),
  glass: hex('#3e4d55'), frame: hex('#2f3336'), fascia: hex('#1d1f22'), grey: hex('#a9a69c'), stone: hex('#d8d1c2'),
  stair: hex('#2a2b2c'), balustrade: hex('#9fb3b8'), floor: hex('#8d8a84'),
}

type Span = { u0: number; u1: number; n: number; s: number }
interface Pavilion {
  /** the box under the roof (café or ticket office): west and east ends as fractions of the length; north/south edges in metres from the roof's north edge (OSM's inner way) */
  box: Span
  /** the river pavilion's grey clad ticket box on the south edge, out past the roof (OSM way/1057258652, claimed by the entry) */
  ticket?: Span
  /** the stair opening in the open part */
  stair: Span
  /** posts: [fraction of length, metres from the north edge] */
  posts: [number, number][]
  kind: 'river' | 'street'
}
const RIVER: Pavilion = { kind: 'river', box: { u0: 0.3, u1: 0.9, n: 1.1, s: 6.6 }, ticket: { u0: 0.28, u1: 0.67, n: 8.1, s: 12 },
  stair: { u0: 0.7, u1: 0.9, n: 7.4, s: 9.6 }, posts: [[0.08, 7.5], [0.68, 7.4], [0.95, 7.4], [0.95, 2]] }
const STREET: Pavilion = { kind: 'street', box: { u0: 0.29, u1: 0.91, n: 3.3, s: 9.1 },
  stair: { u0: 0.58, u1: 0.88, n: 0.5, s: 2.9 }, posts: [[0.08, 2.4], [0.4, 2.6], [0.95, 2.6], [0.95, 8.5]] }

/** a box from x/z/y extents */
const blk = (out: MeshBuilder, x0: number, x1: number, y0: number, y1: number, z0: number, z1: number, c: Rgb, tag: number): void =>
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, Math.abs(x1 - x0) / 2, Math.abs(y1 - y0) / 2, Math.abs(z1 - z0) / 2, c, tag)

/** vertical slats over a dark backing on one face of the box: along x at z (dir ±1 = which way the face looks) */
function slatsX(out: MeshBuilder, x0: number, x1: number, z: number, dir: number, y0: number, y1: number): void {
  blk(out, x0, x1, y0, y1, z - dir * 0.04, z, C.woodDark, CONCRETE)
  for (let x = x0 + A.slatEvery / 2; x < x1; x += A.slatEvery) blk(out, x - A.slat, x + A.slat, y0, y1, z, z + dir * A.slatDepth, C.wood, PLANKS)
}
function slatsZ(out: MeshBuilder, z0: number, z1: number, x: number, dir: number, y0: number, y1: number): void {
  blk(out, x - dir * 0.04, x, y0, y1, z0, z1, C.woodDark, CONCRETE)
  for (let z = z0 + A.slatEvery / 2; z < z1; z += A.slatEvery) blk(out, x, x + dir * A.slatDepth, y0, y1, z - A.slat, z + A.slat, C.wood, PLANKS)
}

/** a glazed wall along x: glass with dark mullions and a transom */
function glazingX(out: MeshBuilder, x0: number, x1: number, z: number, dir: number, y0: number, y1: number): void {
  blk(out, x0, x1, y0, y1, z - dir * 0.05, z, C.glass, GLASS)
  const n = Math.max(1, Math.round((x1 - x0) / A.mullion))
  for (let i = 0; i <= n; i++) { const x = x0 + (x1 - x0) * i / n; blk(out, x - 0.05, x + 0.05, y0, y1, z, z + dir * 0.08, C.frame, METAL) }
  blk(out, x0, x1, y0 + 2.5, y0 + 2.6, z, z + dir * 0.08, C.frame, METAL)
}
function glazingZ(out: MeshBuilder, z0: number, z1: number, x: number, dir: number, y0: number, y1: number): void {
  blk(out, x - dir * 0.05, x, y0, y1, z0, z1, C.glass, GLASS)
  const n = Math.max(1, Math.round((z1 - z0) / A.mullion))
  for (let i = 0; i <= n; i++) { const z = z0 + (z1 - z0) * i / n; blk(out, x, x + dir * 0.08, y0, y1, z - 0.05, z + 0.05, C.frame, METAL) }
  blk(out, x, x + dir * 0.08, y0 + 2.5, y0 + 2.6, z0, z1, C.frame, METAL)
}

const pavilion = (P: Pavilion) => (out: MeshBuilder, fit: Fit): void => {
  const hx = fit.hx, hz = fit.hz, H = fit.height
  const X = (u: number): number => -hx + 2 * hx * u      // fraction of length → x
  const Z = (m: number): number => -hz + m               // metres from the north edge → z
  const top = H - A.step                                   // the lower plate's top
  // the roof: the west plate low, the east plate a step higher and pushed south, overlapping at the split
  const xs = X(A.split)
  blk(out, -hx, xs + 0.6, top - A.slab, top, -hz, hz - A.stagger, C.slab, CONCRETE)
  blk(out, xs - 0.6, hx, H - A.slab, H, -hz + A.stagger, hz, C.slab, CONCRETE)
  blk(out, -hx + 0.3, xs, top - A.slab - 0.04, top - A.slab, -hz + 0.3, hz - A.stagger - 0.3, C.soffit, CONCRETE)
  blk(out, xs, hx - 0.3, H - A.slab - 0.04, H - A.slab, -hz + A.stagger + 0.3, hz - 0.3, C.soffit, CONCRETE)
  // the low box
  const b = P.box, bx0 = X(b.u0), bx1 = X(b.u1), bz0 = Z(b.n), bz1 = Z(b.s)
  const bh = top - A.slab - 0.04
  for (const [u, m] of P.posts) {
    const x = X(u), z = Z(m), yTop = x < xs ? top - A.slab : H - A.slab
    blk(out, x - A.post, x + A.post, 0, yTop, z - A.post, z + A.post, C.steel, METAL)
  }
  blk(out, bx0, bx1, 0, bh, bz0 + 0.1, bz1 - 0.1, C.floor, CONCRETE)   // core, so no face is see-through
  if (P.kind === 'river') {
    // the café: the east 45% of the box, glazed on three sides, a black fascia over it
    const cx = bx0 + (bx1 - bx0) * 0.45
    glazingX(out, cx, bx1, bz1, 1, 0, bh); glazingX(out, cx, bx1, bz0, -1, 0, bh); glazingZ(out, bz0, bz1, bx1, 1, 0, bh)
    blk(out, cx + 0.8, bx1 - 0.6, bh - 1.25, bh - 0.55, bz1 + 0.1, bz1 + 0.18, C.fascia, PANEL)
    blk(out, bx1 + 0.1, bx1 + 0.18, bh - 1.25, bh - 0.55, bz0 + 0.8, bz1 - 0.8, C.fascia, PANEL)
    // timber slats on the west part of the box
    slatsX(out, bx0, cx, bz1, 1, 0, bh); slatsX(out, bx0, cx, bz0, -1, 0, bh); slatsZ(out, bz0, bz1, bx0, -1, 0, bh)
    // the grey clad ticket box, "GARE DU PONT DE L'ALMA" over its ticket machines, which face south
    const t = P.ticket!, tx0 = X(t.u0), tx1 = X(t.u1), tz0 = Z(t.n), tz1 = Z(t.s)
    blk(out, tx0, tx1, 0, bh - 0.2, tz0, tz1, C.grey, CONCRETE)
    blk(out, tx0 + 0.6, tx1 - 0.6, 2.3, 2.42, tz1, tz1 + 0.9, C.grey, CONCRETE)              // the little canopy over the machines
    for (const f of [0.3, 0.45]) blk(out, tx0 + (tx1 - tx0) * f - 0.45, tx0 + (tx1 - tx0) * f + 0.45, 0, 1.75, tz1, tz1 + 0.45, hex('#d8d8d4'), METAL)
    blk(out, tx0 + (tx1 - tx0) * 0.12, tx0 + (tx1 - tx0) * 0.6, 0.3, 2.2, tz1, tz1 + 0.05, C.wood, PLANKS)   // the timber recess behind them
  } else {
    // the ticket office: timber slats all round, a clerestory glazing band under the roof, a stone pier at the west end
    const cl = bh - 0.9
    slatsX(out, bx0, bx1, bz1, 1, 0, cl); slatsX(out, bx0, bx1, bz0, -1, 0, cl)
    slatsZ(out, bz0, bz1, bx1, 1, 0, cl); slatsZ(out, bz0, bz1, bx0, -1, 0, cl)
    glazingX(out, bx0, bx1, bz0, -1, cl, bh); glazingX(out, bx0, bx1, bz1, 1, cl, bh)
    blk(out, bx0 - 1.3, bx0 - 0.3, 0, top - A.slab, bz0 + 0.5, bz0 + 1.6, C.stone, ASHLAR)
    blk(out, bx0 + (bx1 - bx0) * 0.35, bx0 + (bx1 - bx0) * 0.5, 0, 2.3, bz0 - 0.06, bz0, C.glass, GLASS)   // the ticket window
  }
  // the stair down to the platforms: a dark well and a glass balustrade round three sides
  const st = P.stair, sx0 = X(st.u0), sx1 = X(st.u1), sz0 = Z(st.n), sz1 = Z(st.s)
  blk(out, sx0, sx1, 0, 0.04, sz0, sz1, C.stair, CONCRETE)
  const r = A.rail
  blk(out, sx0, sx1, 0, r, P.kind === 'river' ? sz1 : sz0, (P.kind === 'river' ? sz1 : sz0) + 0.04, C.balustrade, GLASS)
  blk(out, sx0, sx0 + 0.04, 0, r, sz0, sz1, C.balustrade, GLASS)
  blk(out, sx1 - 0.04, sx1, 0, r, sz0, sz1, C.balustrade, GLASS)
}

export const gareAlmaRiver = pavilion(RIVER)
export const gareAlmaStreet = pavilion(STREET)
