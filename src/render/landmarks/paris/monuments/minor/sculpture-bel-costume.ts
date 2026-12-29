import type { MeshBuilder } from '../../../../buildings.ts'
import type { Rgb } from '../../../../models.ts'
import { block, hex } from '../../../kit.ts'
import type { Fit } from '../../../fit.ts'
import { fitted } from '../../palaces/common.ts'
import { FIXED } from '../common.ts'
import { G } from './monument-kit.ts'

/*
 * LE BEL COSTUMÉ (Jean Dubuffet, 1973; this cast 1998; Jardin des Tuileries, OSM node/2165181090, Q3220400): a 4.05 m by
 * 2.55 m (Wikidata) standing figure of the Hourloupe cycle, thick flat lobes painted white with black outlines and red and
 * blue cells. Procedural (owner's era rule: a modern stylised figure is a builder; its flat painted planes would be mush
 * from img2glb): each lobe is a flat stroke (in-plane width, depth STROKE_T) with round joints, a slightly larger black
 * stroke behind it for the outline, and black bands and coloured cells laid on both faces. The strokes are traced off
 * ONE frontal Flickr photo (52633957653, CC licence), in its pixels; the cell pattern is invented, not copied.
 * Frame: −z is the figure's front; x across; y up from the ground (G).
 */
export const HX = 1.6
export const HZ = 1.0

// tunables (m)
const FIG_H = 4.05          // foot to the top of the raised hand (Wikidata height)
const STROKE_T = 0.34       // the lobes' depth front to back
const OUTLINE = 0.035       // the black edge proud of each white lobe
const BAND_PITCH = 0.42     // a black band across a lobe every this many metres
const BAND_W = 0.035
const CELL_SHARE = 0.55     // share of the spaces between bands that hold a coloured cell
const BASE: [number, number, number] = [1.35, 0.8, 0.1]   // the pale slab under it: half-width, half-depth, height
const WHITE: Rgb = hex('#f1efe8')
const BLACK: Rgb = hex('#161616')
const RED: Rgb = hex('#c4232c')
const BLUE: Rgb = hex('#2b5da6')
const SLAB: Rgb = hex('#c9c3b6')

// the strokes in the photo's pixels (x right, y down) with their width in pixels; the feet stand at FOOT_PX
const FOOT_PX: [number, number] = [172, 440]
const TOP_PX = 58
const STROKES: { pts: [number, number][]; w: number }[] = [
  { pts: [[62, 178], [85, 150], [120, 128], [160, 118], [200, 108]], w: 28 },  // the hat's brim
  { pts: [[100, 128], [92, 100], [110, 85], [130, 92]], w: 22 },               // its left curl
  { pts: [[150, 112], [165, 88], [188, 72]], w: 24 },                          // its horn
  { pts: [[195, 108], [205, 90]], w: 20 },
  { pts: [[155, 145], [158, 215]], w: 62 },                                    // the face
  { pts: [[150, 215], [160, 260], [175, 300], [180, 320]], w: 95 },            // the body
  { pts: [[110, 245], [80, 275], [75, 320], [90, 360]], w: 36 },               // the low arm
  { pts: [[62, 270], [68, 300]], w: 26 },
  { pts: [[205, 245], [240, 205], [252, 150], [248, 95], [245, 72]], w: 40 },  // the raised arm
  { pts: [[222, 68], [264, 70]], w: 26 },                                      // its hand
  { pts: [[135, 315], [128, 380], [132, 432]], w: 34 },                        // legs
  { pts: [[195, 315], [205, 380], [214, 432]], w: 38 },
  { pts: [[225, 300], [245, 345], [242, 385]], w: 30 },                        // the coat's flap
]

type V2 = [number, number]

/** A flat disc of radius r in the x-y plane between z0 and z1. */
function disc(q: MeshBuilder, c: V2, r: number, z0: number, z1: number, col: Rgb, n = 14): void {
  for (let i = 0; i < n; i++) {
    const a0 = (i / n) * Math.PI * 2, a1 = ((i + 1) / n) * Math.PI * 2
    const p0: V2 = [c[0] + Math.cos(a0) * r, c[1] + Math.sin(a0) * r], p1: V2 = [c[0] + Math.cos(a1) * r, c[1] + Math.sin(a1) * r]
    const am = (a0 + a1) / 2
    q.quad([[p0[0], p0[1], z0], [p1[0], p1[1], z0], [p1[0], p1[1], z1], [p0[0], p0[1], z1]], [Math.cos(am), Math.sin(am), 0],
      [[0, 0], [1, 0], [1, 1], [0, 1]], col, FIXED)
    q.quad([[c[0], c[1], z0], [p1[0], p1[1], z0], [p0[0], p0[1], z0], [c[0], c[1], z0]], [0, 0, -1], [[0, 0], [1, 0], [1, 1], [0, 1]], col, FIXED)
    q.quad([[c[0], c[1], z1], [p0[0], p0[1], z1], [p1[0], p1[1], z1], [c[0], c[1], z1]], [0, 0, 1], [[0, 0], [1, 0], [1, 1], [0, 1]], col, FIXED)
  }
}

