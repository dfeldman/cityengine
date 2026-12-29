/**
 * San Francisco's remaining MODERN SCULPTURES of SF_MINOR_MONUMENTS.md section B (2026-12-12), procedural, one builder
 * each: di Suvero's Pax Jerusalemme (Legion of Honor), Stahly's Fountain of the Four Seasons (Sydney Walton Square),
 * Goldsworthy's Drawn Stone (de Young entrance) and Wood Line (Presidio), and three de Young garden pieces: Hepworth's
 * Pierced Monolith with Colour, Beverly Pepper's three cast-iron columns and Zhan Wang's Artificial Rock. Positions from
 * OSM; dimensions are rarely published (the museum pages refuse automated reads), so the tables below are estimates
 * from photos and descriptions, said so in each entry's note.
 * Frame: +x east, +z north before rotateDeg; every part stands on fit.groundAt (the base is 0.5 m under the lowest ground).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, prism, strut, type Rgb } from '../../../models.ts'
import { boxAlong } from '../../parts.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

type V3 = [number, number, number]
const ground = (fit: Fit) => (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0.5

/** an I-beam from a to b: web `d` deep, flanges `w` wide (two flange struts and a web strut) */
function ibeam(out: MeshBuilder, a: V3, b: V3, d: number, w: number, c: Rgb): void {
  const m = surfaceTag('metal')
  const dx = b[0] - a[0], dz = b[2] - a[2], L = Math.hypot(dx, dz) || 1
  // the flanges sit either side across the beam's horizontal normal (a vertical beam uses x)
  const nx = L > 1e-3 ? -dz / L : 1, nz = L > 1e-3 ? dx / L : 0
  for (const s of [-1, 1]) strut(out, [a[0] + nx * s * d / 2, a[1], a[2] + nz * s * d / 2], [b[0] + nx * s * d / 2, b[1], b[2] + nz * s * d / 2], w, 0.04, c, m)
  strut(out, a, b, 0.03, w * 0.9, c, m)
}

/** PAX JERUSALEMME (Mark di Suvero, 1999; n3102310161, direction 229): red-painted steel I-beams, a tilted tripod of
 * long beams meeting high up, a cross beam through the apex and a short beam hung off its end. Layout and sizes guessed
 * from memory of photos (est. 11 m high). */
export const PAX = {
  colour: [0.72, 0.14, 0.1] as Rgb, d: 0.45, w: 0.3,
  feet: [[-4.2, -2.4], [3.6, -3.0], [0.4, 4.4]] as [number, number][], apex: [0.6, 10.5, -0.4] as V3,
  cross: [[-5.5, 8.2, 1.8], [6.4, 12.4, -2.6]] as [V3, V3], hang: 3.2,
}
export function diSuveroPaxJerusalemme(out: MeshBuilder, fit: Fit): void {
  const P = PAX, g = ground(fit)
  for (const [x, z] of P.feet) {
    const y = g(x, z)
    ibeam(out, [x, y - 0.3, z], P.apex, P.d, P.w, P.colour)
    box(out, x, y + 0.05, z, 0.5, 0.1, 0.5, [0.3, 0.3, 0.3], surfaceTag('metal'))
  }
  ibeam(out, P.cross[0], P.cross[1], P.d, P.w, P.colour)
  const e = P.cross[1]
  strut(out, e, [e[0], e[1] - P.hang * 0.4, e[2]], 0.05, 0.05, [0.2, 0.2, 0.2], surfaceTag('metal'))
  ibeam(out, [e[0] - 1.2, e[1] - P.hang * 0.4, e[2] + 0.5], [e[0] + 0.8, e[1] - P.hang, e[2] - 0.3], P.d * 0.8, P.w, P.colour)
}

/** FOUNTAIN OF THE FOUR SEASONS (François Stahly, 1971; n8722065771, Sydney Walton Square): four tall cast-bronze columns
 * of stacked, swelling forms standing in a square pool amid a labyrinth of low granite blocks. Column height ~5.5 m
 * (one secondary source); pool and blocks estimated. */
