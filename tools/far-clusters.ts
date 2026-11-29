/**
 * THE TALL PLACES ACROSS THE WATER, for San Francisco's skyline (render/landmarks/sf/far-clusters.ts): every OSM building
 * over a cluster's MIN_H, from the local norcal pbf (Overpass refuses), as footprints in metres about the cluster's
 * anchor (+x east, +z north), heights, and each one's ground over the anchor's (terrarium tiles, cached); and the Port
 * of Oakland's container cranes, each with the bearing its boom reaches out over the water.
 *
 *   npx tsx tools/far-clusters.ts      → src/city/sf/far/<id>.json
 *
 * Outlines only — most towers carry both an outline and a copy of it as a `building:part` — except the few in a
 * cluster's `parts`, whose tiers are what make them recognisable (City Hall's wedding cake), which take their parts.
 */
import { execFileSync } from 'node:child_process'
import { mkdirSync, mkdtempSync, readFileSync, writeFileSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { Projection } from '../src/city/geo.ts'
import { Elevation } from './terrarium.ts'

const PBF = 'tools/cache/osm/norcal-latest.osm.pbf'
const OUT = 'src/city/sf/far'
/** levels → metres where a building has no height */
const STOREY = 3.6

interface Cluster { id: string; anchor: { lat: number; lon: number }; bbox: [number, number, number, number]; minH: number; parts?: string[] }
const CLUSTERS: Cluster[] = [
  // downtown, uptown and the Pill Hill medical towers (Broadway–Webster, Summit, Kaiser), anchored at 14th and Broadway
  { id: 'oakland', anchor: { lat: 37.8045, lon: -122.2700 }, bbox: [-122.285, 37.795, -122.240, 37.835], minH: 30, parts: ['Oakland City Hall', 'Oakland Tribune Tower'] },
  // Pacific Park Plaza and the Watergate towers on the shore at the Bay Bridge's toll plaza
  { id: 'emeryville', anchor: { lat: 37.8390, lon: -122.2930 }, bbox: [-122.305, 37.825, -122.280, 37.850], minH: 30 },
  // downtown, the Campanile and the campus
  { id: 'berkeley', anchor: { lat: 37.8700, lon: -122.2680 }, bbox: [-122.280, 37.860, -122.250, 37.880], minH: 35 },
  // the airport hotels and offices along the shore, seen from Candlestick, Hunters Point and Twin Peaks
  { id: 'burlingame', anchor: { lat: 37.5900, lon: -122.3500 }, bbox: [-122.375, 37.575, -122.325, 37.605], minH: 35 },
]
/** the port's cranes: the box, and how far either side of the quay to look for land when deciding which way the boom faces, metres (`probes`) */
const PORT = { anchor: { lat: 37.8020, lon: -122.3050 }, bbox: [-122.345, 37.785, -122.270, 37.820] as const, probes: [40, 80, 120, 160, 200, 250, 300, 400], maxLand: 1e6 }

const tmp = mkdtempSync(join(tmpdir(), 'far-'))
const run = (...a: string[]) => execFileSync('osmium', a, { stdio: ['ignore', 'ignore', 'inherit'] })
type Feat = { properties: Record<string, string>; geometry: { type: string; coordinates: unknown } }
function features(bbox: readonly number[], ...filters: string[]): Feat[] {
  const k = `${bbox.join('_')}${filters.join('')}`.replace(/[^\w.-]/g, '')
  run('extract', '-b', bbox.join(','), PBF, '-o', join(tmp, `${k}a.pbf`), '--overwrite')
  run('tags-filter', join(tmp, `${k}a.pbf`), ...filters, '-o', join(tmp, `${k}b.pbf`), '--overwrite')
  run('export', join(tmp, `${k}b.pbf`), '-f', 'geojson', '-o', join(tmp, `${k}.geojson`), '--overwrite')
  return (JSON.parse(readFileSync(join(tmp, `${k}.geojson`), 'utf8')) as { features: Feat[] }).features
}
const num = (s: string | undefined) => { const v = parseFloat(String(s ?? '').split(' ')[0]); return Number.isFinite(v) ? v : undefined }
const heightOf = (t: Record<string, string>) => num(t.height) ?? (num(t['building:levels']) !== undefined ? num(t['building:levels'])! * STOREY : undefined)
const outer = (g: Feat['geometry']): number[][] | null =>
  g.type === 'MultiPolygon' ? (g.coordinates as number[][][][])[0][0] : g.type === 'Polygon' ? (g.coordinates as number[][][])[0] : null
const inside = (p: number[], ring: number[][]) => {
  let c = false
  for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
    const [xi, zi] = ring[i], [xj, zj] = ring[j]
    if ((zi > p[1]) !== (zj > p[1]) && p[0] < ((xj - xi) * (p[1] - zi)) / (zj - zi) + xi) c = !c
  }
  return c
}
const r1 = (v: number) => Math.round(v * 10) / 10

const elev = new Elevation(12)
for (const c of [...CLUSTERS, PORT]) elev.require({ minLon: c.bbox[0], minLat: c.bbox[1], maxLon: c.bbox[2], maxLat: c.bbox[3] })
await elev.load()
mkdirSync(OUT, { recursive: true })

