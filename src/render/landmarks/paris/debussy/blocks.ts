/**
 * The block beside Square Claude-Debussy, Paris 16e (Av. du Maréchal Fayolle / Av. Chantemesse / Bd Lannes),
 * 2026-12-11, claude-opus-5-5. From the owner's aerial and two Street View frames.
 *
 *   debussyBlob (ways 713960146-49): four curvy apartment blocks, pinched like peanuts and an S. White render,
 *     a storey of thin white pilotis under them with the lobbies set back in shadow, five storeys of tall French
 *     windows with low railings, each with a white sliding shutter folded beside it or drawn across it, placed
 *     off-grid (no two storeys line up), a slim lip at the roof and a green sedum roof.
 *   montherlantGym (way 353950121): Piscine-Gymnase Henry de Montherlant, 1970s: vertically fluted beige
 *     concrete walls in big panels, a deep brown ribbed-metal fascia band overhanging the top.
 *
 * Everything is a knob in K / G below.
 */
import earcut from 'earcut'
import type { MeshBuilder } from '../../../buildings.ts'
import { capPolygon } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, box, prism, type Rgb } from '../../kit.ts'
import { offsetRing, signText } from '../../parts.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

type P2 = { x: number; z: number }
type V3 = [number, number, number]

const STUCCO = surfaceTag('stucco')
const GLASS = surfaceTag('glass')
const METAL = surfaceTag('metal')
const CONCRETE = surfaceTag('concrete')

/** the apartments */
const K = {
  pilotis: 3.4,         // open ground storey, to the slab's underside
  slab: 0.45,           // slab edge showing below the first storey
  floor: 3.0,           // storey height
  floors: 5,
  parapet: 0.9,         // wall above the roof membrane
  lip: 0.14,            // roof lip projection
  lipH: 0.22,
  step: 1.0,            // resample the outline every metre
  smooth: 2,            // Chaikin passes on the OSM outline
  colInset: 0.7,        // pilotis stand this far in from the face
  colPitch: 6.5,
  colR: 0.15,
  lobbyInset: 4.5,      // the glazed cores stand on a line this far in
  lobbyGlass: 0.55,     // share of a core's wall panels that are glass
  corePer: 38,          // one core per this many metres of that line
  core: { w: 5.5, d: 3.2 },
  win: { w: 1.3, h: 2.2, sill: 0.4, pitch: 3.3, jitter: 0.9, skip: 0.1, closed: 0.3, frame: 0.07, rail: 0.95 },
  stack: { w: 0.14, d: 0.32 },   // folded shutter stack, standing out from the wall
  plant: 3,             // rooftop plant boxes per block
  colours: {
    wall: hex('#eeeeea'), soffit: hex('#e2e2dd'), frame: hex('#f4f4f1'), glass: hex('#3c4348'),
    shutter: hex('#dcdfdf'), seam: hex('#c9cbc8'), rail: hex('#55595c'), lobby: hex('#8a8c8a'),
    lobbyGlass: hex('#2f3538'), column: hex('#f0efe9'), roof: hex('#5e6446'), plant: hex('#9a9c98'),
  },
}

/** the gymnase */
const G = {
  height: 10.5,
  fascia: 2.8,          // brown band at the top
  fasciaOut: 0.55,      // its overhang
  rib: 0.42,            // flute pitch on the concrete
  ribW: 0.2,
  ribD: 0.06,
  panel: 6.2,           // joint between precast panels
  corr: 0.3,            // fascia corrugation pitch
  colours: { wall: hex('#b9ad93'), rib: hex('#c6bba2'), joint: hex('#6f675a'), fascia: hex('#6e5a46'), corr: hex('#54443a'), roof: hex('#8d877c'), letters: hex('#3b3631') },
}

/* ------------------------------------------------------------ ring helpers */

