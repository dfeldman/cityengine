/**
 * Which OSM statues, busts and sculptures in the paris-centre bake are still drawn procedurally (owner, 2026-12-04:
 * "statues in Paris that are NOT included as GLBs and are instead procedurally rendered … also La Défense and Versailles").
 *
 * Re-runs the bake's own filter (tools/bake.ts parisStreetKind: tourism=artwork / historic=memorial, artwork_type or memorial
 * statue|bust|sculpture, not indoor, no level, not on a wall) over the local pbf, keeps what falls in the detail box or a
 * detail region, then sorts each one by what the game draws there:
 *   glb        a statue model (paris-statues.json / paris-statues-img2glb.json) within GLB_M, or the same name nearby
 *   landmark   a landmark entry's point (within its half-size + 2 m) or a claimed way's ring — the builder owns it
 *   roundabout on a roundabout island: render/paris/roundabout-monuments.ts draws a generic monument instead
 *   river      out on the Seine: dropped (bridge-structures.ts has them)
 *   inside     inside a building outline (likely indoor, e.g. the Château de Versailles) — drawn, but hidden
 *   generic    the generic procedural figure (render/paris/street.ts)
 * Writes docs/landmarks/PROCEDURAL-STATUES.md.
 *   node --experimental-strip-types tools/procedural-statues.ts [--json=rows.json]   (rows.json feeds tools/known-missing-statues.py)
 */
import { execFileSync } from 'node:child_process'
import { closeSync, existsSync, mkdtempSync, openSync, readdirSync, readFileSync, readSync, rmSync, writeFileSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { resolve } from 'node:path'
import { VERSAILLES_REGIONS } from './regions/versailles.ts'
import { PARIS_EXTRA_REGIONS } from './regions/paris-extra.ts'
import type { DetailRegion } from './cities.ts'

const ROOT = resolve(import.meta.dirname, '..')
/** a model this close is the work */
const GLB_M = 6
/** a model this close but beyond GLB_M is probably the same work, drawn twice (figure and model) */
const NEAR_M = 15
/** a model with the same name this close is the work (OSM point off by a plinth's width or a garden) */
const GLB_NAME_M = 120
/** the paris-centre frame (tools/cities.ts: centre lon 2.332, lat 48.8605) */
const LON0 = 2.332, LAT0 = 48.8605
const X = (lon: number): number => (lon - LON0) * 111320 * Math.cos(LAT0 * Math.PI / 180)
const Z = (lat: number): number => (lat - LAT0) * 111320
const DETAIL = { west: 8355, east: 5715, north: 4175, south: 4510 }
const BBOX = '2.06,48.78,2.47,48.92'

type Tags = Record<string, string>
const kindOf = (t: Tags): string | null => {
  if (t.indoor === 'yes') return null
  if (t.tourism !== 'artwork' && t.historic !== 'memorial') return null
  if (t.level !== undefined || /wall|building|facade/.test(`${t.support ?? ''} ${t.location ?? ''}`)) return null
  const what = t.artwork_type ?? t.memorial ?? ''
  return /^(bust|statue|sculpture)$/.test(what) ? what : null
}

const pip = (ring: { x: number; z: number }[], x: number, z: number): boolean => {
  let inside = false
  for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
    const a = ring[i], b = ring[j]
    if ((a.z > z) !== (b.z > z) && x < (b.x - a.x) * (z - a.z) / (b.z - a.z) + a.x) inside = !inside
  }
  return inside
}
const segDist = (px: number, pz: number, a: { x: number; z: number }, b: { x: number; z: number }): number => {
  const dx = b.x - a.x, dz = b.z - a.z, L = dx * dx + dz * dz
  const t = L ? Math.max(0, Math.min(1, ((px - a.x) * dx + (pz - a.z) * dz) / L)) : 0
  return Math.hypot(px - a.x - t * dx, pz - a.z - t * dz)
}
const P = ([la, lo]: [number, number]): { x: number; z: number } => ({ x: X(lo), z: Z(la) })
function regionOf(x: number, z: number, regs: DetailRegion[]): string | null {
  for (const r of regs) {
    for (const ring of r.rings ?? []) {
      const pr = ring.map(P)
      if (pip(pr, x, z)) return r.name
      for (let i = 0; i < pr.length; i++) if (segDist(x, z, pr[i], pr[(i + 1) % pr.length]) <= r.margin) return r.name
    }
    if (r.line) { const pl = r.line.map(P); for (let i = 0; i + 1 < pl.length; i++) if (segDist(x, z, pl[i], pl[i + 1]) <= r.margin) return r.name }
  }
  return null
}

