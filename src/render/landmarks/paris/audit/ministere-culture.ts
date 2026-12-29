/**
 * LE MINISTÈRE DE LA CULTURE, rue des Bons-Enfants (1er; OSM way/54046934, the block between the Rue Saint-Honoré, the Rue
 * des Bons-Enfants, the Rue Montesquieu and the Rue Croix-des-Petits-Champs). A cream stone block of 1919 and its 1960s
 * neighbour, re-fronted by Francis Soler in 2004 with a continuous STAINLESS-STEEL RÉSILLE: square-ish panels of
 * cut steel, each a tangle of branching curvy lines, standing ~0.5 m off the stone over storeys 1–6, the ground floor
 * (shopfront bays, pedimented doors) left clear (owner's photo and report, 2026-12-09). It was drawn as a brick civic
 * block: tools/paris-civic.ts gave it `ministere` / APUR period 5, whose kit recipe is brick.
 *
 * The stone block is `facade()` on the OSM outline. The résille is ONE QUAD PER PANEL on surface NET with its uv.x in
 * [−2, −1] (cartoon-material.ts: the LACE branch of NET's discard), so the branching pattern is cut in the shader and
 * costs two triangles a panel; the panels follow the outline's convex hull edges (the court notch on the Bons-Enfants
 * side is left bare), offset LACE.out from a Douglas–Peucker line of the cadastre's jogging outline.
 *
 *   ministereCulture   way/54046934
 */
import { MeshBuilder } from '../../../buildings.ts'
import type { Rgb } from '../../../models.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import type { Fit } from '../../fit.ts'
import { facade } from '../../facade.ts'

type P = { x: number; z: number }

/** the stone block: storeys counted on the photo (ground, six, attic) */
const B = { ground: 1, shaft: 6, attic: 1, mansard: 3.0, shopBay: 3.6 }
/** the résille: panel width aimed at (the real ones ~2.7 m), metres out from the simplified outline, the simplifier's tolerance */
export const LACE = { panelW: 2.7, out: 0.75, tol: 0.7, minEdge: 1.2, hullTol: 1.2, from: 1, to: 7, variants: 16 }
const STEEL: Rgb = [0.82, 0.85, 0.88]
const SLATE: Rgb = [0.36, 0.39, 0.42]
const NET = surfaceTag('net')

/** Douglas–Peucker on a closed ring (indices kept) */
function simplify(ring: P[], tol: number): P[] {
  const n = ring.length
  // start from the two points furthest apart so the closed ring splits into two open runs
  let ia = 0, ib = 0, best = -1
  for (let i = 0; i < n; i++) for (let j = i + 1; j < n; j++) {
    const d = Math.hypot(ring[i].x - ring[j].x, ring[i].z - ring[j].z)
    if (d > best) { best = d; ia = i; ib = j }
  }
  const keep = new Set<number>([ia, ib])
  const run = (s: number, e: number): void => {
    const a = ring[s % n], b = ring[e % n]
    const L = Math.hypot(b.x - a.x, b.z - a.z) || 1
    let far = -1, fd = tol
    for (let k = s + 1; k < e; k++) {
      const p = ring[k % n]
      const d = Math.abs((b.x - a.x) * (a.z - p.z) - (a.x - p.x) * (b.z - a.z)) / L
      if (d > fd) { fd = d; far = k }
    }
    if (far >= 0) { keep.add(far % n); run(s, far); run(far, e) }
  }
  run(ia, ib); run(ib, ia + n)
  return [...keep].sort((p, q) => p - q).map((i) => ring[i])
}

/** convex hull (monotone chain), anticlockwise */
function hull(pts: P[]): P[] {
  const s = [...pts].sort((a, b) => a.x - b.x || a.z - b.z)
  const cross = (o: P, a: P, b: P): number => (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x)
  const lo: P[] = [], up: P[] = []
  for (const p of s) { while (lo.length >= 2 && cross(lo[lo.length - 2], lo[lo.length - 1], p) <= 0) lo.pop(); lo.push(p) }
  for (const p of s.reverse()) { while (up.length >= 2 && cross(up[up.length - 2], up[up.length - 1], p) <= 0) up.pop(); up.push(p) }
  return lo.slice(0, -1).concat(up.slice(0, -1))
}