/** A flat bar of width w from a to b in the x-y plane between z0 and z1. */
function bar(q: MeshBuilder, a: V2, b: V2, w: number, z0: number, z1: number, col: Rgb): void {
  const l = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1
  const n: V2 = [-(b[1] - a[1]) / l * w / 2, (b[0] - a[0]) / l * w / 2]
  const c = [[a[0] + n[0], a[1] + n[1]], [b[0] + n[0], b[1] + n[1]], [b[0] - n[0], b[1] - n[1]], [a[0] - n[0], a[1] - n[1]]]
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  q.quad([[c[0][0], c[0][1], z1], [c[1][0], c[1][1], z1], [c[2][0], c[2][1], z1], [c[3][0], c[3][1], z1]].reverse() as [number, number, number][], [0, 0, 1], uv, col, FIXED)
  q.quad([[c[0][0], c[0][1], z0], [c[1][0], c[1][1], z0], [c[2][0], c[2][1], z0], [c[3][0], c[3][1], z0]], [0, 0, -1], uv, col, FIXED)
  for (const [i, j, s] of [[0, 1, 1], [2, 3, -1]] as const) {
    q.quad([[c[i][0], c[i][1], z0], [c[j][0], c[j][1], z0], [c[j][0], c[j][1], z1], [c[i][0], c[i][1], z1]], [n[0] * s, n[1] * s, 0], uv, col, FIXED)
  }
}

function draw(q: MeshBuilder): void {
  block(q, -BASE[0], BASE[0], -BASE[1], BASE[1], G, G + BASE[2], SLAB)
  const s = FIG_H / (FOOT_PX[1] - TOP_PX)
  const y0 = G + BASE[2]
  const P = (p: [number, number]): V2 => [(FOOT_PX[0] - p[0]) * s, y0 + (FOOT_PX[1] - p[1]) * s]
  const t = STROKE_T / 2
  let k = 0
  for (const st of STROKES) {
    const pts = st.pts.map(P), w = st.w * s
    // the black outline stroke a little wider and a little shallower, then the white lobe over it
    for (const [ww, tt, col] of [[w + OUTLINE * 2, t - 0.01, BLACK], [w, t, WHITE]] as const) {
      for (const p of pts) disc(q, p, ww / 2, -tt, tt, col)
      for (let i = 0; i < pts.length - 1; i++) bar(q, pts[i], pts[i + 1], ww, -tt, tt, col)
    }
    // black bands across each lobe and coloured cells between them, on both faces
    for (let i = 0; i < pts.length - 1; i++) {
      const a = pts[i], b = pts[i + 1], len = Math.hypot(b[0] - a[0], b[1] - a[1])
      const nb = Math.max(1, Math.round(len / BAND_PITCH))
      for (let j = 0; j <= nb; j++) {
        const f = j / nb, m: V2 = [a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f]
        const dir: V2 = [(b[0] - a[0]) / len, (b[1] - a[1]) / len]
        for (const z of [-t - 0.004, t + 0.004]) {
          const lean = 0.25 * Math.sin(k * 1.7)          // bands run a little askew, as painted
          const e: V2 = [-dir[1] + dir[0] * lean, dir[0] + dir[1] * lean]
          bar(q, [m[0] - e[0] * w * 0.5, m[1] - e[1] * w * 0.5], [m[0] + e[0] * w * 0.5, m[1] + e[1] * w * 0.5], BAND_W, z - 0.002, z + 0.002, BLACK)
          if (j < nb && (Math.sin(k * 2.3 + j) * 0.5 + 0.5) < CELL_SHARE) {
            const c: V2 = [m[0] + dir[0] * len / nb * 0.5, m[1] + dir[1] * len / nb * 0.5]
            const off = 0.18 * Math.sin(k * 3.1 + j * 1.3) * w
            const cc: V2 = [c[0] - dir[1] * off, c[1] + dir[0] * off]
            const half = Math.min(len / nb, w) * 0.28
            const col = (k + j) % 3 === 0 ? BLUE : RED
            bar(q, [cc[0] - dir[0] * half, cc[1] - dir[1] * half], [cc[0] + dir[0] * half, cc[1] + dir[1] * half], half * 1.3 + 0.05, z - 0.002, z + 0.002, BLACK)
            bar(q, [cc[0] - dir[0] * (half - 0.025), cc[1] - dir[1] * (half - 0.025)], [cc[0] + dir[0] * (half - 0.025), cc[1] + dir[1] * (half - 0.025)], half * 1.3, z - 0.003, z + 0.003, col)
          }
          k++
        }
      }
    }
  }
}

export function sculptureBelCostume(out: MeshBuilder, fit: Fit): void {
  fitted(out, fit, HX, HZ, draw)
}
