/**
 * STREET MOSAICS data (owner, 2026-12-04: "more french flag mosaics would be good ... we want to make it feel like Paris!").
 *
 * OSM's tourism=artwork + artwork_type=mosaic points, plus one ground inlay at each Paris town hall (amenity=townhall, "Mairie"),
 * become public/landmarks/paris-mosaics.json: [lat, lon, design, size, kind, osmId] rows. Only WHERE comes from OSM; every design
 * is our own (render/street-mosaics.ts draws them), none is a real artist's piece, so the artist tags are dropped.
 *
 *   osmium tags-filter tools/cache/osm/ile-de-france-latest.osm.pbf nwr/artwork_type=mosaic -o $T/m.pbf
 *   osmium tags-filter ...pbf nwr/amenity=townhall -o $T/t.pbf ; osmium export -f geojsonseq (each) ; then (--walls adds the wall rows; off)
 *   node --experimental-strip-types tools/street-mosaics.ts $T/m.geojsonseq $T/t.geojsonseq
 */
import { readFileSync, writeFileSync } from 'node:fs'
import { MOSAIC_DESIGNS, designFor } from '../src/render/street-mosaics-designs.ts'

/** wall pieces are OFF (owner, 2026-12-04: the OSM point and the rendered facade do not line up, so they floated); true puts them back in the data */
const WALLS = process.argv.includes('--walls')
const [mFile, tFile] = process.argv.slice(2).filter((a) => !a.startsWith('--'))
const BOX = { lat0: 48.80, lat1: 48.92, lon0: 2.20, lon1: 2.47 }
const read = (f: string): any[] => readFileSync(f, 'utf8').split('\n').filter(Boolean).map((l) => JSON.parse(l.replace(/^\x1e/, '')))
const centre = (g: any): [number, number] | null => {
  if (g.type === 'Point') return [g.coordinates[0], g.coordinates[1]]
  const pts: number[][] = []
  const walk = (c: any): void => { if (typeof c[0] === 'number') pts.push(c); else for (const k of c) walk(k) }
  walk(g.coordinates)
  if (!pts.length) return null
  return [pts.reduce((s, p) => s + p[0], 0) / pts.length, pts.reduce((s, p) => s + p[1], 0) / pts.length]
}
const inBox = (lon: number, lat: number): boolean => lat > BOX.lat0 && lat < BOX.lat1 && lon > BOX.lon0 && lon < BOX.lon1
const hash = (n: number, s: number): number => { let h = Math.imul(n ^ Math.imul(s, 0x27d4eb2d), 0x9e3779b1); h ^= h >>> 15; h = Math.imul(h, 0x85ebca6b); return ((h ^ (h >>> 13)) >>> 0) / 4294967296 }
const FLAG = /drapeau|tricolore|french flag|bleu.?blanc.?rouge/i
const GROUND = /\bsol\b|au sol|trottoir|pavement|ground|floor|pav[ée]/i
const idOf = (f: any): number => Number(String(f.id ?? f.properties?.['@id'] ?? 0).replace(/\D/g, '')) || 0

const rows: [number, number, string, number, 'wall' | 'ground', number, number?][] = []
for (const f of read(mFile)) {
  const c = centre(f.geometry); if (!c || !inBox(c[0], c[1])) continue
  const p = f.properties ?? {}, text = `${p.description ?? ''} ${p.name ?? ''} ${p.inscription ?? ''}`
  const id = idOf(f)
  const ground = GROUND.test(text)
  if (!ground && !WALLS) continue
  const flag = FLAG.test(text)
  const d = designFor(id, { flag, ground })
  rows.push([+c[1].toFixed(6), +c[0].toFixed(6), d, ground ? +(1 + hash(id, 3)).toFixed(2) : +(0.3 + 0.3 * hash(id, 3)).toFixed(2), ground ? 'ground' : 'wall', id])
}
// the town halls: a tricolore or cocarde inlay in the pavement before each (the runtime sets it out from the nearest wall)
const seen: [number, number][] = []
for (const f of read(tFile)) {
  const p = f.properties ?? {}
  if (!/mairie/i.test(p.name ?? '')) continue
  const c = centre(f.geometry); if (!c || !inBox(c[0], c[1])) continue
  if (seen.some((s) => Math.hypot((s[0] - c[0]) * 73000, (s[1] - c[1]) * 111000) < 40)) continue
  seen.push(c)
  const id = idOf(f)
  rows.push([+c[1].toFixed(6), +c[0].toFixed(6), hash(id, 9) < 0.5 ? 'cocarde' : 'flag32', +(1.4 + 0.6 * hash(id, 5)).toFixed(2), 'ground', id || 1, 1])
}
const names = Object.keys(MOSAIC_DESIGNS)
const out = { designs: names, rows: rows.map((r) => [r[0], r[1], names.indexOf(r[2]), r[3], r[4] === 'ground' ? 1 : 0, r[5], r[6] ?? 0]) }
writeFileSync(new URL('../public/landmarks/paris-mosaics.json', import.meta.url), JSON.stringify(out))
const flagN = rows.filter((r) => MOSAIC_DESIGNS[r[2]].flag).length
console.log(`${rows.length} mosaics: ${rows.filter((r) => r[4] === 'wall').length} wall, ${rows.filter((r) => r[4] === 'ground').length} ground (${seen.length} town halls), ${flagN} flag-themed`)
