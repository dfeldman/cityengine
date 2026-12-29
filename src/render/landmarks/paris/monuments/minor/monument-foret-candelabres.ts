import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { lathe } from '../../../../models.ts'
import { block, hex, shade } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { G } from '../plaza-common.ts'
import { sweptTube } from './monument-kit.ts'

/*
 * LA FORÊT DE CANDÉLABRES (Inges Idee, for the tram T3b, Porte de la Villette; Wikidata Q23638031, OSM node/8096262772):
 * a grove of nine dark-grey street lamps of different families and heights standing close together on the paving, some
 * leaning, as if the city's lamp posts had gathered. Procedural only (modern work). Frame: x across, z deep, y up from
 * the paving (G). Read off ONE Commons photo (Foret_de_candelables_Paris_19.jpg): count, heads and relative heights by
 * eye; the exact spacing is a guess.
 */

type V3 = [number, number, number]
type Head = 'double' | 'cone' | 'globe' | 'cobra' | 'box' | 'plain' | 'crook'
/** each lamp: foot x, z; height; lean in degrees and the compass-ish direction of the lean in the frame (0 = +x); head */
const LAMPS: [number, number, number, number, number, Head][] = [
  [-3.2, 0.6, 9.6, 0, 0, 'double'],
  [-2.6, -1.0, 6.8, 2, 200, 'cone'],
  [-1.6, 0.9, 8.6, 0, 0, 'globe'],
  [-0.9, -0.6, 10.2, 3, 30, 'cobra'],
  [0.2, 1.3, 7.2, 0, 0, 'box'],
  [0.9, -0.9, 9.3, 7, 340, 'crook'],
  [1.8, 0.4, 8.0, 4, 160, 'double'],
  [2.7, -0.3, 11.4, 0, 0, 'plain'],
  [3.3, 1.2, 6.2, 0, 0, 'cone'],
]
const POLE: Rgb = hex('#45494d')
const HEADC: Rgb = hex('#5b5f63')
const SHADE: Rgb = hex('#d9dad6')
const GLOBE: Rgb = hex('#ecebe2')
const R0 = 0.11, R1 = 0.065 // pole radius at the foot and the top
export const HX = 4.2
export const HZ = 2.2

function lamp(q: MeshBuilder, x: number, z: number, h: number, lean: number, dir: number, head: Head): void {
  const l = (lean * Math.PI) / 180, d = (dir * Math.PI) / 180
  const top: V3 = [x + Math.sin(l) * h * Math.cos(d), G + Math.cos(l) * h, z + Math.sin(l) * h * Math.sin(d)]
  lathe(q, x, z, [[0.2, G - 0.3], [0.2, G + 0.35], [R0, G + 0.5]], 10, shade(POLE, 0.85), FIXED, { capTop: true })
  sweptTube(q, [[x, G + 0.4, z], top], { r: (t) => R0 + (R1 - R0) * t, sides: 8, c: POLE })
  const [tx, ty, tz] = top
  switch (head) {
    case 'double': // a T-bar with a flat paddle lantern at each end
      sweptTube(q, [[tx - 1.1, ty - 0.1, tz], [tx, ty + 0.15, tz], [tx + 1.1, ty - 0.1, tz]], { r: 0.06, sides: 6, c: POLE })
      for (const s of [-1, 1]) block(q, tx + s * 1.1 - 0.45, tx + s * 1.1 + 0.45, tz - 0.18, tz + 0.18, ty - 0.25, ty - 0.08, HEADC)
      break
    case 'cone': // an upturned-bell shade, pale
      lathe(q, tx, tz, [[0.55, ty - 0.55], [0.38, ty - 0.3], [0.12, ty], [0, ty + 0.05]], 14, SHADE, FIXED, { capBottom: true })
      break
    case 'globe':
      lathe(q, tx, tz, [[0, ty - 0.02], [0.24, ty + 0.06], [0.33, ty + 0.3], [0.24, ty + 0.55], [0, ty + 0.62]], 12, GLOBE)
      break
    case 'cobra': // a long arm curving out to a flat head
      sweptTube(q, [[tx, ty - 0.4, tz], [tx + 0.5, ty + 0.15, tz], [tx + 1.3, ty + 0.3, tz], [tx + 2.0, ty + 0.2, tz]], { r: 0.06, sides: 6, c: POLE })
      block(q, tx + 1.7, tx + 2.6, tz - 0.22, tz + 0.22, ty + 0.02, ty + 0.2, HEADC)
      break
    case 'box': // a square lantern on the top
      block(q, tx - 0.25, tx + 0.25, tz - 0.25, tz + 0.25, ty, ty + 0.6, HEADC)
      block(q, tx - 0.32, tx + 0.32, tz - 0.32, tz + 0.32, ty + 0.6, ty + 0.7, shade(HEADC, 0.8))
      break
    case 'crook': // a shepherd's-crook top with a hanging lantern
      sweptTube(q, [[tx, ty, tz], [tx - 0.15, ty + 0.5, tz], [tx - 0.6, ty + 0.75, tz], [tx - 1.05, ty + 0.55, tz], [tx - 1.15, ty + 0.25, tz]], { r: 0.055, sides: 6, c: POLE })
      lathe(q, tx - 1.15, tz, [[0.08, ty + 0.25], [0.28, ty - 0.1], [0.22, ty - 0.35], [0, ty - 0.4]], 10, HEADC)
      break
    case 'plain':
      lathe(q, tx, tz, [[R1, ty], [0.14, ty + 0.1], [0.14, ty + 0.4], [0, ty + 0.5]], 10, HEADC)
      break
  }
}

function draw(q: MeshBuilder): void {
  for (const [x, z, h, lean, dir, head] of LAMPS) lamp(q, x, z, h, lean, dir, head)
}

export function foretCandelabres(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
