/**
 * Where a baked city's ground stands well above IGN's lidar bare earth (2026-11-27: a 5 m ridge along the tram on
 * Boulevard Victor that no source had). Scans every tile at STEP m, clusters the samples more than RISE m over the
 * lidar, and lists the clusters biggest first with the nearest named way, so a bake pass that heaps ground up shows
 * everywhere it does it. Paris only (the lidar is IGN's).
 *   npx tsx tools/ground-ridges.ts <city> [STEP=6] [RISE=2.5] [top=40]
 *   (BOX=x0,z0,x1,z1 limits it to a local box; MAXAREA=m² drops clusters bigger than a street feature — the far country's
 *    opened terrarium ground is tens of km² over the lidar and is not what this looks for)
 */
import { readPackage, readV2 } from './bake-files.ts'
import { Terrain } from '../src/city/terrain.ts'
import { unpackPoints } from '../src/city/package.ts'
import { Projection } from '../src/city/geo.ts'
import { ignLidar } from './ign-lidar.ts'
import { TILE } from '../src/city/tiles.ts'

const [city, st, rs, tp] = process.argv.slice(2)
const STEP = Number(st ?? 6), RISE = Number(rs ?? 2.5), TOP = Number(tp ?? 40)
const pkg = readPackage(city), v2 = readV2(city), terrain = new Terrain(pkg.terrain)
const MAXAREA = Number(process.env.MAXAREA ?? Infinity)
let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
for (const t of v2.tiles) {
  const [tx, tz] = t.key.split(',').map(Number)
  terrain.addTile(tx, tz, t.terrain)
  x0 = Math.min(x0, tx * TILE); x1 = Math.max(x1, (tx + 1) * TILE); z0 = Math.min(z0, tz * TILE); z1 = Math.max(z1, (tz + 1) * TILE)
}
if (process.env.BOX) [x0, z0, x1, z1] = process.env.BOX.split(',').map(Number)
const proj = new Projection(v2.index.origin)
const datum = (v2.index as unknown as { datumMsl?: number }).datumMsl ?? 32.94
const a = proj.toLatLon({ x: x0, z: z0 }), b = proj.toLatLon({ x: x1, z: z1 })
const mnt = await ignLidar({ south: Math.min(a.lat, b.lat), north: Math.max(a.lat, b.lat), west: Math.min(a.lon, b.lon), east: Math.max(a.lon, b.lon) })
const cols = Math.ceil((x1 - x0) / STEP), rows = Math.ceil((z1 - z0) / STEP)
const over = new Float32Array(cols * rows)
// (water is the river's own level, not ground: left out)
const wet = (pkg.areas ?? []).filter((q: { kind: string }) => q.kind === 'water').map((q: { ring: number[] }) => unpackPoints(q.ring))
const inRing = (r: { x: number; z: number }[], x: number, z: number): boolean => {
  let o = false
  for (let i = 0, j = r.length - 1; i < r.length; j = i++) if ((r[i].z > z) !== (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o
  return o
}
for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) {
  const x = x0 + (c + 0.5) * STEP, z = z0 + (r + 0.5) * STEP
  const q = proj.toLatLon({ x, z }), v = mnt.at(q.lat, q.lon)
  if (v === null) continue
  const d = terrain.rawHeightAt(x, z) - (v - datum)
  if (d > RISE) over[r * cols + c] = d
}
const seen = new Uint8Array(cols * rows)
const clusters: { n: number; max: number; x: number; z: number; w: number; h: number }[] = []
for (let i = 0; i < over.length; i++) {
  if (!over[i] || seen[i]) continue
  const stack = [i]; seen[i] = 1
  let n = 0, max = 0, sx = 0, sz = 0, cx0 = Infinity, cx1 = -Infinity, cz0 = Infinity, cz1 = -Infinity
  while (stack.length) {
    const j = stack.pop()!, r = Math.floor(j / cols), c = j % cols
    const x = x0 + (c + 0.5) * STEP, z = z0 + (r + 0.5) * STEP
    n++; max = Math.max(max, over[j]); sx += x; sz += z
    cx0 = Math.min(cx0, x); cx1 = Math.max(cx1, x); cz0 = Math.min(cz0, z); cz1 = Math.max(cz1, z)
    for (let dr = -1; dr <= 1; dr++) for (let dc = -1; dc <= 1; dc++) {
      const rr = r + dr, cc = c + dc
      if (rr < 0 || cc < 0 || rr >= rows || cc >= cols) continue
      const k = rr * cols + cc
      if (over[k] && !seen[k]) { seen[k] = 1; stack.push(k) }
    }
  }
  const x = sx / n, z = sz / n
  if (wet.some((w) => inRing(w, x, z)) || n * STEP * STEP > MAXAREA) continue
  clusters.push({ n, max, x, z, w: cx1 - cx0 + STEP, h: cz1 - cz0 + STEP })
}
clusters.sort((p, q) => q.n * q.max - p.n * p.max)
const named = pkg.edges.filter((e: { name?: string }) => e.name).map((e: { name?: string; kind: string; points: number[] }) => ({ name: e.name!, kind: e.kind, p: unpackPoints(e.points) }))
const nearest = (x: number, z: number): string => {
  let best = { d: 60, s: '' }
  for (const e of named) for (const q of e.p) { const d = Math.hypot(q.x - x, q.z - z); if (d < best.d) best = { d, s: `${e.name} (${e.kind})` } }
  return best.s
}
console.log(`${clusters.length} clusters over ${RISE} m above the lidar (step ${STEP} m, datum ${datum})`)
for (const k of clusters.slice(0, TOP)) {
  const q = proj.toLatLon({ x: k.x, z: k.z })
  console.log(`${(k.n * STEP * STEP).toFixed(0).padStart(6)} m²  max +${k.max.toFixed(1)}  ${k.w.toFixed(0)}×${k.h.toFixed(0)} m  ${q.lat.toFixed(5)},${q.lon.toFixed(5)}  x,z ${k.x.toFixed(0)},${k.z.toFixed(0)}  ${nearest(k.x, k.z)}`)
}
