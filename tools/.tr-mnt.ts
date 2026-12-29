// ground vs lidar MNT along east-west transects: tr.ts city lat lon x,z [x,z...]
import { readPackage, readV2 } from './bake-files.ts'
import { Terrain } from '../src/city/terrain.ts'
import { Projection } from '../src/city/geo.ts'
import { ignLidar } from './ign-lidar.ts'
const [city, la, lo, ...pts] = process.argv.slice(2), lat = Number(la), lon = Number(lo)
const pkg = readPackage(city), v2 = readV2(city), terrain = new Terrain(pkg.terrain)
for (const t of v2.tiles) { const [tx, tz] = t.key.split(',').map(Number); terrain.addTile(tx, tz, t.terrain) }
const proj = new Projection(v2.index.origin), datum = (v2.index as any).datumMsl ?? 32.94
const mnt = await ignLidar({ south: lat - 0.003, north: lat + 0.003, west: lon - 0.0045, east: lon + 0.0045 }, 1024)
const M = (x: number, z: number) => { const q = proj.toLatLon({ x, z }), v = mnt.at(q.lat, q.lon); return v === null ? NaN : v - datum }
for (const p of pts) { const [x0, z0] = p.split(',').map(Number); const row: string[] = []
  for (let dx = -80; dx <= 80; dx += 10) { const x = x0 + dx; row.push(`${terrain.rawHeightAt(x, z0).toFixed(1)}/${M(x, z0).toFixed(1)}`) }
  console.log(`${p}: ${row.join(' ')}`) }