function distToHull(p: P, h: P[]): number {
  let d = Infinity
  for (let i = 0; i < h.length; i++) {
    const a = h[i], b = h[(i + 1) % h.length]
    const L2 = (b.x - a.x) ** 2 + (b.z - a.z) ** 2 || 1
    const t = Math.max(0, Math.min(1, ((p.x - a.x) * (b.x - a.x) + (p.z - a.z) * (b.z - a.z)) / L2))
    d = Math.min(d, Math.hypot(p.x - a.x - t * (b.x - a.x), p.z - a.z - t * (b.z - a.z)))
  }
  return d
}

/** the résille: one NET quad per panel per storey, on the street (hull) edges of the outline */
function lace(out: MeshBuilder, ring: P[], storeyH: number): void {
  let area = 0
  for (let i = 0; i < ring.length; i++) { const a = ring[i], b = ring[(i + 1) % ring.length]; area += a.x * b.z - b.x * a.z }
  const r = area >= 0 ? ring : [...ring].reverse()
  const line = simplify(r, LACE.tol)
  const h = hull(r)
  const onHull = line.map((p) => distToHull(p, h) < LACE.hullTol)
  const n = line.length
  // outward unit normal of edge i (anticlockwise ring: the right-hand side of the direction of travel)
  const nrm = (i: number): P => {
    const a = line[i], b = line[(i + 1) % n]
    const L = Math.hypot(b.x - a.x, b.z - a.z) || 1
    return { x: (b.z - a.z) / L, z: -(b.x - a.x) / L }
  }
  // a mitred offset vertex, so neighbouring runs meet round the rounded corners
  const off = (i: number): P => {
    const n0 = nrm((i - 1 + n) % n), n1 = nrm(i)
    const m = { x: n0.x + n1.x, z: n0.z + n1.z }
    const ml = Math.hypot(m.x, m.z) || 1
    const k = LACE.out / Math.max(0.5, (m.x * n1.x + m.z * n1.z) / ml)
    return { x: line[i].x + (m.x / ml) * k, z: line[i].z + (m.z / ml) * k }
  }
  let panel = 0
  for (let i = 0; i < n; i++) {
    const j = (i + 1) % n
    if (!onHull[i] || !onHull[j]) continue
    const a = off(i), b = off(j)
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < LACE.minEdge) continue
    const N = nrm(i)
    const cols = Math.max(1, Math.round(L / LACE.panelW))
    for (let c = 0; c < cols; c++) {
      const p0 = { x: a.x + ((b.x - a.x) * c) / cols, z: a.z + ((b.z - a.z) * c) / cols }
      const p1 = { x: a.x + ((b.x - a.x) * (c + 1)) / cols, z: a.z + ((b.z - a.z) * (c + 1)) / cols }
      for (let s = LACE.from; s < LACE.to; s++) {
        const y0 = s * storeyH, y1 = (s + 1) * storeyH
        const v = ((panel++ * 2654435761) >>> 0) % LACE.variants
        // the wall runs a → b along +t; seen from outside (−N looking in) that is left to right, as the quad wants
        out.quad([[p0.x, y0, p0.z], [p1.x, y0, p1.z], [p1.x, y1, p1.z], [p0.x, y1, p0.z]], [N.x, 0, N.z],
          [[-2, v], [-1, v], [-1, v + 1], [-2, v + 1]], STEEL, NET)
      }
    }
  }
}

export function ministereCulture(out: MeshBuilder, fit: Fit): void {
  const total = B.ground + B.shaft + B.attic
  const H = fit.height > 3 ? fit.height : 29
  const ring: P[] = fit.ring && fit.ring.length >= 3 ? fit.ring
    : [{ x: -fit.hx, z: -fit.hz }, { x: fit.hx, z: -fit.hz }, { x: fit.hx, z: fit.hz }, { x: -fit.hx, z: fit.hz }]
  let longest = 0
  for (let i = 0; i < ring.length; i++) longest = Math.max(longest, Math.hypot(ring[(i + 1) % ring.length].x - ring[i].x, ring[(i + 1) % ring.length].z - ring[i].z))
  facade(out, fit, {
    ground: { kind: 'shopfronts', bays: Math.max(3, Math.round(longest / B.shopBay)), storeys: B.ground, material: 'limestone' },
    shaft: { storeys: B.shaft, windows: 'balanced', material: 'limestone' },
    top: { kind: 'attic', storeys: B.attic, material: 'limestone' },
    bands: { aboveGround: 'cornice', belowTop: 'cornice', top: 'cornice' },
    crown: { kind: 'mansard', height: B.mansard, inset: 1.0, colour: SLATE, dormers: 3 },
    frame: null,
    entrance: null,
    material: 'limestone',
  })
  lace(out, ring, H / total)
}
