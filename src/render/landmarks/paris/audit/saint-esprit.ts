/**
 * Église du Saint-Esprit, 186 avenue Daumesnil, 12e (Paul Tournon, 1928-35; docs/landmarks/MODEL-SAINT-ESPRIT.md).
 * A reinforced-concrete church clad in red-pink brick: a square crossing block under a shallow verdigris dome after
 * Hagia Sophia (22 m span inside, ring of small drum windows), a narthex toward the avenue with a tall arched glazed
 * portal, low aisles and a choir block behind, and the slender square brick bell tower with stepped top and a spire
 * set askew on the avenue.
 * Heights from the IGN lidar MNS (2 m grid read in the nave's own frame): dome crown 37 m, springing ~27-29 m at
 * r 13 m, crossing block 27 m, narthex 20-25 m, aisles and choir 14-17 m, tower body ~42 m, top stages to the lidar's
 * 60 m spire point (cross guessed above it). Commons photos (docs/landmarks/refs/saint-esprit-daumesnil/): colours,
 * the tower's slots and setbacks, the portal; window counts and the link block are guessed.
 * Frame: metres east/north of the OSM way's box centre; u along the nave toward the front (AXIS, NE), v across.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

type Kit = ReturnType<typeof churchKit>
type Tl = ReturnType<typeof tools>

// ── tunables ──
const AXIS = 36                         // +u toward the narthex front (NE, avenue Daumesnil)
const U_BACK = -38, U_CROSS0 = -19, U_CROSS1 = 8, U_FRONT = 20
const V0 = -15, V1 = 18                 // outer aisle walls
const CV0 = -11, CV1 = 14               // crossing block sides
const H_AISLE = 15, H_CHOIR = 16.5, H_CROSS = 27, H_NARTHEX = 21.5
const DOME_U = -5.5, DOME_V = 1.5, DOME_R = 13, DOME_DRUM = 2.0, DOME_CROWN = 37, DOME_N = 28, DRUM_WIN = 24
const PORTAL_W = 9, PORTAL_H = 17       // the tall arched glazed portal on the narthex front
const LINK_U1 = 33, LINK_V0 = 2, LINK_V1 = 12, H_LINK = 10
// tower: its own frame turned TOWER_AXIS from east, centre (TU, TV) in that frame (= e,n 27,28)
const TOWER_AXIS = 55, TU = 38.4, TV = -6.1
const T_W0 = 8.6, T_H0 = 42             // shaft
const T_W1 = 6.6, T_H1 = 48             // first setback
const T_W2 = 4.6, T_H2 = 53             // second setback (lantern)
const SPIRE_R = 1.9, SPIRE_TOP = 62, CROSS_H = 3.5
const BRICK = '#a95a45', BRICK_DK = '#8e4a3a', CONCRETE = '#8f8a80', DOME = '#7d9b8a', ROOF = '#55504c', GLASS = '#2f3a44', DOOR = '#3b2e26'

/** the OSM way's outline (simplified), metres east/north of its box centre */
const OSM: P2[] = [[21.4,37.1],[16.1,27.5],[18.1,26.5],[17.5,25.3],[20.5,23.7],[16.2,17.3],[13.8,16.2],[8.4,23.7],[6.1,26.4],[2.4,23.7],[-36.1,-3.4],[-29.3,-12.9],[-25.5,-18.3],[-21.3,-18.6],[-19.9,-20],[-32.4,-29.6],[-28.1,-35.1],[-22.4,-37.1],[-12.9,-29.8],[-3,-22.3],[6.8,-15.1],[16.5,-7.9],[27,-0.1],[18.8,11.1],[19.8,14.9],[24.4,21.7],[28.4,19.4],[29.1,20.5],[30.9,19.6],[36.1,28.9],[28.7,33],[21.4,37.1]]

/** a surface of revolution about (uc, vc): profile [radius, height] bottom to top */
function lathe(T: Tl, k: Kit, uc: number, vc: number, prof: [number, number][], n: number, col: Rgb): void {
  for (let s = 0; s + 1 < prof.length; s++) {
    const [r0, h0] = prof[s], [r1, h1] = prof[s + 1]
    const c = shade(col, s % 2 ? 1.03 : 0.97)
    for (let i = 0; i < n; i++) {
      const a0 = (i / n) * Math.PI * 2, a1 = ((i + 1) / n) * Math.PI * 2, am = (a0 + a1) / 2
      const q = (a: number, r: number, h: number): V3 => k.P(uc + r * Math.cos(a), vc + r * Math.sin(a), h)
      const pts: V3[] = r1 < 1e-6 ? [q(a0, r0, h0), q(a1, r0, h0), q(am, 0, h1)] : [q(a0, r0, h0), q(a1, r0, h0), q(a1, r1, h1), q(a0, r1, h1)]
      const dh = Math.max(h1 - h0, 0.02)
      T.poly(pts, c, [...k.en(Math.cos(am) * dh, Math.sin(am) * dh), r0 - r1] as V3)
    }
  }
}

