/**
 * Collège des Bernardins, 20 rue de Poissy (5e): the 13th-14th c. Cistercian college (nave of 17 bays, restored 2008),
 * OSM way/26584053 (docs/landmarks/MODEL-BERNARDINS.md). Plan from the OSM ring; heights from the IGN lidar MNS read in
 * the building's own frame (walls ~12 m, tiled ridge ~21.5 m, north block ridge ~19 m, stair tower ~17 m); colour and
 * openings from Commons/Panoramax photographs (pale limestone, deep buttresses, pointed ground-floor windows, small
 * rectangular upper windows, reddish-brown tile roof with small dormers, a rose in the south gable). Window and dormer
 * counts are guessed from the bay rhythm.
 * Frame: metres east/north of the OSM box centre; u along the nave toward NNE (32.7 deg east of north), v across (+v WNW toward the Piscine Pontoise court; rue de Poissy is on the -v side).
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import { churchKit } from '../catholic/common.ts'

const B_AXIS = 57.3                       // degrees anticlockwise from east (= 32.7 deg east of north)
// main nave
const B_U0 = -43.8, B_U1 = 28.3           // south gable, north end (meets the north block)
const B_V0 = -7.4, B_V1 = 9.8             // long walls
const B_EAVE = 12, B_RIDGE = 21.5
const B_BAYS = 17
const B_BUT_W = 1.0, B_BUT_D = 1.3, B_BUT_H = 7.5, B_BUT_D2 = 0.8, B_BUT_H2 = 10   // buttress width, depth/height, upper step
const B_WIN_Y = 1.4, B_WIN_W = 1.9, B_WIN_H = 5.0                                     // pointed ground-floor windows
const B_UP_Y = 8.0, B_UP_W = 0.9, B_UP_H = 1.9                                        // rectangular upper windows (two a bay)
const B_DORMER_EVERY = 2, B_DORMER_W = 1.5, B_DORMER_H = 1.7
const B_ROSE_Y = 16.6, B_ROSE_R = 1.7
// north block (lower, wider)
const B_N_U1 = 45, B_N_V0 = -9.7, B_N_V1 = 11, B_N_EAVE = 12.5, B_N_RIDGE = 19
// stair tower on the west (court) side
const B_T_U0 = -13.7, B_T_U1 = -0.5, B_T_V1 = 14.4, B_T_EAVE = 15, B_T_TOP = 17.5
const B_STONE = '#d6cbb1', B_TRIM = '#e2d8c0', B_ROOF = '#8b5d4b', B_GLASS = '#343c48', B_DOOR = '#4f3a2c', B_BUT = '#cfc3a6'
const B_OSM: P2[] = [[-31.6,-31.8],[-18.3,-40.3],[-19.2,-41.9],[-18,-42.6],[-17,-41.2],[-15.5,-42],[-14.8,-41],[-16.6,-39.6],[1.7,-11],[2.5,-9.8],[3.1,-8.8],[21.5,19.8],[23.5,18.5],[23.7,19],[24.8,18.3],[25.9,20.2],[24.8,20.8],[25.8,22.6],[31.6,34],[24.7,37.6],[18.4,40.6],[14.3,42.6],[7.2,29.4],[-8.6,5],[-12.4,7.4],[-19.5,-3.7],[-15.7,-6.3],[-21.6,-15.3],[-27.6,-24.7],[-30.5,-29.2],[-30.2,-29.5]]

export function collegeDesBernardins(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(B_OSM, fit), T = tools(out, F)
  const stone = hex(B_STONE), trim = hex(B_TRIM), roofC = hex(B_ROOF), glass = hex(B_GLASS), door = hex(B_DOOR), butC = hex(B_BUT)
  const k = churchKit({ axisDeg: B_AXIS, T, roofC, stone, trim, discN: 14, corniceH: 0.45, corniceOut: 0.25 })
  const { P, solid, decal, pointed, rect, disc, cornice, ridge, gable } = k
  const c = (B_V0 + B_V1) / 2, half = (B_V1 - B_V0) / 2

  // nave body, cornice, tiled roof, gables
  solid(B_U0, B_U1, B_V0, B_V1, 0, B_EAVE, stone, null, 3)
  cornice(B_U0, B_U1, B_V0, B_V1, B_EAVE, 0.45, 0.25)
  ridge('u', B_U0, B_U1, c, half + 0.2, B_EAVE, B_RIDGE, 0.5)
  gable('v', B_U0, c, half, B_EAVE, B_RIDGE, -1)
  gable('v', B_U1, c, half, B_EAVE, B_RIDGE, 1)

  // bays: buttresses at each bay line, a pointed window and two small upper windows between
  const bay = (B_U1 - B_U0) / B_BAYS
  for (const [vw, s] of [[B_V0, -1], [B_V1, 1]] as [number, 1 | -1][]) {
    for (let i = 0; i <= B_BAYS; i++) {
      const u = B_U0 + i * bay
      if (s > 0 && u > B_T_U0 - 0.5 && u < B_T_U1 + 0.5) continue   // the stair tower covers these
      const ua = Math.max(B_U0 - 0.3, u - B_BUT_W / 2), ub = Math.min(B_U1, u + B_BUT_W / 2)
      const v0 = s > 0 ? vw : vw - B_BUT_D, v1 = s > 0 ? vw + B_BUT_D : vw
      solid(ua, ub, v0, v1, 0, B_BUT_H, butC, butC, 2)
      const w0 = s > 0 ? vw : vw - B_BUT_D2, w1 = s > 0 ? vw + B_BUT_D2 : vw
      solid(ua, ub, w0, w1, B_BUT_H, B_BUT_H2, butC, null, 2)
      // sloped weathering on the lower step
      const vo = vw + s * B_BUT_D, vi = vw + s * B_BUT_D2
      T.poly([P(ua, vo, B_BUT_H), P(ub, vo, B_BUT_H), P(ub, vi, B_BUT_H + 0.9), P(ua, vi, B_BUT_H + 0.9)], butC, [...k.en(0, s), 0.6] as V3)
      T.poly([P(ua, vi, B_BUT_H2), P(ub, vi, B_BUT_H2), P(ub, vw, B_BUT_H2 + 0.8), P(ua, vw, B_BUT_H2 + 0.8)], butC, [...k.en(0, s), 0.6] as V3)
    }
    for (let i = 0; i < B_BAYS; i++) {
      const u = B_U0 + (i + 0.5) * bay
      if (s > 0 && u > B_T_U0 && u < B_T_U1) continue
      decal(u, vw, 0, s, 0.05, pointed(0, B_WIN_Y - 0.2, B_WIN_W + 0.5, B_WIN_H + 0.35), trim)
      decal(u, vw, 0, s, 0.1, pointed(0, B_WIN_Y, B_WIN_W, B_WIN_H), glass)
      for (const dt of [-0.85, 0.85]) {
        const t = dt, y0 = B_UP_Y, w = B_UP_W, h = B_UP_H
        decal(u, vw, 0, s, 0.06, [[t - w / 2 - 0.15, y0 - 0.15], [t + w / 2 + 0.15, y0 - 0.15], [t + w / 2 + 0.15, y0 + h + 0.15], [t - w / 2 - 0.15, y0 + h + 0.15]], trim)
        decal(u, vw, 0, s, 0.1, [[t - w / 2, y0], [t + w / 2, y0], [t + w / 2, y0 + h], [t - w / 2, y0 + h]], glass)
      }
    }
    // dormers on the tiled slope
    for (let i = 1; i < B_BAYS; i += B_DORMER_EVERY) {
      const u = B_U0 + (i + 0.5) * bay, d = half - 1.6, yf = B_RIDGE - ((B_RIDGE - B_EAVE) * d) / half
      const vf = c + s * d, vb = c + s * (d - 2.2)
      const va = Math.min(vf, vb), vz = Math.max(vf, vb)
      solid(u - B_DORMER_W / 2, u + B_DORMER_W / 2, va, vz, yf - 0.4, yf + B_DORMER_H, stone, null, 2)
      ridge('v', va, vz, u, B_DORMER_W / 2 + 0.1, yf + B_DORMER_H, yf + B_DORMER_H + 0.9, 0.15)
      gable('u', vf, u, B_DORMER_W / 2, yf + B_DORMER_H, yf + B_DORMER_H + 0.9, s)
      decal(u, vf, 0, s, 0.06, [[-0.4, yf], [0.4, yf], [0.4, yf + 1.2], [-0.4, yf + 1.2]], glass)
    }
  }

  // south gable: corner buttresses, a rose, two tall pointed windows, a door
  for (const v of [B_V0, B_V1 - B_BUT_W]) solid(B_U0 - B_BUT_D, B_U0, v, v + B_BUT_W, 0, B_BUT_H2, butC, butC, 2)
  decal(B_U0, c, -1, 0, 0.06, disc(0, B_ROSE_Y, B_ROSE_R + 0.3), trim)
  decal(B_U0, c, -1, 0, 0.1, disc(0, B_ROSE_Y, B_ROSE_R), glass)
  for (const t of [-3.2, 3.2]) {
    decal(B_U0, c, -1, 0, 0.06, pointed(t, 4.5, 2.2, 6.4), trim)
    decal(B_U0, c, -1, 0, 0.1, pointed(t, 4.7, 1.8, 6.0), glass)
  }
  decal(B_U0, c, -1, 0, 0.1, pointed(0, 0, 1.8, 3.4), door)

  // north block: lower, wider, gabled along u
  const nc = (B_N_V0 + B_N_V1) / 2, nh = (B_N_V1 - B_N_V0) / 2
  solid(B_U1, B_N_U1, B_N_V0, B_N_V1, 0, B_N_EAVE, stone, null, 3)
  cornice(B_U1, B_N_U1, B_N_V0, B_N_V1, B_N_EAVE, 0.45, 0.25)
  ridge('u', B_U1, B_N_U1, nc, nh + 0.2, B_N_EAVE, B_N_RIDGE, 0.4)
  gable('v', B_N_U1, nc, nh, B_N_EAVE, B_N_RIDGE, 1)
  for (const [vw, s] of [[B_N_V0, -1], [B_N_V1, 1]] as [number, 1 | -1][]) {
    for (let u = B_U1 + 2.2; u < B_N_U1 - 1; u += 3.3) {
      decal(u, vw, 0, s, 0.1, pointed(0, 1.6, 1.4, 3.6), glass)
      decal(u, vw, 0, s, 0.1, [[-0.45, 7.6], [0.45, 7.6], [0.45, 9.5], [-0.45, 9.5]], glass)
    }
  }
  for (let t = -7.5; t <= 7.5; t += 3.75) {
    decal(B_N_U1, nc, 1, 0, 0.1, [[t - 0.5, 2], [t + 0.5, 2], [t + 0.5, 5], [t - 0.5, 5]], glass)
    decal(B_N_U1, nc, 1, 0, 0.1, [[t - 0.45, 7.6], [t + 0.45, 7.6], [t + 0.45, 9.5], [t - 0.45, 9.5]], glass)
  }

  // stair tower on the west (court) side, pyramid-capped
  solid(B_T_U0, B_T_U1, B_V1 - 0.2, B_T_V1, 0, B_T_EAVE, stone, null, 3)
  cornice(B_T_U0, B_T_U1, B_V1 - 0.2, B_T_V1, B_T_EAVE, 0.4, 0.2)
  {
    const a = B_T_U0 - 0.3, b = B_T_U1 + 0.3, v0 = B_V1 - 0.2, v1 = B_T_V1 + 0.3
    const A = P((a + b) / 2, (v0 + v1) / 2 - 0.5, B_T_TOP), A2 = P((a + b) / 2 + 2.5, (v0 + v1) / 2 - 0.5, B_T_TOP)
    const A1 = P((a + b) / 2 - 2.5, (v0 + v1) / 2 - 0.5, B_T_TOP)
    T.poly([P(a, v1, B_T_EAVE), P(b, v1, B_T_EAVE), A2, A1], roofC, [...k.en(0, 1), 0.8] as V3)
    T.poly([P(b, v1, B_T_EAVE), P(b, v0, B_T_EAVE), A2], roofC, [...k.en(1, 0), 0.8] as V3)
    T.poly([P(a, v0, B_T_EAVE), P(a, v1, B_T_EAVE), A1], roofC, [...k.en(-1, 0), 0.8] as V3)
    void A
  }
  for (let u = B_T_U0 + 2.2; u < B_T_U1 - 1; u += 3.0) {
    decal(u, B_T_V1, 0, 1, 0.1, pointed(0, 0, 1.6, 3.2), u < B_T_U0 + 3 ? door : glass)
    decal(u, B_T_V1, 0, 1, 0.1, [[-0.45, 8], [0.45, 8], [0.45, 10], [-0.45, 10]], glass)
  }
  void rect
}
