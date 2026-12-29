/**
 * ÉGLISE NOTRE-DAME-DE-CLIGNANCOURT (place Jules-Joffrin / rue Hermel, 18e; OSM way/36855293; Lassus' pupil
 * Lucien Magne, 1859-65, Romanesque-Gothic). A parish church of pale limestone on a basilica plan: a nave under a slate
 * gable between lean-to aisles, a short transept, a half-octagon apse with a low ambulatory, a gabled west front with
 * a round portal, a rose and a porch, flanked by two square towers with slate pyramids. The OSM footprint (91 x 36 m,
 * the cadastre's whole parcel with the presbytery wings) is only used to register the model; the church is drawn
 * inside it. Heights are estimates (OSM building:levels=5). Frame: metres east/north of the way's centre (48.89318,
 * 2.34507); u runs along the nave from the west front (U_FRONT) toward the apse, AXIS_DEG anticlockwise from east.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from './common.ts'

// ── tunables (metres, church frame) ────────────────────────────────────────────────────────────────────────
const AXIS_DEG = 69                     // the footprint's long axis, west front toward the apse
const U_FRONT = -46, NAVE_U1 = 26       // west front; end of nave and aisles (the apse starts here)
const NAVE_V = 7.2, AISLE_V = 12.6      // nave half-width, outer aisle wall
const AISLE_EAVE = 9, AISLE_HI = 12     // aisle wall top, lean-to's top against the clerestory
const EAVE_H = 17, RIDGE_H = 23         // nave eaves and ridge
const TR_U0 = 4, TR_U1 = 14, TR_V = 15.5, TR_EAVE = 14, TR_RIDGE = 20   // transept (a little proud of the aisles)
const APSE_R = 7, APSE_N = 8, AMB_R = 11.5, AMB_H = 9.5                  // half-octagon radius, ambulatory outer radius and height
const TW_U1 = -39, TW_HW = 3.6, TW_V = 10.8, TW_H = 27, TW_PYR = 40, BELF0 = 20  // twin west towers: depth end, half-width, centre v
const PORCH_U = 3.2, PORCH_HW = 4.4, PORCH_H = 7.5                       // gabled porch before the central portal
const BAY = 6, STEP_H = 0.5
const STONE = '#d4c8aa', TRIM = '#e6dcc0', ROOF = '#4d525c', SPIRE = '#3b4049', GLASS = '#2f394e', DOOR = '#4a3426', DARK = '#26272c'

/** the OSM way's ring (every 4th node), metres east/north of 48.89318, 2.34507 */
export const RING: P2[] = [[-20.4,-44.6],[-22.9,-43.7],[-26.5,-41.0],[-27.4,-40.7],[-28.6,-33.8],[-21.5,-25.2],[-18.1,-16.4],[-14.6,-7.3],[-13.7,2.9],[-15.8,6.5],[-14.4,10.4],[-10.9,12.4],[-7.1,11.4],[-7.1,17.6],[-6.5,31.4],[2.9,26.3],[5.0,27.0],[6.9,29.7],[8.1,33.1],[9.4,36.4],[11.2,38.6],[13.5,39.1],[15.9,38.5],[17.5,36.6],[17.8,34.1],[16.4,30.8],[15.0,27.4],[13.7,24.1],[13.8,22.7],[15.1,22.1],[20.7,23.5],[15.6,11.8],[15.7,5.4],[15.9,3.1],[18.0,-1.2],[16.2,-5.4],[12.3,-7.1],[8.7,-6.0],[5.2,-15.0],[1.6,-24.1],[-1.8,-33.0],[-2.7,-46.1],[-7.3,-47.9],[-8.4,-48.5],[-12.5,-46.9],[-15.2,-46.4]]

