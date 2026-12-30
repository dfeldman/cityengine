/**
 * GOLDEN: src/render/models.ts — every exported builder, varied args (workstream J5; BUILDSTEPS-MAP.md section 8).
 * One line per case: `{case, nv, ni, hP, hN, hU, hC, hI}` (FNV-1a 32 of the Float32 LE bytes of the four vertex streams and the Uint32 indices,
 * the same hashing as tiles-sections.mjs). `full=<case>` also dumps that case's streams as JSON for diffing.
 *   npx vite-node runtime/golden/models.ts -- [out=runtime/golden/out/models.jsonl] [full=name]
 * The C++ side (tests/models_test.cpp) defines the SAME case list in the SAME order; a case present in one and not the other fails.
 */
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import * as M from '../../src/render/models.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/models.jsonl'), FULL = arg('full', '')
type Rgb = [number, number, number]
const fnv = (arr: ArrayLike<number>, f32: boolean): string => {
  const a = f32 ? new Float32Array(arr as number[]) : new Uint32Array(arr as number[])
  const u8 = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) }
  return (h >>> 0).toString(16).padStart(8, '0')
}
const cases: [string, (o: MeshBuilder) => void][] = []
const add = (name: string, f: (o: MeshBuilder) => void): void => { cases.push([name, f]) }
const C1: Rgb = [0.8, 0.3, 0.2], C2: Rgb = [0.15, 0.55, 0.7]

// primitives
add('box', (o) => M.box(o, 1, 2, 3, 0.5, 0.7, 0.9, C1))
add('box.fixed', (o) => M.box(o, -1.25, 0.5, 7, 2, 0.1, 0.3, C2, M.FIXED))
add('boxSubdivided', (o) => M.boxSubdivided(o, 0, 5, 0, 3, 0.4, 47, C1))
add('boxSubdivided.20', (o) => M.boxSubdivided(o, 10, 5, 20, 6, 0.4, 33, C2, M.BODY, 7))
add('slopedSlab', (o) => M.slopedSlab(o, 0, 5, -10, 90, (z) => 8 + 0.03 * z, 0.6, C1))
add('slopedSlab.2', (o) => M.slopedSlab(o, 2, 3, 0, 45, (z) => 3 + Math.sin(z / 9), 0.4, C2, M.FIXED, 5, 12))
add('strut.diag', (o) => M.strut(o, [0, 0, 0], [3, 2, 1], 0.2, 0.3, C1))
add('strut.vert', (o) => M.strut(o, [1, 0, 1], [1, 5, 1], 0.1, 0.1, C2, M.BODY))
add('strut.nocaps', (o) => M.strut(o, [-2, 1, 0.5], [4, 1.5, 6], 0.05, 0.07, C1, M.FIXED, false))
add('strut.short', (o) => M.strut(o, [0, 0, 0], [0, 0.00001, 0], 0.05, 0.07, C1))
add('lathe.col', (o) => M.lathe(o, 1, 2, [[0.3, 0], [0.3, 0.2], [0.18, 0.25], [0.15, 1.5], [0.2, 1.6], [0, 1.7]], 8, C1, M.FIXED, { capBottom: true }))
add('lathe.hard', (o) => M.lathe(o, 0, 0, [[0.2, 0], [0.25, 0.4], [0.1, 0.9], [0, 1]], 4, C2, M.EMIT, { phase: Math.PI / 4, hard: true }))
add('lathe.caps', (o) => M.lathe(o, -3, 4, [[0.5, 0], [0.5, 1], [0.3, 1], [0.3, 2]], 12, C1, M.FIXED, { capTop: true, capBottom: true }))
add('tube.1', (o) => M.tube(o, [[0, 0, 0], [0, 1, 0], [0.5, 1.5, 0.2], [1, 1.5, 0.5], [1.4, 1.2, 0.5]], 0.05, 6, C1))
add('tube.taper', (o) => M.tube(o, [[0, 0, 0], [0, 0.5, 0], [0, 1, 0.3], [0.2, 1.4, 0.6]], [0.1, 0.08, 0.05], 5, C2, M.EMIT))
add('wedge', (o) => M.wedge(o, 1, 1, 1, 1, 0.4, 2, 0.3, C1))
add('wheel', (o) => M.wheel(o, 0.5, 0.4, 2, 0.4, 0.1, C2))
add('wheel.8', (o) => M.wheel(o, 0, 1, 0, 1, 0.2, C1, 8))
add('prism', (o) => M.prism(o, 1, 2, 0, 3, 0.5, 8, C1))
add('prism.taper', (o) => M.prism(o, 1, 2, 0, 3, 0.5, 6, C2, M.EMIT, 0.2))
add('prism.nocap', (o) => M.prism(o, 0, 0, 1, 2, 0.4, 7, C1, M.FIXED, 0.3, false, 0.4))
add('prism.point', (o) => M.prism(o, 0, 0, 1, 2, 0.4, 6, C1, M.FIXED, 0))
add('disc', (o) => M.disc(o, 1, 2, 3, 0.4, C1))
add('disc.12', (o) => M.disc(o, 0, 0, 0, 1, C2, M.EMIT, 12))
add('slab', (o) => M.slab(o, 1, 1, 1, 0.5, 0.1, 0.8, 0.4, C1))
add('slab.0', (o) => M.slab(o, 0, 0, 0, 0.5, 0.1, 0.8, 0, C2, M.BODY))
add('member', (o) => M.member(o, 0.3, [[0, 0], [0.2, 0.4], [0.6, 0.5], [0.8, 0.1]], 0.05, 0.04, C1))
// vehicles, people
for (const n of ['car', 'bus', 'carriage', 'personBody', 'personHead', 'personHair', 'riderTorso', 'personLeg', 'personArm', 'birdWing', 'plane'] as const) add(n, (o) => (M as any)[n](o))
// street furniture
for (const n of ['wallLamp', 'lampPost', 'trafficLight', 'bench', 'guimardEntrance', 'parisEntrance', 'nycSubwayEntrance', 'ctaEntrance', 'genericEntrance', 'drinkingTap',
  'morrisColumn', 'parisBarrier', 'metroTotem', 'parisNewsstand', 'parisKiosk', 'kiosk', 'trafficLightParis'] as const) add(n, (o) => (M as any)[n](o))
