/**
 * GOLDEN: runtime/geo/balloons.hpp <- src/render/paris/balloons.ts (the Balloon's cycle and matrices) and its float builders (landmarks/paris/batch1/parks.ts citroenBallonFloat,
 * bugs/artworks.ts vasqueFloat).
 *
 *   npx vite-node runtime/golden/balloons.ts -- [out=runtime/golden/out/balloons.jsonl]
 *
 * balloons.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched): the Babylon Mesh is a stub and cartoonMaterial a no-op, so the real Balloon class runs
 * and its two matrix buffers (`fm` the rising part, `cm` the cable) are read after every step.
 * Lines: { kind: 'model', name, nv, ni, sums, mesh } | { kind: 'sim', id, x, z, ground, steps: [{ t, h, fm, cm }] }.
 */
import { writeFileSync, mkdirSync, readFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { citroenBallonFloat } from '../../src/render/landmarks/paris/batch1/parks.ts'
import { vasqueFloat } from '../../src/render/landmarks/paris/bugs/artworks.ts'
import { box } from '../../src/render/models.ts'
import { surfaceTag } from '../../src/render/cartoon-material.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/balloons.jsonl')
const root = resolve('.')
const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const lines: string[] = []
const model = (name: string, f: (mb: MeshBuilder) => void): void => {
  const m = new MeshBuilder(); f(m)
  lines.push(JSON.stringify({ kind: 'model', name, nv: m.positions.length / 3, ni: m.indices.length,
    sums: { P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) },
    mesh: { P: Array.from(m.positions), N: Array.from(m.normals), C: Array.from(m.colors), I: Array.from(m.indices) } }))
}
model('citroenBallonFloat', citroenBallonFloat)
model('vasqueFloat', vasqueFloat)
model('cable', (mb) => box(mb, 0, 0.5, 0, 0.04, 0.5, 0.04, [0.2, 0.2, 0.22], surfaceTag('metal')))

let src = readFileSync('src/render/paris/balloons.ts', 'utf8')
src = src.replace(/from '\.\/([^']+)'/g, `from '${root}/src/render/paris/$1'`).replace(/from '\.\.\/\.\.\/([^']+)'/g, `from '${root}/src/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/render/$1'`)
src = src.replace("import { Mesh } from '@babylonjs/core/Meshes/mesh'\n", 'class Mesh { material: any; isPickable = true; alwaysSelectAsActiveMesh = false; renderingGroupId = 0; constructor(public name: string, _s: any) {} thinInstanceSetBuffer(..._a: any[]) {} thinInstancePartialBufferUpdate(..._a: any[]) {} }\n')
src = src.replace(/import \{ cartoonMaterial, surfaceTag \} from [^\n]+\n/, "const cartoonMaterial = (..._a: any[]) => ({}); const surfaceTag = (_n: string) => 0\n")
src = src.replace('      mb.toVertexData().applyToMesh(m)\n', '')
const patched = resolve(dirname(OUT), 'balloons-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const B: any = await import(patched)
for (const [spec, x, z, g] of [[B.BALLON_DE_PARIS, 123.4, -567.8, 31.25], [B.VASQUE, -40.5, 210.25, 33.1]] as [any, number, number, number][]) {
  const b = new B.Balloon({}, x, z, g, spec)
  const steps: { t: number; h: number; fm: number[]; cm: number[] }[] = []
  const rec = (): void => { steps.push({ t: b.t, h: b.height(), fm: Array.from(b.fm), cm: Array.from(b.cm) }) }
  rec()
  // two and a half cycles in uneven steps, crossing every phase
  const dts = [0.016, 0.05, 0.5, 1, 3.3, 7, 0.016]
  for (let i = 0; steps.length < 400; i++) { b.update(dts[i % dts.length]); if (i % 3 === 0) rec() }
  lines.push(JSON.stringify({ kind: 'sim', id: spec.id, x, z, ground: g, steps }))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`balloons: 3 models, 2 sims -> ${OUT}`)
