/**
 * GOLDEN: a landmark's NAMED plants (render/plants.ts addPlants / loadNamed / loadRock / loadTree :398-466, and update() :538 for them), run on the
 * real Plants class with the stub GLB loader (veg-stubs/loader.ts) over the real libraries (assetkit plants/, trees/, the repo's rocks/index.json).
 *   npx vite-node -c runtime/golden/veg.vite.config.ts runtime/golden/plants.ts
 * Writes runtime/golden/out/plants.jsonl: one 'models' line (the models after the named loads) and one 'buckets' line per mix. Species are named one at
 * a time, awaited, so the model order (which the TS leaves to the loaders' timing) is the call order the C++ test replays.
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
;(globalThis as any).document = { baseURI: 'http://localhost/' }
const KIT = '/Users/dfeldman/assetkit/public'
const MAP: [string, string][] = [['http://localhost/plants/', `${KIT}/plants/`], ['http://localhost/trees/', `${KIT}/trees/`], ['http://localhost/rocks/', 'public/rocks/']]
;(globalThis as any).fetch = async (url: string) => {
  for (const [p, d] of MAP) if (url.startsWith(p)) { const t = readFileSync(d + url.slice(p.length), 'utf8'); return { ok: true, status: 200, json: async () => JSON.parse(t) } }
  return { ok: false, status: 404, json: async () => ({}) }
}
const STUB_H = (x: number, z: number): number => 3 * Math.sin(x * 0.013) + 2 * Math.cos(z * 0.017)
const { NullEngine } = await import('@babylonjs/core/Engines/nullEngine')
const { Scene } = await import('@babylonjs/core/scene')
const { Mesh } = await import('@babylonjs/core/Meshes/mesh')
const { Plants } = await import('../../src/render/plants.ts')
const warn = console.warn; console.warn = () => {}
const scene = new Scene(new NullEngine())
let cap = new Map<string, number[]>()
;(Mesh.prototype as any).thinInstanceSetBuffer = function (kind: string, buf: Float32Array) { if (kind === 'matrix') cap.set(this.name, Array.from(buf)); return 0 }
const terrain = { heightAt: STUB_H, rawHeightAt: (x: number, z: number) => STUB_H(x, z) + 0.5, drape: () => {} } as any
const trees = JSON.parse(readFileSync(`${KIT}/trees/index.json`, 'utf8')).trees as any[]
const treeSp = trees.find((t) => t.season !== 'winter')!.species
const NAMES = ['niwaki', 'reeds', 'agave', 'azalea', 'bamboo', 'fern', 'lavender', 'bush_green', 'no_such_plant', 'rock:grey', 'rock:mossy-group', 'rock:dark', 'rock:nope', `tree:${treeSp}`, 'tree:nope', 'dahlia']

const out: string[] = []
const plants: any = new Plants(scene, terrain, 'http://localhost/plants/')
await plants.load()
// a default tile first (the pools a named model must stay out of): shrubs and flowers
const dflt: any[] = []
for (let i = 0; i < 40; i++) dflt.push({ x: 10 + i * 3.7, z: 20 + (i % 7) * 5.3, s: 0.6 + (i % 5) * 0.3, spin: i * 0.7, kind: i % 3 ? 'shrub' : 'flower' })
plants.byTile.set('t', dflt)
for (const sp of NAMES) {
  const list = [0, 1, 2, 3, 4, 5].map((i) => ({ x: -40 + i * 6.1 + NAMES.indexOf(sp), z: 12 - i * 3.3, species: sp, h: 0.4 + i * 0.55, spin: i * 1.1, dy: i % 2 ? 0.3 * i : undefined, raw: i % 3 === 0 ? true : undefined }))
  plants.addPlants(list)
  await Promise.all([...plants.named.values()])
}
const modelsOut = plants.models.map((m: any) => ({ kind: m.kind, species: m.species, top: m.top, own: m.own ?? null, named: !!m.named, part: m.parts[0].name }))
out.push(JSON.stringify({ sec: 'models', names: NAMES, models: modelsOut }))
cap = new Map(); plants.update()
const b: Record<string, number[]> = {}; for (const [k, v] of cap) b[k] = v
out.push(JSON.stringify({ sec: 'buckets', buckets: b }))
mkdirSync('runtime/golden/out', { recursive: true })
writeFileSync('runtime/golden/out/plants.jsonl', out.join('\n') + '\n')
console.warn = warn
console.log(`plants golden: ${modelsOut.length} models (${modelsOut.filter((m: any) => m.named).length} named), ${Object.keys(b).length} buckets`)
