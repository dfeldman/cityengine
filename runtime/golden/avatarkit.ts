// AVATARKIT GOLDEN (avatarkit/src: spec.ts, presets.ts, body/*; crowd-baked.ts cityClothes): specs, body/eye/proxy geometry for the C++ port (runtime/geo/avatarkit).
//   npx vite-node runtime/golden/avatarkit.ts      (from /Users/dfeldman/cityengine)
// Writes runtime/golden/out/avatarkit/avatarkit.json: specs[] (randomSpec seeds, presets, cityClothes variants for both wardrobes), geo[] (spec + quality ->
//   rig + per-part {buffer: n, FNV-1a 32 over the LE bytes}), skin[] (skinTone fnv).
import { mkdirSync, writeFileSync } from 'node:fs'
import { randomSpec, PRESETS } from '/Users/dfeldman/avatarkit/src/index.ts'
import { buildAvatarGeometry, preloadAssets } from '/Users/dfeldman/avatarkit/src/body/build.ts'
import { cityClothes, wardrobeFor } from '/Users/dfeldman/cityengine/src/render/crowd-baked.ts'

function fnv(a: ArrayBufferView): number {
  const b = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < b.length; i++) { h ^= b[i]; h = Math.imul(h, 0x01000193) >>> 0 }
  return h >>> 0
}
const summ = (m: any, keys: string[]) => { const o: any = {}; for (const k of keys) o[k] = { n: m[k].length, fnv: fnv(m[k]) }; return o }
const KEYS = ['positions', 'normals', 'indices', 'boneIndices', 'boneWeights', 'parts', 'uvs']
const specs: any[] = []
const geo: any[] = []
async function geom(spec: any, q: 'low' | 'medium' | 'high', tag: string) {
  await preloadAssets(spec, q)
  const g = buildAvatarGeometry(spec, q, false)
  const body = { ...summ(g.body, [...KEYS, 'src', 'ao', 'tone']) }
  geo.push({ tag, q, spec, rig: g.rig, body, eyes: summ(g.eyes, KEYS), cornea: summ(g.cornea, KEYS),
    proxies: g.proxies.map((p: any) => ({ kind: p.kind, id: p.id, ...summ(p, KEYS) })) })
}
async function main() {
  for (let s = 1; s <= 30; s++) specs.push({ kind: 'random', seed: s, spec: randomSpec(s) })
  specs.push({ kind: 'random', seed: 123456789, spec: randomSpec(123456789) }, { kind: 'random', seed: 4000000000, spec: randomSpec(4000000000) })
  for (const p of PRESETS as any[]) specs.push({ kind: 'preset', id: p.id, spec: p.spec })
  for (const region of ['city', 'paris']) {
    wardrobeFor(region)
    for (let s = 1; s <= 8; s++) for (const idx of [0, 1, 2, 11, -1]) specs.push({ kind: 'city', region, seed: s, index: idx, spec: cityClothes(randomSpec(s), s, idx) })
  }
  for (const s of [1, 2, 3, 5, 8, 13, 21, 34, 55, 89]) await geom(randomSpec(s), 'low', 'random' + s)
  for (const s of [3, 7]) await geom(randomSpec(s), 'medium', 'random' + s)
  for (const s of [3]) await geom(randomSpec(s), 'high', 'random' + s)
  wardrobeFor('paris')
  for (let s = 1; s <= 4; s++) await geom(cityClothes(randomSpec(s), s, s), 'low', 'paris' + s)
  mkdirSync('runtime/golden/out/avatarkit', { recursive: true })
  writeFileSync('runtime/golden/out/avatarkit/avatarkit.json', JSON.stringify({ specs, geo }))
  console.log('avatarkit golden:', specs.length, 'specs,', geo.length, 'geo')
}
main().catch((e) => { console.error(e); process.exit(1) })
