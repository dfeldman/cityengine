/**
 * GOLDEN: runtime/geo/ferris.hpp <- src/render/sf/ferris.ts (wheelMesh, gondolaMesh, cabinMesh, legsMesh, and the wheel's pose maths toWorld / pivot / sway / update).
 *
 *   npx vite-node runtime/golden/ferris.ts -- [out=runtime/golden/out/ferris.jsonl]
 *
 * ferris.ts is a MIRROR run from a patched copy (written next to the output, src/ untouched) that also exports its private mesh builders. The pose lines run the real
 * FerrisWheel.prototype.toWorld / pivot on an object made without the constructor (it needs a Scene), at several angles.
 * One JSON per piece: { name, nv, ni, sums:{P,N,U,C,I}, mesh? (the first two, or all with full=1) } and { name:'pose', ... }.
 */
import { readFileSync, mkdirSync, writeFileSync } from 'node:fs'
import { dirname, resolve } from 'node:path'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/ferris.jsonl'), FULL = arg('full', '0') === '1'
const root = resolve('.')
let src = readFileSync('src/render/sf/ferris.ts', 'utf8')
src = src.replace(/from '\.\.\/\.\.\/([^']+)'/g, `from '${root}/src/$1'`).replace(/from '\.\.\/([^']+)'/g, `from '${root}/src/render/$1'`)
src += '\nexport { wheelMesh, cabinMesh, gondolaMesh, legsMesh, pivotOf }\n'
const patched = resolve(dirname(OUT), 'ferris-mirror.ts')
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(patched, src)
const F: any = await import(patched)

const wsum = (a: ArrayLike<number>): number => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * ((i % 97) + 1); return s }
const sums = (m: any) => ({ P: wsum(m.positions), N: wsum(m.normals), U: wsum(m.uvs), C: wsum(m.colors), I: wsum(m.indices) })
const lines: string[] = []
const pieces: [string, any][] = [
  ['skystar-wheel', F.wheelMesh(F.SKYSTAR)], ['skystar-gondola', F.gondolaMesh()],
  ['roue-wheel', F.wheelMesh(F.ROUE_DE_PARIS)], ['roue-cabin', F.cabinMesh()], ['roue-legs', F.legsMesh(F.ROUE_DE_PARIS)],
]
pieces.forEach(([name, m], k) => {
  const o: any = { name, nv: m.positions.length / 3, ni: m.indices.length, sums: sums(m) }
  if (FULL || k < 2) o.mesh = { P: Array.from(m.positions), N: Array.from(m.normals), U: Array.from(m.uvs), C: Array.from(m.colors), I: Array.from(m.indices) }
  lines.push(JSON.stringify(o))
})
for (const spec of [F.SKYSTAR, F.ROUE_DE_PARIS]) {
  const w: any = Object.create(F.FerrisWheel.prototype)
  w.W = spec; w.PIVOT = F.pivotOf(spec); w.face = spec.heading
  const V = (p: any) => [p.x, p.y, p.z]
  w.base = { x: 123.4, y: 5.6, z: -789.1 }
  const rows: number[][] = []
  for (const ang of [0, 0.7, 2.9, 5.1]) {
    w.angle = ang
    const ps: number[][] = []
    for (let i = 0; i < spec.count; i++) ps.push(V(F.FerrisWheel.prototype.pivot.call(w, i)))
    rows.push([ang, ...V(F.FerrisWheel.prototype.toWorld.call(w, 1.5, -2.5, 3.5)), ...ps.flat()])
  }
  lines.push(JSON.stringify({ name: 'pose:' + spec.id, rows }))
}
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`ferris golden: ${lines.length} lines -> ${OUT}`)