// ---- OSM
const KEEP = process.env.PSTAT_DIR
const dir = KEEP ?? mkdtempSync(resolve(tmpdir(), 'pstat-'))
const pbf = resolve(ROOT, 'tools', 'cache', 'osm', 'ile-de-france-latest.osm.pbf')
const box = resolve(dir, 'box.pbf'), art = resolve(dir, 'art.pbf'), bld = resolve(dir, 'bld.pbf')
const bldj = resolve(dir, 'bld.geojsonseq')
if (!KEEP || !existsSync(bldj)) {
  execFileSync('osmium', ['extract', '-b', BBOX, '--overwrite', '-o', box, pbf], { stdio: 'ignore' })
  execFileSync('osmium', ['tags-filter', box, 'nwr/tourism=artwork', 'nwr/historic=memorial', '--overwrite', '-o', art], { stdio: 'ignore' })
  execFileSync('osmium', ['tags-filter', box, 'w/building', 'r/building', '--overwrite', '-o', bld], { stdio: 'ignore' })
  execFileSync('osmium', ['export', bld, '-f', 'geojsonseq', '--add-unique-id=type_id', '--overwrite', '-o', bldj], { stdio: 'ignore' })
}
interface F { type: string; id: string; properties: Tags; geometry: { type: string; coordinates: unknown } }
const read = (f: string): F[] => execFileSync('osmium', ['export', f, '-f', 'geojsonseq', '--add-unique-id=type_id'], { maxBuffer: 1 << 30 }).toString()
  .split('\n').map((l) => l.replace(/^\x1e/, '').trim()).filter(Boolean).map((l) => JSON.parse(l) as F)
const arts = read(art)
/** osmium's ids: n/w/r, and a<N> for an area (a closed way 2N, a multipolygon relation 2N+1) */
const realId = (id: string): string => {
  const n = Number(id.slice(1))
  return id[0] === 'n' ? `node/${n}` : id[0] === 'w' ? `way/${n}` : id[0] === 'r' ? `relation/${n}` : n % 2 === 0 ? `way/${n / 2}` : `relation/${(n - 1) / 2}`
}
const outer = (g: F['geometry']): number[][][] => g.type === 'Polygon' ? [(g.coordinates as number[][][])[0]] : (g.coordinates as number[][][][]).map((p) => p[0])
const centroid = (g: F['geometry']): [number, number] => {
  let c = g.coordinates as unknown[]
  while (Array.isArray(c[0])) c = (c as unknown[][]).flat()
  const f = c as number[]; let lo = 0, la = 0
  for (let i = 0; i < f.length; i += 2) { lo += f[i]; la += f[i + 1] }
  return [lo / (f.length / 2), la / (f.length / 2)]
}
// (only buildings that hold some figure point, or a claimed one: the whole box's buildings don't fit in a string)
const pts = arts.filter((f) => kindOf(f.properties)).map((f) => centroid(f.geometry))
const buildings: F[] = []
{
  const fd = openSync(bldj, 'r'), buf = Buffer.alloc(1 << 24); let rest = '', n: number
  const take = (l: string): void => {
    const s = l.replace(/^\x1e/, '').trim(); if (!s) return
    const f = JSON.parse(s) as F
    if (f.geometry.type !== 'Polygon' && f.geometry.type !== 'MultiPolygon') return
    let lo0 = 1e9, lo1 = -1e9, la0 = 1e9, la1 = -1e9
    for (const r of outer(f.geometry)) for (const [lo, la] of r) { lo0 = Math.min(lo0, lo); lo1 = Math.max(lo1, lo); la0 = Math.min(la0, la); la1 = Math.max(la1, la) }
    if (pts.some(([lo, la]) => lo >= lo0 && lo <= lo1 && la >= la0 && la <= la1)) buildings.push(f)
  }
  while ((n = readSync(fd, buf, 0, buf.length, null)) > 0) {
    const parts = (rest + buf.toString('utf8', 0, n)).split('\n'); rest = parts.pop()!
    for (const l of parts) take(l)
  }
  take(rest); closeSync(fd)
}
if (!KEEP) rmSync(dir, { recursive: true, force: true })
// building grid for the inside test
const CELL = 100
const bgrid = new Map<string, { ring: { x: number; z: number }[]; holes: { x: number; z: number }[][]; id: string; name: string }[]>()
const polys = (g: F['geometry']): number[][][][] => g.type === 'Polygon' ? [g.coordinates as number[][][]] : g.coordinates as number[][][][]
for (const b of buildings) for (const poly of polys(b.geometry)) {
  const r = poly[0]
  const ring = r.map(([lo, la]) => ({ x: X(lo), z: Z(la) }))
  const holes = poly.slice(1).map((h) => h.map(([lo, la]) => ({ x: X(lo), z: Z(la) })))
  const xs = ring.map((p) => p.x), zs = ring.map((p) => p.z)
  for (let cx = Math.floor(Math.min(...xs) / CELL); cx <= Math.floor(Math.max(...xs) / CELL); cx++)
    for (let cz = Math.floor(Math.min(...zs) / CELL); cz <= Math.floor(Math.max(...zs) / CELL); cz++) {
      const k = `${cx},${cz}`; if (!bgrid.has(k)) bgrid.set(k, []); bgrid.get(k)!.push({ ring, holes, id: realId(b.id), name: b.properties.name ?? b.properties.building })
    }
}
const insideBuilding = (x: number, z: number, self: string): string | null => {
  for (const b of bgrid.get(`${Math.floor(x / CELL)},${Math.floor(z / CELL)}`) ?? []) if (b.id !== self && pip(b.ring, x, z) && !b.holes.some((h) => pip(h, x, z))) return b.name
  return null
}

