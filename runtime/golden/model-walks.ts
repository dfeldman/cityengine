/**
 * GOLDEN for runtime/geo/ride/model_walks.hpp: city/model-walks.ts (modelLevelAt, modelWalkCircles, onLevels, liftPackedWalks) and the ride-graph lift of game.ts:474-487.
 *   npx vite-node runtime/golden/model-walks.ts -- [cities=bir-hakeim-mini,paris-centre] [probes=3000]
 * writes runtime/golden/out/model-walks-<city>.jsonl: meta, probe points (level height or null), the ride edges the game's lift changed, and per tile near
 * the model the packed edges liftPackedWalks changed. Only paris has modelWalks (the Trocadéro's parvis): cite-mini/sf-mini have none, so those cities are
 * covered by the unchanged ride goldens.
 */
import { readFileSync, readdirSync, writeFileSync, statSync, mkdirSync } from 'node:fs'
import { decodeRide, rideColumns, type RideSide } from '../../src/city/ridebin.ts'
import { modelLevelAt, onLevels, modelWalkCircles, liftPackedWalks } from '../../src/city/model-walks.ts'
import { region } from '../../src/city/region.ts'
import { Projection } from '../../src/city/geo.ts'
import { adaptTile } from '../../src/map/adapt.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITIES = arg('cities', 'bir-hakeim-mini,paris-centre').split(','), PROBES = +arg('probes', '3000')
const SRC = ['src/city/model-walks.ts', 'src/city/ridebin.ts', 'bakery/lib/city-model/regions.json', 'src/map/adapt.ts', 'src/game.ts']
const mtimes = Object.fromEntries(SRC.map((f) => [f, new Date(statSync(f).mtimeMs).toISOString()]))
mkdirSync('runtime/golden/out', { recursive: true })
const warn = console.warn
/** mulberry32 as golden/ride.ts (integer ops only); the probes' points are in the golden, so the C++ never regenerates them */
function mulberry32(seed: number): () => number {
  let a = seed >>> 0
  return () => {
    a = (a + 0x6D2B79F5) >>> 0
    let t = a
    t = Math.imul(t ^ (t >>> 15), t | 1)
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61)
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296
  }
}
for (const city of CITIES) {
  const dir = `public/cities/${city}/v3`
  const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
  const specs = region(index.region).modelWalks
  const proj = new Projection(index.origin)
  const levelAt = modelLevelAt(specs, proj)
  const out: string[] = []
  const put = (o: unknown): void => { out.push(JSON.stringify(o)) }
  if (!levelAt || !specs) { console.log(`${city}: no modelWalks`); continue }
  const circles = modelWalkCircles(specs, proj)
  put({ k: 'meta', city, mtimes, specs: specs.length, circles })
  // probes: points over each spec's local bounding box (grown 8 m), mapped back to world, so most are on a level and some just off
  const R = mulberry32(777)
  for (const m of specs) {
    const c = proj.toLocal({ lat: m.at[0], lon: m.at[1] }), t = (m.rotateDeg * Math.PI) / 180, cs = Math.cos(t), sn = Math.sin(t)
    let x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9
    for (const [a, b, c0, d] of m.levels) { x0 = Math.min(x0, a); x1 = Math.max(x1, b); z0 = Math.min(z0, c0); z1 = Math.max(z1, d) }
    for (let i = 0; i < PROBES; i++) {
      const lx = x0 - 8 + R() * (x1 - x0 + 16), lz = z0 - 8 + R() * (z1 - z0 + 16)
      const x = c.x + lx * cs + lz * sn, z = c.z - lx * sn + lz * cs
      put({ k: 'probe', x, z, y: levelAt(x, z) })
    }
  }
  // the ride graph as game.ts:474-487 lifts it
  const b = readFileSync(`${dir}/ride-bike.bin`)
  const side = JSON.parse(readFileSync(`${dir}/ride-bike.side.json`, 'utf8')) as RideSide
  const rides = decodeRide(b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength) as ArrayBuffer, side)
  const c = rideColumns(rides)
  let nRide = 0, foot = 0, withH = 0
  for (let i = 0; i < c.ids.length; i++) {
    let near = false
    for (let p = c.pOff[i]; p < c.pOff[i + 1] && !near; p++) for (const k of circles) if (Math.hypot(c.px[p] - k.x, c.pz[p] - k.z) <= k.r) { near = true; break }
    if (!near) continue
    nRide++
    const e = rides.edges.get(c.ids[i])
    if (e?.foot && e.heights) {
      foot++
      const before = [...e.heights]
      const r = onLevels(levelAt, e.points, e.heights)
      if (r) { e.heights = r.heights; e.onModel = true; put({ k: 'ride', id: e.id, before, heights: r.heights, on: r.on, onModel: true }) } else withH++
    }
  }
  put({ k: 'rideTotal', near: nRide, footWithHeights: foot, edges: c.ids.length })
  // the tiles near the model, as map/store.ts loads them
  console.warn = () => {}
  let nTiles = 0
  const T = index.tile as number
  for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
    const [tx, tz] = f.replace('.json', '').split('_').map(Number)
    const mid = { x: (tx + 0.5) * T, z: (tz + 0.5) * T }
    if (!circles.some((k) => Math.hypot(mid.x - k.x, mid.z - k.z) <= k.r + T)) continue
    const d = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
    const before = new Map(d.edges.map((e) => [e.id, e.heights ? [...e.heights] : null]))
    liftPackedWalks(levelAt, d.edges)
    const changed = d.edges.filter((e) => e.onModel).map((e) => ({ id: e.id, before: before.get(e.id), heights: e.heights, onModel: true }))
    put({ k: 'tile', file: f, edges: d.edges.length, changed })
    nTiles++
  }
  console.warn = warn
  writeFileSync(`runtime/golden/out/model-walks-${city}.jsonl`, out.join('\n') + '\n')
  console.log(`${city}: ${out.length} lines; ride near=${nRide} foot=${foot}; tiles=${nTiles}`)
}