const signedArea = (r: P2[]): number => {
  let a = 0
  for (let i = 0; i < r.length; i++) { const p = r[i]; const q = r[(i + 1) % r.length]; a += p.x * q.z - q.x * p.z }
  return a / 2
}

/** anticlockwise in the tower convention (outward normal of edge a→b is (tz, −tx)) */
const ccw = (r: P2[]): P2[] => (signedArea(r) >= 0 ? r : [...r].reverse())

function chaikin(r: P2[], passes: number): P2[] {
  let out = r
  for (let k = 0; k < passes; k++) {
    const n: P2[] = []
    for (let i = 0; i < out.length; i++) {
      const a = out[i]
      const b = out[(i + 1) % out.length]
      n.push({ x: a.x * 0.75 + b.x * 0.25, z: a.z * 0.75 + b.z * 0.25 }, { x: a.x * 0.25 + b.x * 0.75, z: a.z * 0.25 + b.z * 0.75 })
    }
    out = n
  }
  return out
}

function resample(r: P2[], step: number): P2[] {
  let per = 0
  for (let i = 0; i < r.length; i++) per += Math.hypot(r[(i + 1) % r.length].x - r[i].x, r[(i + 1) % r.length].z - r[i].z)
  const n = Math.max(8, Math.round(per / step))
  const ds = per / n
  const out: P2[] = []
  let i = 0
  let acc = 0
  for (let k = 0; k < n; k++) {
    const want = k * ds
    for (;;) {
      const a = r[i % r.length]
      const b = r[(i + 1) % r.length]
      const L = Math.hypot(b.x - a.x, b.z - a.z)
      if (acc + L >= want || i > r.length * 2) {
        const t = L > 0 ? (want - acc) / L : 0
        out.push({ x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t })
        break
      }
      acc += L
      i++
    }
  }
  return out
}

/** a walk along the ring by arc length: the point, the tangent and the outward normal there */
function walker(r: P2[]) {
  const cum: number[] = [0]
  for (let i = 0; i < r.length; i++) cum.push(cum[i] + Math.hypot(r[(i + 1) % r.length].x - r[i].x, r[(i + 1) % r.length].z - r[i].z))
  const per = cum[r.length]
  const at = (s: number): { p: P2; tx: number; tz: number; nx: number; nz: number } => {
    s = ((s % per) + per) % per
    let lo = 0
    let hi = r.length - 1
    while (lo < hi) { const m = (lo + hi + 1) >> 1; if (cum[m] <= s) lo = m; else hi = m - 1 }
    const a = r[lo]
    const b = r[(lo + 1) % r.length]
    const L = cum[lo + 1] - cum[lo] || 1
    const t = (s - cum[lo]) / L
    const tx = (b.x - a.x) / L
    const tz = (b.z - a.z) / L
    return { p: { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }, tx, tz, nx: tz, nz: -tx }
  }
  return { per, at }
}

const quad = (out: MeshBuilder, p: V3[], n: V3, c: Rgb, tag: number, uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]): void =>
  out.quad(p, n, uv, c, tag)

/** a vertical wall band on every edge of the ring, each edge its own normal (outward, or inward with `inward`) */
function wallBand(out: MeshBuilder, r: P2[], y0: number, y1: number, c: Rgb, tag: number, inward = false, o = 0): void {
  for (let i = 0; i < r.length; i++) {
    const a = r[i]
    const b = r[(i + 1) % r.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < 0.05) continue
    const nx = (b.z - a.z) / L
    const nz = -(b.x - a.x) / L
    const s = inward ? -1 : 1
    quad(out, [[a.x + nx * o, y0, a.z + nz * o], [b.x + nx * o, y0, b.z + nz * o], [b.x + nx * o, y1, b.z + nz * o], [a.x + nx * o, y1, a.z + nz * o]],
      [nx * s, 0, nz * s], c, tag, [[0, 0], [L / 3, 0], [L / 3, (y1 - y0) / 3], [0, (y1 - y0) / 3]])
  }
}