// ---- what the game has
const lm = resolve(ROOT, 'public', 'landmarks')
interface Statue { id: string; name: string; lat?: number; lon?: number; attach?: { to: string }; replaces?: string; clear?: [number, number][] }
const models: Statue[] = [...JSON.parse(readFileSync(resolve(lm, 'paris-statues.json'), 'utf8')), ...JSON.parse(readFileSync(resolve(lm, 'paris-statues-img2glb.json'), 'utf8'))]
interface Entry { name: string; lat?: number; lon?: number; size?: number[]; osm?: string | string[]; procedural?: string; model?: string }
const entries: Entry[] = []
for (const f of [resolve(lm, 'paris.json'), ...readdirSync(resolve(lm, 'paris')).filter((f) => f.endsWith('.json')).map((f) => resolve(lm, 'paris', f))]) {
  if (!existsSync(f)) continue
  const d = JSON.parse(readFileSync(f, 'utf8')) as Entry[] | { landmarks?: Entry[] }
  entries.push(...(Array.isArray(d) ? d : d.landmarks ?? []))
}
const claimed = new Map<string, Entry>()
for (const e of entries) for (const ref of e.osm ? (Array.isArray(e.osm) ? e.osm : [e.osm]) : []) claimed.set(ref, e)
const claimedRings: { ring: { x: number; z: number }[]; e: Entry }[] = []
// (claimed ways' rings: the buildings export has the building ones; good enough — non-building claims are rare for statues)
for (const b of buildings) { const e = claimed.get(realId(b.id)); if (e) for (const r of outer(b.geometry)) claimedRings.push({ ring: r.map(([lo, la]) => ({ x: X(lo), z: Z(la) })), e }) }
const index = JSON.parse(readFileSync(resolve(ROOT, 'public', 'cities', 'paris-centre', 'v3', 'index.json'), 'utf8')) as { legacy?: { roundabouts?: { lat?: number; lon?: number; r?: number }[] }; roundabouts?: { lat?: number; lon?: number; r?: number }[] }
const isles = (index.legacy?.roundabouts ?? index.roundabouts ?? []).filter((r) => r.lat !== undefined)
const normal = (s: string): string => s.toLowerCase().normalize('NFD').replace(/[̀-ͯ]/g, '').replace(/[^a-z0-9 ]/g, ' ').replace(/\s+/g, ' ').trim()
const SEINE = (() => { // the Seine's water within the box, from the bake's river file when there is one
  const f = resolve(ROOT, 'public', 'cities', 'paris-centre', 'v3', 'river.json')
  return existsSync(f) ? f : null
})()

