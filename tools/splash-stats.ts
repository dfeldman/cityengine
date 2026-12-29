/**
 * The numbers on the splash page (index.html): for each city in src/cities.json, the length of its roads and
 * paths and how many buildings it has, read from the baked tiles in public/cities/<id>/v3. Writes
 * src/splash-stats.json, which src/splash.ts bundles.
 *
 *   npx tsx tools/splash-stats.ts
 *
 * A way is stored whole in every tile it touches, so ways and buildings are counted once each, by id / ref.
 */
import { readdirSync, readFileSync, writeFileSync, existsSync } from 'node:fs'
import { resolve } from 'node:path'

const ROOT = resolve(import.meta.dirname, '..')
/** kinds that count as rideable roads; the rest of `street` ways (footways, paths, steps…) count as paths */
const ROADS = new Set(['residential', 'secondary', 'tertiary', 'primary', 'service', 'tertiary_link', 'secondary_link',
  'trunk', 'busway', 'unclassified', 'primary_link', 'living_street', 'motorway', 'motorway_link', 'trunk_link'])
const NOT_STREETS = new Set(['rail', 'tram', 'subway'])

const cities = JSON.parse(readFileSync(resolve(ROOT, 'src/cities.json'), 'utf8')) as { id: string; name: string }[]
/** landmarks: distinct hand-written builders (`procedural`) in public/landmarks/<file>.json and <file>/*.json */
const LANDMARK_FILE: Record<string, string> = { 'paris-centre': 'paris', 'san-francisco': 'san-francisco' }
function landmarks(id: string): number {
  const file = LANDMARK_FILE[id]
  if (!file) return 0
  const lists: string[] = [resolve(ROOT, 'public/landmarks', `${file}.json`)]
  const dir = resolve(ROOT, 'public/landmarks', file)
  if (existsSync(dir)) for (const f of readdirSync(dir).filter((f) => f.endsWith('.json'))) lists.push(resolve(dir, f))
  const builders = new Set<string>()
  for (const f of lists) {
    const j = JSON.parse(readFileSync(f, 'utf8'))
    for (const e of (Array.isArray(j) ? j : Object.values(j)) as { procedural?: string }[]) if (e?.procedural) builders.add(e.procedural)
  }
  return builders.size
}
const out: Record<string, { name: string; roadKm: number; pathKm: number; buildings: number; landmarks: number; baked: string }> = {}
for (const c of cities) {
  const dir = resolve(ROOT, 'public/cities', c.id, 'v3')
  if (!existsSync(dir)) { console.warn(`${c.id}: no bake`); continue }
  const index = JSON.parse(readFileSync(resolve(dir, 'index.json'), 'utf8'))
  const kinds: string[] = index.dict.kinds
  const seenWays = new Set<number>(), seenBuildings = new Set<string>()
  let road = 0, path = 0
  for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) {
    const t = JSON.parse(readFileSync(resolve(dir, f), 'utf8'))
    for (const b of t.buildings ?? []) seenBuildings.add(b.ref)
    for (const w of t.ways ?? []) {
      if (w.role !== 'street' || seenWays.has(w.id)) continue
      seenWays.add(w.id)
      const kind = kinds[w.kind]
      if (NOT_STREETS.has(kind)) continue
      let len = 0
      for (let i = 1; i < w.nodes.length; i++) {
        const a = w.nodes[i - 1] * 3, b = w.nodes[i] * 3
        len += Math.hypot(t.nodes[b] - t.nodes[a], t.nodes[b + 1] - t.nodes[a + 1])
      }
      if (ROADS.has(kind)) road += len; else path += len
    }
  }
  out[c.id] = { name: c.name, roadKm: Math.round(road / 1e5), pathKm: Math.round(path / 1e5), buildings: seenBuildings.size, landmarks: landmarks(c.id), baked: index.baked }
  console.log(c.id, out[c.id])
}
writeFileSync(resolve(ROOT, 'src/splash-stats.json'), JSON.stringify(out, null, 2) + '\n')
