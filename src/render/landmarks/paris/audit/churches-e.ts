/**
 * Four more Paris churches of the coverage audit (docs/landmarks/MODEL-CHURCHES-E.md), each replacing a generic parisCivic:eglise.
 * Plans and heights from the IGN lidar MNS (2 m grid, read in each church's own frame) and Commons photographs
 * (docs/landmarks/refs/churches-e/); window counts, ornament and the hidden parts are guessed.
 *  - saintPierreDeMontrouge: Vaudremer's buff-stone neo-Romanesque church (1864-72), red-brick bands, a 58 m square tower over the porch.
 *  - saintGermainDeCharonne: the small medieval village church on its terrace, a 13th-c. tower with a red tile hip, a steep tiled nave.
 *  - saintAnneButteAuxCailles: Romano-Byzantine cream-stone front with an arcaded porch, a rose window, two scaled-cap towers, a lead dome.
 *  - saintMarguerite: the low white Faubourg church with a pedimented front, a presbytery block behind and a slate clock tower.
 * Frame of each: metres east/north of the OSM way's box centre; u along the nave toward the front (AXIS), v across (left of +u).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

type Kit = ReturnType<typeof churchKit>
type Tl = ReturnType<typeof tools>

/** a surface of revolution about (uc, vc): profile [radius, height] from bottom to top, n sides, courses alternate in tone */
function lathe(T: Tl, k: Kit, uc: number, vc: number, prof: [number, number][], n: number, col: Rgb, rot = 0, band = 0.05): void {
  for (let s = 0; s + 1 < prof.length; s++) {
    const [r0, h0] = prof[s], [r1, h1] = prof[s + 1]
    const c = band ? shade(col, s % 2 ? 1 + band : 1 - band) : col
    for (let i = 0; i < n; i++) {
      const a0 = rot + (i / n) * Math.PI * 2, a1 = rot + ((i + 1) / n) * Math.PI * 2, am = (a0 + a1) / 2
      const q = (a: number, r: number, h: number): V3 => k.P(uc + r * Math.cos(a), vc + r * Math.sin(a), h)
      const pts: V3[] = r1 < 1e-6 ? [q(a0, r0, h0), q(a1, r0, h0), q(am, 0, h1)] : [q(a0, r0, h0), q(a1, r0, h0), q(a1, r1, h1), q(a0, r1, h1)]
      const dh = h1 - h0, dr = r0 - r1
      T.poly(pts, c, [...k.en(Math.cos(am) * Math.max(dh, 0.02), Math.sin(am) * Math.max(dh, 0.02)), dr] as V3)
    }
  }
}
/** a hipped/pyramid roof over u0..u1 x v0..v1; a ridge along the long side when it is longer than wide */
function hip(T: Tl, k: Kit, u0: number, u1: number, v0: number, v1: number, h0: number, h1: number, col: Rgb, over = 0.3): void {
  const a = u0 - over, b = u1 + over, c = v0 - over, d = v1 + over
  const uc = (u0 + u1) / 2, vc = (v0 + v1) / 2
  const long = u1 - u0 > v1 - v0 ? 'u' : 'v'
  const hw = Math.min(u1 - u0, v1 - v0) / 2
  const R0: [number, number] = long === 'u' ? [u0 + hw, vc] : [uc, v0 + hw]
  const R1: [number, number] = long === 'u' ? [u1 - hw, vc] : [uc, v1 - hw]
  const rp = (r: [number, number]): V3 => k.P(r[0], r[1], h1)
  const e = (u: number, v: number): V3 => k.P(u, v, h0)
  if (long === 'u') {
    T.poly([e(a, c), e(b, c), rp(R1), rp(R0)], col, [...k.en(0, -1), 0.7] as V3)
    T.poly([e(b, d), e(a, d), rp(R0), rp(R1)], col, [...k.en(0, 1), 0.7] as V3)
    T.poly([e(b, c), e(b, d), rp(R1)], col, [...k.en(1, 0), 0.7] as V3)
    T.poly([e(a, d), e(a, c), rp(R0)], col, [...k.en(-1, 0), 0.7] as V3)
  } else {
    T.poly([e(b, c), e(b, d), rp(R1), rp(R0)], col, [...k.en(1, 0), 0.7] as V3)
    T.poly([e(a, d), e(a, c), rp(R0), rp(R1)], col, [...k.en(-1, 0), 0.7] as V3)
    T.poly([e(a, c), e(b, c), rp(R0)], col, [...k.en(0, -1), 0.7] as V3)
    T.poly([e(b, d), e(a, d), rp(R1)], col, [...k.en(0, 1), 0.7] as V3)
  }
}
/** a flat disc/polygon cap facing up */
export function capUV(T: Tl, k: Kit, uc: number, vc: number, r: number, n: number, h: number, col: Rgb, rot = 0): void {
  const pts: V3[] = Array.from({ length: n }, (_, i) => k.P(uc + r * Math.cos(rot + (i / n) * Math.PI * 2), vc + r * Math.sin(rot + (i / n) * Math.PI * 2), h))
  T.poly(pts, col, [0, 0, 1])
}
/** a window on a wall: frame + glass, round or pointed head */
function winK(k: Kit, kind: 'r' | 'p', trim: Rgb, glass: Rgb): (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number) => void {
  const f = kind === 'r' ? k.round : k.pointed
  return (u, v, nu, nv, t, y0, w, h) => {
    k.decal(u, v, nu, nv, 0.04, f(t, y0 - 0.15, w + 0.5, h + 0.3), trim)
    k.decal(u, v, nu, nv, 0.09, f(t, y0, w, h), glass)
  }
}
const rectDec = (t0: number, t1: number, y0: number, y1: number): [number, number][] => [[t0, y0], [t1, y0], [t1, y1], [t0, y1]]