interface Row { name: string; kind: string; lat: number; lon: number; osm: string; area: string; cls: string; why: string; vase: boolean; artist: string; wikidata: string }
const rows: Row[] = []
const seen = new Set<string>()
const matched = new Set<string>()
for (const f of arts) {
  const t = f.properties
  const kind = kindOf(t)
  if (!kind) continue
  const [lon, lat] = centroid(f.geometry)
  const x = X(lon), z = Z(lat)
  const inDetail = x >= -DETAIL.west && x <= DETAIL.east && z >= -DETAIL.south && z <= DETAIL.north
  const reg = inDetail ? null : regionOf(x, z, [...VERSAILLES_REGIONS, ...PARIS_EXTRA_REGIONS])
  if (!inDetail && !reg) continue
  const osm = realId(f.id)
  const key = t.name ? `${t.name}|${Math.round(lat * 5000)}|${Math.round(lon * 5000)}` : osm
  if (seen.has(key)) continue
  seen.add(key)
  const area = reg ?? (lon < 2.255 && lat > 48.884 ? 'La Défense' : 'Paris')
  const name = t.name ?? t['subject:name'] ?? t.inscription?.slice(0, 50) ?? ''
  let cls = 'generic', why = ''
  const near = models.find((m) => (m.lat !== undefined && Math.hypot(X(m.lon!) - x, Z(m.lat) - z) < GLB_M)
    || (m.clear ?? []).some(([la, lo]) => Math.hypot(X(lo) - x, Z(la) - z) < GLB_M))
  const nearish = models.find((m) => m.lat !== undefined && Math.hypot(X(m.lon!) - x, Z(m.lat) - z) < NEAR_M)
  const named = name ? models.find((m) => { const a = normal(m.name), b = normal(name); return (a === b || (a.length > 4 && b.length > 4 && (a.includes(b) || b.includes(a)))) && (m.lat !== undefined && Math.hypot(X(m.lon!) - x, Z(m.lat) - z) < GLB_NAME_M) }) : undefined
  // (the entry that claims this very way, else one whose name shares a word with the work's, else the nearest centre)
  const spots = entries.filter((e) => e.lat !== undefined && e.lon !== undefined && Math.hypot(X(e.lon) - x, Z(e.lat) - z) < Math.max(6, ...(e.size ?? [12, 12])) / 2 + 2)
  const words = normal(name).split(' ').filter((w) => w.length > 3)
  const spot = claimed.get(osm)
    ?? spots.find((e) => words.some((w) => normal(e.name).includes(w)))
    ?? spots.sort((a, b) => Math.hypot(X(a.lon!) - x, Z(a.lat!) - z) - Math.hypot(X(b.lon!) - x, Z(b.lat!) - z))[0]
  const ringE = claimedRings.find((r) => pip(r.ring, x, z))?.e
  const isle = isles.find((r) => Math.hypot(X(r.lon!) - x, Z(r.lat!) - z) < (r.r ?? 0))
  const inB = insideBuilding(x, z, osm)
  if (near) { cls = 'glb'; why = near.id; matched.add(near.id) }
  // (a vase OSM tags as a sculpture — the Tuileries' flank each statue — is its own thing, drawn as an abstract sculpture)
  else if ((named || nearish) && !/\bvase\b/i.test(`${t.note ?? ''} ${t.description ?? ''}`)) { const m = (named ?? nearish)!; cls = 'doubled'; why = `${m.id}, ${Math.hypot(X(m.lon!) - x, Z(m.lat!) - z).toFixed(0)} m off`; matched.add(m.id) }
  else if (inB) { cls = 'inside'; why = inB }
  else if (spot || ringE) {
    const e = (spot ?? ringE)!
    const att = models.filter((m) => m.attach?.to === e.name || m.replaces === e.name)
    cls = att.length || e.model ? 'landmark-glb' : 'landmark'; why = `${e.name}${e.procedural ? ` (${e.procedural})` : e.model ? ' (GLB landmark)' : ''}${att.length ? `; GLBs on it: ${att.map((m) => m.id).join(', ')}` : ''}`
  }
  else if (isle) cls = 'roundabout'
  rows.push({ name, kind, lat, lon, osm, area, cls, why, vase: /\bvase\b/i.test(`${t.note ?? ''} ${t.description ?? ''}`), artist: t.artist_name ?? t.artist ?? '', wikidata: t.wikidata ?? t['subject:wikidata'] ?? '' })
}
void SEINE

