/** Profiles of baked ways near a point vs IGN lidar MNT (bare earth) and MNS (surface: decks). npx tsx tools/.overpass-profile.ts <city> lat,lon [R=30] */
import { readPackage, readV2 } from './bake-files.ts'
import { Terrain } from '../src/city/terrain.ts'
import { unpackPoints } from '../src/city/package.ts'
import { Projection } from '../src/city/geo.ts'
import { ignLidar, MNS_LAYER } from './ign-lidar.ts'
const [city, ll, Rs] = process.argv.slice(2), [lat, lon] = ll.split(',').map(Number), R = Number(Rs ?? 30)
const pkg = readPackage(city), v2 = readV2(city), terrain = new Terrain(pkg.terrain)
for (const t of v2.tiles) { const [tx, tz] = t.key.split(',').map(Number); terrain.addTile(tx, tz, t.terrain) }
const proj = new Projection(v2.index.origin), c = proj.toLocal({ lat, lon })
const datum = (v2.index as unknown as { datumMsl?: number }).datumMsl ?? 32.94
const d = 0.004, box = { south: lat - d, north: lat + d, west: lon - d * 1.5, east: lon + d * 1.5 }
const mnt = await ignLidar(box, 1024), mns = await ignLidar(box, 1024, MNS_LAYER)
const L = (g: typeof mnt, x: number, z: number) => { const q = proj.toLatLon({ x, z }), v = g.at(q.lat, q.lon); return v === null ? NaN : v - datum }
// datum check: median ground-MNT on a ring of points
const diffs: number[] = []; for (let a = 0; a < 64; a++) for (const r of [80, 150, 220]) { const x = c.x + r * Math.cos(a / 10), z = c.z + r * Math.sin(a / 10); const v = terrain.rawHeightAt(x, z) - L(mnt, x, z); if (isFinite(v)) diffs.push(v) }
diffs.sort((a, b) => a - b); console.log(`datum ${datum} median ground-MNT ${diffs[diffs.length >> 1].toFixed(2)} local ${c.x.toFixed(1)},${c.z.toFixed(1)}`)
const f = (v: number) => (isFinite(v) ? v.toFixed(1) : '  -').padStart(6)
for (const e of pkg.edges) {
  if (['footway', 'cycleway', 'path', 'steps', 'service'].includes(e.kind)) continue
  const p = unpackPoints(e.points); if (!p.some((q) => Math.hypot(q.x - c.x, q.z - c.z) < R)) continue
  const fl = `${e.bridge ? 'B' : ''}${e.tunnel ? 'T' : ''}${e.cut ? 'C' : ''}${e.trench ? 'Tr' : ''}${e.ramp ? 'R' : ''}${e.lid ? 'Li' : ''}`
  console.log(`edge ${e.id} ${e.kind} ${e.name ?? ''} ${fl} L${e.layer ?? 0} osm ${(e as any).osmId ?? (e as any).way ?? ''}   [i: way ground MNT MNS dist]`)
  console.log(p.map((q, i) => `   ${i}:${f(e.heights?.[i] ?? NaN)}${f(terrain.rawHeightAt(q.x, q.z))}${f(L(mnt, q.x, q.z))}${f(L(mns, q.x, q.z))}${f(Math.hypot(q.x - c.x, q.z - c.z))}`).join('\n'))
}