/** a flat polygon facing down (a soffit) */
function capDown(out: MeshBuilder, r: P2[], y: number, c: Rgb, tag: number): void {
  const flat: number[] = []
  for (const p of r) flat.push(p.x, p.z)
  const tris = earcut(flat)
  const base = out.positions.length / 3
  for (const p of r) {
    out.positions.push(p.x, y, p.z)
    out.normals.push(0, -1, 0)
    out.uvs.push(p.x / 3, p.z / 3)
    out.colors.push(c[0], c[1], c[2], tag)
  }
  for (let i = 0; i < tris.length; i += 3) {
    const a = r[tris[i]]
    const b = r[tris[i + 1]]
    const d = r[tris[i + 2]]
    const ny = (b.z - a.z) * (d.x - a.x) - (b.x - a.x) * (d.z - a.z)
    // the opposite winding to capPolygon's: this one faces down
    if (ny > 0) out.indices.push(base + tris[i], base + tris[i + 1], base + tris[i + 2])
    else out.indices.push(base + tris[i], base + tris[i + 2], base + tris[i + 1])
  }
}

/** a flat ring-shaped strip between two rings with the same vertex count (offsetRing keeps it), facing up (1) or down (−1) */
function strip(out: MeshBuilder, a: P2[], b: P2[], y: number, c: Rgb, up: 1 | -1): void {
  for (let i = 0; i < a.length; i++) {
    const j = (i + 1) % a.length
    quad(out, [[a[i].x, y, a[i].z], [a[j].x, y, a[j].z], [b[j].x, y, b[j].z], [b[i].x, y, b[i].z]], [0, up, 0], c, STUCCO)
  }
}

/** a deterministic 0..1 from integers */
const hash = (...k: number[]): number => {
  let h = 2166136261
  for (const v of k) { h ^= v + 0x9e3779b9 + (h << 6) + (h >>> 2); h = Math.imul(h, 16777619) }
  return ((h >>> 0) % 10007) / 10007
}

/* ------------------------------------------------------------ the curvy apartments */