export const STAHLY = {
  pool: 6.5, rim: 0.45, rimT: 0.45, colH: 5.5, colR: 0.55, cols: [[-2.0, -1.6], [1.8, -2.2], [2.2, 1.7], [-1.6, 2.1]] as [number, number][],
  blocks: 14, blockH: [0.3, 0.9] as [number, number], bronze: [0.24, 0.2, 0.14] as Rgb,
}
export function stahlyFourSeasons(out: MeshBuilder, fit: Fit): void {
  const P = STAHLY, g = ground(fit), y0 = g(0, 0), gr = surfaceTag('granite'), GR: Rgb = [0.6, 0.58, 0.55]
  // the pool's rim
  for (const [x, z, hx, hz] of [[0, P.pool, P.pool + P.rimT, P.rimT / 2], [0, -P.pool, P.pool + P.rimT, P.rimT / 2], [P.pool, 0, P.rimT / 2, P.pool], [-P.pool, 0, P.rimT / 2, P.pool]]) {
    box(out, x, y0 + P.rim / 2 - 0.25, z, hx, P.rim / 2 + 0.25, hz, GR, gr)
  }
  box(out, 0, y0 - 0.3, 0, P.pool, 0.2, P.pool, [0.3, 0.32, 0.32], gr)
  const ring = [{ x: -P.pool, z: -P.pool }, { x: P.pool, z: -P.pool }, { x: P.pool, z: P.pool }, { x: -P.pool, z: P.pool }]
  out.water.push({ kind: 'pool', ring, y: y0 + P.rim * 0.6, colour: [0.24, 0.34, 0.36] })
  // the labyrinth: low granite blocks standing out of the water
  for (let k = 0; k < P.blocks; k++) {
    const u = ((k * 0.618) % 1) * 2 - 1, v = ((k * 0.414 + 0.3) % 1) * 2 - 1
    const h = P.blockH[0] + ((k * 0.29) % 1) * (P.blockH[1] - P.blockH[0])
    box(out, u * (P.pool - 1), y0 + h / 2, v * (P.pool - 1), 0.4 + (k % 3) * 0.3, h / 2 + 0.3, 0.4 + ((k + 1) % 3) * 0.25, GR, gr)
  }
  // the four columns: stacked swelling lobes, each a little turned
  for (const [i, [x, z]] of P.cols.entries()) {
    const prof: [number, number][] = [], n = 7
    for (let k = 0; k <= n * 2; k++) {
      const t = k / (n * 2), lobe = k % 2 === 0 ? 0.65 : 1 + 0.25 * Math.sin(i + k)
      prof.push([Math.max(0.05, P.colR * lobe * (1 - 0.3 * t)), y0 + t * P.colH])
    }
    prof.push([0.02, y0 + P.colH + 0.15])
    lathe(out, x, z, prof, 10, P.bronze, surfaceTag('metal'), { phase: i })
    out.water.push({ kind: 'jet', at: [x, y0 + P.colH * 0.8, z], v: [0.6 * Math.sign(-x), 0.4, 0.6 * Math.sign(-z)], width: 0.1, spread: 0.3 })
  }
}

/** DRAWN STONE (Andy Goldsworthy, 2005; w705003094, 32 m): a long crack running through the de Young's sandstone entry
 * paving and splitting the boulders it meets, which serve as seats. Drawn as a sandstone strip with a dark meandering
 * crack and four split stones along it; runs along local x (the entry turns it). */
export const DRAWN = { len: 32, width: 2.4, crack: 0.05, wiggle: 0.35, stones: [-11, -3, 6, 13] as number[], stoneR: 0.75 }
export function goldsworthyDrawnStone(out: MeshBuilder, fit: Fit): void {
  const P = DRAWN, g = ground(fit), sand: Rgb = [0.72, 0.64, 0.5], tag = surfaceTag('granite')
  const N = 32, seg = P.len / N
  let z0 = 0
  for (let i = 0; i < N; i++) {
    const x = -P.len / 2 + (i + 0.5) * seg, y = g(x, 0)
    box(out, x, y - 0.15, 0, seg / 2 + 0.01, 0.2, P.width / 2, sand, tag)
    const z1 = P.wiggle * Math.sin(i * 1.7) * Math.cos(i * 0.6)
    const a = Math.atan2(z1 - z0, seg)
    boxAlong(out, x, y + 0.055, (z0 + z1) / 2, seg / 2 / Math.cos(a) + 0.02, 0.005, P.crack, a, [0.12, 0.1, 0.09], tag)
    z0 = z1
  }
  // the split boulders: two halves apart across the crack
  for (const x of P.stones) {
    const y = g(x, 0)
    for (const s of [-1, 1]) lathe(out, x, s * 0.12 + s * P.stoneR * 0.5, [[P.stoneR * 0.55, y - 0.2], [P.stoneR * 0.6, y + 0.25], [P.stoneR * 0.4, y + 0.5], [0.05, y + 0.55]], 7, [0.66, 0.6, 0.48], surfaceTag('rock'), { phase: x })
  }
}

/** WOOD LINE (Andy Goldsworthy, 2011; n9443918151): eucalyptus trunks laid end to end in a sinuous line ~365 m along the
 * floor of a Presidio eucalyptus grove (Lovers' Lane). OSM has only a point, so the line's course is guessed: a wave
 * along local x centred on it (the entry turns it). */
export const WOODLINE = { len: 120, amp: 2.2, wave: 18, logR: 0.28, logL: 3.5, colour: [0.45, 0.4, 0.34] as Rgb }
export function goldsworthyWoodLine(out: MeshBuilder, fit: Fit): void {
  const P = WOODLINE, g = ground(fit), N = Math.round(P.len / P.logL)
  const at = (u: number): V3 => { const x = -P.len / 2 + u, z = P.amp * Math.sin((u / P.wave) * Math.PI * 2); return [x, g(x, z) + P.logR * 0.6, z] }
  for (let i = 0; i < N; i++) {
    const a = at(i * P.logL), b = at((i + 1) * P.logL - 0.05)
    strut(out, a, b, P.logR * 2, P.logR * 2, P.colour, surfaceTag('planks'))
  }
}

