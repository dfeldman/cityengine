/**
 * GOLDEN: the vegetation layers on a bake's tiles (render/vegetation.ts seat/plant, render/plants.ts plantTile/update, render/palms.ts).
 *   npx vite-node -c runtime/golden/veg.vite.config.ts runtime/golden/veg.ts -- [city=cite-mini] [tiles=60]
 * Runs the REAL Vegetation/Plants classes with a stub GLB loader (veg-stubs/loader.ts) and a stub terrain (STUB_H below, mirrored in
 * the C++ test), then writes runtime/golden/out/veg-<city>.jsonl and (once) veg-palms.jsonl. Tunables at the top.
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync, openSync, writeSync, closeSync } from 'node:fs'
;(globalThis as any).document = { baseURI: 'http://localhost/' }
const ASSETKIT = '/Users/dfeldman/assetkit/public'
const MAP: [string, string][] = [['http://localhost/trees/', `${ASSETKIT}/trees/`], ['http://localhost/plants/', `${ASSETKIT}/plants/`], ['http://localhost/sftrees/', 'public/sftrees/']]
;(globalThis as any).fetch = async (url: string) => {
  for (const [p, d] of MAP) if (url.startsWith(p)) { const t = readFileSync(d + url.slice(p.length), 'utf8'); return { ok: true, status: 200, json: async () => JSON.parse(t) } }
  return { ok: false, status: 404, json: async () => ({}) }
}
const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), MAXT = +arg('tiles', '60'), OUT = arg('out', `runtime/golden/out/veg-${CITY}.jsonl`)
/** the stub ground, mirrored in tests/veg_test.cpp */
const STUB_H = (x: number, z: number): number => 3 * Math.sin(x * 0.013) + 2 * Math.cos(z * 0.017)
const THICKNESS = 3

const { NullEngine } = await import('@babylonjs/core/Engines/nullEngine')
const { Scene } = await import('@babylonjs/core/scene')
const { Mesh } = await import('@babylonjs/core/Meshes/mesh')
const { adaptIndex, adaptTile } = await import('../../src/map/adapt.ts')
const { Vegetation } = await import('../../src/render/vegetation.ts')
const { Plants } = await import('../../src/render/plants.ts')
const { palm } = await import('../../src/render/palms.ts')
const { PlantZones } = await import('../../src/city/zone-planting.ts')
const { parisFlora } = await import('../../src/render/paris/flora.ts')
const { sfFlora } = await import('../../src/render/sf/flora.ts')
const { Projection } = await import('../../src/city/geo.ts')
const { TILE } = await import('../../src/city/tiles.ts')

const warn = console.warn; console.warn = () => {}
const dir = `public/cities/${CITY}/v3`
const raw = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const pkg = adaptIndex(raw)
const scene = new Scene(new NullEngine())
const terrain = { heightAt: STUB_H, rawHeightAt: STUB_H, drape: () => {} } as any
mkdirSync('runtime/golden/out', { recursive: true })
const fd = openSync(OUT, 'w')
const W = (o: unknown): void => { writeSync(fd, JSON.stringify(o) + '\n') }

// ---- capture every thin-instance matrix buffer by mesh name
let cap = new Map<string, number[]>()
;(Mesh.prototype as any).thinInstanceSetBuffer = function (kind: string, buf: Float32Array) { if (kind === 'matrix') cap.set(this.name, Array.from(buf)); return 0 }
const bucketsOut = (): Record<string, number[]> => { const o: Record<string, number[]> = {}; for (const [k, v] of cap) o[k] = v; return o }

// ---- tiles
const tiles: { key: string; tile: any; rect: any }[] = []
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const m = JSON.parse(readFileSync(`${dir}/${f}`, 'utf8'))
  const t = adaptTile(m, raw)
  if (!t.plantings.length && !t.areas.some((a: any) => a.kind === 'park' || a.kind === 'grass')) continue
  tiles.push({ key: f.replace('.json', ''), tile: t, rect: { x0: m.tx * TILE, z0: m.ty * TILE, x1: (m.tx + 1) * TILE, z1: (m.ty + 1) * TILE } })
}
// most planted first, so the cap keeps the interesting ones; then back to file order
const picked = [...tiles].sort((a, b) => b.tile.plantings.length - a.tile.plantings.length).slice(0, MAXT).sort((a, b) => (a.key < b.key ? -1 : 1))
const REGION = pkg.region ?? 'paris'
W({ sec: 'meta', city: CITY, region: REGION, tiles: picked.map((t) => t.key), origin: pkg.origin })

// ---- TREES
const flora = REGION === 'paris' ? parisFlora() : sfFlora((x, z) => new Projection(pkg.origin!).toLatLon({ x, z }))
const veg: any = new Vegetation(scene, terrain, 'http://localhost/trees/', flora, THICKNESS, true)
veg.farCrowns = REGION === 'paris'
await veg.load()
const idxOf = new Map<any, number>(veg.models.map((m: any, i: number) => [m, i]))
const pid = (ms: any[]): string => ms[0].name
W({ sec: 'models', farCrowns: veg.farCrowns, list: veg.models.map((m: any) => ({ park: m.park, palm: !!m.palm, top: m.top, farTop: m.farTop ?? null, parts: [pid(m.parts), pid(m.far), pid(m.farther)] })),
  formPools: [...veg.formPools].map(([c, p]: [number, any[]]) => [c, p.map((m) => idxOf.get(m))]), districtPalms: veg.districtPalms.map((m: any) => idxOf.get(m)) })