for (const cl of CLUSTERS) {
  const proj = new Projection(cl.anchor)
  const g0 = Math.max(0, elev.at(cl.anchor))
  const local = (ring: number[][]) => {
    const pts = ring.slice(0, -1).map(([lon, lat]) => proj.toLocal({ lat, lon }))
    // anticlockwise seen from above with +z north (the wall loop's outward normal is (uz, −ux))
    let a = 0
    for (let i = 0; i < pts.length; i++) { const p = pts[i], q = pts[(i + 1) % pts.length]; a += p.x * q.z - q.x * p.z }
    if (a < 0) pts.reverse()
    return pts.map((p) => [r1(p.x), r1(p.z)])
  }
  const feats = features(cl.bbox, 'w/building', 'w/building:part', 'r/building')
  const partOutlines = feats.filter((f) => outer(f.geometry) && f.properties.building && (cl.parts ?? []).some((n) => (f.properties.name ?? '').includes(n)))
  const out: { name?: string; kind: string; ring: number[][]; h: number; min?: number; g?: number }[] = []
  for (const f of feats) {
    const t = f.properties
    const h = heightOf(t)
    const o = outer(f.geometry)
    if (h === undefined || !o) continue
    const ring = local(o)
    if (ring.length < 3) continue
    const c = ring.reduce((s, p) => [s[0] + p[0] / ring.length, s[1] + p[1] / ring.length], [0, 0])
    const ll = proj.toLatLon({ x: c[0], z: c[1] })
    const g = r1(Math.max(0, elev.at(ll)) - g0)
    const ground = Math.abs(g) >= 1 ? { g } : {}
    if (t.building) {
      if (h < cl.minH || partOutlines.includes(f)) continue
      out.push({ ...(t.name ? { name: t.name } : {}), kind: t.building, ring, h: r1(h), ...ground })
    } else {
      const host = partOutlines.find((p) => inside(c, local(outer(p.geometry)!)))
      if (!host) continue
      out.push({ name: host.properties.name, kind: 'part', ring, h: r1(h), ...(num(t.min_height) ? { min: num(t.min_height) } : {}), ...ground })
    }
  }
  out.sort((a, b) => b.h - a.h)
  writeFileSync(`${OUT}/${cl.id}.json`, JSON.stringify({ anchor: cl.anchor, groundMsl: r1(g0), source: `OSM (${PBF}), minH ${cl.minH}`, buildings: out }) + '\n')
  console.log(`${cl.id}: ${out.length} buildings, tallest ${out[0]?.name ?? '?'} ${out[0]?.h} m, ground ${r1(g0)} m`)
}

// ---- the port's cranes
{
  const proj = new Projection(PORT.anchor)
  const feats = features(PORT.bbox, 'n/man_made=crane', 'w/landuse', 'w/building', 'r/landuse')
  const cranes = feats.filter((f) => f.properties.man_made === 'crane' && f.geometry.type === 'Point' && f.properties['crane:type'] !== 'floor-mounted_crane')
    .map((f) => proj.toLocal({ lon: (f.geometry.coordinates as number[])[0], lat: (f.geometry.coordinates as number[])[1] }))
  // land: every landuse/building polygon, in local metres
  // land: every landuse/building polygon, in local metres, but not the few that sweep over the water too (a whole
  // district's landuse drawn out across the harbour): nothing on a quay is a square kilometre
  const area = (r: number[][]) => Math.abs(r.reduce((a, p, k) => { const q = r[(k + 1) % r.length]; return a + p[0] * q[1] - q[0] * p[1] }, 0)) / 2
  const land = feats.map((f) => outer(f.geometry)).filter((o): o is number[][] => o !== null)
    .map((o) => o.map(([lon, lat]) => { const p = proj.toLocal({ lat, lon }); return [p.x, p.z] })).filter((r) => area(r) < PORT.maxLand)
  const onLand = (x: number, z: number) => land.some((r) => inside([x, z], r))
  const out = cranes.map((p, i) => {
    // the quay runs through the crane and its nearest neighbours; the boom is square to it, out over the side with no land
    const near = cranes.filter((q) => q !== p).sort((a, b) => Math.hypot(a.x - p.x, a.z - p.z) - Math.hypot(b.x - p.x, b.z - p.z)).slice(0, 2)
    let tx = 1, tz = 0
    if (near.length) { tx = near[near.length - 1].x - near[0].x; tz = near[near.length - 1].z - near[0].z; if (near.length === 1 || Math.hypot(tx, tz) < 5) { tx = near[0].x - p.x; tz = near[0].z - p.z } }
    const L = Math.hypot(tx, tz) || 1
    let nx = tz / L, nz = -tx / L
    // the land either side, sampled out to 400 m: a terminal's polygon often takes in its own berth, so a single probe
    // reads land both ways; further out, the water side runs off it into the channel
    const score = (k: number) => PORT.probes.filter((d) => onLand(p.x + nx * d * k, p.z + nz * d * k)).length
    const landA = score(1), landB = score(-1)
    if (landA > landB) { nx = -nx; nz = -nz }
    const bearing = Math.round((Math.atan2(nx, nz) * 180) / Math.PI)
    return { x: r1(p.x), z: r1(p.z), bearing, unsure: landA === landB ? 1 : undefined, i }
  })
  writeFileSync(`${OUT}/port-cranes.json`, JSON.stringify({ anchor: PORT.anchor, groundMsl: 3, source: `OSM man_made=crane (${PBF})`, cranes: out.map(({ i: _i, ...c }) => c) }) + '\n')
  console.log(`port: ${out.length} cranes, ${out.filter((c) => c.unsure).length} with no clear water side`)
}
