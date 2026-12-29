/**
 * Centre Jeanne-Hachette and Les Étoiles, Ivry-sur-Seine (Jean Renaudie / Renée Gailhoustet, 1970-80s), 2026-12-04,
 * claude-opus-5-5. From Commons "Etoiles d'Ivry @ Brutalist housing project @ Jean Renaudie @ Place Voltaire @
 * Ivry-sur-Seine (30669169885).jpg" and "... (30581423661).jpg": raw grey concrete storeys on a pointed plan, each
 * storey stepped back from the one below so the roof of one is the planted terrace of the next, a thick concrete
 * parapet with greenery spilling over its lip, dark strip windows set back. One shared builder; the constants are the knobs.
 */
import { capPolygon, type MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
import { hex } from '../../kit.ts'
import { offsetRing, simplifyRing } from '../../parts.ts'
import { surfaceTag } from '../../../cartoon-material.ts'
import { tower } from '../../tower.ts'

type P2 = { x: number; z: number }
type Rgb = [number, number, number]

const CONCRETE = hex('#a8a59c')   // raw béton brut, sun side
const SOFFIT = hex('#8a8780')     // the wall behind the parapet
const GLASS = hex('#3c4247')
const GREEN = hex('#5d7a3e')
const FLOOR = 3.0                 // storey height
const PARAPET = 1.1               // the solid concrete lip of each terrace
const PLANT_H = 0.7               // greenery standing above the lip
const PLANT_IN = 0.9              // planter width behind the lip
const STEP = 2.6                  // how far each storey steps back (>= 2.5: no shimmer)
const WIN_SET = 0.5               // strip window set back behind the wall line
const SOLID = 1                   // storeys drawn on the full footprint before stepping starts
const EVERY = 2                   // storeys per step back (1 = every storey; 2 keeps pointed plans from running out)
const MIN_AREA = 0.18             // stop stepping when a storey is under this share of the footprint

const C = surfaceTag('concrete')
const G = surfaceTag('glass')
const F = surfaceTag('foliage')

const area = (r: P2[]): number => r.reduce((a, p, i) => { const q = r[(i + 1) % r.length]; return a + p.x * q.z - q.x * p.z }, 0) / 2
const ccw = (r: P2[]): P2[] => (area(r) < 0 ? [...r].reverse() : r)

function walls(out: MeshBuilder, ring: P2[], y0: number, y1: number, c: Rgb, tag: number): void {
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i]
    const b = ring[(i + 1) % ring.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < 0.05) continue
    const n: [number, number, number] = [(b.z - a.z) / L, 0, -(b.x - a.x) / L]
    out.quad([[a.x, y0, a.z], [b.x, y0, b.z], [b.x, y1, b.z], [a.x, y1, a.z]], n, [[0, 0], [L / 4, 0], [L / 4, (y1 - y0) / 4], [0, (y1 - y0) / 4]], c, tag)
  }
}

/** A ring offset that is still sane (same winding, not blown out) or null. */
function stepIn(base: P2[], d: number): P2[] | null {
  if (d <= 0) return base
  const r = offsetRing(base, -d)
  const a0 = area(base)
  const a = area(r)
  if (!(a > 0) || a > a0 || a < a0 * MIN_AREA) return null
  // reject spikes thrown out by an acute reflex corner
  const lim = Math.max(...base.map((p) => Math.hypot(p.x, p.z))) + 1
  return r.every((p) => Math.hypot(p.x, p.z) < lim) ? r : null
}

const terraces = (o: { storeys?: number }) => (out: MeshBuilder, fit: Fit): void => {
  const raw = fit.ring ?? [{ x: -fit.hx, z: -fit.hz }, { x: fit.hx, z: -fit.hz }, { x: fit.hx, z: fit.hz }, { x: -fit.hx, z: fit.hz }]
  const base = ccw(simplifyRing(ccw(raw), 1.5, 0.06))
  const n = o.storeys ?? Math.max(2, Math.round(fit.height / FLOOR))
  let prev: P2[] | null = null
  for (let k = 0; k < n; k++) {
    const ring = stepIn(base, Math.max(0, Math.floor((k - SOLID + 1) / EVERY)) * STEP)
    if (!ring) break
    const y = k * FLOOR
    const last = k === n - 1 || !stepIn(base, Math.max(0, Math.floor((k - SOLID + 2) / EVERY)) * STEP)
    // the storey: parapet band on the outer line, strip window set back, concrete lintel band
    walls(out, ring, y, y + PARAPET, CONCRETE, C)
    const back = offsetRing(ring, -WIN_SET)
    walls(out, back, y + PARAPET, y + FLOOR - 0.5, GLASS, G)
    capPolygon(out, ring, y + PARAPET, SOFFIT, C)
    walls(out, ring, y + FLOOR - 0.5, y + FLOOR, CONCRETE, C)
    capPolygon(out, ring, y + FLOOR, SOFFIT, C)  // the terrace floor the next storey stands on
    // the planted lip of the terrace this storey's predecessor leaves open
    if (prev && area(prev) - area(ring) > 1) plants(out, prev, y)
    prev = ring
    if (last) {
      plants(out, ring, y + FLOOR)
      break
    }
  }
}

/** A planter band just inside a terrace's lip, greenery above the parapet. */
function plants(out: MeshBuilder, edge: P2[], y: number): void {
  walls(out, edge, y, y + PARAPET, CONCRETE, C)
  const inner = offsetRing(edge, -PLANT_IN)
  if (!(area(inner) > 0)) return
  walls(out, offsetRing(edge, -0.15), y + PARAPET, y + PARAPET + PLANT_H, GREEN, F)
  const top = y + PARAPET + PLANT_H
  for (let i = 0; i < edge.length; i++) {   // a band of greenery along the lip, not a lawn over the terrace
    const j = (i + 1) % edge.length
    out.quad([[edge[i].x, top, edge[i].z], [inner[i].x, top, inner[i].z], [inner[j].x, top, inner[j].z], [edge[j].x, top, edge[j].z]],
      [0, 1, 0], [[0, 0], [0, 1], [1, 1], [1, 0]], GREEN, F)
  }
}

/** Centre Jeanne-Hachette (way 79147666): the big stepped block over the shops. */
export const ivryJeanneHachette = terraces({ storeys: 7 })
/** The lower Étoiles blocks (ways 79148358, 79151132, 79155090, 79147852). */
export const ivryEtoile = terraces({})

/** Tour Raspail (Gailhoustet, way 79154895): a concrete tower with deep balconies. */
export const ivryTourRaspail = (out: MeshBuilder, fit: Fit): void => tower(out, fit, {
  height: fit.height, roof: hex('#7d7a74'),
  tiers: [{ to: 1, face: { kind: 'punched', wall: CONCRETE, glass: GLASS, pitch: 2.8, solid: 0.45, floor: FLOOR, depth: 0.6, material: 'concrete' } }],
  crown: { kind: 'parapet', height: 1.0, colour: CONCRETE, material: 'concrete' },
})
