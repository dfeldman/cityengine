/**
 * ÉGLISE SAINT-EUGÈNE-SAINTE-CÉCILE (9e, rue Sainte-Cécile; Louis-Auguste Boileau and Lusson 1854-56; OSM way/50371917).
 * The first Paris church with a cast-iron frame, in cream limestone: a steep-gabled nave front with a big rose window,
 * a pointed portal under a gablet and slender octagonal pinnacles, low aisle fronts with paired lancets and an oculus,
 * a long nave under a slate gable with lancet clerestory, and aisle walls broken into one transverse gable per bay.
 * Measured: the OSM outline (25 m wide, 48 m long, axis 265 deg from east, a lower annex along the east wall) and the
 * IGN lidar MNS (nave ridge about 25.5 m, aisle cross-gable ridges about 15.5 m). Window and gable details from
 * Commons photos (docs/landmarks/MODEL-SE-SC.md). Church (u, v) frame: u from the facade toward the apse, v across
 * (east positive), origin = the facade centre.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex, shade } from '../../kit.ts'
import { registerRing, tools, type P2, type V3 } from '../museums/enframe.ts'
import type { Rgb } from '../../../models.ts'
import { churchKit } from '../catholic/common.ts'

// ── tunables (metres, church frame) ────────────────────────────────────────────────────────────────────────────
const AXIS_DEG = 265.2
const HALF = 12.5, U_END = 48                        // whole width / length
const NAVE_HALF = 7.0, NAVE_EAVE = 19.8, NAVE_RIDGE = 25.5
const AISLE_EAVE = 11.0, AISLE_RIDGE = 15.6, BAYS = 9, BAY_PIER = 0.7
const FACE_PEAK = 26.2, ROSE_Y = 16.2, ROSE_R = 2.6
const ANNEX_V = 16.2, ANNEX_U0 = 6.5, ANNEX_U1 = 47.9, ANNEX_H = 8.5
const STONE = '#d6c59c', TRIM = '#e2d4b0', ROOF = '#575b64', GLASS = '#2e3540', DOOR = '#7a2a2a'

export const RING: P2[] = ([[1100.9, 1453.8], [1125.7, 1451.7], [1126.8, 1451.7], [1126.3, 1446.1], [1128.4, 1445.2], [1127.1, 1421.2], [1127.0, 1403.6], [1122.2, 1403.7], [1103.8, 1404.3], [1099.7, 1405.7], [1096.4, 1406.2], [1096.3, 1411.5], [1097.2, 1416.4], [1097.7, 1421.4], [1098.3, 1426.4], [1099.1, 1436.3], [1100.2, 1446.3]] as P2[]).map(([x, z]) => [x - 1112, z - 1428] as P2)

export function saintEugeneSainteCecile(out: MeshBuilder, fit: Fit): void {
  const F = registerRing(RING, fit), T = tools(out, F)
  const stone: Rgb = hex(STONE), trim: Rgb = hex(TRIM), roofC: Rgb = hex(ROOF), glass: Rgb = hex(GLASS), door: Rgb = hex(DOOR)
  const { en, P, solid, decal, pointed, disc, cornice, ridge, gable } = churchKit({ axisDeg: AXIS_DEG, T, roofC, stone, trim, discN: 20, corniceH: 0.5, corniceOut: 0.25 })
  const FACE = -1
  const fd = (off: number, pts: [number, number][], col: Rgb): void => decal(0, 0, FACE, 0, off, pts.map(([t, y]) => [-t, y] as [number, number]), col)
  const lancet = (u: number, v: number, nv: number, y0: number, w: number, h: number): void => {
    decal(u, v, 0, nv, 0.04, pointed(0, y0 - 0.15, w + 0.6, h + 0.3), trim)
    decal(u, v, 0, nv, 0.09, pointed(0, y0, w, h), glass)
  }

  // ── aisles (a block with a transverse gable per bay) and nave ──
  solid(0, U_END, -HALF, HALF, 0, AISLE_EAVE, stone, null, 3)
  solid(-0.1, U_END + 0.1, -HALF - 0.12, HALF + 0.12, 0, 1.0, shade(stone, 0.9), shade(stone, 0.9), 2)
  const bay = (U_END - 3) / BAYS, u0 = 1.5
  for (let i = 0; i < BAYS; i++) {
    const uc = u0 + (i + 0.5) * bay, half = bay / 2 - BAY_PIER / 2
    for (const s of [-1, 1]) {
      const vE = s * HALF
      ridge('v', s * NAVE_HALF, vE, uc, half, AISLE_EAVE, AISLE_RIDGE, 0.15)
      gable('v', vE, uc, half, AISLE_EAVE, AISLE_RIDGE, s as 1 | -1, stone)
      lancet(uc, vE, s, 3.0, 1.9, 6.3)
      decal(uc, vE, 0, s, 0.06, [[-1.6, 1.0], [1.6, 1.0], [1.6, 1.3], [-1.6, 1.3]], shade(stone, 0.88))
    }
  }
  for (let i = 0; i <= BAYS; i++) for (const s of [-1, 1]) {            // buttress piers between the gables
    const u = u0 + i * bay
    solid(u - 0.4, u + 0.4, s > 0 ? HALF : -HALF - 0.45, s > 0 ? HALF + 0.45 : -HALF, 0, AISLE_EAVE + 0.4, shade(stone, 1.03), trim, 0)
  }
  solid(0, U_END, -NAVE_HALF, NAVE_HALF, AISLE_EAVE, NAVE_EAVE, stone, null, 3)
  cornice(0, U_END, -NAVE_HALF, NAVE_HALF, NAVE_EAVE, 0.5, 0.25)
  ridge('u', 0, U_END, 0, NAVE_HALF + 0.25, NAVE_EAVE, NAVE_RIDGE, 0.3)
  for (let i = 0; i < BAYS; i++) {                                  // clerestory lancets over the aisle roofs
    const uc = u0 + (i + 0.5) * bay
    for (const s of [-1, 1]) lancet(uc, s * NAVE_HALF, s, AISLE_RIDGE + 0.3, 1.7, NAVE_EAVE - AISLE_RIDGE - 0.7)
  }
  gable('u', U_END, 0, NAVE_HALF + 0.25, NAVE_EAVE, NAVE_RIDGE, 1, stone)

  // east annex (sacristy and chapels), lower, with a flat lead roof
  solid(ANNEX_U0, ANNEX_U1, HALF - 0.1, ANNEX_V, 0, ANNEX_H, shade(stone, 0.96), shade(roofC, 1.1), 3)
  for (let i = 0; i < 6; i++) { const u = ANNEX_U0 + 3 + i * ((ANNEX_U1 - ANNEX_U0 - 4) / 5); lancet(u, ANNEX_V, 1, 2.4, 1.3, 4.2) }

  // ── facade ──
  const FV = HALF
  solid(-0.5, 0.1, -FV, FV, 0, AISLE_EAVE - 1.5, shade(stone, 1.02), null, 3)                  // aisle fronts (lean-to ends)
  for (const s of [-1, 1]) {
    T.poly([P(-0.5, s * FV, AISLE_EAVE - 1.5), P(-0.5, s * NAVE_HALF, AISLE_EAVE + 2.2), P(0.1, s * NAVE_HALF, AISLE_EAVE + 2.2), P(0.1, s * FV, AISLE_EAVE - 1.5)], shade(stone, 0.8), [0, 0, 1] as V3)
    const vc = s * (NAVE_HALF + FV) / 2
    for (const dv of [-1.1, 1.1]) { fd(0.62, pointed(vc + dv, 3.4, 1.0, 3.6).map(([t, y]) => [t, y] as [number, number]), trim); fd(0.67, pointed(vc + dv, 3.55, 0.7, 3.3), glass) }
    fd(0.62, disc(vc, 8.0, 0.75), trim); fd(0.67, disc(vc, 8.0, 0.55), glass)
  }
  // nave front: wall rising to the steep gable
  solid(-0.7, 0.2, -NAVE_HALF, NAVE_HALF, AISLE_EAVE - 1.5, NAVE_EAVE, stone, null, 3)
  gable('u', -0.7, 0, NAVE_HALF + 0.25, NAVE_EAVE, FACE_PEAK, -1, shade(stone, 1.02))
  solid(0.0, 0.8, -NAVE_HALF - 0.05, NAVE_HALF + 0.05, 0, 0.3, stone, stone, 0)
  // rose window
  fd(0.85, disc(0, ROSE_Y, ROSE_R + 0.45), trim); fd(0.9, disc(0, ROSE_Y, ROSE_R), glass)
  for (let k = 0; k < 8; k++) { const a = (k / 8) * Math.PI * 2; fd(0.95, [[Math.cos(a) * 0.15 - 0.06, ROSE_Y + Math.sin(a) * 0.15], [Math.cos(a) * ROSE_R, ROSE_Y + Math.sin(a) * ROSE_R], [Math.cos(a) * 0.15 + 0.06, ROSE_Y + Math.sin(a) * 0.15]], trim) }
  // portal: pointed arch with a gablet
  fd(0.8, pointed(0, 0, 5.4, 8.6), trim); fd(0.86, pointed(0, 0, 4.4, 7.8), door)
  fd(0.78, [[-3.0, 8.2], [3.0, 8.2], [0, 12.8]], trim); fd(0.82, [[-2.2, 8.8], [2.2, 8.8], [0, 11.8]], shade(stone, 0.93))
  for (const s of [-1, 1]) fd(0.8, pointed(s * 5.2, 5.0, 1.4, 5.0), shade(stone, 0.86))   // blind niches either side
  // tall lancets over the portal flanks
  for (const s of [-1, 1]) { fd(0.8, pointed(s * 5.0, 9.8, 1.5, 4.4), trim); fd(0.86, pointed(s * 5.0, 9.95, 1.1, 4.1), glass) }
  // pinnacled buttresses: at the nave corners, rising past the eaves into octagonal spirelets
  for (const s of [-1, 1]) for (const [v, h] of [[NAVE_HALF + 0.2, 23], [HALF - 0.2, 14.5]] as [number, number][]) {
    const w = 0.6
    solid(-1.2, 0.2, s * v - w, s * v + w, 0, h, shade(stone, 1.03), trim, 0)
    const n = 8, rr = 0.6
    const ring = Array.from({ length: n }, (_, i) => { const a = (i / n) * Math.PI * 2 + Math.PI / 8; return [-0.5 + Math.cos(a) * rr, s * v + Math.sin(a) * rr] as [number, number] })
    T.prism(ring.map(([u, vv]) => en(u, vv)), h, h + 2.0, trim, null, 0)
    for (let i = 0; i < n; i++) { const [a, b] = ring[i], [c, d] = ring[(i + 1) % n]; T.poly([P(a, b, h + 2.0), P(c, d, h + 2.0), P(-0.5, s * v, h + 5.0)], roofC, [...en(a + c + 1, b + d), 0.4] as V3) }
  }
  // cross on the gable
  solid(-0.75, -0.55, -0.1, 0.1, FACE_PEAK, FACE_PEAK + 2.2, trim, trim, 0)
  solid(-0.75, -0.55, -0.5, 0.5, FACE_PEAK + 1.3, FACE_PEAK + 1.6, trim, trim, 0)
}