/** PIERCED MONOLITH WITH COLOUR (Barbara Hepworth, 1965; n6621497633): an upright carved stone slab with a round hole
 * through it, the hole's inside painted blue. Estimated 2.6 x 1.0 x 0.55 m on a low plinth. */
export const HEPWORTH = { h: 2.6, w: 1.0, t: 0.55, holeY: 1.75, holeR: 0.22, plinth: 0.2, stone: [0.82, 0.8, 0.74] as Rgb, paint: [0.25, 0.42, 0.7] as Rgb }
export function hepworthPiercedMonolith(out: MeshBuilder, fit: Fit): void {
  const P = HEPWORTH, y0 = ground(fit)(0, 0), st = surfaceTag('stucco')
  box(out, 0, y0 + P.plinth / 2 - 0.2, 0, P.w / 2 + 0.25, P.plinth / 2 + 0.2, P.t / 2 + 0.25, [0.5, 0.49, 0.47], surfaceTag('concrete'))
  const yb = y0 + P.plinth, hy = yb + P.holeY, r = P.holeR
  // the slab round the hole: below, above, and the two sides of the hole's band; its top rounded off in two steps
  box(out, 0, (yb + hy - r) / 2, 0, P.w / 2, (hy - r - yb) / 2, P.t / 2, P.stone, st)
  box(out, 0, (hy + r + yb + P.h - 0.2) / 2, 0, P.w / 2, (yb + P.h - 0.2 - hy - r) / 2, P.t / 2, P.stone, st)
  box(out, 0, yb + P.h - 0.1, 0, P.w / 2 - 0.12, 0.1, P.t / 2 - 0.04, P.stone, st)
  for (const s of [-1, 1]) box(out, s * (P.w / 4 + r / 2), hy, 0, (P.w / 2 - r) / 2, r, P.t / 2, P.stone, st)
  // the hole's painted lining (seen through it) and a dark core
  box(out, 0, hy, 0, r, r, P.t / 2 - 0.01, P.paint, surfaceTag('stucco'))
}

/** BEVERLY PEPPER's three cast-iron columns (n6621497649, 1981): tall rust-dark iron forms, each a tapering, slightly
 * leaning prism with a sloped cut top, in a row. Heights estimated 4–5.5 m. */
export const PEPPER = { cols: [[-1.6, 0, 4.4, 0.06], [0, 0.3, 5.4, -0.04], [1.6, -0.1, 4.8, 0.05]] as [number, number, number, number][], half: 0.32, colour: [0.27, 0.19, 0.14] as Rgb }
export function pepperIronColumns(out: MeshBuilder, fit: Fit): void {
  const P = PEPPER, g = ground(fit), m = surfaceTag('metal')
  for (const [x, z, h, lean] of P.cols) {
    const y = g(x, z)
    strut(out, [x, y - 0.3, z], [x + lean * h, y + h, z], P.half * 2, P.half * 1.4, P.colour, m)
    strut(out, [x + lean * h - 0.2, y + h, z], [x + lean * h + 0.25, y + h - 0.5, z], P.half * 1.2, P.half * 1.4, P.colour, m)
  }
}

/** ARTIFICIAL ROCK (Zhan Wang, 2005; n6621512002): a polished stainless-steel cast of a scholar's rock, pitted and lumpy,
 * on a dark stone base. A lumpy lathe stack with an offset bulge per course stands in for the rock; ~2.6 m. */
export const ZHAN = { h: 2.6, r: 0.75, courses: 12, sway: 0.32, overlap: 1.8, base: [1.3, 0.35] as [number, number], steel: [0.72, 0.74, 0.77] as Rgb }
export function zhanWangArtificialRock(out: MeshBuilder, fit: Fit): void {
  const P = ZHAN, y0 = ground(fit)(0, 0), m = surfaceTag('metal')
  prism(out, 0, 0, y0 - 0.2, y0 + P.base[1], P.base[0] / 2, 8, [0.22, 0.22, 0.23], surfaceTag('granite'))
  const yb = y0 + P.base[1], h = P.h / P.courses
  // (overlapping lumps, each taller than its course and pinched at both ends, so the stack reads as one knobbly mass;
  //  short lumps came out as a pile of discs)
  for (let k = 0; k < P.courses; k++) {
    const t = k / P.courses, ox = P.sway * Math.sin(k * 2.1), oz = P.sway * 0.8 * Math.cos(k * 1.3 + 0.5)
    const r = P.r * (0.5 + 0.5 * Math.sin(Math.PI * (t * 0.85 + 0.1))) * (0.7 + 0.6 * ((k * 0.618) % 1))
    const a = yb + k * h - h * (P.overlap - 1) / 2, b = a + h * P.overlap
    lathe(out, ox, oz, [[r * 0.35, a], [r * 0.9, a + (b - a) * 0.3], [r, a + (b - a) * 0.55], [r * 0.6, a + (b - a) * 0.85], [r * 0.15, b]], 9, P.steel, m, { phase: k * 0.7, capTop: true, capBottom: true })
  }
  box(out, 0, yb, 0, 0.3, 0.05, 0.3, P.steel, m)
}
