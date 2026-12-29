/**
 * BALLAST (Richard Serra, 2004-06), UCSF Mission Bay: two Cor-ten plates, each 49'2" x 14'9" x ~5" (UCSF art collection:
 * 15.0 x 4.5 x 0.13 m), leaning 18" each way, standing in a plaza in thirds. Plate positions are OSM's artwork polygon
 * (the two rectangles 43.6 m apart, long side N-S); the lean direction (across the thin axis, opposite ways) is read
 * from the UCSF text, which of the two leans east first is a guess. The entry's centre is the midpoint of the pair.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import type { Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'

const PLATE_H = 15.0          // m, 49'2"
const PLATE_W = 4.5           // m, 14'9"
const PLATE_T = 0.14          // m, ~5.5"
const LEAN = 0.457            // m, 18" over the height
const PLATE_DX = 21.8         // m, each plate's offset from the entry centre along x (OSM: 43.6 m apart)
const PLATE_DZ = 1.5          // m, the east plate stands this far (OSM) toward +z of the west one: offset ∓
const BANDS = 5               // weathering bands up each plate
const RUST: Rgb[] = [[0.40, 0.20, 0.11], [0.45, 0.23, 0.12], [0.36, 0.18, 0.10], [0.43, 0.22, 0.13], [0.38, 0.19, 0.11]]

/** a plate section from y0 to y1 whose centre line runs at x = cx + lean*(y/PLATE_H): a sheared box, six quads */
function leaning(out: MeshBuilder, cx: number, cz: number, y0: number, y1: number, lean: number, c: Rgb): void {
  const tag = surfaceTag('metal')
  const hw = PLATE_W / 2, ht = PLATE_T / 2
  const X = (y: number) => cx + lean * (y / PLATE_H)
  const P = (sx: number, y: number, sz: number): [number, number, number] => [X(y) + sx * ht, y, cz + sz * hw]
  const uv: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]
  const h = y1 - y0
  const nx = (s: number): [number, number, number] => { const l = Math.hypot(h, lean * h / PLATE_H); return [s * h / l, -s * (lean * h / PLATE_H) / l, 0] }
  out.quad([P(1, y0, 1), P(1, y0, -1), P(1, y1, -1), P(1, y1, 1)], nx(1), uv, c, tag)
  out.quad([P(-1, y0, -1), P(-1, y0, 1), P(-1, y1, 1), P(-1, y1, -1)], nx(-1), uv, c, tag)
  out.quad([P(-1, y0, 1), P(1, y0, 1), P(1, y1, 1), P(-1, y1, 1)], [0, 0, 1], uv, c, tag)
  out.quad([P(1, y0, -1), P(-1, y0, -1), P(-1, y1, -1), P(1, y1, -1)], [0, 0, -1], uv, c, tag)
  out.quad([P(-1, y1, 1), P(1, y1, 1), P(1, y1, -1), P(-1, y1, -1)], [0, 1, 0], uv, c, tag)
  out.quad([P(-1, y0, -1), P(1, y0, -1), P(1, y0, 1), P(-1, y0, 1)], [0, -1, 0], uv, c, tag)
}

export function serraBallast(out: MeshBuilder, fit: Fit): void {
  void fit
  for (const s of [-1, 1]) {
    for (let k = 0; k < BANDS; k++) {
      leaning(out, s * PLATE_DX, -s * PLATE_DZ / 2, PLATE_H * k / BANDS, PLATE_H * (k + 1) / BANDS, -s * LEAN, RUST[k % RUST.length])
    }
  }
}
