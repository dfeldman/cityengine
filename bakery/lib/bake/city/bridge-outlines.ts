/**
 * Adds the outlines of bridges and lids to the package, takes away the buildings that stand on a bridge, and levels footways on rail
 * bridges.
 *
 * Takes: proj, groundFine, lidSlabsOut, pkg.
 */
import { type CityPackage, packPoints, unpackPoints } from '../../../../src/city/package.ts'
import { RAIL_DECKS } from '../../../../src/city/paris/rail-decks.ts'
import { levelFootOnDecks } from '../../../../src/render/rail-overbridge.ts'
import { bridgesQuery, outerRings } from '../../../../tools/overpass.ts'
import type { LidSlab } from '../../../../tools/tunnels.ts'
import { overpassBox } from '../osm-fetch.ts'
import { area, pointInRing } from '../rings.ts'
import type { Given, State } from './state.ts'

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
    // the lids' slabs (tools/tunnels.ts `lidSlabs`), ids clear of OSM's
    // (at the streets' level as shipped: the slab's level was taken before the Seine band's multi-level pass moved the streets on it, and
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
    /*
     * What stands ON a Seine bridge is part of it (the Seine audit, 2026-10-30). OSM maps the Pont Alexandre III's four pylons as `building=yes` with a height of
     * 17 m, and they came out as four little Haussmann blocks with windows, each beside the pylon the structure draws (render/bridge-structures.ts). A small building
     * whose middle is inside a river bridge's own outline goes. Paris only; and not a boat or a houseboat, which an outline has never taken in.
     */
    if (spec.region === 'paris') {
      const rings = out.filter((b) => /^(Pont|Passerelle)\b/.test(b.name ?? '')).map((b) => unpackPoints(b.ring))
      const pylons = out.filter((b) => b.name === 'Pont Alexandre III').map((b) => unpackPoints(b.ring))
      const before = s.pkg.buildings.length
      s.pkg.buildings = s.pkg.buildings.filter((q) => {
        const r = unpackPoints(q.ring)
        if (r.length < 3 || Math.abs(area(r)) > 250) return true
        const cx = r.reduce((v, u) => v + u.x, 0) / r.length, cz = r.reduce((v, u) => v + u.z, 0) / r.length
        if (rings.some((g) => pointInRing(g, cx, cz))) return false
        // (the Alexandre III's four stand just off the ends of its outline, on their own plinths at the bank)
        return !pylons.some((g) => g.some((u, i) => {
          const v = g[(i + 1) % g.length], dx = v.x - u.x, dz = v.z - u.z
          const t = Math.max(0, Math.min(1, ((cx - u.x) * dx + (cz - u.z) * dz) / (dx * dx + dz * dz || 1)))
          return Math.hypot(u.x + dx * t - cx, u.z + dz * t - cz) < 16
        }))
      })
      if (s.pkg.buildings.length < before) console.log(`  ${before - s.pkg.buildings.length} buildings on the bridges' outlines gone (the Alexandre III's pylons)`)
      // the pavements on a street's bridge over tracks, at its level (render/rail-overbridge.ts)
      const onDecks = levelFootOnDecks([...out, ...RAIL_DECKS], s.pkg.edges, s.pkg.rails ?? [], s.groundFine)
      if (onDecks) console.log(`  ${onDecks} foot ways on streets' bridges over tracks taken to the deck's level`)
    }
  }
}