// ---- hand-built statue builders (tools/nonbuildings.ts EXPLICIT kind 'statue', or a figure's name), whatever OSM tags them
const nb = readFileSync(resolve(ROOT, 'tools', 'nonbuildings.ts'), 'utf8')
const statueBuilders = new Set([...nb.matchAll(/(\w+): 'statue'/g)].map((m) => m[1]))
const FIGURE_NAME = /\bstatue|\bbuste?\b|équestre|equestrian|\bmonument (à|au|aux|du|de)\b/i
const builders = entries.filter((e) => e.procedural && (statueBuilders.has(e.procedural) || FIGURE_NAME.test(e.name)))
  .map((e) => ({ e, glbs: models.filter((m) => m.attach?.to === e.name || m.replaces === e.name || (m.lat !== undefined && e.lat !== undefined && Math.hypot(X(m.lon!) - X(e.lon!), Z(m.lat) - Z(e.lat)) < GLB_M)) }))
const unmatched = models.filter((m) => m.lat !== undefined && !matched.has(m.id))

// ---- write
const CLASSES = ['glb', 'doubled', 'generic', 'landmark', 'landmark-glb', 'roundabout', 'inside'] as const
const AREAS = ['Paris', 'La Défense']
const areaGroup = (r: { area: string }): string => AREAS.includes(r.area) ? r.area : /Versailles|Trianon/.test(r.area) ? 'Versailles' : `Other regions`
const count = (rs: Row[], c: string): number => rs.filter((r) => r.cls === c).length
const lines: string[] = []
lines.push('# Statues still drawn procedurally (Paris, La Défense, Versailles)', '',
  `Written by tools/procedural-statues.ts, ${new Date().toISOString().slice(0, 10)}, from the local OSM pbf with the bake's own statue filter (tools/bake.ts parisStreetKind: artwork_type or memorial = statue|bust|sculpture, not indoor, no level, not on a wall), inside the paris-centre detail box and its detail regions. ` +
  'A work OSM tags otherwise is not drawn as a figure and is not in the OSM tables; the hand-built builders are listed separately at the end.', '',
  'Classes:', '',
  `- **glb**: a model in paris-statues.json / paris-statues-img2glb.json within ${GLB_M} m (the game's STATUE_FIGURE_CLEAR); not listed.`,
  `- **doubled**: a model of the same name within ${GLB_NAME_M} m, or any model within ${NEAR_M} m, but beyond ${GLB_M} m — the generic figure probably still stands beside the model.`,
  '- **generic**: the generic procedural figure on a plinth (render/paris/street.ts). The main list.',
  '- **landmark**: a landmark builder owns the spot and has no GLB on it — the figure is procedural, or not drawn at all (the bake drops OSM figures there).',
  '- **landmark-glb**: a landmark builder owns the spot and a GLB attaches to or replaces it.',
  '- **roundabout**: on a roundabout island; a generic roundabout monument (render/paris/roundabout-monuments.ts) stands in.',
  '- **inside**: inside a building outline (courtyards excluded) — indoor, not worth modelling.', '',
  `| Area | ${CLASSES.join(' | ')} |`, `|---|${CLASSES.map(() => '---|').join('')}`)
