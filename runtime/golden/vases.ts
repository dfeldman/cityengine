/**
 * GOLDEN: runtime/geo/vases.hpp <- src/render/vases.ts (vase, vaseShowcase, vaseKindFor, and the Vases constructor's placement and per-cell merge).
 *
 *   npx vite-node runtime/golden/vases.ts -- [out=runtime/golden/out/vases.jsonl]
 *
 * vases.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): the Vases constructor returns where it would build its Babylon meshes,
 * handing back the per-cell MeshBuilders. One JSON object per case: { case, nv, ni, sums:{P,N,U,C,I}, mesh? }; the placement cases carry { cells:[{key,cx,cz,near,far}], positions }.
 * Terrain: the fixed analytic HEIGHT (also in tests/vases_test.cpp). The entries are public/landmarks/versailles-vases.json over versailles-mini's origin and box.
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/vases.jsonl')
const root = resolve('.')
let src = readFileSync('src/render/vases.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/$1'`)
const hook = "const mat = cartoonMaterial(scene, 'cartoonLandmark', false)"
if (!src.includes(hook)) throw new Error('vases.ts changed: hook line not found')
src = src.replace(hook, ";(globalThis as any).__vgroups = groups; return")
const patched = resolve(dirname(OUT), 'vases-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const V: any = await import(patched)

const HEIGHT = (x: number, z: number): number => 100 + 0.8 * Math.abs(((x * 0.013 + z * 0.007) % 2) - 1)
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const summary = (m: MeshBuilder, full: boolean): any => {
  const o: any = { nv: m.positions.length / 3, ni: m.indices.length, sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) } }
  if (full) o.mesh = { P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices }
  return o
}
const lines: string[] = []
const push = (o: any): void => { lines.push(JSON.stringify(o)) }

{ const m = new MeshBuilder(); V.vaseShowcase(m); push({ case: 'showcase', ...summary(m, true) }) }
let full = 0
for (const kind of ['campana', 'urn', 'handled']) for (const mat of ['marble', 'bronze', 'granite']) for (const far of [false, true]) for (const [h, turn] of [[1.6, undefined], [0.7, 0]] as const) {
  const m = new MeshBuilder()
  V.vase(m, 3.5, 12.25, -7.75, h, kind, mat, { far, turnDeg: turn })
  push({ case: `vase:${kind}:${mat}:${far ? 'far' : 'near'}:${h}`, args: [3.5, 12.25, -7.75, h, kind, mat, far, turn === undefined ? null : turn], ...summary(m, full++ < 2) })
}
for (const [name, mat] of [['Vase à décor de lierre', 'marble'], ['Vase aux anses de dauphin', 'bronze'], ['Les Douze vases', 'marble'], ['Canaux', 'granite'], ['Termes', 'marble'],
  ['Chimère', 'bronze'], ['Médaillon', 'marble'], ['Sirène', 'bronze'], ['Bélier', 'marble'], ['Sacrifice dionysiaque', 'granite'], [undefined, 'bronze'], [undefined, 'granite'], [undefined, 'marble'], ['', 'marble']] as const) {
  push({ case: 'kind', name: name ?? null, mat, kind: V.vaseKindFor(name, mat) })
}
const entries = JSON.parse(readFileSync('public/landmarks/versailles-vases.json', 'utf8'))
const origin = { lat: 48.8044, lon: 2.1269 }
const terrain: any = { heightAt: HEIGHT }
for (const [label, box] of [['all', undefined], ['box', { x0: -900, x1: -600, z0: -200, z1: 200 }]] as const) {
  ;(globalThis as any).__vgroups = null
  const v = new V.Vases(null, entries, origin, terrain, box)
  const groups: Map<string, any> = (globalThis as any).__vgroups
  const cells = [...groups].map(([key, g]) => ({ key, cx: g.cx, cz: g.cz, near: summary(g.near, false), far: summary(g.far, false) }))
  push({ case: `cells:${label}`, box: box ?? null, origin, count: v.count, positions: v.positions.map((p: any) => [p.x, p.z, p.id]), cells })
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} cases -> ${OUT}`)
