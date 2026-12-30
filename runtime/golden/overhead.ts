/**
 * GOLDEN: runtime/geo/overhead.hpp <- src/render/overhead.ts (OverheadLines.addRails), run on every tile of a bake that has electric tram track.
 *
 *   npx vite-node runtime/golden/overhead.ts -- [city=sf-mini] [out=runtime/golden/out/overhead-<city>.jsonl] [full=1]
 *
 * overhead.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): the Babylon tail (`new Mesh`, cartoonMaterial) is replaced by a hook that hands back
 * each rail's MeshBuilder. The terrain is the fixed analytic HEIGHT below and `blocked` the analytic BLOCKED (both also in the C++ test), so the pole-shift path is exercised.
 * One JSON object per tile: { tile, rails:[{id, nv, ni, sums:{P,N,U,C,I}, mesh?}] } (sums position-weighted; mesh in full for the first 2 rails, or all with full=1).
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'sf-mini'), OUT = arg('out', `runtime/golden/out/overhead-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))

let src = readFileSync('src/render/overhead.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = 'if (out.triangles === 0) continue'
if (!src.includes(hook)) throw new Error('overhead.ts changed: hook line not found')
src = src.replace(hook, 'if (out.triangles === 0) continue\n      ;((globalThis as any).__ovOut as any[]).push({ id: r.id, out })\n      continue')
const patched = resolve(dirname(OUT), 'overhead-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const A: any = await import(patched)

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const BLOCKED = (x: number, z: number): boolean => Math.floor(x * 0.37 + z * 0.11) % 5 === 0
const ol = new A.OverheadLines(null, { heightAt: HEIGHT })
ol.blocked = BLOCKED

const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []
let nMesh = 0
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const raw = readFileSync(`${dir}/${f}`, 'utf8')
  if (!raw.includes('rail')) continue
  const t = adaptTile(JSON.parse(raw), index)
  if (!t.rails.some((r: any) => r.kind === 'tram' && !r.cable && !r.heights)) continue
  ;(globalThis as any).__ovOut = []
  ol.addRails(t.rails, t.key)
  const rails = ((globalThis as any).__ovOut as any[]).map((q) => {
    const m = q.out
    const o: any = { id: q.id, nv: m.positions.length / 3, ni: m.indices.length, sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) } }
    if (FULL || nMesh++ < 2) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
    return o
  })
  lines.push(JSON.stringify({ tile: t.key, rails }))
}
console.warn = warn
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles with tram track -> ${OUT}`)