// ══════════════════════════════════════════════════ SAINT-PIERRE DE MONTROUGE ══════════════════════════════════════════════════
const M_AXIS = -95.7                   // +u toward the front (south, place Victor-Basch); nave ridge at v = -4
const M_NV0 = -10, M_NV1 = 2           // nave walls
const M_AV0 = -15, M_AV1 = 8.5         // aisle outer walls
const M_UF = 30.5, M_UC = -4           // nave front wall; nave runs from the crossing at M_UC
const M_EAVE = 20, M_RIDGE = 23.6, M_AEAVE = 10.8, M_ACL = 14.2
const M_CR_U0 = -26, M_CR_U1 = -4, M_CR_V0 = -12, M_CR_V1 = 4, M_CR_EAVE = 26.5, M_CR_RIDGE = 32   // crossing block
const M_AR_EAVE = 19.4, M_AR_RIDGE = 23.4, M_AR_VL = -22.5, M_AR_VR = 21     // transept arms (outer faces)
const M_CH_U0 = -34, M_APSE_R = 7.5, M_APSE_H = 15.5                          // choir bay and apse
const M_TW_U0 = 31, M_TW_U1 = 40.5, M_TW_V0 = -9, M_TW_V1 = 1.5               // the front tower
const M_SH_H = 32.5, M_BEL_H = 40.2, M_SPIRE_H = 58.4
const M_STONE = '#cdb78a', M_TRIM = '#dccfae', M_BAND = '#a24b33', M_SLATE = '#585d66', M_GLASS = '#3a3d48', M_DARK = '#2a2622', M_DOOR = '#4b3426'
const M_OSM: P2[] = [[-18.3,32.9],[-17.3,32.7],[-17.4,32.3],[-10.5,31.4],[-10.4,31.9],[-9.7,31.7],[-9,37.5],[-7.2,38.8],[-4.9,38.8],[-3.3,36.8],[-3.3,36.5],[-2.8,36.5],[-2.8,38],[1.6,41],[4.2,40.7],[7.7,36.8],[7.4,35.1],[8,35],[8,35.4],[9.9,36.8],[12.5,36.5],[13.8,34.9],[13.1,28.9],[13.6,28.8],[13.6,28.3],[20.6,27.4],[20.7,27.9],[21.7,27.7],[20.9,21.6],[21.2,21.6],[20.8,18.4],[21.3,18.4],[22.8,17.2],[23.6,15],[23.3,12.9],[22.1,11.3],[20.2,10.3],[19.7,10.3],[19.3,7.1],[19.1,7],[18.4,1.2],[17.3,1.3],[17.3,1.9],[9.9,2.8],[7.9,-12.4],[5.7,-30],[6,-30.1],[5.9,-31.3],[1,-30.7],[0.9,-31.1],[0.4,-31.1],[0,-33.3],[-1.4,-33.1],[-2.3,-40.3],[-3.7,-40.1],[-3.8,-41],[-10.8,-40.3],[-10.7,-39.3],[-12.2,-39.2],[-11.3,-31.8],[-12.9,-31.6],[-12.6,-29.5],[-13,-29.4],[-12.9,-29],[-17.8,-28.4],[-17.6,-27.2],[-17.3,-27.3],[-13.2,5.7],[-20.7,6.6],[-20.7,6.2],[-21.8,6.4],[-21,12.4],[-21.3,12.4],[-20.8,15.6],[-21.3,15.7],[-22.8,16.8],[-23.6,18.9],[-23.4,20.8],[-21.8,22.9],[-20.3,23.6],[-19.7,23.6],[-19.3,26.8],[-19.1,26.8],[-18.3,32.9]]

