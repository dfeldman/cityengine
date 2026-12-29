/**
 * THE GRILLE DU COQ (Adrien Chancel for President Loubet, 1900; OSM way 67109668, barrier=gate, 'Grille du Coq'), the gate at
 * the foot of the Élysée garden on the Avenue Gabriel, facing Hittorff's Fontaine de la Grille du Coq. Five bays on an
 * 11 m line: the arched double gate in the middle between two tall dark iron pylons (gilt cartouches, gilt-banded caps,
 * gilt finials), lower railing wings each side ending in low iron piers, and over the gate a pierced arch ring carrying the
 * crest: the RF shield between gilt fasces with the gilt cockerel on top. The leaves are solid dark panelling low down,
 * bars with gilt tips above. Drawn closed: it is the President's garden.
 *
 * Frame: x along the gate line (OSM way, bearing 115), −z toward the avenue (front 205). Proportions read off one Commons
 * photo (File:Grille_du_Coq,_Palais_de_l'Élysée,_Paris_14_February_2010.jpg) by a subagent, 2026-12-12; nothing surveyed.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, lathe, prism, strut, FIXED, type Rgb } from '../../../models.ts'
import { ASHLAR, GILT, IRON, STONE, leaf, railing, sheet } from './common.ts'

const K = {
  gate: 2.1,           // half the opening (m)
  pylonH: 0.42,        // half a pylon's width
  pylonTop: 6.0,
  wing: 1.85,          // each railing wing, pylon to low pier
  lowH: 0.25,          // half a low pier's width
  lowTop: 3.4,
  plinth: 0.45,
  rail: 2.9,
  leafTop: 3.6,
  leafArch: 0.45,
  ringBase: 4.5,       // the arch ring springs from the pylons here
  ringRise: 1.15,
  ringBand: 0.28,      // the ring's depth, outer arc to inner
}
const DARK: Rgb = [0.07, 0.09, 0.09]

export function grilleCoq(out: MeshBuilder, _fit: Fit): void {
  const g = K.gate
  for (const s of [-1, 1]) {
    // the pylon: dark iron, a gilt cartouche on each face, the gilt band and cap, the finial
    const px = s * (g + K.pylonH)
    box(out, px, (K.pylonTop - 0.55) / 2, 0, K.pylonH, (K.pylonTop - 0.55) / 2, K.pylonH, IRON, FIXED)
    box(out, px, 0.25, 0, K.pylonH + 0.06, 0.25, K.pylonH + 0.06, DARK, FIXED)
    for (const y of [1.6, 3.4]) box(out, px, y, 0, K.pylonH * 0.6, 0.32, K.pylonH + 0.02, DARK, FIXED)   // the lace panels
    box(out, px, 4.25, 0, 0.18, 0.24, K.pylonH + 0.04, GILT, FIXED)                                      // cartouche
    box(out, px, K.pylonTop - 0.5, 0, K.pylonH + 0.05, 0.06, K.pylonH + 0.05, GILT, FIXED)               // the gilt band
    box(out, px, K.pylonTop - 0.3, 0, K.pylonH + 0.1, 0.14, K.pylonH + 0.1, IRON, FIXED)                 // cornice
    box(out, px, K.pylonTop - 0.1, 0, K.pylonH - 0.05, 0.1, K.pylonH - 0.05, IRON, FIXED)
    lathe(out, px, 0, [[0, K.pylonTop], [0.2, K.pylonTop + 0.05], [0.26, K.pylonTop + 0.3], [0.12, K.pylonTop + 0.55],
      [0.05, K.pylonTop + 0.62], [0.04, K.pylonTop + 1.0], [0, K.pylonTop + 1.05]], 10, GILT, FIXED)
    // the wing: stone plinth, railing with gilt tips, the low pier and its gilt ball
    const x0 = g + 2 * K.pylonH, x1 = x0 + K.wing, lx = s * (x1 + K.lowH)
    box(out, s * (x0 + x1) / 2, K.plinth / 2 - 0.15, 0, K.wing / 2, K.plinth / 2 + 0.15, 0.2, STONE, ASHLAR)
    railing(out, [s * x0, 0], [s * x1, 0], K.plinth, K.rail, 0.12, true)
    box(out, lx, K.lowTop / 2 - 0.15, 0, K.lowH, K.lowTop / 2 + 0.15, K.lowH, IRON, FIXED)
    box(out, lx, K.lowTop - 0.08, 0, K.lowH + 0.06, 0.08, K.lowH + 0.06, IRON, FIXED)
    lathe(out, lx, 0, [[0, K.lowTop], [0.08, K.lowTop + 0.05], [0.16, K.lowTop + 0.2], [0.12, K.lowTop + 0.33], [0, K.lowTop + 0.38]], 8, GILT, FIXED)
  }
  // the leaves, closed, meeting in the middle; the solid lower panelling and the gilt medallion
  leaf(out, -g, 0, g, 0.05, K.leafTop, K.leafArch, 0, 1)
  leaf(out, g, 0, g, 0.05, K.leafTop, K.leafArch, 0, -1)
  sheet(out, [[-g, 0.1, 0.02], [g, 0.1, 0.02], [g, 1.1, 0.02], [-g, 1.1, 0.02]], DARK)
  for (const s of [-1, 1]) {
    prism(out, s * 0.55, 0, 2.05, 2.55, 0.22, 10, GILT, FIXED)       // a medallion each leaf (flattened by the frame: a disc)
  }
  // the pierced arch ring over the gate
  const y0 = K.ringBase
  strut(out, [-g, y0, 0], [g, y0, 0], 0.07, 0.07, IRON)
  const n = 12
  const arc = (t: number, r: number): [number, number, number] => [-Math.cos(t * Math.PI) * g, y0 + Math.sin(t * Math.PI) * (K.ringRise - r), 0]
  for (let i = 0; i < n; i++) {
    strut(out, arc(i / n, 0), arc((i + 1) / n, 0), 0.06, 0.06, IRON)
    strut(out, arc(i / n, K.ringBand), arc((i + 1) / n, K.ringBand), 0.045, 0.045, IRON)
    if (i > 0) strut(out, arc(i / n, 0), arc(i / n, K.ringBand), 0.03, 0.03, GILT)
    const [x, y] = arc(i / n, K.ringBand)
    if (i > 0) strut(out, [x, y0, 0], [x, y, 0], 0.02, 0.02, IRON)
  }
  // the crest: the RF shield, the fasces either side, the cockerel
  const top = y0 + K.ringRise
  box(out, 0, top + 0.32, 0, 0.3, 0.38, 0.05, GILT, FIXED)
  box(out, 0, top + 0.32, 0, 0.22, 0.28, 0.07, [0.16, 0.22, 0.42], FIXED)            // the shield's blue field
  for (const s of [-1, 1]) {
    strut(out, [s * 0.75, top - 0.15, 0], [s * 0.42, top + 0.75, 0], 0.07, 0.07, GILT)  // fasces
    prism(out, s * 0.42 + s * 0.02, 0, top + 0.75, top + 0.95, 0.05, 4, GILT, FIXED, 0.01)
  }
  const c = top + 0.78
  box(out, 0, c + 0.2, 0, 0.2, 0.12, 0.07, GILT, FIXED)                               // the cockerel: body
  strut(out, [0.14, c + 0.25, 0], [0.24, c + 0.5, 0], 0.05, 0.05, GILT)               // neck
  box(out, 0.26, c + 0.55, 0, 0.07, 0.06, 0.04, GILT, FIXED)                          // head
  box(out, 0.25, c + 0.64, 0, 0.05, 0.03, 0.015, [0.7, 0.2, 0.15], FIXED)             // comb
  for (const [dx, dy] of [[-0.35, 0.45], [-0.42, 0.32], [-0.3, 0.55]]) strut(out, [-0.15, c + 0.22, 0], [dx, c + dy, 0], 0.035, 0.035, GILT)  // tail
  for (const dx of [-0.06, 0.06]) strut(out, [dx, c + 0.08, 0], [dx, c - 0.05, 0], 0.02, 0.02, GILT)                                       // legs
}
