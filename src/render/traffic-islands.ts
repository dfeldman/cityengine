import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { Scene } from '@babylonjs/core/scene'
import { MeshBuilder, capPolygonWithHoles } from './buildings.ts'
import type { Rgb } from './models.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import type { TileLayer } from './city.ts'
import type { Terrain } from '../city/terrain.ts'
import { TILE } from '../city/tiles.ts'

/*
 * THE TRAFFIC ISLANDS (owner, 2026-12-11, at the Pont d'Iéna's ends: "two traffic lights and a lamppost in the center of
 * the road, but in a median of course so people don't crash in"). OSM maps them as areas, `area:highway=traffic_island`
 * (tools/overpass.ts islandsQuery, CityPackage.islands); each is a slab KERB high over the road, its kerb in granite and
 * its top paved. The islands stop where OSM's shapes stop, short of the junction, so the turns into the bridge stay open.
 * Each tile draws the islands whose middle is in it.
 */
const FIXED = 0
/** the kerb's height over the road (m), and how far its face runs down into the ground so a slope shows no gap */
const KERB = 0.15
const SINK = 0.12
const KERB_STONE: Rgb = [0.7, 0.69, 0.66]
const TOP: Rgb = [0.5, 0.49, 0.47]
/** the top's own colour this far in from the kerb (m): a granite edge round a darker paved top */
const EDGE = 0.25

type P = { x: number; z: number }

function ccw(r: P[]): P[] {
  let a = 0
  for (let i = 0; i < r.length; i++) { const p = r[i], q = r[(i + 1) % r.length]; a += p.x * q.z - q.x * p.z }
  return a > 0 ? r : [...r].reverse()
}

/** the ring moved `d` in from each edge (a plain mitre, capped, for the small convex-ish islands OSM draws) */
function inset(r: P[], d: number): P[] {
  const n = r.length
  const out: P[] = []
  for (let i = 0; i < n; i++) {
    const a = r[(i + n - 1) % n], b = r[i], c = r[(i + 1) % n]
    const l1 = Math.hypot(b.x - a.x, b.z - a.z) || 1, l2 = Math.hypot(c.x - b.x, c.z - b.z) || 1
    // the inward normals of the two edges (ccw: outward is (dz, −dx))
    const n1 = { x: -(b.z - a.z) / l1, z: (b.x - a.x) / l1 }, n2 = { x: -(c.z - b.z) / l2, z: (c.x - b.x) / l2 }
    let mx = n1.x + n2.x, mz = n1.z + n2.z
    const ml = Math.hypot(mx, mz) || 1
    mx /= ml; mz /= ml
    const k = Math.min(3, 1 / Math.max(0.3, mx * n1.x + mz * n1.z))
    out.push({ x: b.x + mx * d * k, z: b.z + mz * d * k })
  }
  return out
}

function island(out: MeshBuilder, flat: number[], terrain: Terrain): void {
  const pts: P[] = []
  for (let i = 0; i + 1 < flat.length; i += 2) pts.push({ x: flat[i], z: flat[i + 1] })
  const r = ccw(pts)
  const g = r.map((p) => terrain.heightAt(p.x, p.z))
  const top = g.reduce((s, y) => s + y, 0) / g.length + KERB
  for (let i = 0; i < r.length; i++) {
    const a = r[i], b = r[(i + 1) % r.length]
    const L = Math.hypot(b.x - a.x, b.z - a.z)
    if (L < 0.01) continue
    const nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L
    const ya = g[i] - SINK, yb = g[(i + 1) % r.length] - SINK
    out.quad([[a.x, ya, a.z], [b.x, yb, b.z], [b.x, top, b.z], [a.x, top, a.z]], [nx, 0, nz], [[0, 0], [L, 0], [L, 1], [0, 1]], KERB_STONE, FIXED)
  }
  // the granite edge, and the paved top inside it (a narrow island is all kerb)
  let w = 0
  for (let i = 0; i < r.length; i++) w = Math.max(w, Math.hypot(r[i].x - r[(i + 1) % r.length].x, r[i].z - r[(i + 1) % r.length].z))
  const inner = inset(r, EDGE)
  const innerOk = w > EDGE * 6 && ccwArea(inner) > EDGE * EDGE * 4
  if (innerOk) {
    capPolygonWithHoles(out, [r, [...inner].reverse()], top, KERB_STONE, FIXED)
    capPolygonWithHoles(out, [inner], top + 0.005, TOP, FIXED)
  } else capPolygonWithHoles(out, [r], top, KERB_STONE, FIXED)
}

function ccwArea(r: P[]): number {
  let a = 0
  for (let i = 0; i < r.length; i++) { const p = r[i], q = r[(i + 1) % r.length]; a += p.x * q.z - q.x * p.z }
  return a / 2
}

