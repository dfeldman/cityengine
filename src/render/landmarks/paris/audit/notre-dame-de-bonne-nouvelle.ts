/**
 * ÉGLISE NOTRE-DAME-DE-BONNE-NOUVELLE (2e, rue de la Lune / rue Notre-Dame-de-Bonne-Nouvelle; Godde 1823-30; OSM
 * way/55178129). A plain neoclassical church of buff ashlar on a rusticated base: a pedimented Greek Doric portico on the
 * street front, long walls with tall round-headed windows, a nave under a slate gable between lower aisles, low annexes
 * to the east, and the old belfry (a square stone tower with a lead cap) at the south-west corner on rue de la Lune.
 * Measured: the OSM outline (axis 267 deg from east, 29 m wide, 38 m long, annex east) and the IGN lidar MNS (nave ridge
 * about 19.5 m, aisles and annexes about 11 m, belfry about 27 m). Portico and window layout from Commons photos
 * (docs/landmarks/MODEL-NDBN.md). Church (u, v) frame: u from the portico toward the south apse, v across (east
 * positive), origin = the portico's front centre.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { prism as cyl } from '../../../models.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

// ── tunables (metres, church frame) ────────────────────────────────────────────────────────────────────────────
const AXIS_DEG = 267
const HALF = 14.5, U_END = 38.5, U_F = 5.2           // half width, length, the front wall (portico stands before it)
const AISLE_H = 11.0, BASE_H = 3.8
const NAVE_HALF = 8.3, NAVE_EAVE = 15.6, NAVE_RIDGE = 19.6
const ANNEX_V = 28.4, ANNEX_H = 10.2
const COL_N = 4, COL_PITCH = 4.5, COL_R = 0.78, COL_H = 8.6, COL_U = 2.4, STEPS = 4
const ENTAB = 1.6, PED_RISE = 2.6, PORT_V = 8.6
const TOWER_U = 40.3, TOWER_V = -13.7, TOWER_W = 2.4, TOWER_H = 22, BELL_H = 3.6
const STONE = '#cdbd97', TRIM = '#d9cba6', BASE = '#b9a982', ROOF = '#5b5f66', LEAD = '#7a8086', GLASS = '#2f3641', DOOR = '#4a3b30'

export const RING: P2[] = ([[1345.5, 995.1], [1335.0, 991.3], [1327.4, 989.5], [1305.8, 984.6], [1300.8, 982.9], [1301.0, 988.2], [1301.9, 1003.3], [1302.9, 1025.9], [1310.4, 1025.4], [1323.0, 1024.7], [1330.0, 1024.1], [1331.6, 1023.7], [1333.7, 1015.7], [1334.7, 1014.0], [1336.6, 1009.1], [1340.4, 1009.9], [1341.8, 1010.2]] as P2[]).map(([x, z]) => [x - 1320, z - 1005] as P2)

const A = (AXIS_DEG * Math.PI) / 180

export function notreDameDeBonneNouvelle(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(RING, fit), T = tools(out, F)
  const stone: Rgb = hex(STONE), trim: Rgb = hex(TRIM), base: Rgb = hex(BASE), roofC: Rgb = hex(ROOF), lead: Rgb = hex(LEAD), glass: Rgb = hex(GLASS), door: Rgb = hex(DOOR)
  const { en, P, solid, decal, round: arch, cornice, ridge, gable } = churchKit({ axisDeg: AXIS_DEG, T, roofC, stone, trim, corniceH: 0.6, corniceOut: 0.3 })
  const win = (u: number, v: number, nv: number, y0: number, w: number, h: number): void => {
    decal(u, v, 0, nv, 0.04, arch(0, y0 - 0.12, w + 0.5, h + 0.25), trim)
    decal(u, v, 0, nv, 0.09, arch(0, y0, w, h), glass)
  }

  // ── aisles and rusticated base ──
  solid(U_F, U_END, -HALF, HALF, 0, AISLE_H, stone, lead, 3)
  solid(U_F - 0.1, U_END + 0.1, -HALF - 0.12, HALF + 0.12, 0, BASE_H, base, base, 2)
  for (let y = 0.9; y < BASE_H; y += 0.9) for (const s of [-1, 1]) solid(U_F, U_END, s > 0 ? HALF + 0.12 : -HALF - 0.17, s > 0 ? HALF + 0.17 : -HALF - 0.12, y, y + 0.08, shade(base, 0.8), null, 0)  // courses
  cornice(U_F, U_END, -HALF, HALF, AISLE_H, 0.8, 0.35)
  // ── nave ──
  solid(U_F, U_END, -NAVE_HALF, NAVE_HALF, AISLE_H, NAVE_EAVE, stone, null, 3)
  cornice(U_F, U_END, -NAVE_HALF, NAVE_HALF, NAVE_EAVE, 0.7, 0.35)
  ridge('u', U_F, U_END, 0, NAVE_HALF + 0.35, NAVE_EAVE, NAVE_RIDGE, 0.35)
  gable('u', U_END, 0, NAVE_HALF + 0.35, NAVE_EAVE, NAVE_RIDGE, 1, stone)
  // aisle roofs: lean-to slates against the nave wall
  for (const s of [-1, 1]) T.poly([P(U_F, s * HALF, AISLE_H), P(U_END, s * HALF, AISLE_H), P(U_END, s * NAVE_HALF, AISLE_H + 1.8), P(U_F, s * NAVE_HALF, AISLE_H + 1.8)], lead, [...en(0, s), 1] as V3)
  // windows along the long walls and in the nave clerestory
  const nb = 8, bay = (U_END - U_F - 2) / nb
  for (let i = 0; i < nb; i++) {
    const u = U_F + 1 + (i + 0.5) * bay
    for (const s of [-1, 1]) {
      win(u, s * HALF, s, 4.9, 2.1, 5.2)
      decal(u, s * HALF, 0, s, 0.05, [[-1.5, 4.1], [1.5, 4.1], [1.5, 4.4], [-1.5, 4.4]], shade(stone, 0.9))
      win(u, s * NAVE_HALF, s, AISLE_H + 2.2, 1.7, NAVE_EAVE - AISLE_H - 2.6)
    }
  }
  for (let i = 0; i <= nb; i++) for (const s of [-1, 1]) {                      // pilaster strips between bays
    const u = U_F + 1 + i * bay
    solid(u - 0.3, u + 0.3, s > 0 ? HALF : -HALF - 0.1, s > 0 ? HALF + 0.1 : -HALF, BASE_H, AISLE_H, shade(stone, 1.03), null, 0)
  }
  // ── east annexes ──
  solid(U_F + 4, U_END - 8, HALF - 0.1, ANNEX_V, 0, ANNEX_H, shade(stone, 0.95), lead, 3)
  solid(U_END - 3.8, U_END + 1.2, HALF - 0.1, ANNEX_V + 0.5, 0, ANNEX_H - 0.5, shade(stone, 0.95), lead, 3)
  for (let i = 0; i < 4; i++) win(U_F + 7 + i * 5.2, ANNEX_V, 1, 2.4, 1.5, 3.8)

  // ── west front wall and portico ──
  decal(U_F, 0, -1, 0, 0.04, [[-HALF, 0], [HALF, 0], [HALF, BASE_H], [-HALF, BASE_H]], base)
  gable('u', U_F - 0.2, 0, NAVE_HALF + 0.35, NAVE_EAVE, NAVE_RIDGE, -1, stone)
  decal(U_F, 0, -1, 0, 0.1, arch(0, BASE_H + 1.0, 5.5, 7.5), shade(stone, 0.88))            // the recessed portal, a plain round-headed bay
  decal(U_F, 0, -1, 0, 0.14, [[-1.7, BASE_H - 3.5], [1.7, BASE_H - 3.5], [1.7, BASE_H + 4.8], [-1.7, BASE_H + 4.8]], door)
  // steps, stylobate, columns, entablature, pediment
  const rise = 0.2
  for (let k = 0; k < STEPS; k++) solid(COL_U - 1.9 + k * 0.45, U_F, -PORT_V - 1.2 + k * 0.1, PORT_V + 1.2 - k * 0.1, 0, rise * (k + 1), shade(base, 1.04), shade(base, 1.0), 0)
  const bs = rise * STEPS
  solid(COL_U - 1.0, U_F, -PORT_V, PORT_V, 0, bs + 0.2, shade(base, 1.04), shade(base, 1.0), 0)
  const c0 = -((COL_N - 1) / 2) * COL_PITCH
  for (let i = 0; i < COL_N; i++) {
    const [e, n] = en(COL_U, c0 + i * COL_PITCH), p = F.xz(e, n)
    cyl(out, p.x, p.z, F.y0 + bs, F.y0 + bs + COL_H, COL_R, 16, shade(stone, 1.03), 0, COL_R * 0.86, true, 0)
    cyl(out, p.x, p.z, F.y0 + bs + COL_H, F.y0 + bs + COL_H + 0.35, COL_R * 1.2, 4, trim, 0, COL_R * 1.2, true, Math.PI / 4 + A)
  }
  const yE = bs + COL_H + 0.35
  solid(COL_U - 0.8, U_F, -PORT_V, PORT_V, yE, yE + ENTAB, trim, trim, 0)
  for (let i = -6; i <= 6; i++) decal(COL_U - 0.8, 0, -1, 0, 0.03, [[i * 1.25 - 0.2, yE + 0.7], [i * 1.25 + 0.2, yE + 0.7], [i * 1.25 + 0.2, yE + ENTAB - 0.1], [i * 1.25 - 0.2, yE + ENTAB - 0.1]], shade(stone, 0.78))
  solid(COL_U - 1.1, U_F, -PORT_V - 0.35, PORT_V + 0.35, yE + ENTAB, yE + ENTAB + 0.5, trim, trim, 0)
  const yP = yE + ENTAB + 0.5
  ridge('u', COL_U - 1.1, U_F, 0, PORT_V + 0.35, yP, yP + PED_RISE, 0.05)
  gable('u', COL_U - 1.1, 0, PORT_V + 0.35, yP, yP + PED_RISE, -1, shade(stone, 0.96))
  for (const s of [-1, 1]) solid(COL_U - 0.8, U_F, s * (PORT_V - 0.6) - 0.6, s * (PORT_V - 0.6) + 0.6, bs, yE, shade(stone, 0.98), null, 0)   // antae

  // ── belfry: square stone tower with lead cap, south-west corner ──
  const tw = TOWER_W
  solid(TOWER_U - tw, TOWER_U + tw, TOWER_V - tw, TOWER_V + tw, 0, TOWER_H, stone, null, 3)
  cornice(TOWER_U - tw, TOWER_U + tw, TOWER_V - tw, TOWER_V + tw, TOWER_H, 0.6, 0.25)
  solid(TOWER_U - tw + 0.2, TOWER_U + tw - 0.2, TOWER_V - tw + 0.2, TOWER_V + tw - 0.2, TOWER_H, TOWER_H + BELL_H, shade(stone, 1.02), null, 0)
  for (const [nu, nv] of [[1, 0], [-1, 0], [0, 1], [0, -1]] as [number, number][]) {
    const u = TOWER_U + nu * (tw - 0.2), v = TOWER_V + nv * (tw - 0.2)
    decal(u, v, nu, nv, 0.04, arch(0, TOWER_H + 0.5, 1.5, 2.6), glass)
    decal(TOWER_U + nu * tw, TOWER_V + nv * tw, nu, nv, 0.05, arch(0, 5.0, 1.0, 2.6), glass)
  }
  const th = TOWER_H + BELL_H, w2 = tw - 0.2
  for (let i = 0; i < 4; i++) {
    const [a0, b0] = [[-1, -1], [1, -1], [1, 1], [-1, 1]][i], [a1, b1] = [[-1, -1], [1, -1], [1, 1], [-1, 1]][(i + 1) % 4]
    T.poly([P(TOWER_U + a0 * w2, TOWER_V + b0 * w2, th), P(TOWER_U + a1 * w2, TOWER_V + b1 * w2, th), P(TOWER_U + a1 * 0.4, TOWER_V + b1 * 0.4, th + 2.2), P(TOWER_U + a0 * 0.4, TOWER_V + b0 * 0.4, th + 2.2)], lead, [...en(a0 + a1, b0 + b1), 0.5] as V3)
  }
  solid(TOWER_U - 0.4, TOWER_U + 0.4, TOWER_V - 0.4, TOWER_V + 0.4, th + 2.2, th + 3.0, lead, lead, 0)
  for (let i = 0; i < 4; i++) {
    const [a0, b0] = [[-1, -1], [1, -1], [1, 1], [-1, 1]][i], [a1, b1] = [[-1, -1], [1, -1], [1, 1], [-1, 1]][(i + 1) % 4]
    T.poly([P(TOWER_U + a0 * 0.4, TOWER_V + b0 * 0.4, th + 3.0), P(TOWER_U + a1 * 0.4, TOWER_V + b1 * 0.4, th + 3.0), P(TOWER_U, TOWER_V, th + 4.8)], lead, [...en(a0 + a1, b0 + b1), 0.6] as V3)
  }
}