const groups = ['Paris', 'La Défense', 'Versailles', 'Other regions']
for (const g of groups) { const rs = rows.filter((r) => areaGroup(r) === g); lines.push(`| ${g} | ${CLASSES.map((c) => count(rs, c)).join(' | ')} |`) }
const order = { statue: 0, sculpture: 1, bust: 2 } as Record<string, number>
const TITLES: [string, string][] = [['generic', 'generic procedural figure'], ['doubled', 'generic figure beside a GLB (probably drawn twice)'], ['landmark', 'on a landmark builder\'s spot, no GLB'], ['landmark-glb', 'on a landmark builder\'s spot, with a GLB'], ['roundabout', 'replaced by a roundabout monument'], ['inside', 'inside a building (indoor)']]
for (const g of groups) {
  for (const [c, title] of TITLES) {
    const rs = rows.filter((r) => areaGroup(r) === g && r.cls === c).sort((a, b) => (Number(!a.name) - Number(!b.name)) || (order[a.kind] - order[b.kind]) || a.name.localeCompare(b.name))
    if (!rs.length) continue
    lines.push('', `## ${g}: ${title} (${rs.length})`, '', '| Work | Kind | Sculptor | Where | lat, lon | OSM | Note |', '|---|---|---|---|---|---|---|')
    for (const r of rs) lines.push(`| ${r.name.replace(/\|/g, '/') || '(unnamed)'} | ${r.kind} | ${r.artist.replace(/\|/g, '/')} | ${r.area} | ${r.lat.toFixed(5)}, ${r.lon.toFixed(5)} | ${r.osm} | ${[r.wikidata, r.why].filter(Boolean).join('; ')} |`)
  }
}
lines.push('', `## Hand-built statue builders (${builders.length}; ${builders.filter((b) => !b.glbs.length).length} with no GLB)`, '',
  "Landmark entries whose builder tools/nonbuildings.ts calls a statue, or whose name says statue / bust / equestrian / monument à…, found from the manifests rather than OSM. 'none' = the figure is procedural.", '',
  '| Entry | Builder | lat, lon | GLB on it |', '|---|---|---|---|')
for (const { e, glbs } of builders.sort((a, b) => Number(a.glbs.length > 0) - Number(b.glbs.length > 0) || a.e.name.localeCompare(b.e.name)))
  lines.push(`| ${e.name.replace(/\|/g, '/')} | ${e.procedural} | ${e.lat !== undefined ? `${e.lat.toFixed(5)}, ${e.lon!.toFixed(5)}` : (Array.isArray(e.osm) ? e.osm[0] : e.osm) ?? ''} | ${glbs.map((m) => m.id).join(', ') || 'none'} |`)
lines.push('', `## Models with a position that matched no OSM figure (${unmatched.length})`, '',
  'Usually a work OSM tags otherwise (fountain, monument, untagged) — fine. Listed so a misplaced model or a missed doubled figure can be spotted.', '',
  '| Model | Name | lat, lon | nearest generic figure |', '|---|---|---|---|')
for (const m of unmatched) {
  const g = rows.filter((r) => r.cls === 'generic').map((r) => ({ r, d: Math.hypot(X(r.lon) - X(m.lon!), Z(r.lat) - Z(m.lat!)) })).sort((a, b) => a.d - b.d)[0]
  lines.push(`| ${m.id} | ${m.name.replace(/\|/g, '/')} | ${m.lat!.toFixed(5)}, ${m.lon!.toFixed(5)} | ${g && g.d < 60 ? `${g.r.name || '(unnamed)'} ${g.r.osm}, ${g.d.toFixed(0)} m` : ''} |`)
}
const md = resolve(ROOT, 'docs', 'landmarks', 'PROCEDURAL-STATUES.md')
writeFileSync(md, lines.join('\n') + '\n')
for (const g of groups) { const rs = rows.filter((r) => areaGroup(r) === g); console.log(g, CLASSES.map((c) => `${c} ${count(rs, c)}`).join(', ')) }
console.log('builders', builders.length, 'no glb', builders.filter((b) => !b.glbs.length).length, 'unmatched models', unmatched.length, 'near a generic', unmatched.filter((m) => rows.some((r) => r.cls === 'generic' && Math.hypot(X(r.lon) - X(m.lon!), Z(r.lat) - Z(m.lat!)) < 60)).length)
const jsonOut = process.argv.find((a) => a.startsWith('--json='))?.slice(7)
if (jsonOut) writeFileSync(jsonOut, JSON.stringify({ rows: rows.map((r) => ({ ...r, group: areaGroup(r) })), builders: builders.map(({ e, glbs }) => ({ name: e.name, procedural: e.procedural, lat: e.lat, lon: e.lon, glbs: glbs.map((m) => m.id) })) }))
console.log('wrote', md)
