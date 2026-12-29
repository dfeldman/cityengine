/**
 * The PIONEER MONUMENT (Frank Happersberger, 1894; James Lick's bequest), Civic Center, on the Fulton Street mall between
 * the Main Library and the Asian Art Museum (SF_MINOR_MONUMENTS.md S1, 2026-12-12). ARCHITECTURE ONLY: the figures are
 * Modly GLBs attached in public/landmarks/san-francisco-statues.json (sf-pioneer-eureka on the top, sf-pioneer-plenty,
 * -commerce and -in49 on the plinths). Read from the Commons photographs (Category:Pioneer Monument (San Francisco):
 * "2017 Pioneer Monument*.jpg", "Pioneer Monument, San Francisco (2013) - 01, 11.JPG"); dimensions scaled off them
 * against a ~3.4 m Eureka, so all guessed to ~10–15%:
 *  - a low two-step granite platform; an octagonal base with a cornice (the pioneers' names — VALLEJO · MARSHALL · SLOAT ·
 *    LARKIN · CABRILLO … — run round its frieze);
 *  - a round lower drum flaring out at its foot, with bronze portrait medallions on the diagonals (FREMONT, DRAKE …);
 *    a round shaft with four bronze relief panels on the axes; a moulded cornice; an upper drum with a bronze garland
 *    band; a round cap under Eureka (with her bear and shield; she faces west, to City Hall);
 *  - four granite plinths on the axes, each group facing out: In '49 (west), Plenty (north), Early Days (east; the group
 *    was removed in September 2018, its plinth stands empty), Commerce (south).
 * Frame: +x east, +z north (the entry's rotateDeg turns it to the street grid).
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

const GRANITE: Rgb = [0.7, 0.69, 0.65]
const GRANITE_DARK: Rgb = [0.6, 0.59, 0.56]
const BRONZE: Rgb = [0.22, 0.28, 0.23]

/** tunables, metres */
export const PIONEER = {
  platformHalf: 5.9, stepRise: 0.25, steps: 2, stepIn: 0.35,
  /** octagonal base: apothems of its foot course, die and cornice; die top; cornice height */
  base: { foot: 3.35, footH: 0.25, die: 3.2, top: 2.05, cornice: 3.4, corniceH: 0.25 },
  /** the round stages: [radius, y] profile from the base cornice up to the cap under Eureka */
  profile: [
    [3.0, 2.3], [3.0, 2.45], [2.7, 2.65], [2.35, 3.0], [2.2, 3.4], [2.2, 4.05], [2.45, 4.15], [2.45, 4.4],
    [1.8, 4.4], [1.8, 9.4], [2.0, 9.55], [2.35, 9.85], [2.35, 10.1], [1.6, 10.1], [1.6, 11.2], [1.75, 11.3],
    [1.75, 11.55], [1.45, 11.55], [1.45, 11.95], [1.5, 11.95], [1.5, 12.05],
  ] as [number, number][],
  /** Eureka's feet (the profile's last y) */
  top: 12.05,
  medallion: { y: 3.72, r: 0.4, at: 2.2 },
  panel: { y0: 6.1, y1: 8.2, half: 0.75, depth: 0.1, r: 1.72 },
  garland: { y: 10.85, r: 1.64, h: 0.3 },
  /** plinths on the axes: centre's distance out, half width (across), half depth (radial), top */
  plinth: { off: 4.25, halfW: 1.1, halfD: 1.1, top: 2.15 },
}

/** the plinths: facing bearing in this frame (0 = +z north, 90 = +x east) — Plenty, Early Days (empty), Commerce, In '49 */
export const PIONEER_PLINTHS = [0, 90, 180, 270]

export function pioneerMonumentPedestal(out: MeshBuilder, fit: Fit): void {
  const P = PIONEER
  const g = surfaceTag('granite'), m = surfaceTag('metal')
  const half = Math.min(P.platformHalf, Math.max(4.5, Math.min(fit.hx, fit.hz)))
  // the platform's steps
  for (let k = 0; k < P.steps; k++) {
    const h = half - k * P.stepIn
    box(out, 0, P.stepRise * (k + 0.5), 0, h, P.stepRise / 2, h, GRANITE_DARK, g)
  }
  const y0 = P.stepRise * P.steps
  // the octagonal base (faces on the axes and diagonals): foot course, die, cornice
  const oct = (a: number, ya: number, yb: number, c: Rgb): void =>
    lathe(out, 0, 0, [[a / Math.cos(Math.PI / 8), ya], [a / Math.cos(Math.PI / 8), yb]], 8, c, g,
      { phase: Math.PI / 8, capTop: true, hard: true })
  const B = P.base
  oct(B.foot, y0, y0 + B.footH, GRANITE_DARK)
  oct(B.die, y0 + B.footH, B.top, GRANITE)
  oct(B.cornice, B.top, B.top + B.corniceH, GRANITE)
  // the round stages
  lathe(out, 0, 0, P.profile, 32, GRANITE, g, { capTop: true })
  // bronze: relief panels on the shaft (on the axes) and portrait medallions on the lower drum (on the diagonals),
  // drawn on +z and turned round
  const panel = new MeshBuilder(), medal = new MeshBuilder()
  box(panel, 0, (P.panel.y0 + P.panel.y1) / 2, P.panel.r + P.panel.depth / 2, P.panel.half, (P.panel.y1 - P.panel.y0) / 2,
    P.panel.depth / 2, BRONZE, m)
  const R = P.medallion.r
  for (let i = -2; i <= 2; i++) {
    const dy = (i / 2.5) * R
    box(medal, 0, P.medallion.y + dy, P.medallion.at + 0.04, Math.sqrt(R * R - dy * dy), R / 5, 0.06, BRONZE, m)
  }
  for (let k = 0; k < 4; k++) {
    rotated(out, panel, (k * Math.PI) / 2)
    rotated(out, medal, (k * Math.PI) / 2 + Math.PI / 4)
  }
  prism(out, 0, 0, P.garland.y - P.garland.h / 2, P.garland.y + P.garland.h / 2, P.garland.r, 24, BRONZE, m)
  // the plinths on the axes: a foot, the die, a cap; Early Days' (east) stands empty
  const L = P.plinth
  const plinth = new MeshBuilder()
  box(plinth, 0, y0 + 0.12, L.off, L.halfW + 0.12, 0.12, L.halfD + 0.12, GRANITE_DARK, g)
  box(plinth, 0, (y0 + 0.24 + L.top - 0.16) / 2, L.off, L.halfW, (L.top - 0.16 - y0 - 0.24) / 2, L.halfD, GRANITE, g)
  box(plinth, 0, L.top - 0.08, L.off, L.halfW + 0.08, 0.08, L.halfD + 0.08, GRANITE, g)
  for (const b of PIONEER_PLINTHS) rotated(out, plinth, (b * Math.PI) / 180)
}
