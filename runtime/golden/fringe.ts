/**
 * GOLDEN: runtime/geo/fringe.hpp <- src/render/fringe.ts (massing, asMassing, midRoads), run on every tile of a bake that has `lod: 'far'` buildings (tile.fringe).
 *
 *   npx vite-node runtime/golden/fringe.ts -- [city=cite-mini] [out=runtime/golden/out/fringe-<city>.jsonl] [full=1]
 *
 * fringe.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): facade-material.ts is replaced by stubs (the layer lookup `pageLayer` is a fixed rule that
 * both sides share: the char-code sum of the style id, even -> layer sum % 7, odd -> none, so the merged page path AND the per-style fallback run in the same tile), and the Babylon tail
 * (`new Mesh`) by a hook that hands back each mesh's MeshBuilder. The terrain is the fixed analytic HEIGHT below (also in the C++ test).
 * One JSON object per tile: { tile, a: the tile's fringe unmerged, b: merged, c: its buildings (asMassing) + fringe unmerged, d: midRoads of its edges }, each { meshes:[{name, nv, ni, sums:{P,N,U,C,I}, mesh?}] }.
 */
import { readFileSync, readdirSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { adaptTile } from '../../src/map/adapt.ts'
import { setHandOrigin } from '../../src/city/hand-looks.ts'
import { region } from '../../src/city/region.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const CITY = arg('city', 'cite-mini'), OUT = arg('out', `runtime/golden/out/fringe-${CITY}.jsonl`), FULL = arg('full', '0') === '1'
const root = resolve('.')
const dir = `public/cities/${CITY}/v3`
const index = JSON.parse(readFileSync(`${dir}/index.json`, 'utf8'))
if (index.origin) setHandOrigin(index.origin)

let src = readFileSync('src/render/fringe.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const rep = (a: string, b: string): void => { if (!src.includes(a)) throw new Error('fringe.ts changed: ' + a.slice(0, 50)); src = src.replace(a, b) }
rep(`import { facadeMaterial, facadePagesMaterial, pageLayer, KIND_WALL, PAGE_STRIDE } from '${root}/src/render/facade-material.ts'`,
  `const facadeMaterial = (): any => null, facadePagesMaterial = (): any => ({}), KIND_WALL = 0, PAGE_STRIDE = 8
const pageLayer = (_set: string, id: string): number => { let s = 0; for (const ch of id) s += ch.charCodeAt(0); return s % 2 === 0 ? s % 7 : -1 }`)
rep(`const MERGE = FRINGE_MERGE && new URLSearchParams(globalThis.location?.search ?? '').get('fringemerge') !== '0'`, `const MERGE = true`)
src = src.split('MERGE ? facadePagesMaterial').join('(globalThis as any).__merge ? facadePagesMaterial')
rep('const m = new Mesh(name, scene)', '(globalThis as any).__fr.push({ name, out })\n    continue\n    const m = new Mesh(name, scene)')
rep('if (out.triangles === 0) return []', 'if (out.triangles === 0) return []\n  ;(globalThis as any).__mid = out\n  return []')
const patched = resolve(dirname(OUT), 'fringe-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const A: any = await import(patched)

const HEIGHT = (x: number, z: number): number => 2 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const terrain: any = { heightAt: HEIGHT }
const reg = region(index.region)
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
let nMesh = 0
const rec = (name: string, m: any): any => {
  const o: any = { name, nv: m.positions.length / 3, ni: m.indices.length, sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) } }
  if (FULL || nMesh++ < 3) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
  return o
}
const run = (list: any[], merge: boolean, tag: string): any => {
  ;(globalThis as any).__merge = merge
  ;(globalThis as any).__fr = []
  A.massing(null, list, reg, terrain, '', tag)
  return { meshes: ((globalThis as any).__fr as any[]).map((q) => rec(q.name, q.out)) }
}
const lines: string[] = []
const warn = console.warn; console.warn = () => {}
for (const f of readdirSync(dir).filter((f) => /^-?\d+_-?\d+\.json$/.test(f)).sort()) {
  const raw = readFileSync(`${dir}/${f}`, 'utf8')
  if (!raw.includes('"far"')) continue
  const t = adaptTile(JSON.parse(raw), index)
  if (!t.fringe.length) continue
  const a = run(t.fringe, false, t.key)
  const b = run(t.fringe, true, t.key)
  const c = run([...t.buildings.map(A.asMassing), ...t.fringe], false, t.key)
  ;(globalThis as any).__mid = null
  A.midRoads(null, t.edges, terrain, t.key)
  const mid = (globalThis as any).__mid
  lines.push(JSON.stringify({ tile: t.key, a, b, c, d: { meshes: mid ? [rec('midroads', mid)] : [] } }))
}
console.warn = warn
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} tiles with fringe buildings -> ${OUT}`)
