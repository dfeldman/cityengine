/**
 * Three Paris parish churches of the coverage audit (docs/landmarks/MODEL-CHURCHES-C.md), each replacing a generic
 * parisCivic:eglise. Plans and heights are measured from the IGN lidar MNS (2 m grid read in each church's own frame) and
 * three Commons photographs apiece (docs/landmarks/refs/churches-c/); window and ornament counts are guessed.
 *  - saintNicolasDuChardonnet: 17th-c. Baroque-classical cross church, nave ridge ~25 m, a square belfry tower beside the front.
 *  - saintMedard: Gothic (15th-16th c.) nave, aisles, lower polygonal choir, a small stone belfry with a spire at the west end.
 *  - saintPierreDuGrosCaillou: Godde 1822-30, slate-roofed basilica behind a deep Tuscan portico, a square clock-belfry behind the pediment.
 * Frame of each: metres east/north of the OSM way's box centre; u along the nave toward the front (AXIS_DEG), v across (left of +u).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

type Kit = ReturnType<typeof churchKit>
type Tl = ReturnType<typeof tools>

/** a four-sided pyramid roof over u0..u1 x v0..v1, eave at h0, apex (uc, vc) at h1 */
function pyramid(T: Tl, k: Kit, u0: number, u1: number, v0: number, v1: number, h0: number, h1: number, col: Rgb, over = 0.3): void {
  const uc = (u0 + u1) / 2, vc = (v0 + v1) / 2, a = u0 - over, b = u1 + over, c = v0 - over, d = v1 + over
  const A = k.P(uc, vc, h1)
  const sides: [V3, V3, number, number][] = [
    [k.P(a, c, h0), k.P(b, c, h0), 0, -1], [k.P(b, c, h0), k.P(b, d, h0), 1, 0], [k.P(b, d, h0), k.P(a, d, h0), 0, 1], [k.P(a, d, h0), k.P(a, c, h0), -1, 0]]
  for (const [p, q, nu, nv] of sides) T.poly([p, q, A], col, [...k.en(nu, nv), 0.7] as V3)
}

// ══════════════════════════════════════════════════ SAINT-NICOLAS-DU-CHARDONNET ══════════════════════════════════════════════════
// axis: the front (rue des Bernardins side) toward SSW; v increases east-ish; the belfry stands at -v beside the aisle.
const N_AXIS = -104
const N_UF = 26                       // front wall
const N_NV0 = -2, N_NV1 = 10          // nave walls (v)
const N_AV0 = -8, N_AV1 = 16          // outer aisle walls
const N_EAVE = 19.5, N_RIDGE = 25.5, N_AEAVE = 9.5, N_ACLR = 13
const N_CHOIR_U = -18, N_CHOIR_EAVE = 17, N_CHOIR_RIDGE = 22
const N_TR_U0 = -6, N_TR_U1 = 6, N_TR_V0 = -10, N_TR_V1 = 15
const N_APSE_U = -31, N_APSE_H = 10.5
const N_TW_U0 = 14, N_TW_U1 = 21.5, N_TW_V0 = -15.5, N_TW_V1 = -8, N_TW_H = 25, N_TW_TOP = 30.5
const N_STONE = '#c6b79a', N_TRIM = '#d9ccb0', N_ROOF = '#5b5e66', N_GLASS = '#323b48', N_DOOR = '#5d3a2a', N_DARK = '#25262b'
const N_OSM: P2[] = [[2.1,-31.1],[-3.9,-30.8],[-7.8,-31.7],[-18.7,-26.1],[-20.2,-19],[-23.5,-15.7],[-20.9,-11.3],[-4.5,20.7],[-2.8,23.4],[0.6,26.9],[4.4,28.9],[9.1,29.7],[12.6,30],[14.9,30.8],[17.6,31.8],[19.1,30.3],[19.3,26.7],[18.9,25.2],[19.5,23.9],[21,23.6],[23.4,19.7],[24.2,16.3],[23.6,12.9],[22,8.5]]