export function trafficIslandsLayer(scene: Scene, terrain: Terrain, islands: number[][]): TileLayer {
  // filed by the tile their middle is in
  const byTile = new Map<string, number[][]>()
  for (const f of islands) {
    let cx = 0, cz = 0
    for (let i = 0; i + 1 < f.length; i += 2) { cx += f[i]; cz += f[i + 1] }
    const n = f.length / 2
    const k = `${Math.floor(cx / n / TILE)},${Math.floor(cz / n / TILE)}`
    ;(byTile.get(k) ?? byTile.set(k, []).get(k)!).push(f)
  }
  return {
    name: 'traffic-islands',
    range: 3,
    build(near) {
      const mine = byTile.get(near.key)
      if (!mine) return []
      const out = new MeshBuilder()
      for (const f of mine) island(out, f, terrain)
      if (out.triangles === 0) return []
      const m = new Mesh(`islands:${near.key}`, scene)
      out.toVertexData().applyToMesh(m)
      m.material = cartoonMaterial(scene, 'cartoonLandmark', false)
      m.renderingGroupId = 3
      m.isPickable = false
      m.freezeWorldMatrix()
      return [m]
    },
  }
}

/*
 * POSTS ON THE ISLANDS (owner, 2026-12-12: the lights and the lamp at the Pont d'Iéna stand on its medians). The signal
 * posts and the street lamps are set by rule from the road graph (render/city.ts), which knows nothing of the islands, so a
 * post that lands in the road within SNAP_REACH of an island is moved onto it, POST_INSET in from its kerb. game.ts hands
 * the rings over before the first tile builds.
 */
/** how far off an island a post may stand and still be moved onto it (m) */
export const SNAP_REACH = 3.5
/** how far in from the island's kerb a moved post stands (m), less on an island too narrow for it */
const POST_INSET = 0.45
/** the grid the rings are filed in (m) */
const CELL = 50

interface Ring { pts: P[]; x0: number; z0: number; x1: number; z1: number }
const grid = new Map<string, Ring[]>()
/** the posts that stayed put though an island was this near (m): window.__islandNear [x, z, metres], for tuning SNAP_REACH */
const NEAR_LOG = 12
const NEAR: number[][] = []
if (typeof window !== 'undefined') (window as unknown as Record<string, unknown>).__islandNear = NEAR

export function setIslandRings(islands: number[][] | undefined): void {
  grid.clear()
  for (const flat of islands ?? []) {
    const pts: P[] = []
    for (let i = 0; i + 1 < flat.length; i += 2) pts.push({ x: flat[i], z: flat[i + 1] })
    if (pts.length < 3) continue
    const r = ccw(pts)
    const ring: Ring = { pts: r, x0: Math.min(...r.map((p) => p.x)), z0: Math.min(...r.map((p) => p.z)), x1: Math.max(...r.map((p) => p.x)), z1: Math.max(...r.map((p) => p.z)) }
    for (let gx = Math.floor((ring.x0 - SNAP_REACH) / CELL); gx <= Math.floor((ring.x1 + SNAP_REACH) / CELL); gx++) {
      for (let gz = Math.floor((ring.z0 - SNAP_REACH) / CELL); gz <= Math.floor((ring.z1 + SNAP_REACH) / CELL); gz++) {
        const k = `${gx},${gz}`
        ;(grid.get(k) ?? grid.set(k, []).get(k)!).push(ring)
      }
    }
  }
}

function inside(r: P[], x: number, z: number): boolean {
  let c = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) {
    const a = r[i], b = r[j]
    if ((a.z > z) !== (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) c = !c
  }
  return c
}

/** the post's spot on the nearest island within `reach` (itself, if it is already well inside one), or null if none is near */
export function islandSpot(x: number, z: number, reach = SNAP_REACH): P | null {
  const rings = grid.get(`${Math.floor(x / CELL)},${Math.floor(z / CELL)}`)
  if (!rings) return null
  let best: { d: number; q: P; n: P; r: Ring } | null = null
  for (const r of rings) {
    if (x < r.x0 - reach || x > r.x1 + reach || z < r.z0 - reach || z > r.z1 + reach) continue
    for (let i = 0; i < r.pts.length; i++) {
      const a = r.pts[i], b = r.pts[(i + 1) % r.pts.length]
      const dx = b.x - a.x, dz = b.z - a.z, L2 = dx * dx + dz * dz || 1
      const t = Math.max(0, Math.min(1, ((x - a.x) * dx + (z - a.z) * dz) / L2))
      const q = { x: a.x + dx * t, z: a.z + dz * t }
      const d = Math.hypot(x - q.x, z - q.z)
      const L = Math.sqrt(L2)
      if (!best || d < best.d) best = { d, q, n: { x: -dz / L, z: dx / L }, r }
    }
  }
  if (!best) return null
  const isIn = inside(best.r.pts, x, z)
  if (isIn && best.d >= POST_INSET) return { x, z }
  if (!isIn && best.d > reach) {
    if (best.d < NEAR_LOG) NEAR.push([Math.round(x * 10) / 10, Math.round(z * 10) / 10, Math.round(best.d * 10) / 10])
    return null
  }
  // in from the nearest kerb; on a sliver too narrow for that, halfway across
  for (const k of [1, 0.5, 0.25]) {
    const p = { x: best.q.x + best.n.x * POST_INSET * k, z: best.q.z + best.n.z * POST_INSET * k }
    if (inside(best.r.pts, p.x, p.z)) return p
  }
  return null
}
