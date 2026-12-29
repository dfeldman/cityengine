/**
 * THE GRILLE D'HONNEUR OF THE PARC DE BAGATELLE (1835, OSM node 1745794555, 'Grille d'Honneur'), the park's ceremonial
 * entrance on its east side: a wrought-iron double gate between two tall rusticated stone piers crowned with urns, a gilt
 * overthrow with a crown over a cartouche, and straight railings on a low wall each side ending in smaller piers (off: the park's own wall, from OSM, meets the piers).
 *
 * The pedestrian way through it (paris-centre edge 188077, 6 m wide) runs at bearing 84, so the front (−z) faces east at 84°;
 * the footway beside it runs parallel to the gate line, 1.8 m off, so the wings stay on the line and never cross it. Sizes are
 * estimates, not surveyed (2026-12-11). Leaves drawn open, swung out toward the front.
 *
 * Photos (Commons, Category:Entrance_of_the_Parc_de_Bagatelle, read 2026-12-12): the ironwork is teal verdigris with gilt
 * rocaille scrolls, and this gate is one of a PAIR flanking the domed Pavillon Louis XV (pavillon.ts), 17 m north. The
 * other gate is not in OSM and the park wall is drawn unbroken where it would stand, so it is left out.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, prism, strut, FIXED } from '../../../models.ts'
import { ASHLAR, GILT, VERDIGRIS as IRON, STONE, leaf, pier, railing, urn } from './common.ts'

const K = {
  gate: 2.0,           // half the opening (m): the park wall OSM draws stops 2 m each side of the gate node
  pierH: 0.65,         // half a main pier's width
  pierTop: 4.6,
  wing: 0,             // a railing wing each side past the piers (m; 0: none, the park wall OSM draws runs on from the piers)
  endPierH: 0.35,
  endPierTop: 2.9,
  wall: 0.55,
  rail: 2.5,
  leafTop: 3.5,
  swing: 1.4,
}

export function grilleBagatelle(out: MeshBuilder, _fit: Fit): void {
  const g = K.gate
  for (const s of [-1, 1]) {
    const px = s * (g + K.pierH)
    pier(out, px, 0, K.pierH, K.pierTop)
    // rustication: a joint every 0.45 m up the shaft
    for (let y = 1.0; y < K.pierTop - 0.6; y += 0.45) box(out, px, y, 0, K.pierH + 0.015, 0.025, K.pierH + 0.015, [0.7, 0.66, 0.58], ASHLAR)
    urn(out, px, K.pierTop, 0, 1.1)
    // the wing: wall, railing, the end pier with its urn
    if (K.wing <= 0) continue
    const x0 = g + 2 * K.pierH, x1 = x0 + K.wing
    box(out, s * (x0 + x1) / 2, K.wall / 2 - 0.15, 0, (x1 - x0) / 2, K.wall / 2 + 0.15, 0.22, STONE, FIXED)
    railing(out, [s * x0, 0], [s * (x1 - K.endPierH), 0], K.wall, K.rail, 0.13, true, IRON)
    pier(out, s * x1, 0, K.endPierH, K.endPierTop)
    urn(out, s * x1, K.endPierTop, 0, 0.6)
  }
  // (swung OUT, toward the front: the side footway runs 1–1.8 m behind the line and the leaves swung in stood across it)
  leaf(out, -g, -0.1, g - 0.05, 0.05, K.leafTop, 0.45, -K.swing, 1, IRON)
  leaf(out, g, -0.1, g - 0.05, 0.05, K.leafTop, 0.45, -K.swing, -1, IRON)
  // the overthrow: a flat lintel from pier to pier, a scrolled arch over it, the cartouche and the crown
  const y0 = K.pierTop - 0.35
  strut(out, [-g, y0, 0], [g, y0, 0], 0.07, 0.07, IRON)
  const n = 10
  const arc = (t: number): [number, number, number] => [(t * 2 - 1) * g, y0 + 1.1 * Math.sin(t * Math.PI), 0]
  for (let i = 0; i < n; i++) {
    strut(out, arc(i / n), arc((i + 1) / n), 0.06, 0.06, IRON)
    const [x, y] = arc(i / n)
    if (i > 0) strut(out, [x, y0, 0], [x, y, 0], 0.025, 0.025, IRON)
  }
  for (const s of [-1, 1]) for (let j = 0; j < 7; j++) {                         // a C-scroll each side of the cartouche
    const a0 = (j / 7) * Math.PI * 1.6, a1 = ((j + 1) / 7) * Math.PI * 1.6, r = 0.32
    strut(out, [s * (1.0 + Math.cos(a0) * r), y0 + 0.45 + Math.sin(a0) * r, 0], [s * (1.0 + Math.cos(a1) * r), y0 + 0.45 + Math.sin(a1) * r, 0], 0.025, 0.025, GILT)
  }
  box(out, 0, y0 + 0.6, 0, 0.45, 0.4, 0.04, GILT, FIXED)                         // the cartouche
  box(out, 0, y0 + 1.25, 0, 0.32, 0.08, 0.06, GILT, FIXED)                       // the crown's band
  for (let i = -2; i <= 2; i++) prism(out, i * 0.14, 0, y0 + 1.3, y0 + 1.6 - Math.abs(i) * 0.04, 0.045, 4, GILT, FIXED, 0.01)
}