export function saintNicolasDuChardonnet(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(N_OSM, fit), T = tools(out, F)
  const stone = hex(N_STONE), trim = hex(N_TRIM), roofC = hex(N_ROOF), glass = hex(N_GLASS), door = hex(N_DOOR), dark = hex(N_DARK)
  const k = churchKit({ axisDeg: N_AXIS, T, roofC, stone, trim, discN: 14, corniceH: 0.6, corniceOut: 0.3 })
  const { P, solid, decal, round, cornice, ridge, gable } = k
  const win = (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number): void => {
    decal(u, v, nu, nv, 0.04, round(t, y0 - 0.2, w + 0.6, h + 0.4), trim)
    decal(u, v, nu, nv, 0.09, round(t, y0, w, h), glass)
  }
  const nc = (N_NV0 + N_NV1) / 2, nh = (N_NV1 - N_NV0) / 2
  // aisles (lean-to slate to the nave wall) with arched windows
  for (const [va, vb, s] of [[N_AV0, N_NV0, -1], [N_NV1, N_AV1, 1]] as [number, number, 1 | -1][]) {
    solid(N_CHOIR_U, N_UF, va, vb, 0, N_AEAVE, stone, null, 3)
    const vo = s > 0 ? vb : va, vi = s > 0 ? va : vb
    T.poly([P(N_CHOIR_U - 0.3, vo + s * 0.4, N_AEAVE - 0.2), P(N_UF + 0.3, vo + s * 0.4, N_AEAVE - 0.2), P(N_UF + 0.3, vi, N_ACLR), P(N_CHOIR_U - 0.3, vi, N_ACLR)], roofC, [...k.en(0, s), 0.8] as V3)
    cornice(N_CHOIR_U, N_UF, s > 0 ? vb - 0.1 : va, s > 0 ? vb : va + 0.1, N_AEAVE, 0.5, 0.2)
    for (let u = N_CHOIR_U + 4; u < N_UF - 3; u += 5.6) if (Math.abs(u) > 8.5 || true) win(u, vo, 0, s, 0, 2.4, 1.6, 4.4)
  }
  // nave + choir (lower ridge) + transept, all slate gables
  solid(N_TR_U1, N_UF, N_NV0, N_NV1, N_ACLR - 0.5, N_EAVE, stone, null, 3)
  solid(N_CHOIR_U, N_TR_U0, N_NV0, N_NV1, N_ACLR - 0.5, N_CHOIR_EAVE, stone, null, 3)
  cornice(N_TR_U1, N_UF, N_NV0, N_NV1, N_EAVE, 0.55, 0.3); cornice(N_CHOIR_U, N_TR_U0, N_NV0, N_NV1, N_CHOIR_EAVE, 0.5, 0.3)
  ridge('u', N_TR_U1, N_UF, nc, nh + 0.3, N_EAVE, N_RIDGE); ridge('u', N_CHOIR_U, N_TR_U0, nc, nh + 0.3, N_CHOIR_EAVE, N_CHOIR_RIDGE)
  for (let u = N_TR_U1 + 3; u < N_UF - 3; u += 5.6) for (const [v, s] of [[N_NV0, -1], [N_NV1, 1]] as [number, number][]) win(u, v, 0, s, 0, 14.4, 1.5, 3.6)
  // transept: gabled across, ends with a pedimented window
  solid(N_TR_U0, N_TR_U1, N_TR_V0, N_TR_V1, 0, N_EAVE, stone, null, 3)
  cornice(N_TR_U0, N_TR_U1, N_TR_V0, N_TR_V1, N_EAVE, 0.55, 0.3)
  const tc = (N_TR_U0 + N_TR_U1) / 2, th = (N_TR_U1 - N_TR_U0) / 2
  ridge('v', N_TR_V0, N_TR_V1, tc, th + 0.3, N_EAVE, N_RIDGE)
  gable('v', N_TR_V0 - 0.3, tc, th + 0.3, N_EAVE, N_RIDGE, -1); gable('v', N_TR_V1 + 0.3, tc, th + 0.3, N_EAVE, N_RIDGE, 1)
  for (const [v, s] of [[N_TR_V0, -1], [N_TR_V1, 1]] as [number, number][]) { win(tc, v, 0, s, 0, 8.5, 2.0, 7); win(tc, v, 0, s, 0, 17.3, 1.4, 2.0) }
  // crossing lantern
  solid(-3, 3, nc - 3, nc + 3, N_RIDGE - 1, N_RIDGE + 2, stone, trim, 2)
  pyramid(T, k, -3, 3, nc - 3, nc + 3, N_RIDGE + 2, N_RIDGE + 5, roofC, 0.4)
  // apse: a low rounded chevet behind the choir
  solid(N_APSE_U, N_CHOIR_U + 0.5, nc - 6, nc + 6, 0, N_APSE_H, stone, hex('#8d8b86'), 3)
  cornice(N_APSE_U, N_CHOIR_U + 0.5, nc - 6, nc + 6, N_APSE_H, 0.5, 0.2)
  for (let u = N_APSE_U + 3; u < N_CHOIR_U; u += 4.5) for (const s of [-1, 1]) win(u, nc + s * 6, 0, s, 0, 3, 1.4, 4.4)
  // ── front: two-order Baroque facade ──
  gable('u', N_UF, nc, nh + 0.3, N_EAVE, N_RIDGE, 1)
  const fv0 = N_AV0, fv1 = N_AV1
  solid(N_UF - 0.2, N_UF + 0.5, fv0, fv1, 0, N_AEAVE + 0.4, stone, trim, 2)                      // lower order across nave and aisles
  solid(N_UF - 0.2, N_UF + 0.4, N_NV0 - 0.4, N_NV1 + 0.4, N_AEAVE, N_EAVE - 1.5, shade(stone, 1.02), trim, 2)  // upper order over the nave
  cornice(N_UF - 0.2, N_UF + 0.5, fv0, fv1, N_AEAVE + 0.4, 0.7, 0.35)
  for (let i = 0; i < 6; i++) { const v = fv0 + 0.9 + i * ((fv1 - fv0 - 1.8) / 5); solid(N_UF + 0.5, N_UF + 1.3, v - 0.45, v + 0.45, 0, N_AEAVE - 0.4, shade(stone, 1.03), trim, 1) }   // pilasters
  const nbays: [number, number][] = [[N_AV0 + 2.2, 1], [nc, 0], [N_AV1 - 2.2, 1]]
  for (const [v, w] of nbays) {
    decal(N_UF + 1.3, v, 1, 0, 0.05, round(0, 0, w ? 2.0 : 3.2, w ? 4.4 : 6.2).map(([t, y]) => [t, y] as [number, number]), shade(trim, 0.92))
    decal(N_UF + 1.3, v, 1, 0, 0.1, round(0, 0, w ? 1.5 : 2.6, w ? 3.9 : 5.6), w ? glass : door)
  }
  win(N_UF + 0.4, nc, 1, 0, 0, 12.4, 2.4, 4.8)
  win(N_UF + 0.4, nc, 1, 0, -4.6, 11.4, 1.1, 3.4); win(N_UF + 0.4, nc, 1, 0, 4.6, 11.4, 1.1, 3.4)
  gable('u', N_UF + 0.45, nc, nh + 0.9, N_EAVE - 1.5, N_RIDGE + 0.4, 1, trim)                      // pediment-like raised gable face
  // ── the belfry tower ──
  const tuc = (N_TW_U0 + N_TW_U1) / 2, tvc = (N_TW_V0 + N_TW_V1) / 2, hw = (N_TW_U1 - N_TW_U0) / 2, hv = (N_TW_V1 - N_TW_V0) / 2
  solid(N_TW_U0, N_TW_U1, N_TW_V0, N_TW_V1, 0, N_TW_H, stone, null, 2.4)
  for (const [y, h] of [[8, 0.5], [14.5, 0.5], [19, 0.5], [N_TW_H, 0.9]] as [number, number][]) cornice(N_TW_U0, N_TW_U1, N_TW_V0, N_TW_V1, y, h, 0.25)
  for (const [u, v, nu, nv, half] of [[N_TW_U1, tvc, 1, 0, hv], [tuc, N_TW_V0, 0, -1, hw]] as [number, number, number, number, number][]) {
    win(u, v, nu, nv, 0, 4, half * 0.45, 3.4)
    win(u, v, nu, nv, 0, 10, half * 0.55, 3.6)
    decal(u, v, nu, nv, 0.05, [[-half * 0.75, 15], [half * 0.75, 15], [half * 0.75, 18.5], [-half * 0.75, 18.5]], shade(stone, 0.93))
    win(u, v, nu, nv, -half * 0.28, 15.6, half * 0.4, 5.4); win(u, v, nu, nv, half * 0.28, 15.6, half * 0.4, 5.4)   // paired louvred belfry lights
    for (const t of [-half * 0.28, half * 0.28]) for (let n = 0; n < 5; n++) decal(u, v, nu, nv, 0.13, [[t - half * 0.17, 16 + n * 0.8], [t + half * 0.17, 16 + n * 0.8], [t + half * 0.17, 16.12 + n * 0.8], [t - half * 0.17, 16.12 + n * 0.8]], dark)
  }
  pyramid(T, k, N_TW_U0, N_TW_U1, N_TW_V0, N_TW_V1, N_TW_H + 0.4, N_TW_TOP + 3, roofC, 0.5)
}