export function saintPierreDeMontrouge(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(M_OSM, fit), T = tools(out, F)
  const stone = hex(M_STONE), trim = hex(M_TRIM), band = hex(M_BAND), slate = hex(M_SLATE), glass = hex(M_GLASS), dark = hex(M_DARK), door = hex(M_DOOR)
  const k = churchKit({ axisDeg: M_AXIS, T, roofC: slate, stone, trim, discN: 16, corniceH: 0.5, corniceOut: 0.3 })
  const { P, en, solid, decal, round, disc, cornice, ridge, gable } = k
  const win = winK(k, 'r', trim, glass)
  const nc = (M_NV0 + M_NV1) / 2, nh = (M_NV1 - M_NV0) / 2
  const redband = (u0: number, u1: number, v0: number, v1: number, y: number): void => solid(u0 - 0.3, u1 + 0.3, v0 - 0.3, v1 + 0.3, y - 0.5, y, band, band, 0)
  // aisles: low lean-to roofs against the clerestory
  for (const [va, vb, s] of [[M_AV0, M_NV0, -1], [M_NV1, M_AV1, 1]] as [number, number, 1 | -1][]) {
    solid(M_UC, M_UF, va, vb, 0, M_AEAVE, stone, null, 3)
    const vo = s > 0 ? vb : va, vi = s > 0 ? va : vb
    T.poly([P(M_UC, vo + s * 0.35, M_AEAVE), P(M_UF + 0.3, vo + s * 0.35, M_AEAVE), P(M_UF + 0.3, vi, M_ACL), P(M_UC, vi, M_ACL)], slate, [...en(0, s), 0.8] as V3)
    redband(M_UC, M_UF, va, vb, M_AEAVE + 0.1)
    for (let u = M_UC + 3; u < M_UF - 2; u += 3.6) win(u, vo, 0, s, 0, 3.2, 1.3, 4.8)
  }
  // nave: clerestory, red band under the eave, one slate gable
  solid(M_UC, M_UF, M_NV0, M_NV1, M_ACL - 0.5, M_EAVE, stone, null, 3)
  redband(M_UC, M_UF, M_NV0, M_NV1, M_EAVE)
  ridge('u', M_UC, M_UF - 0.2, nc, nh + 0.3, M_EAVE, M_RIDGE)
  for (let u = M_UC + 3; u < M_UF - 2; u += 3.6) for (const [v, s] of [[M_NV0, -1], [M_NV1, 1]] as [number, number][]) win(u, v, 0, s, 0, 15, 1.1, 3.2)
  // crossing block: tall, hipped
  solid(M_CR_U0, M_CR_U1, M_CR_V0, M_CR_V1, 0, M_CR_EAVE, stone, null, 3)
  redband(M_CR_U0, M_CR_U1, M_CR_V0, M_CR_V1, M_CR_EAVE)
  hip(T, k, M_CR_U0, M_CR_U1, M_CR_V0, M_CR_V1, M_CR_EAVE, M_CR_RIDGE, slate, 0.35)
  for (const [u, v, nu, nv, c0] of [[M_CR_U0, 0, -1, 0, -4], [M_CR_U1, 0, 1, 0, -4], [0, M_CR_V0, 0, -1, (M_CR_U0 + M_CR_U1) / 2], [0, M_CR_V1, 0, 1, (M_CR_U0 + M_CR_U1) / 2]] as [number, number, number, number, number][]) {
    const x = nu !== 0 ? u : c0, y = nu !== 0 ? c0 : v
    for (const d of [-2.4, 0, 2.4]) win(x, y, nu, nv, d, 20, 1.3, 4.6)
  }
  // transept arms: gabled across
  for (const [va, vb, s] of [[M_AR_VL, M_CR_V0, -1], [M_CR_V1, M_AR_VR, 1]] as [number, number, 1 | -1][]) {
    solid(M_CR_U0 + 0.5, M_CR_U1 + 4, va, vb, 0, M_AR_EAVE, stone, null, 3)
    redband(M_CR_U0 + 0.5, M_CR_U1 + 4, va, vb, M_AR_EAVE)
    const uc = (M_CR_U0 + 0.5 + M_CR_U1 + 4) / 2, uh = (M_CR_U1 + 4 - M_CR_U0 - 0.5) / 2
    ridge('v', va, vb, uc, uh + 0.3, M_AR_EAVE, M_AR_RIDGE)
    const vo = s > 0 ? vb : va
    gable('v', vo + s * 0.05, uc, uh + 0.3, M_AR_EAVE, M_AR_RIDGE, s, stone)
    win(uc, vo + s * 0.05, 0, s, 0, 6, 2.0, 7.2); win(uc, vo + s * 0.05, 0, s, -4.4, 5, 1.2, 4.8); win(uc, vo + s * 0.05, 0, s, 4.4, 5, 1.2, 4.8)
    decal(uc, vo + s * 0.05, 0, s, 0.08, disc(0, 16.6, 1.4), glass)
  }
  // choir bay and apse
  solid(M_CH_U0, M_CR_U0 + 0.3, M_NV0 + 0.5, M_NV1 - 0.5, 0, 19, stone, null, 3)
  ridge('u', M_CH_U0, M_CR_U0 + 0.3, nc, nh - 0.2, 19, 22.4)
  lathe(T, k, M_CH_U0, nc, [[M_APSE_R, 0], [M_APSE_R, M_APSE_H], [M_APSE_R + 0.3, M_APSE_H], [M_APSE_R + 0.3, M_APSE_H + 0.5], [0, 22]], 10, stone, Math.PI / 2 + 0.15, 0.0)
  // ── front: the tower over the porch, taking the buff stone, red bands and a pointed slate spire ──
  const tvc = (M_TW_V0 + M_TW_V1) / 2, thv = (M_TW_V1 - M_TW_V0) / 2, tuc = (M_TW_U0 + M_TW_U1) / 2, thu = (M_TW_U1 - M_TW_U0) / 2
  solid(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, 0, M_SH_H, stone, null, 2.4)
  for (const y of [6.4, 13.2, 21.5, 28.4]) solid(M_TW_U0 - 0.12, M_TW_U1 + 0.12, M_TW_V0 - 0.12, M_TW_V1 + 0.12, y - 0.3, y, band, band, 0)
  cornice(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, M_SH_H, 0.9, 0.35)
  solid(M_TW_U0 - 0.3, M_TW_U1 + 0.3, M_TW_V0 - 0.3, M_TW_V1 + 0.3, M_SH_H - 0.9, M_SH_H - 0.4, band, band, 0)
  // belfry stage: three round-arched openings a face, a red band, an overhanging eave
  solid(M_TW_U0 + 0.4, M_TW_U1 - 0.4, M_TW_V0 + 0.4, M_TW_V1 - 0.4, M_SH_H, M_BEL_H, shade(stone, 1.03), null, 2)
  for (const [u, v, nu, nv, half] of [[M_TW_U1 - 0.4, tvc, 1, 0, thv - 0.5], [M_TW_U0 + 0.4, tvc, -1, 0, thv - 0.5], [tuc, M_TW_V0 + 0.4, 0, -1, thu - 0.5], [tuc, M_TW_V1 - 0.4, 0, 1, thu - 0.5]] as [number, number, number, number, number][]) {
    for (const t of [-half * 0.55, 0, half * 0.55]) { decal(u, v, nu, nv, 0.04, round(t, M_SH_H + 0.9, 1.6, 6.6), trim); decal(u, v, nu, nv, 0.09, round(t, M_SH_H + 1.1, 1.1, 6.2), dark) }
  }
  solid(M_TW_U0 - 0.5, M_TW_U1 + 0.5, M_TW_V0 - 0.5, M_TW_V1 + 0.5, M_BEL_H - 0.7, M_BEL_H, band, band, 0)
  hip(T, k, M_TW_U0 - 0.3, M_TW_U1 + 0.3, M_TW_V0 - 0.3, M_TW_V1 + 0.3, M_BEL_H, M_SPIRE_H, hex('#4f545d'), 0.1)
  // shaft windows and the clock face
  const fu = M_TW_U1
  win(fu, tvc, 1, 0, -2.4, 15, 1.1, 4.4); win(fu, tvc, 1, 0, 2.4, 15, 1.1, 4.4)
  win(fu, tvc, 1, 0, 0, 22.5, 1.1, 4.2)
  decal(fu, tvc, 1, 0, 0.06, disc(0, 26.2, 1.1), trim); decal(fu, tvc, 1, 0, 0.1, disc(0, 26.2, 0.85), hex('#efe9d8'))
  // portal: a deep round arch, a gable on pilasters over it, a mosaic lunette
  decal(fu, tvc, 1, 0, 0.05, round(0, 0, 5.8, 8.6), shade(trim, 0.88))
  decal(fu, tvc, 1, 0, 0.1, round(0, 0, 4.6, 7.6), dark)
  decal(fu, tvc, 1, 0, 0.14, round(0, 0, 2.8, 5), door)
  decal(fu, tvc, 1, 0, 0.12, round(0, 5.2, 3.0, 2.2), hex('#b79a4e'))
  for (const s of [-1, 1]) solid(fu - 0.1, fu + 0.7, tvc + s * 3.4 - 0.5, tvc + s * 3.4 + 0.5, 0, 9.6, trim, trim, 0.5)
  T.poly([P(fu + 0.9, tvc - 4.2, 9.6), P(fu + 0.9, tvc + 4.2, 9.6), P(fu + 0.9, tvc, 12.4)], trim, [...en(1, 0), 0] as V3)
  solid(fu - 0.1, fu + 0.9, tvc - 4.2, tvc + 4.2, 9.2, 9.6, trim, trim, 0)
  for (let i = 0; i < 3; i++) solid(fu + 0.1 + i * 0.45, fu + 0.55 + i * 0.45, tvc - 3 - i * 0.3, tvc + 3 + i * 0.3, 0, 0.5 - i * 0.16, stone, trim, 0)
  // nave front wall beside the tower, with a gable and two aisle doors
  gable('u', M_UF + 0.05, nc, nh + 0.3, M_EAVE, M_RIDGE, 1)
  decal(M_UF + 0.05, nc, 1, 0, 0.1, disc(0, M_EAVE + 1.2, 1.3), glass)
}

