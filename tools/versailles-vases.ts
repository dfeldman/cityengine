/**
 * VERSAILLES VASES: the park's `artwork_type=ornamental_vase` nodes as public/landmarks/versailles-vases.json, drawn at runtime
 * by src/render/vases.ts (no bake reads them: parisStreetKind has no vase kind).
 *
 *   osmium extract -b 2.075,48.79,2.1474,48.8287 tools/cache/osm/ile-de-france-latest.osm.pbf -o box.pbf
 *   osmium tags-filter box.pbf n/artwork_type=ornamental_vase -o vases.osm.pbf
 *   osmium export vases.osm.pbf -f geojsonseq --add-unique-id=type_id -o vases.geojsonl
 *   node --experimental-strip-types tools/versailles-vases.ts vases.geojsonl
 *
 * Left out: a vase with a pool model (paris-statues*.json) within SAME_AS m, and the vases a procedural landmark already draws
 * (EXCLUDE: Neptune's 22 lead vases on its balustrade).
 */
import { readFileSync, writeFileSync } from 'node:fs'

/** a pool model this close is the same work, m */
const SAME_AS = 3
/** landmarks that draw their own vases: centre and radius, m */
const EXCLUDE: { name: string; lat: number; lon: number; r: number }[] = [
  { name: 'Bassin de Neptune (versailles/neptune.ts)', lat: 48.80855, lon: 2.12225, r: 95 },
]

const metres = (a: { lat: number; lon: number }, b: { lat: number; lon: number }): number =>
  Math.hypot((a.lon - b.lon) * 111320 * Math.cos((a.lat * Math.PI) / 180), (a.lat - b.lat) * 110574)

const pool: { lat: number; lon: number; id: string }[] = []
for (const f of ['public/landmarks/paris-statues.json', 'public/landmarks/paris-statues-img2glb.json']) {
  for (const e of JSON.parse(readFileSync(f, 'utf8')) as { id: string; lat?: number; lon?: number }[]) if (e.lat !== undefined && e.lon !== undefined) pool.push({ lat: e.lat, lon: e.lon, id: e.id })
}

const lines = readFileSync(process.argv[2], 'utf8').split('\n').filter((l) => l.trim())
const out: Record<string, unknown>[] = []
const dropped: Record<string, number> = {}
for (const l of lines) {
  const f = JSON.parse(l.replace(/^\x1e/, '')) as { id: string; geometry: { coordinates: [number, number] }; properties: Record<string, string> }
  const p = f.properties
  const at = { lon: +f.geometry.coordinates[0].toFixed(7), lat: +f.geometry.coordinates[1].toFixed(7) }
  const ex = EXCLUDE.find((x) => metres(at, x) < x.r)
  if (ex) { dropped[ex.name] = (dropped[ex.name] ?? 0) + 1; continue }
  const twin = pool.find((q) => metres(at, q) < SAME_AS)
  if (twin) { dropped[`pool ${twin.id}`] = (dropped[`pool ${twin.id}`] ?? 0) + 1; continue }
  const m = `${p.material ?? ''};${p.metal ?? ''};${p.stone ?? ''}`
  const material = /bronze|metal/.test(m) ? 'bronze' : /granite/.test(m) ? 'granite' : 'marble'
  const h = p.height ? parseFloat(p.height) : undefined
  out.push({
    id: f.id, lat: at.lat, lon: at.lon, ...(p.name ? { name: p.name } : {}), material,
    ...(h && h > 0 ? { height: h } : {}), ...(p.support ? { support: p.support } : {}),
  })
}
writeFileSync('public/landmarks/versailles-vases.json', '[\n' + out.map((o) => ' ' + JSON.stringify(o)).join(',\n') + '\n]\n')
console.log(`${lines.length} vases, ${out.length} written; dropped:`, dropped)
