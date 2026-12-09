/**
 * ÉGLISE SAINT-PHILIPPE-DU-ROULE (8e, rue du Faubourg-Saint-Honoré; Chalgrin 1774-84; OSM way/68831257). A Roman-style
 * basilica of pale limestone: a pedimented portico of four unfluted Greek Doric columns on a stepped base, a flat
 * ashlar facade with three arched doors and windows over them, side aisles with round-headed windows under a
 * parapet, a taller clerestory nave with a long slate gable roof (barrel vault inside) and a semicircular apse.
 * Measured: the OSM outline (axis 65 deg from east, 27 m wide, 66 m long) and the 22 m height of the older entry; the
 * portico, window bays and apse are drawn from memory of Chalgrin's plan (docs/landmarks/MODEL-ST-PHILIPPE.md).
 * Church (u, v) frame: u from the portico front toward the apse, v across; origin = the portico's centre.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import { prism as cyl } from '../../../models.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

// ── tunables (metres, church frame) ────────────────────────────────────────────────────────────────────────────
const AXIS_DEG = 65
const U_F = 4.6                // the facade wall (portico stands in front of it)
const U_APSE = 59              // aisle ends / apse springs
const AISLE_V = 13.5, AISLE_H = 11, PARAPET = 0.9
const NAVE_V = 6.9, NAVE_EAVE = 19.2, NAVE_RIDGE = 22.4
const BAY = 4.2
const COL_R = 0.62, COL_H = 8.6, COL_N = 4, COL_PITCH = 3.9, COL_U = 1.1
const ENTAB = 1.7, PED_RISE = 2.5, PORT_V = 8.0
const STEPS = 5
const STONE = '#cfc3a4', TRIM = '#dbd0b4', ROOF = '#6b7077', LEAD = '#767b80', GLASS = '#343c4c', DOOR = '#4a3f36', DARK = '#26272c'

export const RING: P2[] = ([[-1582.8, 1440.9], [-1585.6, 1435.3], [-1584.6, 1434.8], [-1594.8, 1413.8], [-1595.0, 1414.0], [-1599.1, 1406.0], [-1574.9, 1393.8], [-1573.9, 1395.8], [-1570.8, 1401.8], [-1571.1, 1402.0], [-1560.8, 1422.8], [-1559.4, 1422.1], [-1557.8, 1425.3], [-1555.9, 1429.0], [-1556.4, 1429.2], [-1546.3, 1449.3], [-1552.2, 1452.2], [-1551.0, 1454.7], [-1554.3, 1456.3], [-1554.2, 1457.0], [-1554.4, 1458.2], [-1554.6, 1458.8], [-1555.2, 1459.7], [-1555.7, 1460.2], [-1556.5, 1460.8], [-1557.2, 1461.1], [-1558.4, 1461.3], [-1559.5, 1461.2], [-1560.6, 1460.7], [-1561.1, 1460.4], [-1561.6, 1460.0], [-1564.9, 1461.7], [-1566.2, 1459.2], [-1571.7, 1461.9], [-1574.9, 1455.6]] as P2[]).map(([x, z]) => [x + 1587, z - 1400] as P2)

const A = (AXIS_DEG * Math.PI) / 180

export function saintPhilippeDuRoule(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(RING, fit), T = tools(out, F)
  const stone: Rgb = hex(STONE), trim: Rgb = hex(TRIM), roofC: Rgb = hex(ROOF), lead: Rgb = hex(LEAD), glass: Rgb = hex(GLASS), door: Rgb = hex(DOOR), dark: Rgb = hex(DARK)
  const { en, P, solid, decal, round: arch, cornice, ridge, gable } = churchKit({ axisDeg: AXIS_DEG, T, roofC, stone, trim, corniceH: 0.6, corniceOut: 0.35 })
  const win = (u: number, v: number, nu: number, nv: number, t: number, y0: number, w: number, h: number): void => {
    decal(u, v, nu, nv, 0.04, arch(t, y0 - 0.15, w + 0.6, h + 0.3), trim)
    decal(u, v, nu, nv, 0.09, arch(t, y0, w, h), glass)
  }

  // ── aisles: ashlar block, string course, parapet, round-headed windows ──
  solid(U_F, U_APSE, -AISLE_V, AISLE_V, 0, AISLE_H, stone, lead, 3)
  cornice(U_F, U_APSE, -AISLE_V, AISLE_V, AISLE_H, 0.7, 0.4)
  for (const s of [-1, 1]) solid(U_F - 0.4, U_APSE + 0.4, s > 0 ? AISLE_V - 0.5 : -AISLE_V - 0.1, s > 0 ? AISLE_V + 0.1 : -AISLE_V + 0.5, AISLE_H, AISLE_H + PARAPET, trim, trim, 0)
  const nb = Math.round((U_APSE - U_F - 2) / BAY), u0 = U_F + 1
  for (let i = 0; i < nb; i++) {
    const u = u0 + (i + 0.5) * ((U_APSE - U_F - 2) / nb)
    for (const s of [-1, 1]) {
      win(u, s * AISLE_V, 0, s, 0, 3.4, 2.2, 5.6)
      decal(u, s * AISLE_V, 0, s, 0.03, [[-1.5, 1.2], [1.5, 1.2], [1.5, 1.45], [-1.5, 1.45]], shade(stone, 0.9))   // sill
    }
  }
  for (let i = 0; i <= nb; i++) {                          // pilaster strips between bays
    const u = u0 + i * ((U_APSE - U_F - 2) / nb)
    for (const s of [-1, 1]) solid(u - 0.3, u + 0.3, s > 0 ? AISLE_V : -AISLE_V - 0.12, s > 0 ? AISLE_V + 0.12 : -AISLE_V, 0, AISLE_H, shade(stone, 0.98), null, 0)
  }
  // low plinth course (rustication line) round the aisles
  solid(U_F - 0.1, U_APSE + 0.1, -AISLE_V - 0.18, AISLE_V + 0.18, 0, 1.2, shade(stone, 0.9), shade(stone, 0.9), 2)

  // ── nave: clerestory walls over the aisle roofs, arched windows, long slate gable ──
  solid(U_F, U_APSE, -NAVE_V, NAVE_V, AISLE_H, NAVE_EAVE, stone, null, 3)
  cornice(U_F, U_APSE, -NAVE_V, NAVE_V, NAVE_EAVE, 0.8, 0.45)
  ridge('u', U_F, U_APSE, 0, NAVE_V + 0.4, NAVE_EAVE, NAVE_RIDGE, 0.5)
  const nn = Math.round((U_APSE - U_F - 2) / BAY)
  for (let i = 0; i < nn; i++) {
    const u = u0 + (i + 0.5) * ((U_APSE - U_F - 2) / nn)
    for (const s of [-1, 1]) win(u, s * NAVE_V, 0, s, 0, 13.4, 2.0, 4.8)
  }

  // ── apse: half drum the nave's width, half-cone roof ──
  const arcN = 14, cr = NAVE_V, apse: P2[] = [], ring2: P2[] = []
  for (let i = 0; i <= arcN; i++) { const a = -Math.PI / 2 + (i / arcN) * Math.PI; apse.push(en(U_APSE + cr * Math.cos(a), cr * Math.sin(a))) }
  for (let i = 0; i <= arcN; i++) { const a = -Math.PI / 2 + (i / arcN) * Math.PI; ring2.push(en(U_APSE + (cr + 0.4) * Math.cos(a), (cr + 0.4) * Math.sin(a))) }
  T.prism([...apse, en(U_APSE, cr), en(U_APSE, -cr)], 0, AISLE_H + 5.5, stone, null, 3)
  T.prism([...ring2, en(U_APSE, cr + 0.4), en(U_APSE, -cr - 0.4)], NAVE_EAVE - 0.8 - 2.2, NAVE_EAVE - 2.2, trim, null, 0)
  T.prism([...apse, en(U_APSE, cr), en(U_APSE, -cr)], AISLE_H + 5.5, NAVE_EAVE - 3, stone, null, 3)
  for (let i = 0; i < arcN; i++) {
    const a0 = -Math.PI / 2 + (i / arcN) * Math.PI, a1 = -Math.PI / 2 + ((i + 1) / arcN) * Math.PI, R = cr + 0.4
    T.poly([P(U_APSE + R * Math.cos(a0), R * Math.sin(a0), NAVE_EAVE - 3), P(U_APSE + R * Math.cos(a1), R * Math.sin(a1), NAVE_EAVE - 3), P(U_APSE, 0, NAVE_EAVE + 1.6)], roofC, [...en(Math.cos((a0 + a1) / 2), Math.sin((a0 + a1) / 2)), 0.8] as V3)
  }
  for (const k of [-1, 0, 1]) {                             // three arched lights on the apse
    const a = k * 0.8, u = U_APSE + cr * Math.cos(a), v = cr * Math.sin(a), nu = Math.cos(a), nv = Math.sin(a)
    T.poly(arch(0, 5, 1.9, 6).map(([t, y]) => P(u - nv * t + nu * 0.05, v + nu * t + nv * 0.05, y)), glass, [...en(nu, nv), 0] as V3)
  }

  // ── west front: facade wall, three doors, windows over, great portico ──
  const WU = U_F
  decal(WU, 0, -1, 0, 0.03, [[-AISLE_V, 0], [AISLE_V, 0], [AISLE_V, 0.9], [-AISLE_V, 0.9]], shade(stone, 0.9))
  for (const [t, w, h] of [[0, 3.4, 6.4], [-6.6, 2.2, 4.6], [6.6, 2.2, 4.6]] as [number, number, number][]) {
    decal(WU, 0, -1, 0, 0.05, arch(t, 0, w + 0.7, h + 0.4), trim)
    decal(WU, 0, -1, 0, 0.1, arch(t, 0, w, h), door)
  }
  for (const t of [-6.6, 0, 6.6]) {                        // windows over the doors
    decal(WU, 0, -1, 0, 0.05, [[t - 1.1, 8.2], [t + 1.1, 8.2], [t + 1.1, 11.3], [t - 1.1, 11.3]], trim)
    decal(WU, 0, -1, 0, 0.1, [[t - 0.8, 8.5], [t + 0.8, 8.5], [t + 0.8, 11.0], [t - 0.8, 11.0]], glass)
  }
  win(WU, 0, -1, 0, -10.2, 2.2, 1.8, 5.6); win(WU, 0, -1, 0, 10.2, 2.2, 1.8, 5.6)
  decal(WU, 0, -1, 0, 0.05, [[-AISLE_V, AISLE_H - 0.5], [AISLE_V, AISLE_H - 0.5], [AISLE_V, AISLE_H], [-AISLE_V, AISLE_H]], trim)
  gable('u', U_F, 0, NAVE_V + 0.4, NAVE_EAVE, NAVE_RIDGE, -1)
  decal(WU, 0, -1, 0, 0.06, arch(0, 14.3, 2.6, 3.6), shade(stone, 0.88))        // blind lunette in the nave front
  decal(WU, 0, -1, 0, 0.1, arch(0, 14.5, 1.9, 3.1), glass)
  // portico: steps, stylobate, columns, entablature, pediment
  const colU = COL_U, c0 = -((COL_N - 1) / 2) * COL_PITCH
  for (let k = 0; k < STEPS; k++) solid(-1.9 + k * 0.5 + 0.4, U_F, -PORT_V - 1 + k * 0.1, PORT_V + 1 - k * 0.1, 0, 0.22 * (k + 1) + 0.0, shade(stone, 0.95), shade(stone, 0.9), 0)
  const base = 0.22 * STEPS
  solid(-0.9, U_F, -PORT_V, PORT_V, 0, base + 0.15, shade(stone, 0.95), shade(stone, 0.92), 0)
  for (let i = 0; i < COL_N; i++) {
    const [e, n] = en(colU, c0 + i * COL_PITCH), p = F.xz(e, n)
    cyl(out, p.x, p.z, F.y0 + base, F.y0 + base + COL_H, COL_R, 14, shade(stone, 1.02), 0, COL_R * 0.88, true, 0)
    cyl(out, p.x, p.z, F.y0 + base + COL_H, F.y0 + base + COL_H + 0.3, COL_R * 1.15, 4, trim, 0, COL_R * 1.2, true, Math.PI / 4 + A)
  }
  const yE = base + COL_H + 0.3
  solid(-0.2, U_F, -PORT_V, PORT_V, yE, yE + ENTAB, trim, trim, 0)                // architrave + frieze
  for (let i = -6; i <= 6; i++) {                          // triglyph ticks on the frieze
    const t = i * 1.2
    decal(-0.2, 0, -1, 0, 0.03, [[t - 0.18, yE + 0.8], [t + 0.18, yE + 0.8], [t + 0.18, yE + ENTAB - 0.05], [t - 0.18, yE + ENTAB - 0.05]], shade(stone, 0.75))
  }
  solid(-0.6, U_F, -PORT_V - 0.4, PORT_V + 0.4, yE + ENTAB, yE + ENTAB + 0.5, trim, trim, 0)
  const yP = yE + ENTAB + 0.5
  ridge('u', -0.6, U_F, 0, PORT_V + 0.4, yP, yP + PED_RISE, 0.1)
  gable('u', -0.6, 0, PORT_V + 0.4, yP, yP + PED_RISE, -1, shade(stone, 0.93))
  // end piers of the portico meeting the facade
  for (const s of [-1, 1]) solid(-0.2, U_F, s * (PORT_V - 0.5) - 0.5, s * (PORT_V - 0.5) + 0.5, base, yE, shade(stone, 0.97), null, 0)
  // aisle-front pilasters at the corners
  for (const s of [-1, 1]) solid(U_F - 0.3, U_F + 0.5, s * AISLE_V - 0.5 + (s > 0 ? 0 : 0), s * AISLE_V + 0.5, 0, AISLE_H + PARAPET, shade(stone, 0.97), trim, 0)
  void dark
}
