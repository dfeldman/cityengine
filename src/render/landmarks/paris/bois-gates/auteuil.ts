/**
 * THE GRILLE D'HONNEUR OF THE JARDIN DES SERRES D'AUTEUIL (Jean-Camille Formigé, 1895–98; MH), on the Avenue de la Porte
 * d'Auteuil: a carriage gate between two tall stone piers carrying draped figures, a wrought-iron overthrow with the
 * 'Établissement horticole' cartouche, a pedestrian gate each side under two more figures, and railings on a low wall out to
 * the two pavilions (OSM ways 83201211 and 83201128, 46 m apart, drawn by the city as they are).
 *
 * Placed on OSM node 4095848942 (entrance=yes, on the axis of the jardin à la française), the line 3 m north of it, level with
 * the pavilions' fronts; the walk through it runs at bearing 2, so the front (−z) faces the avenue at 2°. The pedestrian
 * gates sit on the side footway 6.7 m off the axis (paris-centre edge 108091). Sizes are estimates from Commons photographs
 * (Jardin_des_serres_d'Auteuil,_grilles,_Paris_16e_1.jpg): not surveyed. Leaves drawn open, swung in, clear of the walks.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, prism, strut, FIXED } from '../../../models.ts'
import { GILT, IRON, STONE, figure, leaf, pier, railing, urn } from './common.ts'

const K = {
  gate: 2.7,           // half the carriage opening (m)
  pierH: 0.55,         // half a main pier's width
  pierTop: 4.3,        // a main pier's height
  statue: 2.3,         // the figures' height
  walkX: 6.7,          // the pedestrian gates' centre off the axis (on the side footway)
  walk: 0.95,          // half a pedestrian opening
  walkPierH: 0.4,
  walkPierTop: 3.6,
  wallEnd: 22.6,       // the railing runs out to the pavilions
  wall: 0.65,          // the low wall under the railing
  rail: 2.7,           // the railing's top
  post: 5,             // stone posts along the railing every this (m)
  leafTop: 3.4,        // the carriage leaves' height at the hinge
  swing: 1.35,         // how far the leaves stand open (radians)
}

export function grilleAuteuil(out: MeshBuilder, _fit: Fit): void {
  const g = K.gate, wp = K.walkX - K.walk - K.walkPierH, wq = K.walkX + K.walk + K.walkPierH
  for (const s of [-1, 1]) {
    // the main piers and their figures, turned a little toward the gate
    pier(out, s * (g + K.pierH), 0, K.pierH, K.pierTop)
    box(out, s * (g + K.pierH), K.pierTop + 0.12, 0, K.pierH * 0.7, 0.12, K.pierH * 0.7, STONE, FIXED)
    figure(out, s * (g + K.pierH), K.pierTop + 0.24, 0, K.statue, s * 0.35)
    // the pedestrian gate's piers, the outer one with a figure, the inner with an urn
    pier(out, s * wp, 0, K.walkPierH, K.walkPierTop)
    urn(out, s * wp, K.walkPierTop, 0, 0.9)
    pier(out, s * wq, 0, K.walkPierH, K.walkPierTop)
    box(out, s * wq, K.walkPierTop + 0.1, 0, K.walkPierH * 0.7, 0.1, K.walkPierH * 0.7, STONE, FIXED)
    figure(out, s * wq, K.walkPierTop + 0.2, 0, K.statue * 0.85, s * 0.2)
    // the short railing between the main pier and the pedestrian gate
    box(out, s * (g + 2 * K.pierH + wp - K.walkPierH) / 2, K.wall / 2 - 0.15, 0, (wp - K.walkPierH - g - 2 * K.pierH) / 2, K.wall / 2 + 0.15, 0.25, STONE, FIXED)
    railing(out, [s * (g + 2 * K.pierH), 0], [s * (wp - K.walkPierH), 0], K.wall, K.rail + 0.3, 0.13, true)
    // the pedestrian leaves, open inward
    leaf(out, s * (wp + K.walkPierH), 0.1, K.walk * 2 - 0.05, 0.05, 2.5, 0.2, K.swing, s > 0 ? 1 : -1)
    // the long railing out to the pavilion, on its wall, a stone post every K.post m, each with an urn
    const x0 = wq + K.walkPierH, x1 = K.wallEnd
    box(out, s * (x0 + x1) / 2, K.wall / 2 - 0.15, 0, (x1 - x0) / 2, K.wall / 2 + 0.15, 0.25, STONE, FIXED)
    const n = Math.max(1, Math.round((x1 - x0) / K.post))
    for (let i = 0; i < n; i++) {
      const a = x0 + ((x1 - x0) * i) / n, b = x0 + ((x1 - x0) * (i + 1)) / n
      railing(out, [s * a, 0], [s * b, 0], K.wall, K.rail, 0.14, true)
      if (i + 1 < n) { pier(out, s * b, 0, 0.25, K.rail + 0.3); urn(out, s * b, K.rail + 0.3, 0, 0.55) }
    }
  }
  // the carriage leaves, open inward (+z)
  const half = g - 0.05
  leaf(out, -g, 0.1, half, 0.05, K.leafTop, 0.5, K.swing, 1)
  leaf(out, g, 0.1, half, 0.05, K.leafTop, 0.5, K.swing, -1)
  // the overthrow: an arch of scrolls between the piers, the cartouche in the middle, a crest of gilt
  const y0 = K.pierTop - 0.3
  const arc = (t: number, lift: number): [number, number, number] => [(t * 2 - 1) * g, y0 + lift * Math.sin(t * Math.PI), 0]
  const n = 12
  for (let i = 0; i < n; i++) {
    strut(out, arc(i / n, 0), arc((i + 1) / n, 0), 0.06, 0.06, IRON)
    strut(out, arc(i / n, 1.3), arc((i + 1) / n, 1.3), 0.06, 0.06, IRON)
    const [x, y] = arc(i / n, 1.3)
    if (i > 0) strut(out, [x, y0, 0], [x, y, 0], 0.025, 0.025, IRON)
    // a scroll in each bay
    const m = 6, [cx] = arc((i + 0.5) / n, 0), cy = y0 + 0.45
    for (let j = 0; j < m; j++) {
      const a0 = (j / m) * Math.PI * 2, a1 = ((j + 1) / m) * Math.PI * 2
      strut(out, [cx + Math.cos(a0) * 0.17, cy + Math.sin(a0) * 0.17, 0], [cx + Math.cos(a1) * 0.17, cy + Math.sin(a1) * 0.17, 0], 0.022, 0.022, IRON)
    }
  }
  // 'ÉTABLISSEMENT HORTICOLE': the gilt-lettered board in its frame, under a gilt crest
  box(out, 0, y0 + 0.95, 0, 1.7, 0.22, 0.03, [0.13, 0.2, 0.16], FIXED)
  box(out, 0, y0 + 0.95, 0, 1.4, 0.06, 0.04, GILT, FIXED)
  prism(out, 0, 0, y0 + 1.35, y0 + 2.0, 0.28, 8, GILT, FIXED, 0.05)
  for (const s of [-1, 1]) strut(out, [0, y0 + 1.4, 0], [s * 0.7, y0 + 1.75, 0], 0.03, 0.03, GILT)
}
