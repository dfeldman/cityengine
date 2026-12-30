/**
 * GOLDEN: runtime/geo/statues.hpp <- src/render/statues.ts (the Statues constructor's placement and pedestal, update()'s attachments, lodFor / fileFor / keyFor / position)
 * and src/render/paris/roundabout-monuments.ts (roundaboutMonuments).
 *
 *   npx vite-node runtime/golden/statues.ts -- [city=cite-mini] [out=runtime/golden/out/statues-<city>.jsonl]
 *
 * statues.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): its Babylon loader / ktx2 imports are dropped, assets.ts is replaced by a stub that
 * reads assetkit's own models indexes by assets.ts's rules (so the C++ side's runtime/assets/statue-models-*.json, made by tools/statue-index.py, is checked against them), the plinth's
 * `new Mesh` becomes a capture. The manifests are statueManifest's: <city>-statues.json or <region>-statues.json plus its -img2glb.json. Terrain: the analytic HEIGHT below.
 * One JSON line per entry: { i, id, at?, plinth?, e:{plinth,plinthColour}, lods:[...], files:[...], pose:{...} }; then `attach` (update() with invented hosts) and `roundabouts` (Paris only).
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { readManifestFile } from '../../src/city/manifest.ts'
import { RIDE_OVERRIDES } from '../../src/city/overrides.ts'
import { Projection } from '../../src/city/geo.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/statues-${CITY}.jsonl`)
const root = resolve('.')
const KIT = process.env.ASSETKIT ?? '/Users/dfeldman/assetkit'
const index = JSON.parse(readFileSync(`public/cities/${CITY}/v3/index.json`, 'utf8'))
const outDir = dirname(OUT)
mkdirSync(outDir, { recursive: true })

// ---- the stub of assets.ts: modelInfo by assets.ts:134-139 over assetkit's real indexes
const models = new Map<string, any>()
for (const region of ['sf', 'paris']) {
  const idx = JSON.parse(readFileSync(`${KIT}/indexes/asset-index-assetkit-models-${region}.json`, 'utf8'))
  for (const a of idx.assets) if (!a.isDeleted && !a.isTemp && a.id && a.extra?.model) models.set(a.id, { ...a.extra.model, region })
}
const stub = resolve(outDir, 'statues-assets-stub.ts')
writeFileSync(stub, `const models = (globalThis as any).__models\nexport const modelInfo = (id: string) => models.get(id) ?? null\nexport const assetRootAndFile = (root: string, file: string): [string, string] => [root, file]\n`)
;(globalThis as any).__models = models

// ---- the patched mirror of render/statues.ts
let src = readFileSync('src/render/statues.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const cut = (line: string): void => { if (!src.includes(line)) throw new Error('statues.ts changed: ' + line); src = src.replace(line, '') }
cut("import '@babylonjs/loaders/glTF/2.0'")
src = src.replace(/import '[^']*ktx2\.ts'/, '')
src = src.replace(`from '${root}/src/assets.ts'`, `from '${stub}'`)
const rep = (a: string, b: string): void => { if (!src.includes(a)) throw new Error('statues.ts changed: ' + a); src = src.replace(a, b) }
rep("const mat = cartoonMaterial(scene, 'cartoonLandmark', false)", 'const mat: any = null')
rep('const m = new Mesh(`plinth:${e.id}`, scene)', 'const m: any = { position: { set: (x: number, y: number, z: number) => { m.pos = [x, y, z] } }, rotation: {}, setEnabled() {}, freezeWorldMatrix() {} }')
rep('pb.toVertexData().applyToMesh(m)', 'm.pb = pb')
const patched = resolve(outDir, 'statues-mirror.ts')
writeFileSync(patched, src)
const A: any = await import(patched)

// ---- the patched mirror of roundabout-monuments.ts
let rsrc = readFileSync('src/render/paris/roundabout-monuments.ts', 'utf8')
rsrc = rsrc.replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/render/$1'`)
const rhook = 'if (out.triangles === 0) return null'
if (!rsrc.includes(rhook)) throw new Error('roundabout-monuments.ts changed')
rsrc = rsrc.replace(rhook, ';(globalThis as any).__rbOut = out; return null')
const rpatched = resolve(outDir, 'roundabouts-mirror.ts')
writeFileSync(rpatched, rsrc)
const R: any = await import(rpatched)

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const summary = (m: MeshBuilder, full: boolean): any => {
  const o: any = { nv: m.positions.length / 3, ni: m.indices.length, sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) } }
  if (full) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
  return o
}

// ---- the manifest, as statueManifest reads it
const region: string = index.region
const readJson = (f: string): any[] | null => { try { const t = readFileSync(`public/landmarks/${f}`, 'utf8'); return t.trimStart().startsWith('[') ? JSON.parse(t) : null } catch { return null } }
let entries: any[] = []
for (const name of [CITY, region]) {
  const own = readJson(`${name}-statues.json`)
  if (own) { entries = [...own, ...(readJson(`${name}-statues-img2glb.json`) ?? [])]; break }
}
const sea = typeof index.datumMsl === 'number' ? -index.datumMsl : null
const proj = new Projection(index.origin)
const lines: string[] = []
const push = (o: any): void => { lines.push(JSON.stringify(o)) }
push({ meta: true, city: CITY, region, n: entries.length, sea, origin: index.origin })

const hosts = new Map<string, any>()
for (const e of entries) if (e.attach && !hosts.has(e.attach.to)) { const k = hosts.size; hosts.set(e.attach.to, { name: e.attach.to, x: 10 + k * 7, y: k % 2 ? undefined : 5 + k, z: -20 + k * 3, rotation: 0.3 * k - 1 }) }
const placedHosts = [...hosts.values()]
const S = new A.Statues({ meshes: [] }, entries.map((e) => JSON.parse(JSON.stringify(e))), index.origin, terrain, 'http://x/', () => placedHosts, sea)
const proto = A.Statues.prototype
const probe = Object.create(proto)
const mn = [-0.4, -0.1, -0.3], mx = [0.6, 1.9, 0.5]
let nFull = 0
S.slots.forEach((s: any, i: number) => {
  const e = s.e
  const o: any = { i, id: e.id, e: { plinth: e.plinth ?? null, plinthColour: e.plinthColour ?? null }, at: s.at ? [s.at.x, s.at.y, s.at.z, s.at.rotation] : null }
  if (s.plinth) o.plinth = { pos: s.plinth.pos, rotY: s.plinth.rotation.y, ...summary(s.plinth.pb, nFull++ < 2) }
  if (e.asset && !models.has(e.asset)) o.missing = true
  if (e.asset || e.model) {
    const slot: any = { e, holder: null, lod: 0, failed: false, at: s.at ?? { x: 1, y: 2, z: 3, rotation: 0.5 } }
    o.files = [0, 1, 3].map((l) => probe.fileFor(slot, l))
    o.keys = [0, 1, 3].map((l) => probe.keyFor(slot, l))
    if (e.asset && e.lodRanges) {
      const r = e.lodRanges
      o.lods = [10, 35, 90, 200].map((d) => probe.lodFor(slot, d))
      o.lodsHeld = [r[0] * 0.95, r[0] * 1.05, r[0] * 1.2].map((d) => [0, 1].map((h) => probe.lodFor({ ...slot, holder: {}, lod: h }, d)))
    }
    const info = e.asset ? models.get(e.asset) ?? null : null
    if (!e.asset || info) {
      let got: any = null
      const holder: any = { scaling: { setAll(v: number) { holder.sc = v } }, rotation: { y: 0 }, position: { set(x: number, y: number, z: number) { holder.p = [x, y, z] } } }
      probe.position(slot, holder, { x: mn[0], y: mn[1], z: mn[2] }, { x: mx[0], y: mx[1], z: mx[2] }, info)
      got = { scale: holder.sc, rotY: holder.rotation.y, pos: holder.p }
      o.pose = got
    }
  }
  push(o)
})
// update(): the attachments resolve against the (invented) hosts; the eye is far away so nothing loads
S.update({ x: 1e9, z: 1e9 })
push({ attach: true, hosts: placedHosts.map((h) => [h.name, h.x, h.y ?? null, h.z, h.rotation]),
  at: S.slots.map((s: any, i: number) => (s.e.attach ? [i, s.at ? [s.at.x, s.at.y, s.at.z, s.at.rotation] : null] : null)).filter(Boolean) })

// ---- roundabouts (Paris only: game.ts:1050)
const rings = (index.legacy?.roundabouts ?? []) as { lat: number; lon: number; r: number; R: number }[]
if (region === 'paris' && rings.length) {
  const landmarks = await readManifestFile<any>('public/landmarks/paris.json')
  const placed = landmarks.filter((e) => e.lat !== undefined && e.lon !== undefined).map((e) => proj.toLocal({ lat: e.lat, lon: e.lon }))
  const hand = (RIDE_OVERRIDES.paris?.roundabouts ?? []).map((h: any) => ({ ...proj.toLocal({ lat: h.lat, lon: h.lon }), R: h.R }))
  const rs = rings.map((r) => ({ ...proj.toLocal({ lat: r.lat, lon: r.lon }), r: r.r }))
  ;(globalThis as any).__rbOut = null
  R.roundaboutMonuments({}, rs, HEIGHT, (x: number, z: number, r: number) => placed.some((p: any) => Math.hypot(p.x - x, p.z - z) < r) || hand.some((h: any) => Math.hypot(h.x - x, h.z - z) < h.R))
  const out = (globalThis as any).__rbOut
  push({ roundabouts: true, nRings: rs.length, nLandmarks: landmarks.length, nPlaced: placed.length, nHand: hand.length, drew: !!out, ...(out ? summary(out, false) : {}) })
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} lines (${entries.length} entries) -> ${OUT}`)