// ══════════════════════════════════════════════════ SAINT-GERMAIN-DE-CHARONNE ══════════════════════════════════════════════════
const C_AXIS = -90                     // +u toward the south front (u = -north), +v = east; the nave runs along v
const C_NU0 = -9.5, C_NU1 = 0.3, C_NV0 = -15.5, C_NV1 = 10.5   // nave walls (u across, v along)
const C_EAVE = 7.2, C_RIDGE = 13.4
const C_AU1 = 8.8, C_AV0 = -3, C_AV1 = 11, C_AEAVE = 4.6, C_ACL = 7.4   // the south aisle
const C_TU0 = 2.8, C_TU1 = 9.6, C_TV0 = -12, C_TV1 = -4.8, C_TH = 15.6, C_TROOF = 23.6   // the 13th-c. tower
const C_STONE = '#b3a98f', C_TRIM = '#cfc6ad', C_TILE = '#8e4d3b', C_TILE2 = '#7a4638', C_DOOR = '#a3202d', C_GLASS = '#30343e'
const C_OSM: P2[] = [[13.5,-7.9],[17.4,-6.7],[16.8,-5.1],[18.2,-2.9],[17.3,0.1],[18.5,1.6],[17.9,2.2],[15.5,-0.8],[15.6,-1.7],[11.5,-3],[10.2,1.6],[11,1.9],[10.9,2.4],[10,2.2],[8.7,6.6],[9.5,6.9],[9.3,7.5],[8.5,7.3],[7.5,10.4],[8.3,10.7],[8.2,11.3],[7.3,11],[7.1,11.9],[2.1,10.6],[2.5,9.5],[-3.2,7.9],[-3.5,9],[-4.1,8.8],[-3.8,7.8],[-7.7,6.7],[-8,7.7],[-8.6,7.6],[-8.3,6.5],[-13.8,4.9],[-14.1,6],[-14.6,5.8],[-14.3,4.7],[-15.3,4.4],[-15.2,3.8],[-18.5,2.8],[-17.5,-0.2],[-15.4,0.4],[-15.3,0.1],[-13.4,0.5],[-10.9,-10.3],[-11.1,-11],[-10.9,-11.6],[-10.4,-11.6],[-10.5,-11.7],[-9.6,-11.4],[-9.9,-11],[-9.8,-10.7],[-6.9,-9.8],[-6.7,-10],[-6.2,-10.1],[-5.9,-10],[-5.7,-9.8],[-4.3,-9.3],[-3.7,-10.8],[-1.9,-10.6],[-1.5,-10.2],[-1.4,-9.5],[0.6,-8.8],[0.8,-9.1],[1.3,-8.9],[2.3,-11.9],[2.8,-11.8],[2.8,-11.6],[8.1,-9.8],[8.2,-9.9],[8.7,-9.7],[8.6,-9.5],[12.8,-8.2],[13,-8.3],[13.5,-8.1],[13.5,-7.9]]

export function saintGermainDeCharonne(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(C_OSM, fit), T = tools(out, F)
  const stone = hex(C_STONE), trim = hex(C_TRIM), tile = hex(C_TILE), tile2 = hex(C_TILE2), door = hex(C_DOOR), glass = hex(C_GLASS)
  const k = churchKit({ axisDeg: C_AXIS, T, roofC: tile, stone, trim, discN: 12, corniceH: 0.4, corniceOut: 0.2 })
  const { P, en, solid, decal, round, cornice, ridge, gable } = k
  const win = winK(k, 'r', trim, glass)
  const nc = (C_NU0 + C_NU1) / 2, nh = (C_NU1 - C_NU0) / 2
  // nave: rubble walls, a steep tiled gable along v, small round windows
  solid(C_NU0, C_NU1, C_NV0, C_NV1, 0, C_EAVE, stone, null, 4)
  cornice(C_NU0, C_NU1, C_NV0, C_NV1, C_EAVE, 0.4, 0.25)
  ridge('v', C_NV0, C_NV1, nc, nh + 0.3, C_EAVE, C_RIDGE, 0.5)
  gable('v', C_NV1 + 0.05, nc, nh + 0.3, C_EAVE, C_RIDGE, 1, stone)
  gable('v', C_NV0 - 0.05, nc, nh + 0.3, C_EAVE, C_RIDGE, -1, stone)
  for (let v = C_NV0 + 4; v < C_NV1 - 2; v += 4.4) { win(C_NU1, v, 1, 0, 0, 2.6, 1.0, 2.8); win(C_NU0 + 0.02, v, -1, 0, 0, 2.6, 1.0, 2.8) }
  // south aisle: a low lean-to of tile against the nave
  solid(C_NU1, C_AU1, C_AV0, C_AV1, 0, C_AEAVE, stone, null, 4)
  T.poly([P(C_NU1, C_AV0 - 0.3, C_ACL), P(C_NU1, C_AV1 + 0.3, C_ACL), P(C_AU1 + 0.3, C_AV1 + 0.3, C_AEAVE), P(C_AU1 + 0.3, C_AV0 - 0.3, C_AEAVE)], tile2, [...en(1, 0), 0.7] as V3)
  for (let v = C_AV0 + 2.5; v < C_AV1 - 1.5; v += 4) win(C_AU1, v, 1, 0, 0, 1.6, 1.0, 2.6)
  // tower: three stages, small slits, a clock, a four-sided tile hip
  const tvc = (C_TV0 + C_TV1) / 2, tuc = (C_TU0 + C_TU1) / 2
  solid(C_TU0, C_TU1, C_TV0, C_TV1, 0, C_TH, shade(stone, 0.96), null, 3.5)
  for (const y of [5.2, 10.2]) solid(C_TU0 - 0.1, C_TU1 + 0.1, C_TV0 - 0.1, C_TV1 + 0.1, y - 0.25, y, trim, trim, 0)
  cornice(C_TU0, C_TU1, C_TV0, C_TV1, C_TH, 0.5, 0.25)
  hip(T, k, C_TU0 - 0.2, C_TU1 + 0.2, C_TV0 - 0.2, C_TV1 + 0.2, C_TH, C_TROOF, tile, 0.25)
  for (const [u, v, nu, nv] of [[C_TU1, tvc, 1, 0], [tuc, C_TV0, 0, -1], [tuc, C_TV1, 0, 1], [C_TU0, tvc, -1, 0]] as [number, number, number, number][]) {
    win(u, v, nu, nv, 0, 11.2, 0.9, 3.3)
    decal(u, v, nu, nv, 0.06, [[-0.7, 6.4], [0.7, 6.4], [0.7, 7.8], [-0.7, 7.8]], trim)
  }
  decal(C_TU1, tvc, 1, 0, 0.1, [[-0.5, 6.6], [0.5, 6.6], [0.5, 7.6], [-0.5, 7.6]], hex('#e8e2cc'))
  // the classical portal against the tower's south face, a red double door under a triangular pediment, on a flight of steps
  const pu = C_TU1
  decal(pu, tvc, 1, 0, 0.06, round(0, 0, 3.2, 4.8), shade(trim, 0.9))
  decal(pu, tvc, 1, 0, 0.12, round(0, 0, 2.5, 4.2), door)
  solid(pu - 0.1, pu + 0.5, tvc - 2.2, tvc - 1.7, 0, 5, trim, trim, 0.5); solid(pu - 0.1, pu + 0.5, tvc + 1.7, tvc + 2.2, 0, 5, trim, trim, 0.5)
  T.poly([P(pu + 0.55, tvc - 2.5, 5), P(pu + 0.55, tvc + 2.5, 5), P(pu + 0.55, tvc, 6.4)], trim, [...en(1, 0), 0] as V3)
  for (let i = 0; i < 7; i++) solid(pu + 0.3 + i * 0.5, pu + 0.8 + i * 0.5, tvc - 3.2 - i * 0.25, tvc + 3.2 + i * 0.25, 0, 0.9 - i * 0.12, stone, trim, 0)
}

