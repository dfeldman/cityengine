/**
 * GOLDEN: src/render/paris/furniture.ts + famous-lamps.ts — every exported builder, varied args.
 * One line per case: `{case, nv, ni, hP, hN, hU, hC, hI, aff}`: FNV-1a 32 of the Float32 LE bytes of the vertex streams and Uint32 indices
 * (same hashing as golden/models.ts), `aff` the builder's affiche faces as number arrays. Constants as `{case:'const.X', v}`.
 *   npx vite-node runtime/golden/paris-furniture.ts -- [out=runtime/golden/out/paris-furniture.jsonl]
 * The C++ side (tests/paris_furniture_test.cpp) defines the SAME case list.
 */
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import * as F from '../../src/render/paris/furniture.ts'
import * as L from '../../src/render/paris/famous-lamps.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/paris-furniture.jsonl')
const fnv = (arr: ArrayLike<number>, f32: boolean): string => {
  const a = f32 ? new Float32Array(arr as number[]) : new Uint32Array(arr as number[])
  const u8 = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) }
  return (h >>> 0).toString(16).padStart(8, '0')
}
const cases: [string, (o: MeshBuilder) => void][] = []
const add = (name: string, f: (o: MeshBuilder) => void): void => { cases.push([name, f]) }

const SEEDS = [0, 1, 2, 3, 5, 7, 11, 13, 100, 12345, -3, 987654321, 4294967299]
for (const [s, full] of [[1, true], [1, false], [0.85, true], [0.8, false], [0.5, true], [1.3, true]] as const) add(`lanternParis.${s}.${full}`, (o) => F.lanternParis(o, 0.3, 2, -0.4, s, full))
add('lanternParis.default', (o) => F.lanternParis(o, 0, 0, 0))
for (const n of ['parisLamp', 'parisLampTaped', 'parisLampConsole', 'parisWallLamp', 'parisBench', 'wallaceFountain', 'horodateur', 'laPosteBox', 'plankBench'] as const) add(n, (o) => F[n](o))
for (const [shelter, seed] of [[true, 0], [true, 1], [true, 7], [false, 0], [false, 5], [false, 12], [true, 4294967299], [false, 33]] as const) add(`parisBusStop.${shelter}.${seed}`, (o) => F.parisBusStop(o, shelter, seed))
add('parisBusStop.default', (o) => F.parisBusStop(o))
for (const s of SEEDS) add(`sucette.${s}`, (o) => F.sucette(o, s))
add('sucette.default', (o) => F.sucette(o))
add('treePit.true', (o) => F.treePit(true)(o))
add('treePit.false', (o) => F.treePit(false)(o))
for (const s of SEEDS) add(`jardiniere.${s}`, (o) => F.jardiniere(o, s))
for (const s of SEEDS) add(`boxwoodPot.${s}`, (o) => F.boxwoodPot(o, s))
for (const s of SEEDS) add(`parisPanel.${s}`, (o) => F.parisPanel(o, s))
for (const s of SEEDS) add(`cafeBoard.${s}`, (o) => F.cafeBoard(o, s))
for (const s of [0, 1, 2, 3, 5, 7]) add(`stoneBench.${s}`, (o) => F.stoneBench(o, s))
add('steelBench.false', (o) => F.steelBench(o, false))
add('steelBench.true', (o) => F.steelBench(o, true))
add('steelBench.default', (o) => F.steelBench(o))
add('champsElyseesMast', (o) => L.champsElyseesMast(o))
add('marechauxMast', (o) => L.marechauxMast(o))

const lines: string[] = []
for (const [name, f] of cases) {
  const o = new MeshBuilder() as MeshBuilder & { affiches?: unknown[] }
  f(o)
  const aff = (o.affiches ?? []).map((a: any) => [a.x, a.y, a.z, a.nx, a.nz, a.hw, a.hh, a.family, a.lit, a.seed, a.k, a.kind ?? null, a.tilt ?? null])
  lines.push(JSON.stringify({ case: name, nv: o.positions.length / 3, ni: o.indices.length, hP: fnv(o.positions, true), hN: fnv(o.normals, true), hU: fnv(o.uvs, true), hC: fnv(o.colors, true), hI: fnv(o.indices, false), aff }))
}
const consts: Record<string, number> = { LN_H: F.LN_H, 'TAPED.every': F.TAPED.every, 'TAPED.hw': F.TAPED.hw, 'TAPED.hh': F.TAPED.hh, 'TAPED.y': F.TAPED.y, 'CE.h': L.CE.h, 'CE.arm': L.CE.arm, 'CE.rise': L.CE.rise, 'CE.baseR': L.CE.baseR, 'MAR.h': L.MAR.h, 'MAR.arm': L.MAR.arm }
for (const [k, v] of Object.entries(consts)) lines.push(JSON.stringify({ case: 'const.' + k, v }))
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} cases -> ${OUT}`)
