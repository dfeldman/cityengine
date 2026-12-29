/**
 * The Louvre pyramid's seven fountain basins (OSM amenity=fountain, owner, 2026-12-06/07: "those triangular fountains
 * are raised a few inches above the plaza, with low walls; the paths run between them, not across"). Each is a dark granite rim a few inches
 * above the plaza, round a water surface, with the walkways in the gaps between.
 *
 * The bed under each basin is levelled to the entry's baseY (regions.json terrainTweaks), and the baked water over
 * them is retyped to paving (regions.json retypeAreas), so only this builder's water shows.
 *
 * Entry: procedural `louvrePyramidBasins` at the centre below, baseY = the levelled bed. Metres from that point, +z north.
 */
import type { MeshBuilder } from '../../buildings.ts'
import { type Rgb } from '../../models.ts'
import { lonScale, latScale } from '../../../city/geo.ts'
import { shade } from '../kit.ts'

// ---- tunables
/** The point the builder is drawn about (the centre of the basins). */
export const BASINS_LAT = 48.860963
export const BASINS_LON = 2.335911
/** The rim's top, m above the bed (owner: "a few inches above the plaza"). */
const KERB_TOP = 0.14
/** The kerb's width, m, measured inwards from each basin's outline. */
const KERB_W = 0.3
/** The water surface, m above the bed: a little under the kerb top. */
const WATER_Y = 0.11
/** the rims are dark polished granite in the photographs */
const STONE: Rgb = [0.24, 0.25, 0.26]

/** The seven basins' outlines, lat/lon (regions.json terrainTweaks). */
const RINGS: [number, number][][] = [
  [[48.8608145, 2.33519], [48.8606988, 2.3356525], [48.8607676, 2.3356003], [48.860907, 2.3354996]],
  [[48.8606881, 2.3356983], [48.8605755, 2.3361517], [48.8608302, 2.3362974], [48.8608706, 2.3363223]],
  [[48.8613244, 2.3360581], [48.8609126, 2.3363465], [48.8610082, 2.3363981], [48.861207, 2.3365143]],
  [[48.8614527, 2.33556], [48.8612459, 2.3356925], [48.8613362, 2.3360124]],
  [[48.861225, 2.3357048], [48.8611066, 2.3361775], [48.8612566, 2.3360691], [48.8613158, 2.3360268]],
  [[48.8608014, 2.3359996], [48.8608957, 2.3363178], [48.8611066, 2.3361775]],
  [[48.8609153, 2.3355315], [48.8608494, 2.3355795], [48.8608049, 2.3356125], [48.8607399, 2.3356601], [48.860708, 2.3356835], [48.8607712, 2.3358979], [48.8608014, 2.3359996]],
]

/** Each ring in metres from the builder's point, as the world projects it. */
function metres(ring: [number, number][]): [number, number][] {
  const kx = lonScale(BASINS_LAT), kz = latScale()
  return ring.map(([lat, lon]) => [(lon - BASINS_LON) * kx, (lat - BASINS_LAT) * kz])
}



/** The polygon moved inward by d (mitred corners), wound as given. */
function inset(poly: [number, number][], d: number): [number, number][] {
  let area = 0
  for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) area += poly[j][0] * poly[i][1] - poly[i][0] * poly[j][1]
  const sgn = area > 0 ? 1 : -1
  const n = poly.length
  // each edge's inward offset line, then each corner where its two lines meet
  const lines = poly.map((p, i) => {
    const q = poly[(i + 1) % n], dx = q[0] - p[0], dz = q[1] - p[1], l = Math.hypot(dx, dz) || 1
    const nx = (-dz / l) * sgn, nz = (dx / l) * sgn
    return { px: p[0] + nx * d, pz: p[1] + nz * d, dx, dz }
  })
  return poly.map((p, i) => {
    const A = lines[(i - 1 + n) % n], B = lines[i]
    const den = A.dx * B.dz - A.dz * B.dx
    if (Math.abs(den) < 1e-9) return [B.px, B.pz]
    const t = ((B.px - A.px) * B.dz - (B.pz - A.pz) * B.dx) / den
    return [A.px + A.dx * t, A.pz + A.dz * t]
  })
}

/** Drop repeated points (OSM rings close on themselves, and some carry near-duplicates). */
function clean(poly: [number, number][]): [number, number][] {
  return poly.filter((p, i) => { const q = poly[(i + 1) % poly.length]; return Math.hypot(p[0] - q[0], p[1] - q[1]) > 0.05 })
}

const UV: [number, number][] = [[0, 0], [1, 0], [1, 1], [0, 1]]

export function louvrePyramidBasins(out: MeshBuilder): void {
  for (const raw of RINGS) {
    const o = clean(metres(raw)), i = inset(o, KERB_W), n = o.length
    for (let k = 0; k < n; k++) {
      const a = o[k], b = o[(k + 1) % n], c = i[k], d = i[(k + 1) % n]
      // the outer face, the top, the inner face down to the water (normals: the quad winds itself to them)
      const ex = b[0] - a[0], ez = b[1] - a[1], l = Math.hypot(ex, ez) || 1
      const mx = (c[0] + d[0]) / 2 - (a[0] + b[0]) / 2, mz = (c[1] + d[1]) / 2 - (a[1] + b[1]) / 2
      const s = (-ez * mx + ex * mz) > 0 ? -1 : 1
      const nx = (-ez / l) * s, nz = (ex / l) * s
      out.quad([[a[0], -0.05, a[1]], [b[0], -0.05, b[1]], [b[0], KERB_TOP, b[1]], [a[0], KERB_TOP, a[1]]], [nx, 0, nz], UV, STONE, 0)
      out.quad([[a[0], KERB_TOP, a[1]], [b[0], KERB_TOP, b[1]], [d[0], KERB_TOP, d[1]], [c[0], KERB_TOP, c[1]]], [0, 1, 0], UV, shade(STONE, 1.15), 0)
      out.quad([[c[0], -0.05, c[1]], [d[0], -0.05, d[1]], [d[0], KERB_TOP, d[1]], [c[0], KERB_TOP, c[1]]], [-nx, 0, -nz], UV, STONE, 0)
    }
    out.water.push({ kind: 'pool', ring: i.map(([x, z]) => ({ x, z })), y: WATER_Y })
  }
}