export function notreDameDeClignancourt(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(RING, fit), T = tools(out, F)
  const stone: Rgb = hex(STONE), trim: Rgb = hex(TRIM), roofC: Rgb = hex(ROOF), glass: Rgb = hex(GLASS), door: Rgb = hex(DOOR), dark: Rgb = hex(DARK)
  const { en, P, solid, decal, round, disc, cornice, ridge, gable } = churchKit({ axisDeg: AXIS_DEG, T, roofC, stone, trim, discN: 16, corniceH: 0.6, corniceOut: 0.25 })
  const win = (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number): void => {
    decal(u, v, nu, nv, 0.04, round(t, y0 - 0.2, w + 0.5, h + 0.35), trim)
    decal(u, v, nu, nv, 0.09, round(t, y0, w, h), glass)
  }
  const u0 = U_FRONT + 0.4, nb = Math.round((NAVE_U1 - u0) / BAY), bl = (NAVE_U1 - u0) / nb
  const inTransept = (u: number): boolean => u > TR_U0 - 1.5 && u < TR_U1 + 1.5

  // ── aisles: walls, lean-to slate roofs, buttress piers, round windows ──
  for (const s of [-1, 1]) {
    solid(u0, NAVE_U1, s * NAVE_V, s * AISLE_V, 0, AISLE_EAVE, stone, null, 3)
    T.poly([P(u0 - 0.3, s * (AISLE_V + 0.3), AISLE_EAVE - 0.2), P(NAVE_U1 + 0.3, s * (AISLE_V + 0.3), AISLE_EAVE - 0.2), P(NAVE_U1 + 0.3, s * NAVE_V, AISLE_HI), P(u0 - 0.3, s * NAVE_V, AISLE_HI)], roofC, [...en(0, s), 0.8] as V3)
    cornice(u0, NAVE_U1, s > 0 ? AISLE_V - 0.1 : -AISLE_V, s > 0 ? AISLE_V : -AISLE_V + 0.1, AISLE_EAVE, 0.5, 0.2)
    for (let i = 0; i <= nb; i++) solid(u0 + i * bl - 0.4, u0 + i * bl + 0.4, s > 0 ? AISLE_V : -AISLE_V - 0.45, s > 0 ? AISLE_V + 0.45 : -AISLE_V, 0, AISLE_EAVE + 0.3, shade(stone, 0.97), trim, 2)
    for (let i = 0; i < nb; i++) {
      const u = u0 + (i + 0.5) * bl
      if (u < TW_U1 + 2 || inTransept(u)) continue
      win(u, s * AISLE_V, 0, s, 0, 2.8, 1.5, 4.6)
    }
  }
  // ── transept: gabled arms a little proud of the aisles, each end with a rose ──
  solid(TR_U0, TR_U1, -TR_V, TR_V, 0, TR_EAVE, stone, null, 3)
  ridge('v', TR_U0, TR_U1, 0, TR_V, TR_EAVE, TR_RIDGE)
  for (const s of [-1, 1]) {
    cornice(TR_U0, TR_U1, s > 0 ? TR_V - 0.1 : -TR_V, s > 0 ? TR_V : -TR_V + 0.1, TR_EAVE, 0.5, 0.2)
    gable('u', s * TR_V, (TR_U0 + TR_U1) / 2, (TR_U1 - TR_U0) / 2 + 0.4, TR_EAVE, TR_RIDGE, s as 1 | -1)
    const cu = (TR_U0 + TR_U1) / 2
    decal(cu, s * TR_V, 0, s, 0.05, disc(0, 14.6, 1.9), trim); decal(cu, s * TR_V, 0, s, 0.09, disc(0, 14.6, 1.5), glass)
    for (const t of [-1.8, 1.8]) win(cu, s * TR_V, 0, s, t, 4.0, 1.3, 5.2)
  }
  // ── nave: clerestory, slate gable roof, round windows ──
  solid(U_FRONT, NAVE_U1, -NAVE_V, NAVE_V, AISLE_HI - 0.5, EAVE_H, stone, null, 3)
  cornice(U_FRONT, NAVE_U1, -NAVE_V, NAVE_V, EAVE_H, 0.55, 0.3)
  ridge('u', U_FRONT, NAVE_U1, 0, NAVE_V + 0.3, EAVE_H, RIDGE_H)
  for (let i = 0; i < nb; i++) {
    const u = u0 + (i + 0.5) * bl
    if (u < TW_U1 + 2) continue
    for (const s of [-1, 1]) win(u, s * NAVE_V, 0, s, 0, 12.3, 1.6, 3.8)
  }
  for (const s of [-1, 1]) for (let i = 0; i <= nb; i++) solid(u0 + i * bl - 0.3, u0 + i * bl + 0.3, s > 0 ? NAVE_V : -NAVE_V - 0.3, s > 0 ? NAVE_V + 0.3 : -NAVE_V, AISLE_HI - 0.4, EAVE_H, shade(stone, 0.97), trim, 2)

  // ── apse: half-octagon under a slate half-cone, ringed by the ambulatory ──
  const cu = NAVE_U1
  const half = (r: number, k: number): P2 => { const a = -Math.PI / 2 + (k / APSE_N) * Math.PI; return [cu + r * Math.cos(a), r * Math.sin(a)] }
  const apse: P2[] = [], amb: P2[] = []
  for (let k = 0; k <= APSE_N; k++) { apse.push(half(APSE_R, k)); amb.push(half(AMB_R, k)) }
  T.prism(apse.map(([u, v]) => en(u, v)), AISLE_HI - 0.5, EAVE_H, stone, null, 3)
  T.prism(amb.map(([u, v]) => en(u, v)), 0, AMB_H, stone, null, 3)
  for (let k = 0; k < APSE_N; k++) {
    const a = half(APSE_R + 0.3, k), b = half(APSE_R + 0.3, k + 1), mid = -Math.PI / 2 + ((k + 0.5) / APSE_N) * Math.PI
    T.poly([P(a[0], a[1], EAVE_H - 0.2), P(b[0], b[1], EAVE_H - 0.2), P(cu, 0, RIDGE_H - 2)], roofC, [...en(Math.cos(mid), Math.sin(mid)), 0.8] as V3)
    const wa = half(AMB_R + 0.3, k), wb = half(AMB_R + 0.3, k + 1), ia = half(APSE_R, k), ib = half(APSE_R, k + 1)
    T.poly([P(wa[0], wa[1], AMB_H - 0.2), P(wb[0], wb[1], AMB_H - 0.2), P(ib[0], ib[1], AISLE_HI), P(ia[0], ia[1], AISLE_HI)], roofC, [...en(Math.cos(mid), Math.sin(mid)), 0.8] as V3)
    win(cu + (APSE_R + 0.05) * Math.cos(mid), (APSE_R + 0.05) * Math.sin(mid), Math.cos(mid), Math.sin(mid), 0, 12.2, 1.2, 3.8)
    win(cu + (AMB_R + 0.05) * Math.cos(mid), (AMB_R + 0.05) * Math.sin(mid), Math.cos(mid), Math.sin(mid), 0, 3.2, 1.1, 3.8)
  }

  // ── west front: central gable with a round portal, rose and porch; aisle doors; steps ──
  const uf = U_FRONT
  gable('v', uf, 0, NAVE_V + 0.3, EAVE_H, RIDGE_H, -1)
  cornice(uf - 0.1, uf + 0.5, -NAVE_V - 0.3, NAVE_V + 0.3, EAVE_H, 0.5, 0.15)
  decal(uf, 0, -1, 0, 0.06, disc(0, 15.2, 2.2), trim); decal(uf, 0, -1, 0, 0.1, disc(0, 15.2, 1.8), glass)
  for (let k = 0; k < 8; k++) { const a = (k / 8) * Math.PI * 2; decal(uf, 0, -1, 0, 0.13, [[-0.06 + 1.4 * Math.cos(a), 15.2 + 1.4 * Math.sin(a)], [0.06 + 1.4 * Math.cos(a), 15.2 + 1.4 * Math.sin(a)], [0.06, 15.2], [-0.06, 15.2]], trim) }
  win(uf, 0, -1, 0, -2.8, 9.6, 1.0, 3.4); win(uf, 0, -1, 0, 2.8, 9.6, 1.0, 3.4)
  // porch: a gabled portico of three round arches on piers, over the portal
  const pu0 = uf - PORCH_U, pu1 = uf + 0.2
  solid(pu0, pu1, -PORCH_HW, PORCH_HW, 0, PORCH_H, stone, null, 2.4)
  cornice(pu0, pu1, -PORCH_HW, PORCH_HW, PORCH_H, 0.5, 0.25)
  ridge('u', pu0, pu1, 0, PORCH_HW + 0.2, PORCH_H, PORCH_H + 2.4, 0.2)
  gable('v', pu0 - 0.1, 0, PORCH_HW + 0.2, PORCH_H, PORCH_H + 2.4, -1)
  for (const t of [-2.7, 0, 2.7]) { decal(pu0, 0, -1, 0, 0.05, round(t, 0, 2.2, 5.0), trim); decal(pu0, 0, -1, 0, 0.1, round(t, 0, 1.7, 4.6), t === 0 ? door : dark) }
  for (const s of [-1, 1]) decal(uf, 0, -1, 0, 0.05, round(0, 0, 3.6, 7.0), shade(stone, 0.78)), decal(pu0 + 1, s * PORCH_HW, 0, s, 0.05, round(0, 0, 1.4, 3.6), dark)
  for (let k = 0; k < 4; k++) solid(pu0 - 0.5 - k * 0.5, pu0, -PORCH_HW + k * 0.4, PORCH_HW - k * 0.4, 0, STEP_H - k * 0.1, shade(stone, 0.94), shade(stone, 0.9), 0)

  // ── twin west towers: square shafts, louvred belfry arches, slate pyramids with finials ──
  const tuc = (U_FRONT + TW_U1) / 2 + 0.1
  const spot = (u: number, v: number): { x: number; z: number } => { const [e, n] = en(u, v); return F.xz(e, n) }
  void spot
  for (const s of [-1, 1]) {
    const v0 = s * TW_V - TW_HW, v1 = s * TW_V + TW_HW
    solid(U_FRONT, TW_U1, v0, v1, 0, TW_H, stone, null, 2.4)
    cornice(U_FRONT, TW_U1, v0, v1, TW_H, 0.8, 0.35)
    cornice(U_FRONT, TW_U1, v0, v1, BELF0, 0.45, 0.2)
    const uc = (U_FRONT + TW_U1) / 2, vc = s * TW_V
    const faces: [number, number, number, number][] = [[U_FRONT, vc, -1, 0], [uc, vc + s * TW_HW, 0, s], [uc, vc - s * TW_HW, 0, -s]]
    for (const [u, v, nu, nv] of faces) {
      win(u, v, nu, nv, 0, 6, 1.1, 3.2)
      decal(u, v, nu, nv, 0.05, round(0, BELF0 + 0.6, 1.9, 4.2), trim)
      decal(u, v, nu, nv, 0.1, round(0, BELF0 + 0.8, 1.5, 3.8), dark)
      for (let k = 0; k < 5; k++) decal(u, v, nu, nv, 0.13, [[-0.7, BELF0 + 1.0 + k * 0.6], [0.7, BELF0 + 1.0 + k * 0.6], [0.7, BELF0 + 1.1 + k * 0.6], [-0.7, BELF0 + 1.1 + k * 0.6]], shade(stone, 0.9))
    }
    // the pyramid: four slate faces to an apex
    const hw = TW_HW + 0.3, ue = U_FRONT - 0.3, ui = TW_U1 + 0.3
    const c4: [number, number][] = [[ue, vc - hw], [ui, vc - hw], [ui, vc + hw], [ue, vc + hw]]
    const apex = P((ue + ui) / 2, vc, TW_PYR)
    for (let k = 0; k < 4; k++) {
      const a = c4[k], b = c4[(k + 1) % 4], mu = (a[0] + b[0]) / 2 - (ue + ui) / 2, mv = (a[1] + b[1]) / 2 - vc
      T.poly([P(a[0], a[1], TW_H + 0.3), P(b[0], b[1], TW_H + 0.3), apex], hex(SPIRE), [...en(mu, mv), 0.8] as V3)
    }
    solid((ue + ui) / 2 - 0.15, (ue + ui) / 2 + 0.15, vc - 0.15, vc + 0.15, TW_PYR - 0.1, TW_PYR + 2.4, dark, dark, 0)
    solid((ue + ui) / 2 - 0.6, (ue + ui) / 2 + 0.6, vc - 0.1, vc + 0.1, TW_PYR + 1.4, TW_PYR + 1.6, dark, dark, 0)
  }
  void tuc
}
