/**
 * The HOLOCAUST MEMORIAL (George Segal, 1984), Lincoln Park, north-east of the Legion of Honor (SF_MINOR_MONUMENTS.md A4,
 * OSM n302481872, Q5883934; 2026-12-12). PROCEDURAL: the paved enclosure, its two white walls (an L at the back) and the
 * barbed-wire fence of tall white posts at the front. The white figures are Modly GLBs attached in
 * public/landmarks/san-francisco-statues.json: the survivor standing behind the wire (sf-holocaust-figure) and the heap of
 * bodies on the paving (sf-holocaust-heap). Read from the Commons photographs (Holocaust-mem-san-francisco-a…e.jpg,
 * Holocaust Memmorial Legion of Honor.JPG), scaled against the 1.85 m figure, so sizes to ~20%; OSM has no outline, so
 * the enclosure's size and its facing (bearing: the open front, where the fence stands) are guesses.
 * Frame: +x east, +z north; drawn with the fence on −z (the front) and turned so −z faces `bearing`.
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { box, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { rotated } from '../../kit.ts'

const PAVING: Rgb = [0.6, 0.59, 0.56]
const WALL: Rgb = [0.88, 0.88, 0.86]
const POST: Rgb = [0.86, 0.85, 0.82]
const WIRE: Rgb = [0.3, 0.28, 0.26]

/** tunables, metres */
export const HOLOCAUST = {
  /** compass bearing the open front (the fence side) faces: a guess */
  bearing: 200,
  /** the paved floor's half size and its top over the middle's ground */
  hx: 6, hz: 5, floor: 0.1,
  /** the L of walls along the back (+z) and the right (+x): height, thickness */
  wallH: 2.4, wallT: 0.3,
  /** the fence: along z = fenceZ from x0 to x1, posts every `step`, post height and half width, wire strands */
  fence: { z: -4.2, x0: -5.5, x1: 0.5, step: 2, h: 3.1, r: 0.07, strands: 6, wireY0: 0.5, wireY1: 2.7 },
  /** where the figures stand (local x, z), on the floor: their y is HOLOCAUST.floor */
  figure: [-3.2, -3.6] as [number, number],
  heap: [1.0, 0.8] as [number, number],
}

export function holocaustMemorial(out: MeshBuilder, fit: Fit): void {
  const H = HOLOCAUST
  const ground = (x: number, z: number): number => fit.groundAt?.(x, z) ?? 0
  const y0 = ground(0, 0)
  const lowest = Math.min(...[[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([sx, sz]) => ground(sx * H.hx, sz * H.hx)))
  const yb = lowest - y0 - 0.3
  const conc = surfaceTag('concrete')
  const p = new MeshBuilder()
  box(p, 0, (yb + H.floor) / 2, 0, H.hx, (H.floor - yb) / 2, H.hz, PAVING, conc)
  // the walls
  const wt = H.wallT / 2
  const top = H.floor + H.wallH
  box(p, 0, (yb + top) / 2, H.hz - wt, H.hx, (top - yb) / 2, wt, WALL, conc)
  box(p, H.hx - wt, (yb + top) / 2, 0, wt, (top - yb) / 2, H.hz, WALL, conc)
  // the fence: posts and strands
  const F = H.fence
  for (let x = F.x0; x <= F.x1 + 1e-6; x += F.step) box(p, x, (H.floor + F.h) / 2, F.z, F.r, (F.h - H.floor) / 2, F.r, POST, conc)
  for (let k = 0; k < F.strands; k++) {
    const y = F.wireY0 + ((F.wireY1 - F.wireY0) * k) / (F.strands - 1)
    box(p, (F.x0 + F.x1) / 2, y, F.z - F.r - 0.01, (F.x1 - F.x0) / 2, 0.012, 0.012, WIRE, surfaceTag('metal'))
  }
  const m = new MeshBuilder()
  rotated(m, p, ((H.bearing + 180) * Math.PI) / 180)   // −z to the bearing
  for (let i = 1; i < m.positions.length; i += 3) m.positions[i] += y0
  rotated(out, m, 0)
}