export function saintEspritDaumesnil(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(OSM, fit), T = tools(out, F)
  const brick = hex(BRICK), brickDk = hex(BRICK_DK), conc = hex(CONCRETE), dome = hex(DOME), roof = hex(ROOF), glass = hex(GLASS), door = hex(DOOR)
  const k = churchKit({ axisDeg: AXIS, T, roofC: roof, stone: brick, trim: conc, discN: 12, corniceH: 0.6, corniceOut: 0.35 })
  const { solid, decal, round, cornice } = k
  const arch = (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number): void => {
    decal(u, v, nu, nv, 0.05, round(t, y0 - 0.3, w + 0.8, h + 0.5), conc)
    decal(u, v, nu, nv, 0.1, round(t, y0, w, h), glass)
  }

  // the low body: choir block behind, aisles along both sides, flat roofs behind brick parapets
  solid(U_BACK, U_FRONT - 0.5, V0, V1, 0, H_AISLE, brick, roof, 3)
  cornice(U_BACK, U_FRONT - 0.5, V0, V1, H_AISLE, 0.5, 0.25)
  solid(U_BACK, U_CROSS0, CV0 + 1, CV1 - 1, H_AISLE - 0.5, H_CHOIR, brick, roof, 3)
  cornice(U_BACK, U_CROSS0, CV0 + 1, CV1 - 1, H_CHOIR, 0.5, 0.25)
  for (const [vv, s] of [[V0, -1], [V1, 1]] as [number, number][])
    for (let u = U_BACK + 4; u < U_FRONT - 3; u += 4.5) arch(u, vv, 0, s, 0, 4, 2.2, 7.5)
  for (let v = CV0 + 3; v < CV1 - 2; v += 4.5) arch(U_BACK, v, -1, 0, 0, 4, 2.2, 7.5)

  // the crossing block: a brick cube to 27 m, a great arched window in each side, corner piers
  solid(U_CROSS0, U_CROSS1, CV0, CV1, H_AISLE - 0.5, H_CROSS, brick, roof, 3)
  cornice(U_CROSS0, U_CROSS1, CV0, CV1, H_CROSS, 0.7, 0.4)
  const cu = (U_CROSS0 + U_CROSS1) / 2, cv = (CV0 + CV1) / 2
  arch(cu, CV0, 0, -1, 0, H_AISLE + 1.2, 14, 9.5)
  arch(cu, CV1, 0, 1, 0, H_AISLE + 1.2, 14, 9.5)
  arch(U_CROSS0, cv, -1, 0, 0, H_CHOIR + 1, 13, 8.5)
  for (const u of [U_CROSS0, U_CROSS1]) for (const v of [CV0, CV1]) solid(u - 1.2, u + 1.2, v - 1.2, v + 1.2, 0, H_CROSS + 1.2, brickDk, conc, 2)

  // the dome: a low drum ringed with small arched windows, then a shallow spherical cap of verdigris copper
  const dTop = H_CROSS + DOME_DRUM
  lathe(T, k, DOME_U, DOME_V, [[DOME_R, H_CROSS - 0.5], [DOME_R, dTop]], DOME_N, brickDk)
  for (let i = 0; i < DRUM_WIN; i++) {
    const a = (i / DRUM_WIN) * Math.PI * 2, nu = Math.cos(a), nv = Math.sin(a)
    decal(DOME_U + nu * DOME_R, DOME_V + nv * DOME_R, nu, nv, 0.08, round(0, H_CROSS + 0.25, 0.9, 1.5), glass)
  }
  const rise = DOME_CROWN - dTop, RS = (DOME_R * DOME_R + rise * rise) / (2 * rise)
  const prof: [number, number][] = []
  for (let i = 0; i <= 6; i++) { const r = DOME_R * (1 - i / 6); prof.push([r, dTop + Math.sqrt(RS * RS - r * r) - (RS - rise)]) }
  lathe(T, k, DOME_U, DOME_V, [[DOME_R + 0.4, dTop], ...prof], DOME_N, dome)
  lathe(T, k, DOME_U, DOME_V, [[0.25, DOME_CROWN - 0.05], [0.25, DOME_CROWN + 1.6], [0, DOME_CROWN + 1.7]], 6, conc)
  solid(DOME_U - 0.08, DOME_U + 0.08, DOME_V - 0.6, DOME_V + 0.6, DOME_CROWN + 1.1, DOME_CROWN + 1.3, conc, conc, 0)

  // the narthex: a brick front block toward the avenue, the tall arched glazed portal on concrete columns
  solid(U_CROSS1, U_FRONT, CV0 - 1, CV1 + 1, H_AISLE - 0.5, H_NARTHEX, brick, roof, 3)
  cornice(U_CROSS1, U_FRONT, CV0 - 1, CV1 + 1, H_NARTHEX, 0.6, 0.3)
  decal(U_FRONT, cv, 1, 0, 0.05, round(0, 0, PORTAL_W + 2, PORTAL_H + 1), conc)
  decal(U_FRONT, cv, 1, 0, 0.1, round(0, 0.3, PORTAL_W, PORTAL_H), glass)
  decal(U_FRONT, cv, 1, 0, 0.14, round(0, 0, PORTAL_W * 0.45, PORTAL_H * 0.42), door)
  for (const t of [-PORTAL_W / 2, -PORTAL_W / 6, PORTAL_W / 6, PORTAL_W / 2]) solid(U_FRONT, U_FRONT + 0.8, cv + t - 0.35, cv + t + 0.35, 0, PORTAL_H - PORTAL_W / 2, conc, conc, 0)
  solid(U_FRONT - 0.1, U_FRONT + 2.2, cv - PORTAL_W / 2 - 1.5, cv + PORTAL_W / 2 + 1.5, 0, 0.5, conc, conc, 0)
  for (const s of [-1, 1]) arch(U_FRONT, cv + s * (PORTAL_W / 2 + 5), 1, 0, 0, 3, 2.2, 6)

  // a low brick link to the tower
  solid(U_FRONT - 0.5, LINK_U1, LINK_V0, LINK_V1, 0, H_LINK, brick, roof, 3)
  cornice(U_FRONT - 0.5, LINK_U1, LINK_V0, LINK_V1, H_LINK, 0.4, 0.2)

  // the bell tower, askew on the avenue: a brick shaft with tall louvred slots, two setbacks, a spire and a cross
  const t = churchKit({ axisDeg: TOWER_AXIS, T, roofC: roof, stone: brick, trim: conc, discN: 12 })
  const box = (w: number, y0: number, y1: number, col: Rgb): void => t.solid(TU - w / 2, TU + w / 2, TV - w / 2, TV + w / 2, y0, y1, col, conc, 3)
  box(T_W0, 0, T_H0, brick)
  t.cornice(TU - T_W0 / 2, TU + T_W0 / 2, TV - T_W0 / 2, TV + T_W0 / 2, T_H0, 0.6, 0.3)
  box(T_W1, T_H0, T_H1, brick)
  t.cornice(TU - T_W1 / 2, TU + T_W1 / 2, TV - T_W1 / 2, TV + T_W1 / 2, T_H1, 0.5, 0.25)
  box(T_W2, T_H1, T_H2, brickDk)
  for (const [nu, nv] of [[1, 0], [-1, 0], [0, 1], [0, -1]] as [number, number][]) {
    const fu = TU + nu * T_W0 / 2, fv = TV + nv * T_W0 / 2
    for (const s of [-1.9, 0, 1.9]) t.decal(fu, fv, nu, nv, 0.06, round(s, T_H0 - 13, 1.1, 11), shade(glass, 1.2))
    for (const s of [-1.9, 0, 1.9]) t.decal(fu, fv, nu, nv, 0.06, [[s - 0.3, 6], [s + 0.3, 6], [s + 0.3, T_H0 - 16], [s - 0.3, T_H0 - 16]], brickDk)
    const gu = TU + nu * T_W1 / 2, gv = TV + nv * T_W1 / 2
    for (const s of [-1.2, 1.2]) t.decal(gu, gv, nu, nv, 0.06, round(s, T_H0 + 1, 0.9, 4.2), glass)
    const hu = TU + nu * T_W2 / 2, hv = TV + nv * T_W2 / 2
    t.decal(hu, hv, nu, nv, 0.06, round(0, T_H1 + 1, 1.4, 3.4), glass)
  }
  t.decal(TU + T_W0 / 2, TV, 1, 0, 0.06, round(0, 0, 3.2, 5.5), conc)
  t.decal(TU + T_W0 / 2, TV, 1, 0, 0.1, round(0, 0, 2.4, 5), door)
  lathe(T, t, TU, TV, [[SPIRE_R * 1.3, T_H2], [SPIRE_R, T_H2 + 1], [0, SPIRE_TOP]], 8, conc)
  t.solid(TU - 0.1, TU + 0.1, TV - 0.1, TV + 0.1, SPIRE_TOP - 0.3, SPIRE_TOP + CROSS_H, conc, conc, 0)
  t.solid(TU - 0.1, TU + 0.1, TV - 0.9, TV + 0.9, SPIRE_TOP + CROSS_H * 0.6, SPIRE_TOP + CROSS_H * 0.6 + 0.25, conc, conc, 0)
}
