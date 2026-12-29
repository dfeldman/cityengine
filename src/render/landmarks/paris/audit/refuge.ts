/**
 * LA CITÉ-REFUGE DE L'ARMÉE DU SALUT (13e, 12 rue Cantagrel; OSM way/79084623): Le Corbusier and Pierre Jeanneret, 1933
 * (heritage-listed). A long white concrete slab of eight storeys (65 m on the OSM outline, ~17 m deep) whose south
 * face is the glazed wall of the original design, re-fronted after the 1950s with the brise-soleil grid: a white
 * frame of floor slabs and fins before dark glass, with coloured (red / yellow / blue) panel bands. In front of the
 * south face stands the low entrance pavilion: a drum with ribbon windows beside a tall cube, and a glazed footbridge
 * from the street wing to the slab. A little roof-top ladder of rooms stands on the slab's east half.
 * Sources: Commons photos (Rue du Chevaleret view; the 3-D print of the model), the OSM outline in the city frame
 * (corners below are world x,z metres, mapped to the model by fit.toLocal), heights from the 8 storeys tag (guessed).
 * Place with front 160 + exactFront (the slab's south face, looking along local −z).
 *
 *   citeRefugeArmeeDuSalut   way/79084623
 */
import { MeshBuilder } from '../../../buildings.ts'
import { box, prism, type Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { boxAlong } from '../../parts.ts'

const T = {
  floors: 8, floorH: 3.1, groundH: 4.0,            // eight storeys, a taller ground floor
  slabDepth: 17, finPitch: 3.0, finProj: 1.0, slabProj: 1.1,
  bandFrom: 3, bandTo: 5,                           // floors carrying the coloured panels (0 = ground)
  bandU0: 0.04, bandU1: 0.62,                       // along the slab, fraction
  roofRooms: 3.2, roofRoomsFrom: 0.45,
  wingH: 11, cubeH: 12.5, drumH: 8.0, drumR: 5.6,
  bridgeY: 5.2,
}
const WHITE: Rgb = [0.88, 0.87, 0.83], GLASS: Rgb = [0.2, 0.27, 0.32], DARK: Rgb = [0.3, 0.3, 0.3]
const RED: Rgb = [0.78, 0.17, 0.13], YELLOW: Rgb = [0.93, 0.74, 0.14], BLUE: Rgb = [0.17, 0.35, 0.62]
const CONC = surfaceTag('concrete'), GLASSY = surfaceTag('glass'), PAINT = surfaceTag('stucco')
// world corners (metres; x = (lon-2.332)*73343, z = (lat-48.8605)*111200)
const A_W = { x: 3265.0, z: -3744.6 }, B_W = { x: 3326.2, z: -3722.3 }       // the slab's north face
const DRUM_W = { x: 3289.2, z: -3755.6 }
const WING_SW: [number, number][] = [[3259.3, -3762.0], [3277.8, -3767.8], [3282.8, -3769.4], [3276.7, -3751.5], [3268.0, -3748.0]]
const CUBE_E: [number, number][] = [[3296.9, -3761.6], [3322.3, -3752.1], [3316.9, -3738.3], [3300.0, -3746.0]]

type P = { x: number; z: number }

function oBox(out: MeshBuilder, c: P, cy: number, hx: number, hy: number, hz: number, t: P, col: Rgb, tag: number): void {
  boxAlong(out, c.x, cy, c.z, hx, hy, hz, Math.atan2(-t.z, t.x), col, tag)
}

/** extrude a convex polygon: walls + flat top */
function extrude(out: MeshBuilder, poly: P[], y0: number, y1: number, col: Rgb, roof: Rgb, tag: number): void {
  let area = 0
  for (let i = 0; i < poly.length; i++) { const j = (i + 1) % poly.length; area += poly[i].x * poly[j].z - poly[j].x * poly[i].z }
  const s = area > 0 ? 1 : -1
  for (let i = 0; i < poly.length; i++) {
    const a = poly[i], b = poly[(i + 1) % poly.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z) || 1
    out.quad([[a.x, y0, a.z], [b.x, y0, b.z], [b.x, y1, b.z], [a.x, y1, a.z]], [(b.z - a.z) / L * s, 0, -(b.x - a.x) / L * s], [[0, 0], [L / 3, 0], [L / 3, 1], [0, 1]], col, tag)
  }
  for (let i = 1; i < poly.length - 1; i++) out.quad([[poly[0].x, y1, poly[0].z], [poly[i].x, y1, poly[i].z], [poly[i + 1].x, y1, poly[i + 1].z], [poly[i + 1].x, y1, poly[i + 1].z]], [0, 1, 0], [[0, 0], [1, 0], [1, 1], [0, 1]], roof, tag)
}

export function citeRefugeArmeeDuSalut(out: MeshBuilder, fit: Fit): void {
  const W = (p: { x: number; z: number }): P => (fit.toLocal ? fit.toLocal(p.x, p.z) : { x: p.x, z: p.z })
  const A = W(A_W), B = W(B_W)
  const L = Math.hypot(B.x - A.x, B.z - A.z)
  const t = { x: (B.x - A.x) / L, z: (B.z - A.z) / L }
  // inward normal: towards the south (the ring's centre side), the face of the grid
  const front = { x: 0, z: -1 }                       // local −z is the south face by construction (front 160)
  let n = { x: -t.z, z: t.x }
  if (n.x * front.x + n.z * front.z < 0) n = { x: -n.x, z: -n.z }       // n now points to −z (the south face side)
  const S = (u: number, v: number): P => ({ x: A.x + t.x * u + n.x * v, z: A.z + t.z * u + n.z * v })
  const D = T.slabDepth
  const H = T.groundH + (T.floors - 1) * T.floorH
  const floorY = (k: number): number => (k === 0 ? 0 : T.groundH + (k - 1) * T.floorH)

  // the slab body: pale concrete, north face with ribbon windows
  oBox(out, S(L / 2, D / 2), H / 2, L / 2, H / 2, D / 2, t, WHITE, CONC)
  for (let k = 1; k < T.floors; k++) {
    const y = floorY(k) + T.floorH * 0.55
    const nn = { x: -n.x, z: -n.z }
    const c = S(L / 2, -0.05)
    oBox(out, c, y, L / 2 - 1.0, 0.7, 0.06, t, GLASS, GLASSY)
    void nn
  }
  // the south face: dark glass wall set behind the grid
  const gl = S(L / 2, D + 0.05)
  oBox(out, gl, H / 2 + 0.3, L / 2 - 0.3, H / 2 - 0.3, 0.08, t, GLASS, GLASSY)
  // floor slabs and fins of the brise-soleil
  for (let k = 0; k <= T.floors; k++) {
    const y = k === T.floors ? H : floorY(k) + (k === 0 ? 0.3 : 0)
    const c = S(L / 2, D + T.slabProj / 2)
    oBox(out, c, y, L / 2, 0.14, T.slabProj / 2, t, WHITE, CONC)
  }
  const nf = Math.round(L / T.finPitch)
  for (let i = 0; i <= nf; i++) {
    const u = (L * i) / nf
    oBox(out, S(u, D + T.finProj / 2), H / 2, 0.11, H / 2, T.finProj / 2, t, WHITE, CONC)
  }
  // coloured panel bands: red above, yellow in the middle, blue below (the photo reads red/yellow/blue from the top)
  const cols = [BLUE, YELLOW, RED]
  const u0 = L * T.bandU0, u1 = L * T.bandU1
  for (let k = T.bandFrom; k <= T.bandTo; k++) {
    const col = cols[Math.min(cols.length - 1, k - T.bandFrom)]
    const y0 = floorY(k) + 0.25, y1 = y0 + 1.0
    oBox(out, S((u0 + u1) / 2, D + T.slabProj - 0.05), (y0 + y1) / 2, (u1 - u0) / 2, 0.5, 0.05, t, col, PAINT)
  }
  // east end: the plain stair tower rises a floor above
  oBox(out, S(L - 3.5, D / 2), H + 1.6, 3.5, 1.6, D / 2 - 1, t, WHITE, CONC)
  // roof rooms: a ladder of cubes on the east half
  const ru0 = L * T.roofRoomsFrom
  for (let i = 0; i < 4; i++) {
    const u = ru0 + (L - ru0 - 8) * (i / 3)
    oBox(out, S(u + 2.5, D * (0.35 + 0.1 * (i % 2))), H + T.roofRooms / 2, 2.6, T.roofRooms / 2, D * 0.25, t, WHITE, CONC)
  }
  oBox(out, S(L / 2, D / 2), H + 0.35, L / 2 + 0.2, 0.35, D / 2 + 0.2, t, WHITE, CONC)   // the roof parapet slab

  // low wings and the cube pavilion, from the world corners
  extrude(out, WING_SW.map((q) => W({ x: q[0], z: q[1] })), 0, T.wingH, [0.84, 0.82, 0.78], DARK, CONC)
  extrude(out, CUBE_E.map((q) => W({ x: q[0], z: q[1] })), 0, T.cubeH, WHITE, DARK, CONC)
  // the drum with ribbon windows
  const dc = W(DRUM_W)
  prism(out, dc.x, dc.z, 0, T.drumH, T.drumR, 20, WHITE, CONC)
  for (const y of [2.0, 5.0]) prism(out, dc.x, dc.z, y, y + 1.3, T.drumR + 0.05, 20, GLASS, GLASSY, T.drumR + 0.05, false)
  prism(out, dc.x, dc.z, T.drumH, T.drumH + 0.25, T.drumR + 0.2, 20, WHITE, CONC)
  // the footbridge: a glazed box from the drum's roof edge across to the slab's south grid
  const f0 = W({ x: DRUM_W.x - 1, z: DRUM_W.z + 4 }), f1 = S(L * 0.28, D)
  const bl = Math.hypot(f1.x - f0.x, f1.z - f0.z), bt = { x: (f1.x - f0.x) / bl, z: (f1.z - f0.z) / bl }
  oBox(out, { x: (f0.x + f1.x) / 2, z: (f0.z + f1.z) / 2 }, T.bridgeY + 1.2, bl / 2, 1.2, 1.2, bt, WHITE, CONC)
  oBox(out, { x: (f0.x + f1.x) / 2, z: (f0.z + f1.z) / 2 }, T.bridgeY + 1.2, bl / 2 - 0.2, 0.55, 1.25, bt, GLASS, GLASSY)
  box(out, 0, -0.5, 0, 0.01, 0.01, 0.01, WHITE, CONC)
}
