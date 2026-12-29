/**
 * San Francisco's small MEMORIALS (SF_MINOR_MONUMENTS.md section C, 2026-12-12), procedural, one builder each. Positions
 * are OSM's (public/landmarks/san-francisco/monuments-minor.json). Few dimensions are published: everything here is
 * estimated from photographs and general descriptions and kept in the tunable tables below; each entry's note says so.
 * Frame: +x east, +z north before the entry's rotateDeg; every part stands on the ground under it (fit.groundAt: the
 * model's base is 0.5 m under the lowest ground of its footprint, so y 0 would bury a low memorial).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, prism, strut, type Rgb } from '../../../models.ts'
import { boxAlong } from '../../parts.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

const GRANITE: Rgb = [0.62, 0.61, 0.58]
const GRANITE_PALE: Rgb = [0.74, 0.72, 0.68]
const GRANITE_DARK: Rgb = [0.2, 0.2, 0.21]
const CONCRETE: Rgb = [0.66, 0.65, 0.62]
const BRONZE: Rgb = [0.2, 0.22, 0.18]
const NAVY_GREY: Rgb = [0.48, 0.5, 0.52]
const WOOD: Rgb = [0.36, 0.25, 0.16]

const ground = (fit: Fit) => (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0.5

/** a bell (bronze, mouth down) hung with its crown at y, `h` tall, mouth radius `r` */
function bell(out: MeshBuilder, x: number, y: number, z: number, h: number, r: number, c: Rgb = BRONZE): void {
  const p: [number, number][] = [[r, 0], [r * 0.93, 0.08 * h], [r * 0.7, 0.3 * h], [r * 0.6, 0.6 * h], [r * 0.58, 0.85 * h], [r * 0.45, 0.97 * h], [0.02, h]]
  lathe(out, x, z, p.map(([a, b]) => [a, y - h + b] as [number, number]), 16, c, surfaceTag('metal'), { capBottom: true })
  prism(out, x, z, y, y + 0.08 * h, 0.12 * r, 6, c, surfaceTag('metal'))
}

/** USS SAN FRANCISCO MEMORIAL (Lands End, n358803480): the shell-holed bridge wings of the cruiser, upright on a granite
 * base, aimed along the great circle to Guadalcanal; granite plaques; a flagpole. Sizes from photos. */
export const USS_SF = { baseL: 9, baseW: 2.6, baseH: 0.45, wingL: 4.2, wingH: 1.9, wingT: 0.06, wingSplay: 0.18, wingGap: 0.6, holes: 7, pole: 12, plaqueX: 3.5 }
export function ussSanFranciscoMemorial(out: MeshBuilder, fit: Fit): void {
  const P = USS_SF, g = ground(fit), y0 = g(0, 0), gr = surfaceTag('granite'), m = surfaceTag('metal')
  box(out, 0, y0 + P.baseH / 2 - 0.3, 0, P.baseL / 2, P.baseH / 2 + 0.3, P.baseW / 2, GRANITE, gr)
  const yt = y0 + P.baseH
  for (const s of [-1, 1]) {
    // each wing: a bulwark plate leaning back a little, splayed off the axis, its top a heavy rail
    const cx = s * (P.wingGap / 2 + P.wingL / 2)
    boxAlong(out, cx, yt + P.wingH / 2, 0, P.wingL / 2, P.wingH / 2, P.wingT, s * P.wingSplay, NAVY_GREY, m)
    boxAlong(out, cx, yt + P.wingH + 0.05, 0, P.wingL / 2 + 0.05, 0.05, 0.14, s * P.wingSplay, NAVY_GREY, m)
    // the shell holes: dark patches through the plate
    for (let k = 0; k < P.holes; k++) {
      const u = ((k * 0.618) % 1 - 0.5) * P.wingL * 0.8, v = 0.35 + ((k * 0.37) % 0.5) * P.wingH
      boxAlong(out, cx + u * Math.cos(s * P.wingSplay), yt + v, -u * Math.sin(s * P.wingSplay), 0.13, 0.11, P.wingT + 0.01, s * P.wingSplay, [0.08, 0.08, 0.09], m)
    }
  }
  // granite plaques either end, sloped tops
  for (const s of [-1, 1]) box(out, s * P.plaqueX, yt + 0.35, P.baseW / 2 + 0.6, 0.55, 0.35 + (yt - g(s * P.plaqueX, P.baseW / 2 + 0.6)) / 2, 0.2, GRANITE_DARK, gr)
  prism(out, 0, -P.baseW / 2 - 1.2, g(0, -P.baseW / 2 - 1.2) - 0.3, g(0, -P.baseW / 2 - 1.2) + P.pole, 0.07, 8, [0.9, 0.9, 0.9], m, 0.05)
}