// ══════════════════════════════════════════════════ SAINTE-ANNE DE LA BUTTE-AUX-CAILLES ══════════════════════════════════════════════════
const A_AXIS = -62                      // +u toward the front (south-east, rue de Tolbiac); the nave centre line is v = A_VC
const A_VC = 5.5
const A_NH = 7.5                        // nave half width
const A_U0 = -23, A_UF = 30.5           // nave from the apse to the front wall
const A_EAVE = 24.6, A_RIDGE = 29
const A_AISLE_H = 16.5, A_AW = 6        // aisles
const A_CHAP_H = 11, A_CW = 4.6         // chapels
const A_TR_U0 = -12, A_TR_U1 = 0, A_TR_V0 = -13, A_TR_V1 = 24, A_TR_EAVE = 24.6, A_TR_RIDGE = 28
const A_DU = -6, A_DR = 7.6, A_DOME_Z = 25             // the crossing dome
const A_TW_U0 = 23.5, A_TW_U1 = 30.5, A_TW_HV = 3.6, A_TW_OFF = 9    // towers at A_VC ± A_TW_OFF
const A_SH_H = 31.5, A_BEL_H = 38.5, A_CAP_H = 48.5
const A_STONE = '#d9cba0', A_TRIM = '#e6dbb8', A_LEAD = '#6a6e76', A_GLASS = '#383c48', A_DARK = '#2a2823', A_DOOR = '#4a3a2c'
const A_OSM: P2[] = [[-27.5,-2.1],[-17.9,3.6],[-11.5,-7.1],[-9.3,-5.8],[3,-26.8],[2.5,-27.1],[3.4,-28.8],[4.7,-31],[6.7,-29.6],[6.9,-30.2],[7.5,-30.7],[8.4,-30.7],[9,-30],[9.7,-30.5],[16.8,-26.4],[16.2,-25.5],[22.2,-22.1],[22.7,-22.9],[28.3,-19.6],[30.1,-18.5],[29.4,-17.4],[30.1,-17.6],[30.6,-17.4],[30.9,-17],[31,-16.5],[30.9,-16.1],[30.3,-15.6],[32.9,-14.4],[30.2,-10.4],[29.8,-10.7],[17.6,10],[19.7,11.3],[13.4,22.2],[12.8,21.9],[7.7,31],[2,27.7],[1.9,27.9],[-13,19.1],[-17,16.8],[-16.8,16.6],[-32.9,7.2],[-27.5,-2.1]]