export const debussyBlob = (out: MeshBuilder, fit: Fit): void => {
  if (!fit.ring || fit.ring.length < 3) return
  const C = K.colours
  const ring = ccw(resample(chaikin(ccw(fit.ring), K.smooth), K.step))
  const seed = Math.round(Math.abs(signedArea(ring)))
  const top = K.pilotis + K.floor * K.floors + K.parapet
  const { per, at } = walker(ring)

  // pilotis: columns a little in from the face, the lobby walls well back, the white slab underside over both
  const colRing = offsetRing(ring, -K.colInset)
  const cw = walker(colRing)
  const nCol = Math.max(4, Math.round(cw.per / K.colPitch))
  for (let i = 0; i < nCol; i++) {
    const q = cw.at((i / nCol) * cw.per).p
    prism(out, q.x, q.z, -0.6, K.pilotis, K.colR, 10, C.column, STUCCO)
  }
  // a few short glazed cores (stairs, lifts, lobbies) under the slab; the rest is open to the garden
  const lobby = offsetRing(ring, -K.lobbyInset)
  if (Math.abs(signedArea(lobby)) > 20) {
    const lw = walker(lobby)
    const n = Math.max(1, Math.round(lw.per / K.corePer))
    for (let k = 0; k < n; k++) {
      const q = lw.at(((k + 0.3 + 0.4 * hash(seed, k, 11)) / n) * lw.per)
      core(out, q.p, q.tx, q.tz, K.core.w / 2, K.core.d / 2, K.pilotis - K.slab, seed + k)
    }
  }
  capDown(out, ring, K.pilotis - K.slab, C.soffit, STUCCO)

  // the white drum: slab edge, storeys and parapet in one smooth band
  wallBand(out, ring, K.pilotis - K.slab, top, C.wall, STUCCO)

  // the roof lip and the sedum roof behind the parapet
  const lip = offsetRing(ring, K.lip)
  const inner = offsetRing(ring, -0.3)
  wallBand(out, lip, top - K.lipH, top + 0.04, C.frame, STUCCO)
  strip(out, lip, ring, top - K.lipH, C.frame, -1)
  strip(out, lip, inner, top + 0.04, C.frame, 1)
  wallBand(out, inner, top - K.parapet, top + 0.04, C.wall, STUCCO, true)
  capPolygon(out, inner, top - K.parapet, C.roof, CONCRETE)
  const plants = offsetRing(ring, -3.5)
  if (Math.abs(signedArea(plants)) > 10) {
    const pw = walker(plants)
    for (let k = 0; k < K.plant; k++) {
      const q = pw.at((k + hash(seed, k)) / K.plant * pw.per).p
      box(out, q.x, top - K.parapet + 0.9, q.z, 0.9 + hash(seed, k, 1), 0.9, 0.9, C.plant, METAL)
    }
  }

  // windows, storey by storey, off the grid
  const W = K.win
  for (let f = 0; f < K.floors; f++) {
    const y0 = K.pilotis + f * K.floor + W.sill
    const y1 = y0 + W.h
    const n = Math.max(1, Math.round(per / W.pitch))
    const pitch = per / n
    const s0 = hash(seed, f) * pitch
    for (let i = 0; i < n; i++) {
      const r = hash(seed, f, i)
      if (r < W.skip) continue
      const sc = s0 + i * pitch + (hash(seed, f, i, 3) - 0.5) * W.jitter
      const closed = hash(seed, f, i, 5) < W.closed
      const side = hash(seed, f, i, 9) < 0.5 ? -1 : 1
      window1(out, at, sc, y0, y1, closed, side)
    }
  }
}

/** a glazed core under the slab, a box turned along the tangent (tx, tz), its panels glass or grey render */
function core(out: MeshBuilder, c: P2, tx: number, tz: number, hw: number, hd: number, y1: number, seed: number): void {
  const C = K.colours
  const nx = tz
  const nz = -tx
  const pt = (u: number, v: number): P2 => ({ x: c.x + tx * u + nx * v, z: c.z + tz * u + nz * v })
  const corners = [pt(-hw, -hd), pt(hw, -hd), pt(hw, hd), pt(-hw, hd)]
  for (let i = 0; i < 4; i++) {
    const a = corners[i]
    const b = corners[(i + 1) % 4]
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    const ex = (b.x - a.x) / L
    const ez = (b.z - a.z) / L
    const m = Math.max(1, Math.round(L / 1.6))
    for (let j = 0; j < m; j++) {
      const p0 = { x: a.x + ex * (L * j / m), z: a.z + ez * (L * j / m) }
      const p1 = { x: a.x + ex * (L * (j + 1) / m), z: a.z + ez * (L * (j + 1) / m) }
      const glass = hash(seed, i, j) < K.lobbyGlass
      // (−ez, ex) points out of this box
      quad(out, [[p0.x, -0.6, p0.z], [p1.x, -0.6, p1.z], [p1.x, y1, p1.z], [p0.x, y1, p0.z]], [-ez, 0, ex],
        glass ? C.lobbyGlass : C.lobby, glass ? GLASS : STUCCO)
    }
  }
}

type At = (s: number) => { p: P2; tx: number; tz: number; nx: number; nz: number }