/** WORLD WAR II MEMORIAL (West Coast Memorial to the Missing, Presidio, n281555367): a long curved granite wall naming the
 * 413 lost at sea, in a grove over Baker Beach; at its end Jean de Marco's Columbia on a pedestal (the figure as a plain
 * draped column-figure stand-in until a Modly model exists). Arc radius and length estimated from aerials. */
export const WWII = { r: 22, arc: 1.15, h: 3.2, t: 0.7, segs: 14, coping: 0.25, columbiaPed: [1.4, 1.4, 1.6] as [number, number, number], columbiaH: 4.2 }
export function westCoastMemorial(out: MeshBuilder, fit: Fit): void {
  const P = WWII, g = ground(fit), gr = surfaceTag('granite')
  // the wall's arc is centred on +z (the wall bows toward -z, its concave face north to the sea)
  const cz = P.r
  const pt = (a: number): [number, number] => [Math.sin(a) * P.r, cz - Math.cos(a) * P.r]
  for (let i = 0; i < P.segs; i++) {
    const a = -P.arc / 2 + (i + 0.5) * P.arc / P.segs
    const [x, z] = pt(a), half = P.r * P.arc / P.segs / 2 + 0.02, yb = g(x, z)
    boxAlong(out, x, yb - 0.4 + (P.h + 0.4) / 2, z, half, (P.h + 0.4) / 2, P.t / 2, -a, GRANITE_PALE, gr)
    boxAlong(out, x, yb + P.h + P.coping / 2, z, half, P.coping / 2, P.t / 2 + 0.08, -a, GRANITE, gr)
    // the names, as a darker band on the inner face
    const o = P.t / 2 + 0.01
    boxAlong(out, x - Math.sin(a) * o, yb + P.h * 0.55, z + Math.cos(a) * o, half - 0.05, P.h * 0.3, 0.01, -a, [0.55, 0.54, 0.51], gr)
  }
  // Columbia at the west end, on her pedestal
  const [ex, ez] = pt(-P.arc / 2 - 0.08), yb = g(ex, ez), [pw, pd, ph] = P.columbiaPed
  box(out, ex, yb - 0.3 + (ph + 0.3) / 2, ez, pw / 2, (ph + 0.3) / 2, pd / 2, GRANITE, gr)
  const yt = yb + ph
  lathe(out, ex, ez, [[0.45, yt], [0.42, yt + 0.4 * P.columbiaH], [0.3, yt + 0.75 * P.columbiaH], [0.22, yt + 0.8 * P.columbiaH], [0.16, yt + 0.92 * P.columbiaH], [0.02, yt + P.columbiaH]], 12, GRANITE_PALE, gr, { capBottom: true })
}

/** ROALD AMUNDSEN STELE (Golden Gate Park, by the Gjøa's old berth, n6453421870): a rough-hewn granite stone, 1930, with
 * its bronze plaque. Sizes estimated. */
export const AMUNDSEN = { w: 1.3, d: 0.55, h: 2.1, plaque: 0.5, base: 0.25 }
export function amundsenStele(out: MeshBuilder, fit: Fit): void {
  const P = AMUNDSEN, y0 = ground(fit)(0, 0), gr = surfaceTag('granite')
  box(out, 0, y0 - 0.2 + (P.base + 0.2) / 2, 0, P.w / 2 + 0.3, (P.base + 0.2) / 2, P.d / 2 + 0.3, GRANITE, gr)
  const yb = y0 + P.base
  // a slightly tapered, rough block: three courses, each a little narrower and shifted
  for (let k = 0; k < 3; k++) box(out, (k - 1) * 0.03, yb + P.h * (k + 0.5) / 3, 0, P.w / 2 * (1 - k * 0.06), P.h / 6, P.d / 2 * (1 - k * 0.05), [0.56 + k * 0.02, 0.55 + k * 0.02, 0.52], surfaceTag('rock'))
  box(out, 0, yb + P.h * 0.62, P.d / 2 + 0.01, P.plaque / 2, P.plaque * 0.65, 0.02, BRONZE, surfaceTag('metal'))
}