// ══════════════════════════════════════════════════ SAINT-MÉDARD ══════════════════════════════════════════════════
const M_AXIS = 185                    // nave axis, front (west, rue Mouffetard side) at +u; +v is south
const M_UF = 31                       // west front
const M_NV0 = -3.5, M_NV1 = 9.5       // nave walls
const M_AV0 = -10, M_AV1 = 16         // outer aisle walls
const M_EAVE = 14.5, M_RIDGE = 21, M_AEAVE = 8.6, M_ACLR = 11.4
const M_CH_U = -10, M_CH_END = -33     // choir between these u
const M_CH_V0 = -1.5, M_CH_V1 = 8.5, M_CH_EAVE = 12, M_CH_RIDGE = 16.5
const M_TW_U0 = 23, M_TW_U1 = 30, M_TW_V0 = -0.5, M_TW_V1 = 6.5, M_TW_H = 20, M_SPIRE = 29
const M_STONE = '#b9ab90', M_TRIM = '#cbbfa5', M_ROOF = '#5c5f66', M_GLASS = '#2f3844', M_DARK = '#24252a', M_SPIRE_C = '#9a9078'
const M_OSM: P2[] = [[-37.6,-6.1],[-32.3,-3.6],[-31.1,-1.8],[-30.2,-0.2],[-31.2,1.4],[-24.8,3.4],[-23.7,0.7],[-14.1,4.7],[-15.1,7.2],[-10.5,9.1],[2.2,14.5],[4.7,15.5],[10.8,13.2],[10.8,14.9],[20.1,19.6],[28.1,23.9],[32.4,15.2],[37.6,4.6],[29.7,0.5],[17.2,-5.4],[15.5,-9.6],[11.8,-11],[13.6,-15.3],[14.6,-17.6],[7.2,-20.7],[4.4,-14.3],[-4.2,-18],[-5,-16.3],[-15.3,-20.5],[-16.9,-16.8],[-20.8,-18.6],[-25.5,-20.7],[-30.1,-22.8],[-31.6,-23.4],[-31,-22.4],[-32.5,-18.6],[-35,-12.5],[-36.4,-9.2]]