/** one French window centred at arc length `sc`: glass, frame, railing, and its shutter drawn across or folded aside */
function window1(out: MeshBuilder, at: At, sc: number, y0: number, y1: number, closed: boolean, side: number): void {
  const C = K.colours
  const W = K.win
  const a = at(sc - W.w / 2)
  const b = at(sc + W.w / 2)
  const m = at(sc)
  const n: V3 = [m.nx, 0, m.nz]
  const P = (q: { p: P2; nx: number; nz: number }, y: number, o: number): V3 => [q.p.x + m.nx * o, y, q.p.z + m.nz * o]
  const lerp = (t: number, y: number, o: number): V3 => {
    const pa = P(a, y, o)
    const pb = P(b, y, o)
    return [pa[0] + (pb[0] - pa[0]) * t, y, pa[2] + (pb[2] - pa[2]) * t]
  }
  const rect = (t0: number, t1: number, ya: number, yb: number, o: number, c: Rgb, tag: number): void =>
    quad(out, [lerp(t0, ya, o), lerp(t1, ya, o), lerp(t1, yb, o), lerp(t0, yb, o)], n, c, tag)
  if (closed) {
    // a sliding shutter across the opening: white boards with a few seams
    rect(-0.05, 1.05, y0 - 0.05, y1 + 0.05, 0.14, C.shutter, STUCCO)
    for (const t of [0.25, 0.5, 0.75]) rect(t - 0.008, t + 0.008, y0 + 0.05, y1 - 0.05, 0.1, C.seam, STUCCO)
    return
  }
  rect(0, 1, y0, y1, 0.03, C.glass, GLASS)
  // the frame round it and a mullion
  const F = W.frame / W.w
  rect(0, F, y0, y1, 0.06, C.frame, STUCCO)
  rect(1 - F, 1, y0, y1, 0.06, C.frame, STUCCO)
  rect(0, 1, y1 - W.frame, y1, 0.06, C.frame, STUCCO)
  rect(0.5 - F / 2, 0.5 + F / 2, y0, y1, 0.05, C.frame, STUCCO)
  // the low railing in the opening
  const yr = y0 + W.rail
  rect(0.02, 0.98, yr - 0.04, yr, 0.12, C.rail, METAL)
  rect(0.02, 0.98, y0 + 0.08, y0 + 0.11, 0.12, C.rail, METAL)
  for (let k = 1; k < 10; k++) { const t = k / 10; rect(t - 0.006, t + 0.006, y0 + 0.08, yr, 0.12, C.rail, METAL) }
  // the shutter folded into a stack at one side, standing out from the wall
  const e = side < 0 ? a : b
  const ox = e.p.x + m.tx * side * (K.stack.w / 2 + 0.02) + m.nx * (K.stack.d / 2)
  const oz = e.p.z + m.tz * side * (K.stack.w / 2 + 0.02) + m.nz * (K.stack.d / 2)
  stack(out, ox, (y0 + y1) / 2, oz, m.tx, m.tz, (y1 - y0) / 2)
}

/** a thin box: `w` along the wall (tx, tz), `d` out from it */
function stack(out: MeshBuilder, cx: number, cy: number, cz: number, tx: number, tz: number, hy: number): void {
  const c = K.colours.shutter
  const hw = K.stack.w / 2
  const hd = K.stack.d / 2
  const nx = tz
  const nz = -tx
  const pt = (u: number, v: number, y: number): V3 => [cx + tx * u + nx * v, y, cz + tz * u + nz * v]
  const y0 = cy - hy
  const y1 = cy + hy
  quad(out, [pt(-hw, hd, y0), pt(hw, hd, y0), pt(hw, hd, y1), pt(-hw, hd, y1)], [nx, 0, nz], c, STUCCO)
  quad(out, [pt(hw, -hd, y0), pt(hw, hd, y0), pt(hw, hd, y1), pt(hw, -hd, y1)], [tx, 0, tz], c, STUCCO)
  quad(out, [pt(-hw, hd, y0), pt(-hw, -hd, y0), pt(-hw, -hd, y1), pt(-hw, hd, y1)], [-tx, 0, -tz], c, STUCCO)
  quad(out, [pt(-hw, -hd, y1), pt(hw, -hd, y1), pt(hw, hd, y1), pt(-hw, hd, y1)], [0, 1, 0], c, STUCCO)
}