/** SAN FRANCISCO VETERANS MEMORIAL (War Memorial Court, w605977669, 16 m square-on): an octagon of low inscribed granite
 * walls round a paved floor, two granite pylons inside. Layout estimated from OSM's way and its two inner polygons. */
export const VETERANS = { apothem: 7.6, wallH: 0.75, wallT: 0.5, pylons: [[-0.9, 0.2], [0.9, -0.2]] as [number, number][], pylonW: 0.9, pylonH: 3.4, gaps: [0] }
export function veteransMemorial(out: MeshBuilder, fit: Fit): void {
  const P = VETERANS, g = ground(fit), y0 = g(0, 0), gr = surfaceTag('granite')
  box(out, 0, y0 - 0.25, 0, P.apothem, 0.3, P.apothem, [0.6, 0.59, 0.56], surfaceTag('concrete'))
  const side = 2 * P.apothem * Math.tan(Math.PI / 8)
  for (let k = 0; k < 8; k++) {
    if (P.gaps.includes(k)) continue               // the entry, on the south side
    const a = Math.PI + k * Math.PI / 4, x = Math.sin(a) * (P.apothem - P.wallT / 2), z = Math.cos(a) * (P.apothem - P.wallT / 2)
    boxAlong(out, x, y0 + P.wallH / 2 - 0.2, z, side / 2, P.wallH / 2 + 0.2, P.wallT / 2, a, GRANITE_PALE, gr)
    boxAlong(out, x, y0 + P.wallH + 0.05, z, side / 2, 0.05, P.wallT / 2 + 0.05, a, GRANITE, gr)
  }
  for (const [x, z] of P.pylons) {
    box(out, x, y0 + P.pylonH / 2 - 0.1, z, P.pylonW / 2, P.pylonH / 2 + 0.1, P.pylonW / 2, GRANITE, gr)
    box(out, x, y0 + P.pylonH + 0.05, z, P.pylonW / 2 + 0.06, 0.05, P.pylonW / 2 + 0.06, GRANITE_DARK, gr)
  }
}

/** KOREAN WAR MEMORIAL (Presidio, 2016, n8893626619): a curved black-granite wall with the inscriptions, a granite
 * plinth before it, on a paved round plaza with benches. All estimated. */
export const KOREAN = { plaza: 8, wallR: 6.5, arc: 1.6, wallH: 2.4, wallT: 0.4, segs: 10, plinth: [1.6, 0.9, 1.1] as [number, number, number] }
export function koreanWarMemorial(out: MeshBuilder, fit: Fit): void {
  const P = KOREAN, g = ground(fit), y0 = g(0, 0), gr = surfaceTag('granite')
  prism(out, 0, 0, y0 - 0.4, y0 + 0.06, P.plaza, 24, [0.68, 0.66, 0.62], surfaceTag('concrete'))
  for (let i = 0; i < P.segs; i++) {
    const a = -P.arc / 2 + (i + 0.5) * P.arc / P.segs, x = Math.sin(a) * P.wallR, z = Math.cos(a) * P.wallR
    boxAlong(out, x, y0 + P.wallH / 2, z, P.wallR * P.arc / P.segs / 2 + 0.02, P.wallH / 2, P.wallT / 2, a, GRANITE_DARK, gr)
  }
  const [pw, pd, ph] = P.plinth
  box(out, 0, y0 + ph / 2, P.wallR * 0.45, pw / 2, ph / 2, pd / 2, GRANITE_DARK, gr)
  for (const s of [-1, 1]) box(out, s * (P.plaza - 1.2), y0 + 0.23, -P.plaza * 0.3, 0.9, 0.04, 0.25, GRANITE, gr)
}

/** CIRCLE OF FRIENDS (National AIDS Memorial Grove, w1036241001, 11 m): a flagstone circle with the names cut into its
 * paving ring, boulders round its edge and one at its middle. */