add('hydrant', (o) => M.hydrant(o))
add('hydrant.paint', (o) => M.hydrant(o, [0.9, 0.8, 0.1], [0.1, 0.3, 0.8]))
add('bollard.a', (o) => M.bollard([0.2, 0.2, 0.22], 0.9)(o))
add('bollard.b', (o) => M.bollard([0.5, 0.1, 0.1], 0.6)(o))
add('trafficLightMast.3', (o) => M.trafficLightMast(3)(o))
add('trafficLightMast.9', (o) => M.trafficLightMast(9)(o))
add('trafficLightMast.1', (o) => M.trafficLightMast(1)(o))
add('hoop', (o) => M.hoop(o, 0.15, 0.75, 1, 0.82, C1))
add('hoop.z', (o) => M.hoop(o, 0, 0.6, -2, 0.9, C2, true))
for (const [i, look] of [
  { colour: C1 }, { colour: C2, bars: 0.4, step: true }, { colour: C1, basket: [0.1, 0.1, 0.1] as Rgb, bars: -0.3 }, { colour: C2, tyre: [0.3, 0.3, 0.3] as Rgb, step: true, basket: [0.5, 0.38, 0.22] as Rgb },
].entries()) add(`parkedBike.${i}`, (o) => M.parkedBike(o, 1.5, -2, 0.3 * i - 0.2, look))
add('bikeDocks', (o) => M.bikeDocks([0.3, 0.5, 0.2])(o))
add('bikeDocks.2', (o) => M.bikeDocks([0.7, 0.1, 0.1])(o))
for (const [n, s] of [[8, 1], [12, 77], [5, 123456789], [3, 4294967299]] as const) add(`velib.${n}.${s}`, (o) => M.velibStation(n, s)(o))
for (const [n, s] of [[6, 0], [10, 1], [10, 9], [4, 0x9e3779b1], [12, 5.5e9 | 0], [7, 3]] as const) add(`bikeParking.${n}.${s}`, (o) => M.bikeParking(n, s)(o))
for (const [n, s] of [[5, 1], [9, 31337], [4, 4294967295]] as const) add(`motoParking.${n}.${s}`, (o) => M.motoParking(n, s)(o))

const lines: string[] = []
for (const [name, f] of cases) {
  const o = new MeshBuilder()
  f(o)
  const r: Record<string, unknown> = { case: name, nv: o.positions.length / 3, ni: o.indices.length, hP: fnv(o.positions, true), hN: fnv(o.normals, true), hU: fnv(o.uvs, true), hC: fnv(o.colors, true), hI: fnv(o.indices, false) }
  if (FULL === name) r.full = { P: o.positions, N: o.normals, U: o.uvs, C: o.colors, I: o.indices }
  lines.push(JSON.stringify(r))
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} cases -> ${OUT}`)
