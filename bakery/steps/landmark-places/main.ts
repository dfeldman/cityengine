/**
 * WHERE EVERY LANDMARK IS, for the Search screen (ui/search.ts).
 *
 * Most manifest entries name their building by OSM id alone (`"osm": ["way/262226218"]`) (nine in ten
 * of them) and the game only learns where such a building is when its tile streams in. That is why the old landmark
 * search "never worked": it could only find what had already been loaded round the rider, plus the 233 entries with
 * a lat/lon of their own. This reads the whole bake once, finds every building an entry names (its outline, its
 * parts, a patched or lidar building that replaced it), and writes the centre of each as a lat/lon:
 *
 *   public/landmarks/<region>.where.json   { "bake": "...", "at": { "way/262226218": [37.78, -122.43], ... } }
 *
 * Keyed by OSM ref, so it stays right while names and styling change; an entry added since simply has no position
 * until this is run again (the Search screen lists it anyway, marked as not placed).
 *
 * A step of the bake; copied from tools/landmark-where.ts of 29 December 2026. The tiles are read in the order of their names, not as the
 * disk lists them: the centres are sums, and the order of a sum can move their last digit.
 */
import { existsSync, readdirSync, readFileSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { Projection } from '../../lib/city-model/geo.ts'
import { readManifestFile } from '../../lib/city-model/places/manifest.ts'
import type { MapIndex, MapTile } from '../../lib/city-model/tiles/format.ts'

const job = JSON.parse(readFileSync(process.env.JOB!, 'utf8')) as { in: Record<string, string>; out: string }
const dir = job.in.map
const m = JSON.parse(readFileSync(resolve(dir, 'index.json'), 'utf8')) as MapIndex
const region = m.region ?? m.id

/** the packed id a ref names: way/N → N, relation/N → 2N+1 (render/landmarks.ts packedIds) */
const packed = (ref: string): number => { const [k, n] = ref.split('/'); return k === 'relation' ? Number(n) * 2 + 1 : Number(n) }

// every building in the bake, by packed id: the sum of its centres (a building cut by a tile edge is in both)
const sum = new Map<number, { x: number; z: number; n: number }>()
const add = (ref: string | undefined, x: number, z: number): void => {
  if (!ref || ref[0] !== 'b') return
  const id = Number(ref.slice(1))
  const s = sum.get(id) ?? { x: 0, z: 0, n: 0 }
  s.x += x; s.z += z; s.n++
  sum.set(id, s)
}
for (const f of readdirSync(dir).sort()) {
  if (!/^-?\d+_-?\d+\.json$/.test(f)) continue
  const t = JSON.parse(readFileSync(resolve(dir, f), 'utf8')) as MapTile
  const ox = t.tx * m.tile * 100
  const oy = t.ty * m.tile * 100
  for (const b of t.buildings ?? []) {
    const x = (b.cx + ox) / 100
    const z = (b.cy + oy) / 100
    add(b.ref, x, z)
    add(b.originalRef, x, z)
    for (const c of b.covers ?? []) add(c, x, z)
    for (const p of b.parts ?? []) {
      // a part has no centre of its own: the mean of its outline's nodes
      const nodes = t.ways[p.way].nodes
      let px = 0
      let pz = 0
      for (const i of nodes) { px += t.nodes[3 * i]; pz += t.nodes[3 * i + 1] }
      add(p.ref, (px / nodes.length + ox) / 100, (pz / nodes.length + oy) / 100)
    }
  }
}

const list = resolve(import.meta.dirname, '../../../public/landmarks', `${region}.json`)
if (!existsSync(list)) console.log(`nobody has listed landmarks of ${region} (public/landmarks/${region}.json): none`)
const entries = existsSync(list) ? await readManifestFile<{ osm?: string | string[]; name?: string; lat?: number; lon?: number }>(list) : []
const proj = new Projection(m.origin)
const at: Record<string, [number, number]> = {}
let missing = 0
let wanted = 0
const lost: string[] = []
for (const e of entries) {
  if (!e.osm || e.lat !== undefined) continue
  for (const ref of Array.isArray(e.osm) ? e.osm : [e.osm]) {
    if (ref in at) continue
    wanted++
    const s = sum.get(packed(ref))
    if (!s) { missing++; lost.push(`${ref} ${e.name ?? ''}`); continue }
    const ll = proj.toLatLon({ x: s.x / s.n, z: s.z / s.n })
    at[ref] = [Number(ll.lat.toFixed(6)), Number(ll.lon.toFixed(6))]
  }
}
const out = resolve(job.out, `${region}.where.json`)
writeFileSync(out, `${JSON.stringify({ bake: m.bake ?? m.baked, at }, null, 0).replace(/],"/g, '],\n"')}\n`)
for (const l of lost) console.log(`  not in the bake: ${l}`)
console.log(`${region}: ${wanted - missing} of ${wanted} OSM refs placed from the ${m.bake ?? m.baked} bake (${missing} not in it)`)
