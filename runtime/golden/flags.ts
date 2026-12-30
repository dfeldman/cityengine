/**
 * GOLDEN: runtime/geo/flags.hpp <- src/render/flags.ts (flagsLayer.build: the posts and the cloth of every tile that has flagpoles).
 *
 *   npx vite-node runtime/golden/flags.ts -- [city=paris-centre] [poles=<flags/*.json names, comma separated; default: <city>,<city>-placed>] [out=runtime/golden/out/flags-<city>.jsonl] [full=1]
 *
 * flags.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): its Babylon tail (`new Mesh`, materials) is replaced by a hook
 * that hands back the two MeshBuilders. The terrain is a fixed analytic function (HEIGHT below, also in the C++ test). The city's origin gives the projection
 * (index.json), so a mini can fly another city's poles (`city=fontenoy-mini poles=paris-centre-placed`: the minis have no flag files of their own).
 * One JSON object per tile that has a pole: { tile, poles, nv, ni, cv, ci, sums:{P,N,U,C,I} (posts), csums (cloth), posts?/cloth? { P,N,U,C,I } in full (the first 2 tiles, or all with full=1) }.
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { Projection } from '../../src/city/geo.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'paris-centre'), OUT = arg('out', `runtime/golden/out/flags-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const POLES = arg('poles', `${CITY},${CITY}-placed`).split(',')
const root = resolve('.')
const index = JSON.parse(readFileSync(`public/cities/${CITY}/v3/index.json`, 'utf8'))

let src = readFileSync('src/render/flags.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = 'const out: Mesh[] = []'
if (!src.includes(hook)) throw new Error('flags.ts changed: hook line not found')
src = src.replace(hook, '(globalThis as any).__flagLast = { posts, cloth }\n      return []')
const patched = resolve(dirname(OUT), 'flags-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const F: any = await import(patched)

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }
// flagPoles(): the OSM file then the hand-placed one, each a JSON array (a missing one is none)
const poles: any[] = []
for (const n of POLES) { try { const t = readFileSync(`public/flags/${n}.json`, 'utf8'); if (t.trimStart().startsWith('[')) poles.push(...JSON.parse(t)) } catch { /* none */ } }
const pr = new Projection(index.origin)
const toLocal = (lat: number, lon: number) => pr.toLocal({ lat, lon })
const layer = F.flagsLayer(null, poles, toLocal, terrain)
const T: number = index.tile
const keys = new Map<string, [number, number]>()
for (const p of poles) { const q = toLocal(p.lat, p.lon); const tx = Math.floor(q.x / T), tz = Math.floor(q.z / T); keys.set(`${tx},${tz}`, [tx, tz]) }
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const sums = (m: any) => ({ P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) })
const full = (m: any) => ({ P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices })
const lines: string[] = []
let nMesh = 0
for (const k of [...keys.keys()].sort()) {
  const [tx, tz] = keys.get(k)!
  const rect = { x0: tx * T, z0: tz * T, x1: (tx + 1) * T, z1: (tz + 1) * T }
  ;(globalThis as any).__flagLast = null
  layer.build(false, rect)
  const last = (globalThis as any).__flagLast
  if (!last) continue
  const n = poles.filter((p, i) => { const q = toLocal(p.lat, p.lon); return q.x >= rect.x0 && q.x < rect.x1 && q.z >= rect.z0 && q.z < rect.z1 }).length
  const o: any = { tile: k, poles: n, nv: last.posts.positions.length / 3, ni: last.posts.indices.length, cv: last.cloth.positions.length / 3, ci: last.cloth.indices.length, sums: sums(last.posts), csums: sums(last.cloth) }
  if (FULL || nMesh++ < 2) { o.posts = full(last.posts); o.cloth = full(last.cloth) }
  lines.push(JSON.stringify(o))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles with flags -> ${OUT}`)