export function saintMedard(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(M_OSM, fit), T = tools(out, F)
  const stone = hex(M_STONE), trim = hex(M_TRIM), roofC = hex(M_ROOF), glass = hex(M_GLASS), dark = hex(M_DARK), spireC = hex(M_SPIRE_C)
  const k = churchKit({ axisDeg: M_AXIS, T, roofC, stone, trim, discN: 14, corniceH: 0.5, corniceOut: 0.25 })
  const { P, en, solid, decal, pointed, cornice, ridge, gable } = k
  const lancet = (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number): void => {
    decal(u, v, nu, nv, 0.04, pointed(t, y0 - 0.15, w + 0.5, h + 0.3), trim)
    decal(u, v, nu, nv, 0.09, pointed(t, y0, w, h), glass)
  }
  const nc = (M_NV0 + M_NV1) / 2, nh = (M_NV1 - M_NV0) / 2, cc = (M_CH_V0 + M_CH_V1) / 2, ch = (M_CH_V1 - M_CH_V0) / 2
  // aisles with lean-to slate
  for (const [va, vb, s] of [[M_AV0, M_NV0, -1], [M_NV1, M_AV1, 1]] as [number, number, 1 | -1][]) {
    solid(M_CH_U, M_UF, va, vb, 0, M_AEAVE, stone, null, 3)
    const vo = s > 0 ? vb : va, vi = s > 0 ? va : vb
    T.poly([P(M_CH_U - 0.3, vo + s * 0.35, M_AEAVE - 0.2), P(M_UF + 0.3, vo + s * 0.35, M_AEAVE - 0.2), P(M_UF + 0.3, vi, M_ACLR), P(M_CH_U - 0.3, vi, M_ACLR)], roofC, [...en(0, s), 0.8] as V3)
    for (let u = M_CH_U + 3; u < M_UF - 3; u += 4.4) lancet(u, vo, 0, s, 0, 2.2, 1.3, 4.4)
    for (let u = M_CH_U + 5; u < M_UF - 2; u += 4.4) { const b = solid; b(u - 0.4, u + 0.4, s > 0 ? vb - 0.1 : va - 0.9, s > 0 ? vb + 0.9 : va + 0.1, 0, M_AEAVE, shade(stone, 0.96), trim, 1) }   // buttresses
  }
  // nave: clerestory, slate gable
  solid(M_CH_U, M_UF, M_NV0, M_NV1, M_ACLR - 0.5, M_EAVE, stone, null, 3)
  cornice(M_CH_U, M_UF, M_NV0, M_NV1, M_EAVE, 0.45, 0.25)
  ridge('u', M_CH_U, M_UF, nc, nh + 0.25, M_EAVE, M_RIDGE)
  for (let u = M_CH_U + 3; u < M_UF - 3; u += 4.4) for (const [v, s] of [[M_NV0, -1], [M_NV1, 1]] as [number, number][]) lancet(u, v, 0, s, 0, 11.8, 1.3, 3.4)
  // choir: narrower, lower, ending in a polygonal apse
  solid(M_CH_END + 5, M_CH_U + 0.5, M_CH_V0, M_CH_V1, 0, M_CH_EAVE, stone, null, 3)
  cornice(M_CH_END + 5, M_CH_U + 0.5, M_CH_V0, M_CH_V1, M_CH_EAVE, 0.45, 0.25)
  ridge('u', M_CH_END + 5, M_CH_U + 0.5, cc, ch + 0.25, M_CH_EAVE, M_CH_RIDGE)
  for (let u = M_CH_END + 8; u < M_CH_U; u += 3.8) for (const [v, s] of [[M_CH_V0, -1], [M_CH_V1, 1]] as [number, number][]) lancet(u, v, 0, s, 0, 4.2, 1.2, 6.2)
  const ap: [number, number][] = [[M_CH_END + 5, M_CH_V0], [M_CH_END + 1.5, M_CH_V0 + 2.6], [M_CH_END, cc], [M_CH_END + 1.5, M_CH_V1 - 2.6], [M_CH_END + 5, M_CH_V1]]
  T.prism([...ap.map(([u, v]) => en(u, v))], 0, M_CH_EAVE, shade(stone, 0.97), null, 3)
  for (let i = 0; i + 1 < ap.length; i++) { const a = ap[i], b = ap[i + 1]; T.poly([P(a[0], a[1], M_CH_EAVE), P(b[0], b[1], M_CH_EAVE), P(M_CH_END + 5, cc, M_CH_RIDGE)], roofC, [...en(-1, 0), 0.7] as V3) }
  // ── west front: gable with a great window and portal, aisle lean-tos, buttresses ──
  gable('u', M_UF, nc, nh + 0.25, M_EAVE, M_RIDGE, 1)
  lancet(M_UF, nc, 1, 0, 0, 9.5, 3.2, 8.5)
  decal(M_UF, nc, 1, 0, 0.06, pointed(0, 0, 3.4, 5.6), shade(trim, 0.9)); decal(M_UF, nc, 1, 0, 0.1, pointed(0, 0, 2.2, 4.6), hex('#4a3426'))
  for (const s of [-1, 1]) { lancet(M_UF, nc + s * 8.8, 1, 0, 0, 2.6, 1.3, 4.0); solid(M_UF, M_UF + 0.7, nc + s * 6.6 - 0.4, nc + s * 6.6 + 0.4, 0, M_AEAVE + 1.5, shade(stone, 0.96), trim, 1) }
  // ── the belfry: a square stone tower, corner turrets, stone spire ──
  const tuc = (M_TW_U0 + M_TW_U1) / 2, tvc = (M_TW_V0 + M_TW_V1) / 2, hw = (M_TW_U1 - M_TW_U0) / 2, hv = (M_TW_V1 - M_TW_V0) / 2
  solid(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, M_EAVE - 2, M_TW_H, stone, trim, 2.4)
  cornice(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, M_TW_H, 0.7, 0.25)
  for (const [u, v, nu, nv, half] of [[M_TW_U1, tvc, 1, 0, hv], [M_TW_U0, tvc, -1, 0, hv], [tuc, M_TW_V0, 0, -1, hw], [tuc, M_TW_V1, 0, 1, hw]] as [number, number, number, number, number][]) {
    decal(u, v, nu, nv, 0.05, pointed(0, M_TW_H - 4.8, half * 1.0, 4.2), trim); decal(u, v, nu, nv, 0.1, pointed(0, M_TW_H - 4.7, half * 0.8, 4.0), dark)
  }
  for (const [u, v] of [[M_TW_U0, M_TW_V0], [M_TW_U1, M_TW_V0], [M_TW_U0, M_TW_V1], [M_TW_U1, M_TW_V1]]) {
    solid(u - 0.35, u + 0.35, v - 0.35, v + 0.35, M_TW_H, M_TW_H + 2.2, stone, trim, 1)
    pyramid(T, k, u - 0.35, u + 0.35, v - 0.35, v + 0.35, M_TW_H + 2.2, M_TW_H + 3.6, spireC, 0.1)
  }
  pyramid(T, k, tuc - 2.2, tuc + 2.2, tvc - 2.2, tvc + 2.2, M_TW_H + 0.4, M_SPIRE + 1.5, spireC, 0.1)
}

