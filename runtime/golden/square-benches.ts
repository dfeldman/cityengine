/**
 * GOLDEN: src/render/paris/square-benches.ts squareBenches on real tiles' paved areas (adaptTile), two `ok` masks (all, and a deterministic one).
 * One line per (tile, mask): {tile, mode, origin, areas: [[x,z,...],...], calls: [[fp, x, z, heading],...]} — fp = "nv:hashP" of the model's
 * built mesh (the models are anonymous closures: identified by what they draw).
 *   npx vite-node runtime/golden/square-benches.ts -- [cities=a,b] [out=runtime/golden/out/square-benches.jsonl]
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { squareBenches } from '../../src/render/paris/square-benches.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITIES = arg('cities', 'cite-mini,concorde-mini,louvre-mini,etoile-mini,marais-mini,montmartre-mini,dauphine-mini,debilly-mini,fontenoy-mini,paris-centre').split(',')
const OUT = arg('out', 'runtime/golden/out/square-benches.jsonl')
const MAXT = +arg('maxtiles', '400')
const fnv = (arr: ArrayLike<number>): string => {
  const a = new Float32Array(arr as number[]), u8 = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) }
  return (h >>> 0).toString(16).padStart(8, '0')
}
const fps = new Map<unknown, string>()
const fp = (m: (o: MeshBuilder) => void): string => {
  let s = fps.get(m)
  if (!s) { const o = new MeshBuilder(); m(o); s = `${o.positions.length / 3}:${fnv(o.positions)}`; fps.set(m, s) }
  return s
}
const lines: string[] = []
const seen = new Set<string>()
let total = 0, tiles = 0
for (const city of CITIES) {
  const dir = `public/cities/${city}/v3`
  const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
  let n = 0
  for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
    if (n >= MAXT) break
    const t = adaptTile(JSON.parse(readFileSync(`${dir}/${f}`, 'utf8')), index)
    const paved = (t.areas as unknown as { kind: string; ring: number[] }[]).filter((a) => a.kind === 'paved')
    if (!paved.length) continue
    const areas = paved.map((a) => { const r: { x: number; z: number }[] = []; for (let i = 0; i + 1 < a.ring.length; i += 2) r.push({ x: a.ring[i], z: a.ring[i + 1] }); return { ring: r } })
    const key = areas.map((a) => a.ring.map((p) => p.x + ',' + p.z).join(';')).join('|')
    if (seen.has(index.origin.lat + key)) continue
    seen.add(index.origin.lat + key); n++
    for (const [mode, ok] of [['all', () => true], ['mask', (x: number, z: number) => (Math.round(x * 3 + z * 7) & 3) !== 0]] as const) {
      const calls: unknown[] = []
      squareBenches(areas, index.origin, ok, (model, x, z, h) => { calls.push([fp(model), x, z, h]) })
      total += calls.length
      lines.push(JSON.stringify({ tile: `${city}/${f}`, mode, origin: index.origin, areas: areas.map((a) => a.ring.flatMap((p) => [p.x, p.z])), calls }))
    }
    tiles++
  }
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${tiles} tiles, ${lines.length} lines, ${total} calls, ${fps.size} model fingerprints -> ${OUT}`)
