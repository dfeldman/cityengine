import type { MeshBuilder } from '../../../../buildings.ts'
import { prism, type Rgb } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { signText } from '../../../parts.ts'

/*
 * MONUMENT AU MARÉCHAL LECLERC, Porte d'Orléans (place du 25-Août-1944, Paris 14e; Raymond Martin and Raymond Subes,
 * 1969; Wikidata Q23448415; OSM way 162670438 = the statue's lawn). One long axis, north to south: granite steps up
 * from the road with the memorial slab lying on the axis (stainless rails, a dark field of wavy steel lines, the gilt map
 * of France and Cross of Lorraine at its north end); a red-brown esplanade (the plane trees are the city's); the lawn
 * with a grey stone platform, six risers up to it, and the tall coursed black-granite pedestal (the shield, Cross of
 * Lorraine and inscription on its north face, a deep round-arched niche in each side) with the bronze Leclerc (Modly
 * `leclerc-orleans-statue`, attached in paris-statues.json at FIGURE_AT) facing north down the axis, between two very tall
 * flagpoles with tricolours. Frame: x across, z north along the axis (the entry's rotateDeg turns it to the real axis,
 * ~15° east of north), y up from the ground (G); the origin is the axis midpoint. Sizes from the owner's aerial and
 * photos (2026-12-12) against the OSM lawn (25 × 19 m), by eye.
 */
// draped entry ("drape": true): the builder's y = 0 is the ground under each vertex, so no ground offset here
const G = 0
export const HX = 12.5
export const HZ = 24

// tunables (metres)
const STATUE_Z = -17                                     // the pedestal's centre on the axis
const TER_H = 0.9                                        // esplanade above the road
const ESP_HW = 9.5, ESP_Z1 = 19.5                        // esplanade half-width, its north edge (top of the stairs)
const STAIR_N = 6, STAIR_RUN = 4.5                       // north stairs down to the road (to z = ESP_Z1 + STAIR_RUN)
const LAWN_HW = 12.5, LAWN_Z0 = -24, LAWN_Z1 = -9.5      // the statue's lawn (OSM way)
const PLAT_HW = 7.5, PLAT_H = 0.9, PLAT_N = 6, PLAT_RUN = 3.0 // grey platform and its north steps
const SLAB_HW = 0.8, SLAB_Z0 = 10, SLAB_PROUD = 0.12     // memorial slab: half-width, south end, rise over the paving
const PED_HW = 1.0, PED_HD = 1.85, PED_H = 4.7, COURSE = 0.5 // the black-granite pedestal
const NICHE_HW = 0.45, NICHE_Y0 = 2.5, NICHE_Y1 = 4.1, NICHE_D = 0.35
const POLE_H = 20, POLE_R0 = 0.16, POLE_R1 = 0.06, POLE_X = 6 // flagpoles: height, base/top radius, ± x
const FLAG_W = 4.2, FLAG_H = 2.8                         // tricolour size, hung just under the pole top
const INSCRIPTION = ['Jurez de ne déposer les armes', 'que le jour où nos couleurs,', 'nos belles couleurs, flotteront', 'sur la cathédrale de Strasbourg']
const HEADING = ['GENERAL LECLERC', 'DE HAVTECLOCQVE', 'MARECHAL DE FRANCE', '1902   1947']
const HEAD_H = 0.09, HEAD_GAP = 0.12                     // the slab's heading: letter height and line pitch
const INS_H = 0.06, INS_GAP = 0.095                      // the quote under it
const STAND_IN = false                                  // the old procedural figure, if the Modly model is unwanted
const PLAT_TOP = G + TER_H + PLAT_H
export const FIGURE_AT: [number, number, number] = [0, PLAT_TOP + PED_H, STATUE_Z]

const STONE: Rgb = hex('#a9a69e')
const PAVE: Rgb = hex('#8a5444')
const LAWN: Rgb = hex('#4f6f3a')
const GRANITE: Rgb = hex('#232526')
const STEEL: Rgb = hex('#c9ccce')
const GILT: Rgb = hex('#c8a24a')
const POLE: Rgb = hex('#e2e2df')
const BLUE: Rgb = hex('#24408e'), WHITE: Rgb = hex('#f2f2f2'), RED: Rgb = hex('#d0283a')