// ══════════════════════════════════════════════════ SAINT-PIERRE-DU-GROS-CAILLOU ══════════════════════════════════════════════════
const P_AXIS = -76                    // the front (rue Saint-Dominique, south) at +u; +v is east
const P_UF = 54                       // nave front wall
const P_U0 = 9                        // nave's north end
const P_NV0 = -8.5, P_NV1 = 14.5      // nave walls
const P_EAVE = 12.8, P_RIDGE = 19.5
const P_POR_U1 = 61.5, P_POR_V0 = -6.5, P_POR_V1 = 12.5, P_COL_H = 9.4, P_ENT = 1.3, P_PED = 3.0, P_COL_R = 0.55
const P_CHEVET_V0 = -12, P_CHEVET_V1 = 15, P_CHEVET_H = 10.5
const P_TW_U0 = 46.5, P_TW_U1 = 52.5, P_TW_V0 = 0, P_TW_V1 = 6, P_TW_H = 23.5, P_TW_TOP = 28
const P_STONE = '#cdbd98', P_TRIM = '#d8caa6', P_ROOF = '#575b63', P_GLASS = '#323a46', P_DARK = '#27282d', P_CLOCK = '#e4dcc0'
const P_OSM: P2[] = [[-26.3,55.2],[-34.5,52.4],[-29.2,36.7],[-16.8,0.2],[-14,-7.8],[-7.9,-16.1],[2.5,-36.1],[9.7,-57.3],[13.8,-56],[15.1,-59.5],[26.4,-55.9],[29.7,-51.1],[34.5,-49],[30.5,-36.6],[23.9,-16.4],[18.7,3.4],[7.7,-0.3],[0.5,21.7],[-5,37.7],[-6.8,50.7],[-12.4,59.5]]
const P_TAIL: P2[] = [[-16.8, 0.2], [7.7, -0.3], [0.5, 21.7], [-5, 37.7], [-2.6, 38.6], [-6.8, 50.7], [-9.1, 49.9], [-12.4, 59.5], [-26.3, 55.2], [-34.5, 52.4], [-29.2, 36.7]]