/* ------------------------------------------------------------ the gymnase */

export const montherlantGym = (out: MeshBuilder, fit: Fit): void => {
  if (!fit.ring || fit.ring.length < 3) return
  const C = G.colours
  const ring = ccw(fit.ring)
  const H = G.height
  const yF = H - G.fascia
  wallBand(out, ring, -0.6, yF, C.wall, CONCRETE)
  // flutes and panel joints, edge by edge
  let longest = 0
  let li = 0
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i]
    const b = ring[(i + 1) % ring.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L > longest) { longest = L; li = i }
    if (L < 1) continue
    const tx = (b.x - a.x) / L
    const tz = (b.z - a.z) / L
    const nx = tz
    const nz = -tx
    const P = (u: number, y: number, o: number): V3 => [a.x + tx * u + nx * o, y, a.z + tz * u + nz * o]
    const nP = Math.max(1, Math.round(L / G.panel))
    const pw = L / nP
    for (let k = 0; k < nP; k++) {
      const u0 = k * pw
      if (k > 0) quad(out, [P(u0 - 0.06, -0.3, 0.01), P(u0 + 0.06, -0.3, 0.01), P(u0 + 0.06, yF, 0.01), P(u0 - 0.06, yF, 0.01)], [nx, 0, nz], C.joint, CONCRETE)
      const nr = Math.max(1, Math.floor((pw - 0.3) / G.rib))
      for (let j = 0; j < nr; j++) {
        const uc = u0 + 0.15 + (j + 0.5) * ((pw - 0.3) / nr)
        const h = G.ribW / 2
        quad(out, [P(uc - h, -0.3, G.ribD), P(uc + h, -0.3, G.ribD), P(uc + h, yF - 0.1, G.ribD), P(uc - h, yF - 0.1, G.ribD)], [nx, 0, nz], C.rib, CONCRETE)
      }
    }
  }
  // the brown fascia, overhanging, with its corrugations and a soffit
  const fr = offsetRing(ring, G.fasciaOut)
  wallBand(out, fr, yF, H, C.fascia, METAL)
  capDown(out, fr, yF, C.corr, METAL)
  for (let i = 0; i < fr.length; i++) {
    const a = fr[i]
    const b = fr[(i + 1) % fr.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < 1) continue
    const tx = (b.x - a.x) / L
    const tz = (b.z - a.z) / L
    const nx = tz
    const nz = -tx
    for (let u = G.corr; u < L - 0.05; u += G.corr) {
      const P = (uu: number, y: number): V3 => [a.x + tx * uu + nx * 0.02, y, a.z + tz * uu + nz * 0.02]
      quad(out, [P(u - 0.035, yF), P(u + 0.035, yF), P(u + 0.035, H), P(u - 0.035, H)], [nx, 0, nz], C.corr, METAL)
    }
  }
  capPolygon(out, fr, H, C.roof, CONCRETE)
  // the name, in raised letters at the left of the longest wall
  const a = ring[li]
  const b = ring[(li + 1) % ring.length]
  const tx = (b.x - a.x) / longest
  const tz = (b.z - a.z) / longest
  const heading = Math.atan2(tz, -tx)
  const u = longest * 0.18
  const cx = a.x + tx * u + tz * 0.1
  const cz = a.z + tz * u - tx * 0.1
  // signText faces +z at heading 0: put it in a frame turned onto the wall
  signLine(out, 'PISCINE GYMNASE', cx, yF - 1.6, cz, heading, 0.75, C.letters)
  signLine(out, 'HENRY DE MONTHERLANT', cx, yF - 2.5, cz, heading, 0.5, C.letters)
}

function signLine(out: MeshBuilder, text: string, x: number, y: number, z: number, heading: number, h: number, c: Rgb): void {
  signText(out, text, x, y, z, h, c, { heading, tag: CONCRETE })
}
