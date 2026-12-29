/**
 * THE PAVILLON LOUIS XV AT BAGATELLE'S EAST ENTRANCE (OSM way 83065012, 9 m round; second half of the 19th century, rocaille):
 * the little domed lodge set back between the two gates of the entrance (the Grille d'Honneur is bagatelle.ts, 17 m south).
 * A cream stone drum with pilasters and tall arched windows framed in teal iron, a moulded cornice, a slate dome with
 * oculi, a small lantern and a gilt finial; the door faces the forecourt.
 *
 * Frame: −z toward the forecourt and the road (front 84, as the gate). Read off Commons photos by a subagent, 2026-12-12
 * (File:Entrée_parc_de_Bagatelle,_bois_de_Boulogne,_Paris_16e.jpg): about 9 m across and 10–11 m to the dome top;
 * lidar (IGN MNS, 2 m) gives 7–8 m over the drum. Nothing surveyed.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { lathe, FIXED, type Rgb } from '../../../models.ts'
import { ASHLAR, GILT, GLASS, VERDIGRIS, sheet, type V3 } from './common.ts'

const K = {
  r: 4.3,              // the drum's radius
  bays: 8,
  wallTop: 5.0,
  cornice: 0.35,
  domeTop: 8.9,
  lantern: 0.7,        // the lantern's radius
  finial: 10.4,
  winW: 0.7,           // half a window's width
  winY0: 1.0,
  winY1: 3.9,
}
const CREAM: Rgb = [0.9, 0.85, 0.73]
const SLATE: Rgb = [0.3, 0.33, 0.37]
const DARK: Rgb = [0.12, 0.14, 0.16]

export function pavillonBagatelle(out: MeshBuilder, _fit: Fit): void {
  const { r, wallTop: w } = K
  // the drum on its plinth, the cornice, the dome, the lantern and the finial
  lathe(out, 0, 0, [[0, -0.3], [r + 0.2, -0.3], [r + 0.2, 0.45], [r, 0.5], [r, w], [r + K.cornice, w + 0.15], [r + K.cornice, w + 0.35], [0, w + 0.35]], 24, CREAM, ASHLAR)
  const dome: [number, number][] = []
  for (let i = 0; i <= 8; i++) {
    const a = (i / 8) * (Math.PI / 2)
    dome.push([K.lantern + (r + 0.1 - K.lantern) * Math.cos(a), w + 0.35 + (K.domeTop - w - 0.35) * Math.sin(a)])
  }
  dome.push([0, K.domeTop])
  lathe(out, 0, 0, dome, 24, SLATE, FIXED)
  lathe(out, 0, 0, [[0, K.domeTop - 0.1], [K.lantern, K.domeTop - 0.1], [K.lantern, K.domeTop + 0.6], [K.lantern + 0.12, K.domeTop + 0.7],
    [0.25, K.domeTop + 1.0], [0, K.domeTop + 1.05]], 12, CREAM, ASHLAR)
  lathe(out, 0, 0, [[0, K.domeTop + 1.0], [0.12, K.domeTop + 1.05], [0.06, K.domeTop + 1.25], [0.03, K.finial], [0, K.finial]], 8, GILT, FIXED)
  // round each bay: a pilaster on the joint, an arched window (the front bay a door) framed in teal
  const at = (a: number, rr: number, y: number, t: number): V3 => [Math.sin(a) * rr + Math.cos(a) * t, y, -Math.cos(a) * rr + Math.sin(a) * t]
  for (let i = 0; i < K.bays; i++) {
    const a = (i / K.bays) * Math.PI * 2, rr = r + 0.03
    const y0 = i === 0 ? 0.5 : K.winY0, y1 = K.winY1
    sheet(out, [at(a, rr, y0, -K.winW), at(a, rr, y0, K.winW), at(a, rr, y1, K.winW), at(a, rr, y1, -K.winW)], DARK, GLASS)
    // the arched head, a frame round it, the oculus in the dome above
    const n = 6
    for (let j = 0; j < n; j++) {
      const t0 = Math.PI * (j / n), t1 = Math.PI * ((j + 1) / n)
      sheet(out, [at(a, rr, y1, -Math.cos(t0) * K.winW), at(a, rr, y1, -Math.cos(t1) * K.winW), at(a, rr, y1 + Math.sin(t1) * 0.55, -Math.cos(t1) * K.winW),
        at(a, rr, y1 + Math.sin(t0) * 0.55, -Math.cos(t0) * K.winW)], DARK, GLASS)
    }
    for (const t of [-K.winW - 0.06, K.winW + 0.06]) sheet(out, [at(a, rr + 0.02, y0, t - 0.06), at(a, rr + 0.02, y0, t + 0.06), at(a, rr + 0.02, y1 + 0.3, t + 0.06), at(a, rr + 0.02, y1 + 0.3, t - 0.06)], VERDIGRIS)
    const p = a + Math.PI / K.bays
    sheet(out, [at(p, r + 0.12, 0.5, -0.28), at(p, r + 0.12, 0.5, 0.28), at(p, r + 0.12, w, 0.28), at(p, r + 0.12, w, -0.28)], CREAM, ASHLAR)
    if (i % 2 === 0) {
      const dr = (r + 0.1 - K.lantern) * Math.cos(0.45) + K.lantern + 0.05, dy = w + 0.35 + (K.domeTop - w - 0.35) * Math.sin(0.45)
      sheet(out, [at(a, dr, dy - 0.3, -0.3), at(a, dr, dy - 0.3, 0.3), at(a, dr - 0.25, dy + 0.3, 0.3), at(a, dr - 0.25, dy + 0.3, -0.3)], DARK, GLASS)
    }
  }
}