export function saintPierreDuGrosCaillou(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(P_OSM, fit), T = tools(out, F)
  const stone = hex(P_STONE), trim = hex(P_TRIM), roofC = hex(P_ROOF), glass = hex(P_GLASS), dark = hex(P_DARK), clock = hex(P_CLOCK)
  const k = churchKit({ axisDeg: P_AXIS, T, roofC, stone, trim, discN: 16, corniceH: 0.6, corniceOut: 0.3 })
  const { solid, decal, round, disc, cornice, ridge, gable } = k
  const nc = (P_NV0 + P_NV1) / 2, nh = (P_NV1 - P_NV0) / 2
  // north: the presbytery tail as a plain block, then the low chevet
  T.prism(P_TAIL, 0, 12.5, shade(stone, 0.95), hex('#8d8b84'), 3)
  solid(-1, P_U0 + 1, P_CHEVET_V0, P_CHEVET_V1, 0, P_CHEVET_H, shade(stone, 0.96), hex('#8d8b84'), 3)
  cornice(-1, P_U0 + 1, P_CHEVET_V0, P_CHEVET_V1, P_CHEVET_H, 0.5, 0.25)
  // nave: walls, slate gable, tall round-headed windows between pilasters
  solid(P_U0, P_UF, P_NV0, P_NV1, 0, P_EAVE, stone, null, 3)
  cornice(P_U0, P_UF + 0.3, P_NV0, P_NV1, P_EAVE, 0.7, 0.4)
  ridge('u', P_U0, P_UF, nc, nh + 0.4, P_EAVE, P_RIDGE, 0.6)
  gable('u', P_U0 - 0.1, nc, nh + 0.4, P_EAVE, P_RIDGE, -1)
  const nb = 9, bl = (P_UF - 3 - (P_U0 + 3)) / (nb - 1)
  for (let i = 0; i < nb; i++) for (const [v, s] of [[P_NV0, -1], [P_NV1, 1]] as [number, number][]) {
    const u = P_U0 + 3 + i * bl
    decal(u, v, 0, s, 0.04, round(0, 3.2, 2.5, 7.2), shade(trim, 0.95)); decal(u, v, 0, s, 0.09, round(0, 3.4, 1.9, 6.7), glass)
    if (i < nb - 1) solid(u + bl / 2 - 0.4, u + bl / 2 + 0.4, s > 0 ? v - 0.05 : v - 0.35, s > 0 ? v + 0.35 : v + 0.05, 0, P_EAVE, shade(stone, 1.03), trim, 1)
  }
  // front wall + portico: stepped stylobate, 4 Tuscan columns across, two rows deep, entablature, low pediment
  solid(P_UF - 0.2, P_UF + 0.4, P_NV0, P_NV1, 0, P_EAVE, stone, trim, 2)
  decal(P_UF + 0.4, nc, 1, 0, 0.05, round(0, 0, 3.6, 7), shade(trim, 0.9)); decal(P_UF + 0.4, nc, 1, 0, 0.1, round(0, 0, 2.6, 6), hex('#4b3526'))
  for (const s of [-1, 1]) { decal(P_UF + 0.4, nc, 1, 0, 0.06, round(s * 6.2, 3.6, 1.6, 4.4), shade(trim, 0.92)); decal(P_UF + 0.4, nc, 1, 0, 0.1, round(s * 6.2, 3.8, 1.2, 3.9), glass) }
  const pc = (P_POR_V0 + P_POR_V1) / 2, ph = (P_POR_V1 - P_POR_V0) / 2
  for (let i = 0; i < 3; i++) solid(P_POR_U1 + 0.2 + i * 0.7, P_POR_U1 + 0.9 + i * 0.7, P_POR_V0 - 0.9, P_POR_V1 + 0.9, 0, 0.5 - i * 0.17, stone, trim, 0)   // steps
  solid(P_UF + 0.4, P_POR_U1 + 0.6, P_POR_V0 - 0.6, P_POR_V1 + 0.6, 0, 0.6, shade(stone, 0.95), trim, 1)           // stylobate
  const colsV = [0, 1, 2, 3].map((i) => P_POR_V0 + 0.9 + i * ((P_POR_V1 - P_POR_V0 - 1.8) / 3))
  const rows = [P_POR_U1 - 1.0, P_UF + (P_POR_U1 - P_UF) * 0.5]
  for (const r of rows) for (const v of colsV) {
    solid(r - P_COL_R, r + P_COL_R, v - P_COL_R, v + P_COL_R, 0.6, 0.6 + P_COL_H, shade(stone, 1.02), trim, 0.5)
    solid(r - P_COL_R - 0.25, r + P_COL_R + 0.25, v - P_COL_R - 0.25, v + P_COL_R + 0.25, 0.6 + P_COL_H - 0.45, 0.6 + P_COL_H, trim, trim, 0)   // capital
  }
  for (const v of [colsV[0], colsV[3]]) for (const r of [P_UF + 1.4, P_UF + (P_POR_U1 - P_UF) * 0.25 + 1]) {
    solid(r - P_COL_R, r + P_COL_R, v - P_COL_R, v + P_COL_R, 0.6, 0.6 + P_COL_H, shade(stone, 1.02), trim, 0.5)
  }
  const eT = 0.6 + P_COL_H
  solid(P_UF + 0.3, P_POR_U1 + 0.3, P_POR_V0 - 0.3, P_POR_V1 + 0.3, eT, eT + P_ENT, trim, trim, 0)                // entablature
  ridge('u', P_UF + 0.3, P_POR_U1 + 0.3, pc, ph + 0.4, eT + P_ENT, eT + P_ENT + P_PED, 0.2)                      // portico roof
  gable('u', P_POR_U1 + 0.5, pc, ph + 0.3, eT + P_ENT, eT + P_ENT + P_PED, 1, shade(trim, 0.88))                // front pediment
  decal(P_POR_U1 + 0.45, pc, 1, 0, 0.04, [[-ph + 1.0, eT + P_ENT + 0.15], [ph - 1.0, eT + P_ENT + 0.15], [0, eT + P_ENT + P_PED - 0.7]], shade(trim, 0.78))
  // ── square clock-belfry behind the pediment ──
  const tuc = (P_TW_U0 + P_TW_U1) / 2, tvc = (P_TW_V0 + P_TW_V1) / 2, hw = (P_TW_U1 - P_TW_U0) / 2, hv = (P_TW_V1 - P_TW_V0) / 2
  solid(P_TW_U0, P_TW_U1, P_TW_V0, P_TW_V1, P_RIDGE - 4, P_TW_H, stone, trim, 2.4)
  cornice(P_TW_U0, P_TW_U1, P_TW_V0, P_TW_V1, P_TW_H, 0.6, 0.3)
  for (const [u, v, nu, nv, half] of [[P_TW_U1, tvc, 1, 0, hv], [P_TW_U0, tvc, -1, 0, hv], [tuc, P_TW_V0, 0, -1, hw], [tuc, P_TW_V1, 0, 1, hw]] as [number, number, number, number, number][]) {
    decal(u, v, nu, nv, 0.06, disc(0, P_RIDGE + 1.0, 1.15), trim); decal(u, v, nu, nv, 0.1, disc(0, P_RIDGE + 1.0, 0.95), clock)
    decal(u, v, nu, nv, 0.14, [[-0.05, P_RIDGE + 1.0], [0.05, P_RIDGE + 1.0], [0.05, P_RIDGE + 1.8], [-0.05, P_RIDGE + 1.8]], dark)
    decal(u, v, nu, nv, 0.05, round(0, P_TW_H - 3.1, half * 1.1, 2.7), trim); decal(u, v, nu, nv, 0.1, round(0, P_TW_H - 3.0, half * 0.85, 2.5), dark)
    for (let n = 0; n < 3; n++) decal(u, v, nu, nv, 0.14, [[-half * 0.4, P_TW_H - 2.7 + n * 0.7], [half * 0.4, P_TW_H - 2.7 + n * 0.7], [half * 0.4, P_TW_H - 2.6 + n * 0.7], [-half * 0.4, P_TW_H - 2.6 + n * 0.7]], shade(stone, 0.85))
  }
  pyramid(T, k, P_TW_U0, P_TW_U1, P_TW_V0, P_TW_V1, P_TW_H + 0.6, P_TW_TOP, roofC, 0.5)
}
