/**
 * Adds the railings and walls along the parks, and all retaining walls.
 *
 * Takes: proj, areas, pkg.
 */
import { packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { fencesQuery } from '../../../../tools/overpass.ts'
import { overpassDetail } from '../osm-fetch.ts'
import { area } from '../rings.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  /*
   * THE RIVER CITY'S PARKS ARE RAILED (owner, 2026-10-30, the Luxembourg at the Porte Gay-Lussac: "parks are often surrounded by tall
   * fences or even walls … probably because they are palace grounds that close"). OSM has 13,700 fences and walls in the
   * box, nearly all private; those along a park's edge (within 12 m of its boundary, and a park of real size) are kept,
   * as bars — or stone where OSM says a wall — and drawn by the city (render/city.ts `railings`).
   */
  const fences = await overpassDetail(fencesQuery, spec).catch((e) => {
    less('osm', e); console.warn(`  fences: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
    return null
  })
  const CELL = 40
  const edges = new Map<string, number[][]>()
  for (const a of s.areas) {
    if (a.kind !== 'park') continue
    const r = unpackPoints(a.ring)
    if (area(r) < 3000) continue
    for (let i = 0; i < r.length; i++) {
      const q = r[i], n = r[(i + 1) % r.length]
      const steps = Math.max(1, Math.ceil(Math.hypot(n.x - q.x, n.z - q.z) / CELL))
      for (let s = 0; s <= steps; s++) {
        const k = `${Math.floor((q.x + (n.x - q.x) * s / steps) / CELL)},${Math.floor((q.z + (n.z - q.z) * s / steps) / CELL)}`
        const l = edges.get(k)
        if (l) l.push([q.x, q.z, n.x, n.z])
        else edges.set(k, [[q.x, q.z, n.x, n.z]])
      }
    }
  }
  const nearEdge = (x: number, z: number): boolean => {
    const gx = Math.floor(x / CELL), gz = Math.floor(z / CELL)
    for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) {
      for (const [ax, az, bx, bz] of edges.get(`${gx + dx},${gz + dz}`) ?? []) {
        const sx = bx - ax, sz = bz - az
        const t = Math.max(0, Math.min(1, ((x - ax) * sx + (z - az) * sz) / (sx * sx + sz * sz || 1)))
        if (Math.hypot(ax + sx * t - x, az + sz * t - z) < 12) return true
      }
    }
    return false
  }
  let kept = 0, retaining = 0
  for (const w of fences?.ways ?? []) {
    if (!w.geometry || w.geometry.length < 2) continue
    const pts = w.geometry.map((g) => s.proj.toLocal(g))
    // RETAINING WALLS, every one (owner, 2026-12-07, Montmartre: the 6 m walls under Sacré-Cœur's terrace were not drawn at all,
    //  and the hill's streets blend into walls and stairs): a stone face from the low ground to the high, render/city.ts
    if (w.tags?.barrier === 'retaining_wall') {
      const h = parseFloat(w.tags.height ?? '')
      s.pkg.walls!.push({ id: w.id, points: packPoints(pts), railing: 'retaining', ...(h > 0 && h < 40 ? { height: h } : {}) })
      retaining++
      continue
    }
    // (most of it along the edge, not a garden fence that merely starts there)
    const along = pts.filter((q) => nearEdge(q.x, q.z)).length
    if (along < Math.max(2, pts.length * 0.6)) continue
    s.pkg.walls!.push({ id: w.id, points: packPoints(pts), railing: w.tags?.barrier === 'wall' ? 'wall' : 'bars' })
    kept++
  }
  console.log(`  ${kept} park railings and walls, ${retaining} retaining walls (of ${fences?.ways.length ?? 0} fences and walls)`)
}