for (const t of picked) veg.layer().build({ key: t.key, tile: t.tile }, t.rect)
let nTrees = 0
for (const [k, ps] of veg.byTile as Map<string, any[]>) {
  const s = veg.seat(ps)
  nTrees += ps.length
  W({ sec: 'tile', key: k, ps: ps.map((p) => [p.x, p.z, p.height, p.spin, p.park ? 1 : 0, p.form ?? null, p.y ?? null, p.ground ?? null]), model: s.model.map((m: any) => idxOf.get(m)), mats: Array.from(s.mats) })
}
// LOD buckets from the densest tile's first tree, then a far eye (crowns)
const dense = [...veg.byTile].sort((a: any, b: any) => b[1].length - a[1].length)[0]
const foci = dense ? [{ x: dense[1][0].x, z: dense[1][0].z }, { x: dense[1][0].x + 420, z: dense[1][0].z }, { x: dense[1][0].x + 100, z: dense[1][0].z - 60 }] : []
for (const f of foci) {
  veg.focus = f; cap = new Map(); veg.plant()
  W({ sec: 'lod', focus: f, buckets: bucketsOut() })
}
const crown = scene.getMeshByName('trees:crown')
if (crown) W({ sec: 'crown', P: Array.from(crown.getVerticesData('position')!), N: Array.from(crown.getVerticesData('normal')!), U: Array.from(crown.getVerticesData('uv')!), C: Array.from(crown.getVerticesData('color')!), I: Array.from(crown.getIndices()!) })

// a clearing (a landmark's paved ground; reach>0 also takes crowns that would overhang) arriving after the tiles were planted
if (dense) {
  const d0 = dense[1][0], ring = [[-30, -30], [30, -30], [30, 30], [-30, 30]].map(([a, b]) => ({ x: d0.x + a, z: d0.z + b }))
  veg.clear(ring, 0.2)
  W({ sec: 'cleared', ring, reach: 0.2, tiles: [...veg.byTile].map(([k, ps]: [string, any[]]) => [k, ps.map((p) => [p.x, p.z, p.height])] ) })
}

// ---- PLANTS
const plants: any = new Plants(scene, terrain, 'http://localhost/plants/')
if (raw.zones?.length) plants.zones = new PlantZones((pkg as any).zones)
if (REGION === 'paris') plants.woodWalls = true
await plants.load()
W({ sec: 'pmodels', zones: plants.zones ? (pkg as any).zones.filter((z: any) => z.props.plant).map((z: any) => ({ ring: z.ring, bbox: z.bbox, priority: z.priority, shrubs: z.props.plant.shrubs ?? null })) : [],
  models: plants.models.map((m: any) => ({ kind: m.kind, species: m.species, top: m.top, own: m.own ?? null, part: m.parts[0].name })) })
for (const t of picked) plants.layer().build({ key: t.key, tile: t.tile }, t.rect)
let nPlants = 0
for (const [k, ps] of plants.byTile as Map<string, any[]>) {
  nPlants += ps.length
  W({ sec: 'ptile', key: k, ps: ps.map((p) => [p.x, p.z, p.s, p.spin, p.kind === 'shrub' ? 0 : 1]) })
}
const eyes = REGION === 'paris' ? [{ x: picked[0].rect.x0 + 100, z: picked[0].rect.z0 + 100 }, { x: picked[picked.length >> 1].rect.x0 + 100, z: picked[picked.length >> 1].rect.z0 + 100 }, null] : [null]
for (const e of eyes) {
  cap = new Map(); plants.plantedAt = null; plants.dirty = true; plants.update(e ?? undefined)
  W({ sec: 'pbuckets', eye: e, buckets: bucketsOut() })
}
const core = scene.getMeshByName('plants:core')
if (core) W({ sec: 'core', woodWalls: plants.woodWalls, P: Array.from(core.getVerticesData('position')!), N: Array.from(core.getVerticesData('normal')!), U: Array.from(core.getVerticesData('uv')!), C: Array.from(core.getVerticesData('color')!), I: Array.from(core.getIndices()!) })
closeSync(fd)
console.warn = warn
console.log(`${CITY}: ${picked.length} tiles, ${nTrees} trees seated, ${veg.models.length} models, ${nPlants} plants`)

// ---- PALMS (city independent): every kind x the seeds the SF flora's pools use, x 3 LODs
if (CITY === 'sf-mini' || process.argv.includes('palms')) {
  const kinds: Record<string, number> = { canary: 1, fan: 2, queen: 3, spiky: 4, windmill: 5, treefern: 6 }
  const pf = openSync('runtime/golden/out/veg-palms.jsonl', 'w')
  let n = 0
  for (const [kind, s] of Object.entries(kinds)) for (let i = 0; i < 4; i++) for (const lod of [0, 1, 2] as const) {
    const b = palm(kind as any, 1000 * s + i * 7919, lod)
    const o: any = { kind, seed: 1000 * s + i * 7919, lod, top: b.top }
    for (const p of ['trunk', 'collar', 'leaves'] as const) o[p] = { P: b[p].positions, N: b[p].normals, U: b[p].uvs, C: b[p].colors, I: b[p].indices }
    writeSync(pf, JSON.stringify(o) + '\n'); n++
  }
  closeSync(pf)
  console.log(`palms: ${n} builds → runtime/golden/out/veg-palms.jsonl`)
}