export function saintAnneButteAuxCailles(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(A_OSM, fit), T = tools(out, F)
  const stone = hex(A_STONE), trim = hex(A_TRIM), lead = hex(A_LEAD), glass = hex(A_GLASS), dark = hex(A_DARK), door = hex(A_DOOR)
  const k = churchKit({ axisDeg: A_AXIS, T, roofC: lead, stone, trim, discN: 16, corniceH: 0.5, corniceOut: 0.3 })
  const { P, en, solid, decal, round, disc, cornice, ridge, gable } = k
  const win = winK(k, 'r', trim, glass)
  const V0 = A_VC - A_NH, V1 = A_VC + A_NH
  // aisles and chapels: lean-to roofs of lead
  for (const s of [-1, 1]) {
    const vi = s > 0 ? V1 : V0, vA = vi + s * A_AW, vC = vA + s * A_CW
    solid(A_TR_U1, A_UF - 2, Math.min(vi, vA), Math.max(vi, vA), 0, A_AISLE_H, stone, null, 3)
    T.poly([P(A_TR_U1, vA + s * 0.3, A_AISLE_H), P(A_UF - 2, vA + s * 0.3, A_AISLE_H), P(A_UF - 2, vi, A_AISLE_H + 2.4), P(A_TR_U1, vi, A_AISLE_H + 2.4)], lead, [...en(0, s), 0.8] as V3)
    solid(A_TR_U1 + 2, A_UF - 8, Math.min(vA, vC), Math.max(vA, vC), 0, A_CHAP_H, stone, trim, 3)
    for (let u = A_TR_U1 + 5; u < A_UF - 10; u += 4.8) win(u, vC, 0, s, 0, 3, 1.5, 5.4)
    for (let u = A_TR_U1 + 3; u < A_UF - 4; u += 4.2) win(u, vA, 0, s, 0, 7.4, 1.2, 5.6)
  }
  // nave
  solid(A_U0, A_UF - 0.2, V0, V1, 0, A_EAVE, stone, null, 3)
  cornice(A_U0, A_UF - 0.2, V0, V1, A_EAVE, 0.7, 0.35)
  ridge('u', A_U0, A_UF - 0.4, A_VC, A_NH + 0.4, A_EAVE, A_RIDGE, 0.5)
  for (let u = A_U0 + 3; u < A_UF - 2; u += 4.2) if (u < A_TR_U0 - 1.5 || u > A_TR_U1 + 1.5) for (const [v, s] of [[V0, -1], [V1, 1]] as [number, number][]) win(u, v, 0, s, 0, 18.6, 1.5, 4.8)
  // transept
  solid(A_TR_U0, A_TR_U1, A_TR_V0, A_TR_V1, 0, A_TR_EAVE, stone, null, 3)
  cornice(A_TR_U0, A_TR_U1, A_TR_V0, A_TR_V1, A_TR_EAVE, 0.7, 0.35)
  const tuc = (A_TR_U0 + A_TR_U1) / 2, thu = (A_TR_U1 - A_TR_U0) / 2, tvc = (A_TR_V0 + A_TR_V1) / 2
  ridge('v', A_TR_V0, A_TR_V1, tuc, thu + 0.3, A_TR_EAVE, A_TR_RIDGE, 0.5)
  for (const [v, s] of [[A_TR_V0, -1], [A_TR_V1, 1]] as [number, 1 | -1][]) {
    gable('v', v + s * 0.05, tuc, thu + 0.3, A_TR_EAVE, A_TR_RIDGE, s, stone)
    win(tuc, v + s * 0.05, 0, s, 0, 8, 1.6, 8); win(tuc, v + s * 0.05, 0, s, -3.4, 8, 1.2, 6.5); win(tuc, v + s * 0.05, 0, s, 3.4, 8, 1.2, 6.5)
    decal(tuc, v + s * 0.05, 0, s, 0.08, disc(0, A_TR_EAVE + 0.4, 1.0), glass)
  }
  void tvc
  // apse
  lathe(T, k, A_U0, A_VC, [[A_NH - 0.5, 0], [A_NH - 0.5, 17.5], [A_NH + 0.3, 17.5], [A_NH + 0.3, 18.2], [0, 23.5]], 10, stone, Math.PI / 2 + 0.16, 0)
  // the crossing dome: a drum with windows, a ribbed lead dome, a lantern
  lathe(T, k, A_DU, A_VC, [[A_DR, A_DOME_Z - 0.5], [A_DR, A_DOME_Z + 5], [A_DR + 0.35, A_DOME_Z + 5], [A_DR + 0.35, A_DOME_Z + 5.7]], 16, stone, 0, 0.03)
  lathe(T, k, A_DU, A_VC, [[A_DR - 0.3, A_DOME_Z + 5.7], [A_DR - 0.5, A_DOME_Z + 7.5], [A_DR - 2, A_DOME_Z + 10.2], [A_DR - 4, A_DOME_Z + 12.2], [A_DR - 5.9, A_DOME_Z + 13.2], [1.4, A_DOME_Z + 14.2]], 16, lead, 0, 0.04)
  lathe(T, k, A_DU, A_VC, [[1.5, A_DOME_Z + 14.2], [1.5, A_DOME_Z + 17], [1.8, A_DOME_Z + 17.1], [0, A_DOME_Z + 20.4]], 8, lead, 0, 0.0)
  for (let i = 0; i < 8; i++) {
    const a = ((i + 0.5) / 8) * Math.PI * 2
    decal(A_DU + (A_DR + 0.4) * Math.cos(a), A_VC + (A_DR + 0.4) * Math.sin(a), Math.cos(a), Math.sin(a), 0.05, round(0, A_DOME_Z + 0.8, 1.5, 3.8), glass)
  }
  // ── front: an arcaded porch, a blind-arcade frieze, a rose window and two towers with scaled caps ──
  const FU = A_UF, fvc = A_VC + 0.5
  const FV0 = A_VC - A_TW_OFF - A_TW_HV, FV1 = A_VC + A_TW_OFF + A_TW_HV
  solid(FU - 5.2, FU + 0.3, FV0, FV1, 0, 13.4, stone, null, 3)      // the porch block, flat-roofed
  cornice(FU - 5.2, FU + 0.3, FV0, FV1, 13.4, 0.7, 0.35)
  for (let i = -5; i <= 5; i++) {   // arcade of the porch: round-headed bays with dark openings
    const t = A_VC - fvc + i * 2.2
    if (Math.abs(t) < 3.2) continue
    decal(FU + 0.3, fvc, 1, 0, 0.04, round(i * 2.2, 0.4, 1.6, 4.8), shade(trim, 0.92)); decal(FU + 0.3, fvc, 1, 0, 0.09, round(i * 2.2, 0.4, 1.2, 4.4), dark)
  }
  // the projecting gabled central portal
  solid(FU + 0.2, FU + 2.6, fvc - 3.4, fvc + 3.4, 0, 8.8, shade(stone, 1.02), trim, 1.4)
  T.poly([P(FU + 2.7, fvc - 3.9, 8.8), P(FU + 2.7, fvc + 3.9, 8.8), P(FU + 2.7, fvc, 12)], trim, [...en(1, 0), 0] as V3)
  solid(FU + 0.2, FU + 2.8, fvc - 3.9, fvc + 3.9, 8.6, 8.9, trim, trim, 0)
  decal(FU + 2.62, fvc, 1, 0, 0.04, round(0, 0, 4.6, 7.2), shade(trim, 0.88))
  decal(FU + 2.62, fvc, 1, 0, 0.09, round(0, 0, 3.6, 6.4), dark)
  decal(FU + 2.62, fvc, 1, 0, 0.13, round(0, 0, 2.2, 4.2), door)
  for (const s of [-1, 1]) solid(FU + 0.5, FU + 2.6, fvc + s * 3.4 - 0.35, fvc + s * 3.4 + 0.35, 0, 7.8, trim, trim, 0.4)
  // frieze of small round arches above the porch
  for (let i = -6; i <= 6; i++) decal(FU - 0.02, fvc, 1, 0, 0.05, round(i * 1.65, 14.2, 1.0, 2.0), shade(stone, 0.8))
  // central gable front above the porch: wall, rose, pediment
  solid(FU - 4.2, FU + 0.1, A_VC - A_TW_OFF + A_TW_HV, A_VC + A_TW_OFF - A_TW_HV, 13.4, 24.6, stone, null, 2.4)
  gable('u', FU + 0.12, A_VC, A_TW_OFF - A_TW_HV + 0.4, 24.6, 28.8, 1, stone)
  decal(FU + 0.12, A_VC, 1, 0, 0.05, disc(0, 19.6, 3.0), trim); decal(FU + 0.12, A_VC, 1, 0, 0.09, disc(0, 19.6, 2.5), glass); decal(FU + 0.12, A_VC, 1, 0, 0.13, disc(0, 19.6, 0.9), trim)
  // towers
  for (const s of [-1, 1]) {
    const tv = A_VC + s * A_TW_OFF, v0 = tv - A_TW_HV, v1 = tv + A_TW_HV
    solid(A_TW_U0, A_TW_U1 + 0.1, v0, v1, 12, A_SH_H, stone, null, 2.4)
    for (const y of [20, 31.2]) solid(A_TW_U0 - 0.15, A_TW_U1 + 0.25, v0 - 0.15, v1 + 0.15, y - 0.35, y, trim, trim, 0)
    cornice(A_TW_U0, A_TW_U1 + 0.1, v0, v1, A_SH_H, 0.8, 0.35)
    for (const d of [-1.3, 1.3]) { decal(A_TW_U1 + 0.1, tv, 1, 0, 0.05, round(d, 17.4, 1.5, 9.4), shade(trim, 0.9)); decal(A_TW_U1 + 0.1, tv, 1, 0, 0.09, round(d, 17.6, 1.1, 9), dark) }
    for (const [u, v, nu, nv] of [[A_TW_U0, tv, -1, 0], [(A_TW_U0 + A_TW_U1) / 2, v0, 0, -1], [(A_TW_U0 + A_TW_U1) / 2, v1, 0, 1]] as [number, number, number, number][])
      for (const d of [-1.3, 1.3]) { decal(u, v, nu, nv, 0.05, round(d, 17.4, 1.5, 9.4), shade(trim, 0.9)); decal(u, v, nu, nv, 0.09, round(d, 17.6, 1.1, 9), dark) }
    // corner pinnacles, an octagonal open belfry and a scaled lead cap with a lantern
    for (const [du, dv] of [[0.5, 0.5], [A_TW_U1 - A_TW_U0 - 0.5, 0.5], [0.5, 2 * A_TW_HV - 0.5], [A_TW_U1 - A_TW_U0 - 0.5, 2 * A_TW_HV - 0.5]]) {
      const pu = A_TW_U0 + du, pv = v0 + dv
      solid(pu - 0.4, pu + 0.4, pv - 0.4, pv + 0.4, A_SH_H, A_SH_H + 2.2, stone, trim, 0.5)
      lathe(T, k, pu, pv, [[0.45, A_SH_H + 2.2], [0, A_SH_H + 3.8]], 4, lead, 0.78, 0)
    }
    const bu = (A_TW_U0 + A_TW_U1) / 2
    lathe(T, k, bu, tv, [[3.1, A_SH_H], [3.1, A_BEL_H - 0.4], [3.5, A_BEL_H - 0.4], [3.5, A_BEL_H]], 8, shade(stone, 1.02), 0.3927, 0.02)
    for (let i = 0; i < 8; i++) {
      const a = 0.3927 + ((i + 0.5) / 8) * Math.PI * 2
      decal(bu + 3.15 * Math.cos(a), tv + 3.15 * Math.sin(a), Math.cos(a), Math.sin(a), 0.05, round(0, A_SH_H + 0.8, 1.4, 5.2), dark)
    }
    lathe(T, k, bu, tv, [[3.6, A_BEL_H], [3.5, A_BEL_H + 1.4], [2.7, A_BEL_H + 3.2], [1.8, A_BEL_H + 5.2], [1.1, A_BEL_H + 7.2], [0.9, A_CAP_H - 0.8]], 8, lead, 0.3927, 0.06)
    lathe(T, k, bu, tv, [[0.9, A_CAP_H - 0.8], [0.9, A_CAP_H], [0.3, A_CAP_H + 1.4]], 6, shade(trim, 0.9), 0, 0)
  }
  void door
}