/** A flight of n steps rising toward −z from the low edge at zLow to zLow − run, from y0 by h in all. */
function flight(q: MeshBuilder, hw: number, zLow: number, run: number, y0: number, h: number, n: number, c: Rgb): void {
  for (let i = 0; i < n; i++) {
    const z1 = zLow - (run * i) / n
    block(q, -hw, hw, z1 - (run * (n - i)) / n, z1, y0, y0 + (h * (i + 1)) / n, shade(c, i % 2 ? 0.96 : 1))
  }
}

function figure(q: MeshBuilder, x: number, y: number, z: number): void {
  const B = hex('#3d4a40')
  prism(q, x, z, y, y + 0.5, 0.2, 8, B, FIXED, 0.22, false)
  prism(q, x, z, y + 0.5, y + 1.7, 0.34, 10, B, FIXED, 0.27, false)
  prism(q, x, z, y + 1.7, y + 2.2, 0.29, 10, B, FIXED, 0.3, true)
  prism(q, x, z, y + 2.2, y + 2.8, 0.13, 10, B, FIXED, 0.12, true)
}

function draw(q: MeshBuilder): void {
  const t = G + TER_H
  // esplanade (red-brown paving) and its stone edge, the north stairs down to the road
  block(q, -ESP_HW, ESP_HW, LAWN_Z1, ESP_Z1, 0, t, PAVE)
  for (const f of [-1, 1]) block(q, f * ESP_HW - 0.3, f * ESP_HW + 0.3, LAWN_Z1, ESP_Z1, 0, t + 0.08, STONE)
  flight(q, ESP_HW, ESP_Z1 + STAIR_RUN, STAIR_RUN, G, TER_H, STAIR_N, STONE)
  // the memorial slab on the axis, from the foot of the stairs onto the esplanade
  const z1 = ESP_Z1 + STAIR_RUN, top = t + SLAB_PROUD
  block(q, -SLAB_HW, SLAB_HW, SLAB_Z0, z1, 0, top, shade(GRANITE, 1.2))
  for (const f of [-1, 1]) block(q, f * SLAB_HW - (f > 0 ? 0.06 : 0), f * SLAB_HW + (f < 0 ? 0.06 : 0), SLAB_Z0, z1, 0, top + 0.06, STEEL)
  for (let z = SLAB_Z0 + 0.3; z < z1 - 2.2; z += 0.22) {
    const off = Math.sin(z * 2.1) * 0.12
    block(q, -SLAB_HW + 0.12 + off, SLAB_HW - 0.12 + off, z, z + 0.05, top, top + 0.02, shade(STEEL, 0.55))
  }
  block(q, -0.62, 0.62, z1 - 2.0, z1 - 0.25, top, top + 0.025, GILT)                          // the map of France
  block(q, -0.05, 0.05, z1 - 2.6, z1 - 2.1, top, top + 0.03, GILT)                              // Cross of Lorraine past the map
  block(q, -0.2, 0.2, z1 - 2.4, z1 - 2.36, top, top + 0.03, GILT)
  block(q, -0.14, 0.14, z1 - 2.28, z1 - 2.24, top, top + 0.03, GILT)
  // the Serment de Koufra (owner's exact words), gilt on the slab's north face, read from the road and the steps
  HEADING.forEach((line, i) => signText(q, line, 0, top - 0.1 - i * HEAD_GAP, z1 + 0.01, HEAD_H, GILT))
  const qy = top - 0.12 - HEADING.length * HEAD_GAP
  INSCRIPTION.forEach((line, i) => signText(q, line, 0, qy - i * INS_GAP, z1 + 0.01, INS_H, GILT))
  // the lawn and the grey platform with its north steps
  block(q, -LAWN_HW, LAWN_HW, LAWN_Z0, LAWN_Z1, 0, t, STONE)
  block(q, -LAWN_HW + 0.3, LAWN_HW - 0.3, LAWN_Z0 + 0.3, LAWN_Z1 - 0.3, t, t + 0.04, LAWN)
  block(q, -PLAT_HW, PLAT_HW, LAWN_Z0 + 0.6, LAWN_Z1 - 0.6 - PLAT_RUN, t, PLAT_TOP, STONE)
  flight(q, PLAT_HW, LAWN_Z1 - 0.6, PLAT_RUN, t, PLAT_H, PLAT_N, STONE)
  // the pedestal: coursed black granite, niches in the sides, the shield and inscription on the north face
  const p0 = PLAT_TOP, zc = STATUE_Z
  block(q, -PED_HW, PED_HW, zc - PED_HD, zc + PED_HD, p0, p0 + NICHE_Y0, GRANITE)
  block(q, -PED_HW + NICHE_D, PED_HW - NICHE_D, zc - PED_HD, zc + PED_HD, p0 + NICHE_Y0, p0 + NICHE_Y1, GRANITE)
  for (const s of [-1, 1]) {
    block(q, -PED_HW, PED_HW, s < 0 ? zc - PED_HD : zc + NICHE_HW, s < 0 ? zc - NICHE_HW : zc + PED_HD, p0 + NICHE_Y0, p0 + NICHE_Y1, GRANITE)
    // the niche's round head: stepped blocks narrowing up
    for (let k = 0; k < 5; k++) {
      const a = ((k + 1) / 6) * (Math.PI / 2), w = NICHE_HW * Math.cos(a)
      for (const f of [-1, 1]) block(q, f > 0 ? PED_HW - NICHE_D : -PED_HW, f > 0 ? PED_HW : -PED_HW + NICHE_D, zc - NICHE_HW, zc - w, p0 + NICHE_Y1 - NICHE_HW + NICHE_HW * Math.sin(a) - 0.001, p0 + NICHE_Y1, GRANITE)
      for (const f of [-1, 1]) block(q, f > 0 ? PED_HW - NICHE_D : -PED_HW, f > 0 ? PED_HW : -PED_HW + NICHE_D, zc + w, zc + NICHE_HW, p0 + NICHE_Y1 - NICHE_HW + NICHE_HW * Math.sin(a) - 0.001, p0 + NICHE_Y1, GRANITE)
    }
    block(q, s * (PED_HW - NICHE_D) - 0.001 * s, s * (PED_HW - NICHE_D), zc - NICHE_HW, zc + NICHE_HW, p0 + NICHE_Y0, p0 + NICHE_Y1, hex('#0c0d0d'))
  }
  block(q, -PED_HW, PED_HW, zc - PED_HD, zc + PED_HD, p0 + NICHE_Y1, p0 + PED_H, GRANITE)
  for (let y = COURSE; y < PED_H - 0.1; y += COURSE) block(q, -PED_HW - 0.01, PED_HW + 0.01, zc - PED_HD - 0.01, zc + PED_HD + 0.01, p0 + y - 0.015, p0 + y + 0.015, shade(GRANITE, 0.6))
  const zf = zc + PED_HD + 0.002
  block(q, -0.32, 0.32, zf, zf + 0.02, p0 + 3.2, p0 + 3.95, shade(GRANITE, 1.5))                // the engraved shield
  block(q, -0.03, 0.03, zf + 0.02, zf + 0.03, p0 + 3.3, p0 + 3.85, GILT)                       // its Cross of Lorraine
  block(q, -0.14, 0.14, zf + 0.02, zf + 0.03, p0 + 3.62, p0 + 3.66, GILT)
  block(q, -0.1, 0.1, zf + 0.02, zf + 0.03, p0 + 3.72, p0 + 3.75, GILT)
  // the three engraved lines: GENERAL LECLERC DE HAUTECLOCQUE / MARECHAL DE FRANCE / 1902-1947
  ;[0.95, 0.6, 0.35].forEach((w, i) => block(q, -0.8 * w, 0.8 * w, zf, zf + 0.012, p0 + 2.85 - i * 0.22, p0 + 2.95 - i * 0.22, shade(STONE, 1.15)))
  // the two flagpoles, slim and tapered, with large tricolours near the top
  for (const f of [-1, 1]) {
    const x = f * POLE_X
    prism(q, x, zc, t, t + POLE_H, POLE_R0, 10, POLE, FIXED, POLE_R1, true)
    const fy1 = t + POLE_H - 0.4, fy0 = fy1 - FLAG_H, fx = x + f * 0.1, d = FLAG_W / 3
    ;[BLUE, WHITE, RED].forEach((c, i) => block(q, Math.min(fx + f * i * d, fx + f * (i + 1) * d), Math.max(fx + f * i * d, fx + f * (i + 1) * d), zc - 0.02, zc + 0.02, fy0, fy1, c))
  }
  if (STAND_IN) figure(q, FIGURE_AT[0], FIGURE_AT[1], FIGURE_AT[2])
}

export function monumentLeclercOrleans(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