export const CIRCLE = { r: 5.5, ring: 1.6, boulders: 9, boulderR: 0.55, centre: 0.8 }
export function circleOfFriends(out: MeshBuilder, fit: Fit): void {
  const P = CIRCLE, g = ground(fit), y0 = g(0, 0), rock = surfaceTag('rock')
  prism(out, 0, 0, y0 - 0.4, y0 + 0.05, P.r, 32, [0.6, 0.57, 0.52], surfaceTag('granite'))
  prism(out, 0, 0, y0 + 0.05, y0 + 0.06, P.r - 0.15, 32, [0.5, 0.48, 0.45], surfaceTag('granite'), P.r - 0.15)
  prism(out, 0, 0, y0 + 0.06, y0 + 0.07, P.r - P.ring, 32, [0.62, 0.59, 0.54], surfaceTag('granite'))
  for (let k = 0; k < P.boulders; k++) {
    const a = k * 2 * Math.PI / P.boulders + 0.3, x = Math.sin(a) * (P.r + 0.5), z = Math.cos(a) * (P.r + 0.5), s = 0.7 + ((k * 0.37) % 0.5)
    lathe(out, x, z, [[P.boulderR * s, g(x, z) - 0.2], [P.boulderR * s * 1.05, g(x, z) + 0.2 * s], [P.boulderR * s * 0.6, g(x, z) + 0.5 * s], [0.05, g(x, z) + 0.58 * s]], 7, [0.5, 0.49, 0.46], rock, { phase: k })
  }
  lathe(out, 0, 0, [[P.centre, y0], [P.centre * 1.05, y0 + 0.4], [P.centre * 0.7, y0 + 0.85], [0.05, y0 + 0.95]], 8, [0.42, 0.41, 0.4], rock)
}

/** VIGILANTE BELL (Presidio, n6816192425): the Committee of Vigilance's bell (Hooper, Boston, 1855), hung in a timber
 * frame on a concrete pad. Frame and bell sizes estimated. */
export const VIGILANTE = { bellH: 0.85, bellR: 0.5, postH: 2.6, span: 1.6, post: 0.2, pad: 1.4 }
export function vigilanteBell(out: MeshBuilder, fit: Fit): void {
  const P = VIGILANTE, y0 = ground(fit)(0, 0), w = surfaceTag('planks')
  box(out, 0, y0 - 0.15, 0, P.pad, 0.2, P.pad * 0.7, CONCRETE, surfaceTag('concrete'))
  for (const s of [-1, 1]) {
    strut(out, [s * (P.span / 2 + 0.25), y0 + 0.05, 0], [s * P.span / 2, y0 + P.postH, 0], P.post, P.post, WOOD, w)
    strut(out, [s * (P.span / 2 + 0.25), y0 + 0.05, -0.5], [s * P.span / 2, y0 + P.postH * 0.6, 0], P.post * 0.7, P.post * 0.7, WOOD, w)
    strut(out, [s * (P.span / 2 + 0.25), y0 + 0.05, 0.5], [s * P.span / 2, y0 + P.postH * 0.6, 0], P.post * 0.7, P.post * 0.7, WOOD, w)
  }
  box(out, 0, y0 + P.postH + 0.12, 0, P.span / 2 + 0.3, 0.13, 0.15, WOOD, w)
  bell(out, 0, y0 + P.postH - 0.05, 0, P.bellH, P.bellR)
}

/** MEXICO'S LIBERTY BELL (Dolores Park, n9756158393): a replica of the Dolores bell, hung in a stone arch on a pedestal
 * beside the Hidalgo statue. Sizes estimated. */
export const LIBERTY = { base: [2.2, 1.2, 0.9] as [number, number, number], pierW: 0.45, archH: 2.3, span: 1.5, bellH: 1.0, bellR: 0.58 }
export function mexicoLibertyBell(out: MeshBuilder, fit: Fit): void {
  const P = LIBERTY, y0 = ground(fit)(0, 0), gr = surfaceTag('granite'), [bw, bd, bh] = P.base
  box(out, 0, y0 - 0.3 + (bh + 0.3) / 2, 0, bw / 2, (bh + 0.3) / 2, bd / 2, GRANITE, gr)
  const yb = y0 + bh
  for (const s of [-1, 1]) box(out, s * (P.span / 2 + P.pierW / 2), yb + P.archH / 2, 0, P.pierW / 2, P.archH / 2, bd / 2 - 0.15, GRANITE_PALE, gr)
  box(out, 0, yb + P.archH + 0.25, 0, P.span / 2 + P.pierW, 0.25, bd / 2 - 0.1, GRANITE_PALE, gr)
  box(out, 0, yb + P.archH + 0.62, 0, 0.25, 0.12, bd / 2 - 0.2, GRANITE, gr)               // the little pediment block
  bell(out, 0, yb + P.archH, 0, P.bellH, P.bellR)
}