// ══════════════════════════════════════════════════ SAINTE-MARGUERITE ══════════════════════════════════════════════════
const G_AXIS = 202.4                    // +u toward the front (west-south-west, rue Saint-Bernard)
const G_UF = 29.7, G_UB = -1            // church block: front wall to the presbytery wall
const G_V0 = -11, G_V1 = 13.6, G_NV0 = -3.5, G_NV1 = 8.5       // church block width; the nave inside it
const G_AEAVE = 8.8, G_EAVE = 9.8, G_RIDGE = 13
const G_P_U0 = -25, G_P_V0 = -5, G_P_V1 = 9.6, G_P_EAVE = 19, G_P_RIDGE = 22   // the tall presbytery block behind
const G_W1_U0 = -18, G_W1_V0 = -20, G_W1_V1 = -5, G_W_H = 10                   // wing on the left
const G_W2_U0 = -24, G_W2_V0 = 9.6, G_W2_V1 = 28, G_W2_U1 = 0, G_W2_H = 10.4  // wing on the right
const G_TW_U = -12, G_TW_V = 12.5, G_TW_W = 4.4, G_TW_SH = 27, G_TW_TOP = 31.2     // the slate clock tower
const G_WALL = '#e6dfcb', G_TRIM = '#efe9d6', G_SLATE = '#5a5e66', G_ROOF = '#68696f', G_GLASS = '#343842', G_DARK = '#27252a', G_STONE = '#cbbf9f'
const G_OSM: P2[] = [[11.2,25.9],[16,11.6],[22,13.6],[22.6,11.7],[23.2,9.7],[23.4,9.8],[26.8,0.7],[26.5,0.6],[31.7,-14.7],[26.3,-16.5],[23.7,-9.4],[21.7,-10.2],[24.8,-18.4],[27.6,-17.4],[28.2,-19.1],[10.7,-26.2],[7,-16.2],[3.9,-17.4],[3.2,-15.6],[2.5,-14],[-22.3,-23.9],[-23.6,-20.6],[-23.9,-20.8],[-24.4,-19.7],[-24,-19.5],[-24.7,-17.9],[-25,-18],[-25.4,-17],[-25.1,-16.9],[-26.1,-14.4],[-26.8,-12.5],[-27.1,-12.6],[-27.5,-11.7],[-27.2,-11.5],[-27.8,-9.9],[-28.1,-10],[-28.5,-9],[-28.2,-8.9],[-29.6,-5.5],[-31.7,-1.1],[-25.2,1.2],[-24.1,1.7],[-23.4,-0.2],[-22.3,-3.3],[-17.2,-1.2],[-14.9,-0.3],[-13.1,0.4],[-10.9,1.3],[-1.2,5],[-6.4,18.7],[1.9,21.9],[1.8,22.2],[4.1,23.1],[3.6,24.4],[8.3,26.2],[8.8,24.9],[11.2,25.9]]

