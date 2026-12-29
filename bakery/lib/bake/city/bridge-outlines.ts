/**
 * Adds the outlines of bridges and lids to the package, takes away the buildings that stand on a bridge, and levels footways on
 * rail bridges.
 *
 * Takes: proj, lidSlabsOut, pkg.
 */
import { type CityPackage, packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { overpassBox } from '../osm-fetch.ts'
import type { Given, State } from './state.ts'
import { outerRings } from '../osm-answers.ts'
import { bridgesQuery } from '../osm-queries.ts'
import type { LidSlab } from '../underpass-lids.ts'

const LID_SLAB_ID0 = 9e14

/** a lid slab's level: this quantile of the street heights on it (low, so it lies under them) */
const LID_LEVEL_Q = 0.1

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  // the bridges' outlines, what each bridge's structure is built from (render/bridges.ts)
  {
    const got = await overpassBox(bridgesQuery, spec).catch((e) => {
      less('osm', e); console.warn(`  bridges: not fetched (${(e as Error).message.split('\n')[0].slice(0, 120)})`)
      return null
    })
    const out: NonNullable<CityPackage['bridges']> = []
    const ring = (g: { lat: number; lon: number }[], id: number, name?: string): void => {
      const pts = g.map((q) => s.proj.toLocal(q))
      if (pts.length > 2 && Math.hypot(pts[0].x - pts[pts.length - 1].x, pts[0].z - pts[pts.length - 1].z) < 0.5) pts.pop()
      if (pts.length < 3) return
      out.push({ id, ring: packPoints(pts), ...(name ? { name } : {}) })
    }
    for (const w of got?.ways ?? []) if (w.geometry && w.geometry.length >= 4) ring(w.geometry, w.id, w.tags?.name)
    for (const r of got?.relations ?? []) for (const g of outerRings(r)) ring(g, r.id, r.tags?.name)
    // the lids' slabs (lib/bake/tunnels.ts `lidSlabs`), ids clear of OSM's
    // (at the streets' level as shipped: the slab's level was taken before the river's band's multi-level pass moved the streets on it, and
    //  the Place de Varsovie's lid stood 0.6 m over its roads — the cars sank into it. From the ways on it, not in its trench)
    const lidY = (l: LidSlab): number => {
      const inside = (x: number, z: number): boolean => { let o = false; const r = l.ring; for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o; return o }
      const hs: number[] = []
      for (const e of s.pkg.edges) {
        if (!e.heights || e.tunnel || e.cut || e.trench || e.foot) continue
        const p = unpackPoints(e.points)
        p.forEach((q, i) => { if (inside(q.x, q.z)) hs.push(e.heights![i]) })
      }
      if (hs.length < 3) return l.y
      // (under the LOW streets on it, not their median: a flat slab over a plaza whose streets vary by a metre covered every street under
      //  its level — the Place de Varsovie's at the median hid the roads below 4.06 m and the vans sank into it)
      hs.sort((a, b) => a - b)
      return Math.round(hs[Math.floor(hs.length * LID_LEVEL_Q)] * 100) / 100
    }
    s.lidSlabsOut.forEach((l, i) => out.push({ id: LID_SLAB_ID0 + i, ring: packPoints(l.ring), lid: { dx: Math.round(l.dir.x * 1000) / 1000, dz: Math.round(l.dir.z * 1000) / 1000, y: lidY(l) } }))
    s.pkg.bridges = out
    console.log(`  ${out.length} bridge outlines (${out.filter((b) => b.name).length} named)`)
  }
}
