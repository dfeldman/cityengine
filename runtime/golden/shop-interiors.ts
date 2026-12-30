/**
 * GOLDEN: runtime/geo/shop_interiors.hpp <- src/render/shop-interiors.ts (tradeOf, registerShopFront / dropShopFronts, the nearest-24 list of updateShopFronts,
 * bindShopInteriors' cumulative trade mix) and src/render/shop-interiors-layout.ts (TRADES, TRADE_MIX, cellOf).
 *
 *   npx vite-node runtime/golden/shop-interiors.ts -- [city=cite-mini] [out=runtime/golden/out/shop-interiors-<city>.jsonl]
 *
 * shop-interiors.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): Babylon's Texture and RawTexture2DArray are stubs, the
 * material a recorder. Inputs: every POI of the bake is a shop sign (name, x, z) registered per tile in sorted tile order with a deterministic half-width,
 * normal and (every few) OSM tag; three tiles are dropped and registered again (a JS Map puts them last); eye points are then asked for the nearest-24 list,
 * after a changed() and, once, without (the 2 m gate).
 * Lines: {kind:'mix', region, ...}, {kind:'trades', region, rows:[[name, tag, trade]]}, {kind:'cells', ...}, then the ops {op:'reg'|'drop'|'changed'|'eye'}.
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { region } from '../../src/city/region.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/shop-interiors-${CITY}.jsonl`)
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
const reg = region(index.region)

let src = readFileSync('src/render/shop-interiors.ts', 'utf8')
const rep = (a: string, b: string): void => { if (!src.includes(a)) throw new Error(`shop-interiors.ts changed: "${a}" not found`); src = src.replace(a, b) }
rep(`import { Constants } from '@babylonjs/core/Engines/constants'`, `const Constants = { TEXTUREFORMAT_RGBA: 5 }`)
rep(`import { RawTexture2DArray } from '@babylonjs/core/Materials/Textures/rawTexture2DArray'`, `class RawTexture2DArray { wrapU = 0; wrapV = 0; constructor(..._a: any[]) {} }`)
rep(`import { Texture } from '@babylonjs/core/Materials/Textures/texture'`, `class Texture { static NEAREST_SAMPLINGMODE = 1; static TRILINEAR_SAMPLINGMODE = 3; static CLAMP_ADDRESSMODE = 0; constructor(..._a: any[]) {} }`)
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`)
const patched = resolve(dirname(OUT), 'shop-interiors-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const S: any = await import(patched)
const L: any = await import(`${root}/src/render/shop-interiors-layout.ts`)

const lines: string[] = []
const num = (a: ArrayLike<number>): number[] => Array.from(a)

// ---- the layout and the mix, both regions
for (const r of ['paris', 'sf'] as const) {
  let cap: any = null
  const mat: any = { f: {} as any, setFloats(n: string, v: number[]) { this.f[n] = num(v) }, setFloat(n: string, v: number) { this.f[n] = v }, setArray4(n: string, v: number[]) { this.f[n] = num(v) }, setTexture() {} }
  S.setShopRegion(r)
  S.bindShopInteriors(mat, {}, 'x/facades/')
  cap = mat.f
  lines.push(JSON.stringify({ kind: 'mix', region: r, cum: cap.shopMix, n: cap.shopTradeN, home0: cap.shopHome0, office: cap.shopOffice, hall0: cap.shopHall0, empty: cap.shopFronts,
    trades: L.TRADES[r], mixw: L.TRADE_MIX[r], cells: L.TRADES[r].flatMap((_: string, t: number) => [L.cellOf(t, false), L.cellOf(t, true)]) }))
}

// ---- the tiles
const map = new Map<string, any>()
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f))) { const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index); map.set(t.key, t) }
console.warn = warn
const keys = [...map.keys()].sort()

// ---- tradeOf: every POI name of the bake, and a battery (accents, capitals, the variants)
const names = new Set<string>(['Café de Flore', 'CAFÉ DE FLORE', 'Salon de Thé', 'THÉ NOIR', 'Maison de la presse', 'Pâtisserie Müller', 'PÂTISSERIE', 'Le Petit Zinc', 'Bar-Tabac du Coin', 'Épicerie Fine', 'ÉPICERIE', 'Crêperie', 'CRÊPERIE BRETONNE',
  'Cave Nicolas', 'La Cave à Vins', 'Les Vins de Paris', 'Viêt Nam', 'Coréen', 'Paul', 'Pain Quotidien', 'Mode & Co', 'Boutique Zoé', 'Joaillerie 🙂 Bijou', 'Starbucks Coffee', 'Joe\'s Pizza', 'Mission Taqueria', 'Dr. Smith, Attorney at Law', 'Golden Dragon Chinese',
  'The Laundromat', 'Harvest Cafe', 'cafe', 'Café', 'Café Zoé', 'Café du Théâtre', 'Café \u{1F600}', 'Wine & Spirits', 'Liquor Barn', 'Book Passage', 'City Lights Books', 'Smoke Shop', 'Vape Lounge', 'Nail Salon', 'Hair Cut', '', 'Zzz'])
const poiNames = new Set<string>()
for (const t of map.values()) for (const p of t.pois ?? []) if (p.name) poiNames.add(p.name)
// a big bake: every Nth distinct POI name, about 5000 (the C++ regex engine is the slow side)
const stride = Math.max(1, Math.ceil(poiNames.size / 5000))
;[...poiNames].forEach((n, i) => { if (i % stride === 0) names.add(n) })
const TAGS = ['', 'pharmacy', 'cafe', 'bakery', 'estate_agent', 'clothes']
const rows: Record<string, any[]> = {}
for (const r of ['paris', 'sf'] as const) {
  rows[r] = []
  for (const n of names) for (const tag of ['', 'pharmacy', 'cafe', 'estate_agent']) rows[r].push([n, tag, L.tradeOf(r, n, tag)])
  lines.push(JSON.stringify({ kind: 'trades', region: r, rows: rows[r] }))
}

// ---- the registry
const R: 'paris' | 'sf' = S.shopRegionOf(reg.roadPaint)
S.setShopRegion(R)
const mat: any = { n: 0, last: [] as number[], setFloats() {}, setFloat() {}, setArray4(_n: string, v: number[]) { this.n++; this.last = num(v) }, setTexture() {} }
S.bindShopInteriors(mat, {}, 'x/facades/')
lines.push(JSON.stringify({ kind: 'head', city: CITY, region: R, tiles: keys.length }))
const perTile = new Map<string, any[]>()
const regTile = (k: string): void => {
  const t = map.get(k)
  const fr: any[] = []
  ;(t.pois ?? []).forEach((p: any, i: number) => {
    const hw = 2 + ((i * 7) % 5) * 0.5, nx = Math.cos(i), nz = Math.sin(i), tag = TAGS[i % TAGS.length]
    S.registerShopFront(k, p.x, p.z, p.name ?? '', hw, nx, nz, tag)
    fr.push({ x: p.x, z: p.z, name: p.name ?? '', hw, nx, nz, tag })
  })
  perTile.set(k, fr)
  lines.push(JSON.stringify({ op: 'reg', tile: k, fronts: fr }))
}
for (const k of keys) regTile(k)
const withFronts = keys.filter((k) => perTile.get(k)!.length > 0)
for (const k of withFronts.slice(0, 3)) { S.dropShopFronts(k); lines.push(JSON.stringify({ op: 'drop', tile: k })) }
for (const k of withFronts.slice(0, 3)) regTile(k)
// eye points: around the busiest tiles, between them, and far from everything
const busy = [...withFronts].sort((a, b) => perTile.get(b)!.length - perTile.get(a)!.length || (a < b ? -1 : 1)).slice(0, 6)
const eyes: [number, number][] = []
for (const k of busy) { const f = perTile.get(k)!; for (const i of [0, Math.floor(f.length / 2), f.length - 1]) eyes.push([f[i].x + 3.1, f[i].z - 2.3]) }
const f0 = perTile.get(busy[0])![0]
eyes.push([f0.x + 1e5, f0.z], [f0.x + 40, f0.z + 40])
const ask = (x: number, z: number, changed: boolean): void => {
  if (changed) { S.shopFrontsChanged(); lines.push(JSON.stringify({ op: 'changed' })) }
  const n0 = mat.n
  S.updateShopFronts({ x, z })
  lines.push(JSON.stringify({ op: 'eye', x, z, arr: mat.n > n0 ? mat.last : null }))
}
for (const [x, z] of eyes) ask(x, z, true)
// the 2 m gate: no change and the eye moves 1 m (gated), then 5 m (a new list)
const [gx, gz] = eyes[0]
ask(gx, gz, true); ask(gx + 1, gz, false); ask(gx + 5, gz, false); ask(gx + 5.5, gz + 0.5, false)
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${keys.length} tiles, ${names.size} names, ${eyes.length} eyes -> ${OUT}`)