export function saintMarguerite(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(G_OSM, fit), T = tools(out, F)
  const wall = hex(G_WALL), trim = hex(G_TRIM), slate = hex(G_SLATE), roof = hex(G_ROOF), glass = hex(G_GLASS), dark = hex(G_DARK), stone = hex(G_STONE)
  const k = churchKit({ axisDeg: G_AXIS, T, roofC: roof, stone: wall, trim, discN: 12, corniceH: 0.45, corniceOut: 0.25 })
  const { P, en, solid, decal, round, disc, cornice, ridge, gable } = k
  const nc = (G_NV0 + G_NV1) / 2, nh = (G_NV1 - G_NV0) / 2
  // the church: a low white block, the nave under one gable, the aisles under flat slate roofs
  solid(G_UB, G_UF, G_V0, G_V1, 0, G_AEAVE, wall, null, 2.6)
  solid(G_UB, G_UF, G_NV0, G_NV1, G_AEAVE - 0.5, G_EAVE, wall, null, 2.6)
  cornice(G_UB, G_UF, G_NV0, G_NV1, G_EAVE, 0.45, 0.3)
  for (const s of [-1, 1]) {
    const vo = s > 0 ? G_V1 : G_V0, vi = s > 0 ? G_NV1 : G_NV0
    T.poly([P(G_UB, vo + s * 0.25, G_AEAVE), P(G_UF, vo + s * 0.25, G_AEAVE), P(G_UF, vi, G_AEAVE + 1.3), P(G_UB, vi, G_AEAVE + 1.3)], slate, [...en(0, s), 0.8] as V3)
    cornice(G_UB, G_UF, s > 0 ? vo - 0.1 : vo, s > 0 ? vo : vo + 0.1, G_AEAVE, 0.4, 0.2)
    for (let u = G_UB + 4; u < G_UF - 3; u += 5) { decal(u, vo, 0, s, 0.05, round(0, 3.0, 1.5, 3.4), shade(trim, 0.95)); decal(u, vo, 0, s, 0.09, round(0, 3.2, 1.1, 3), glass) }
  }
  ridge('u', G_UB, G_UF - 0.1, nc, nh + 0.4, G_EAVE, G_RIDGE, 0.4)
  // the front: a Greek pediment on pilasters, a round door, oculi in the flanks
  const fvc = nc
  gable('u', G_UF + 0.05, nc, nh + 0.5, G_EAVE, G_RIDGE + 0.5, 1, stone)
  solid(G_UF - 0.1, G_UF + 0.4, G_V0, G_V1, 0, G_AEAVE + 0.6, shade(wall, 1.02), null, 2.6)
  solid(G_UF - 0.1, G_UF + 0.4, G_NV0, G_NV1, G_AEAVE, G_EAVE + 0.1, shade(wall, 1.02), null, 2.6)
  for (const v of [G_V0 + 0.7, G_NV0, G_NV1, G_V1 - 0.7]) solid(G_UF - 0.1, G_UF + 0.6, v - 0.45, v + 0.45, 0, G_EAVE, trim, trim, 0.4)
  solid(G_UF - 0.2, G_UF + 0.7, G_NV0 - 0.6, G_NV1 + 0.6, G_EAVE, G_EAVE + 0.55, trim, trim, 0)
  decal(G_UF + 0.4, fvc, 1, 0, 0.05, round(0, 0, 3.0, 5.2), shade(trim, 0.88)); decal(G_UF + 0.4, fvc, 1, 0, 0.1, round(0, 0, 2.2, 4.6), hex('#4a3b2e'))
  for (const s of [-1, 1]) { const v = s > 0 ? (G_NV1 + G_V1) / 2 : (G_NV0 + G_V0) / 2; decal(G_UF + 0.4, v, 1, 0, 0.06, disc(0, 4.6, 0.8), trim); decal(G_UF + 0.4, v, 1, 0, 0.1, disc(0, 4.6, 0.55), dark) }
  decal(G_UF + 0.06, fvc, 1, 0, 0.1, disc(0, G_EAVE + 1.6, 0.5), dark)
  // the presbytery and wings behind: plain white walls, rows of shuttered windows, slate roofs
  const block = (u0: number, u1: number, v0: number, v1: number, h: number, hr: number | null, rows: number[]): void => {
    solid(u0, u1, v0, v1, 0, h, wall, null, 2.6)
    cornice(u0, u1, v0, v1, h, 0.45, 0.3)
    if (hr !== null) hip(T, k, u0, u1, v0, v1, h, hr, slate, 0.3)
    else T.poly([P(u0, v0, h + 0.15), P(u1, v0, h + 0.15), P(u1, v1, h + 0.15), P(u0, v1, h + 0.15)], slate, [0, 0, 1])
    for (const [vv, s, uu0, uu1] of [[v0, -1, u0, u1], [v1, 1, u0, u1]] as [number, number, number, number][])
      for (let u = uu0 + 2; u < uu1 - 1; u += 3.2) for (const y of rows) { decal(u, vv, 0, s, 0.04, round(0, y, 1.1, 2.0), shade(trim, 0.9)); decal(u, vv, 0, s, 0.08, round(0, y + 0.1, 0.8, 1.8), glass) }
  }
  block(G_P_U0, G_UB + 0.2, G_P_V0, G_P_V1, G_P_EAVE, G_P_RIDGE, [3, 6.4, 9.8, 13.2, 16.2])
  block(G_W1_U0, G_UB + 0.2, G_W1_V0, G_W1_V1, G_W_H, null, [2.6, 6])
  block(G_W2_U0, G_W2_U1, G_W2_V0, G_W2_V1, G_W2_H, null, [2.6, 6])
  // the clock tower: a white base, a slate-clad shaft with a clock and louvres, an open cupola with a cross
  const tu0 = G_TW_U - G_TW_W / 2, tu1 = G_TW_U + G_TW_W / 2, tv0 = G_TW_V - G_TW_W / 2, tv1 = G_TW_V + G_TW_W / 2
  solid(tu0, tu1, tv0, tv1, G_P_EAVE - 3, 23.2, wall, null, 2)
  cornice(tu0, tu1, tv0, tv1, 23.2, 0.5, 0.3)
  solid(tu0 + 0.2, tu1 - 0.2, tv0 + 0.2, tv1 - 0.2, 23.2, G_TW_SH, slate, null, 0.5)
  cornice(tu0 + 0.2, tu1 - 0.2, tv0 + 0.2, tv1 - 0.2, G_TW_SH, 0.7, 0.35)
  for (const [u, v, nu, nv] of [[tu1 - 0.2, G_TW_V, 1, 0], [tu0 + 0.2, G_TW_V, -1, 0], [G_TW_U, tv0 + 0.2, 0, -1], [G_TW_U, tv1 - 0.2, 0, 1]] as [number, number, number, number][]) {
    decal(u, v, nu, nv, 0.05, disc(0, 25.6, 1.0), trim); decal(u, v, nu, nv, 0.09, disc(0, 25.6, 0.8), hex('#ece6d6'))
    for (let i = 0; i < 4; i++) decal(u, v, nu, nv, 0.06, rectDec(-0.8, 0.8, 23.9 + i * 0.0 - 0.0 - 0.0, 24.0), dark)
  }
  solid(G_TW_U - 1.1, G_TW_U + 1.1, G_TW_V - 1.1, G_TW_V + 1.1, G_TW_SH, G_TW_SH + 1.7, wall, trim, 0.4)
  for (const [du, dv] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) solid(G_TW_U + du * 1.0 - 0.15, G_TW_U + du * 1.0 + 0.15, G_TW_V + dv * 1.0 - 0.15, G_TW_V + dv * 1.0 + 0.15, G_TW_SH + 1.7, G_TW_SH + 3.4, trim, trim, 0)
  solid(G_TW_U - 1.3, G_TW_U + 1.3, G_TW_V - 1.3, G_TW_V + 1.3, G_TW_SH + 3.4, G_TW_SH + 3.7, slate, slate, 0)
  solid(G_TW_U - 0.05, G_TW_U + 0.05, G_TW_V - 0.05, G_TW_V + 0.05, G_TW_SH + 3.7, G_TW_TOP + 1.6, dark, dark, 0)
  solid(G_TW_U - 0.45, G_TW_U + 0.45, G_TW_V - 0.04, G_TW_V + 0.04, G_TW_TOP + 0.6, G_TW_TOP + 0.75, dark, dark, 0)
}
