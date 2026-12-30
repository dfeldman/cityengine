/**
 * GOLDEN: runtime/geo/clocks.hpp <- src/render/clocks.ts (clockTime, handAngles, Clocks.raise), on the real source.
 *
 *   npx vite-node runtime/golden/clocks.ts -- [out=runtime/golden/out/clocks.jsonl]
 *
 * Lines: { kind:'time', ms, tz, h, m, hour, minute } over a deterministic spread of instants (every month, both sides of each daylight-saving switch, midnight and noon) in the
 * four zones regions.json uses, and { kind:'hands', clocks:[{x,y,z,nx,nz,r,hands?}], hands:[{name, pos:[x,y,z], P:[...]}] } from Clocks.raise on a NullEngine scene (each hand's
 * mesh position and its own-frame vertices; the C++ side bakes position + vertex).
 */
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { Clocks, clockTime, handAngles } from '../../src/render/clocks.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/clocks.jsonl')
const lines: string[] = []
const ZONES = ['Europe/Paris', 'America/Los_Angeles', 'America/New_York', 'America/Chicago']
const instants: number[] = []
let seed = 99
const rnd = (): number => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return seed / 4294967296 }
for (const y of [2025, 2026, 2027]) for (let m = 0; m < 12; m++) for (const d of [1, 9, 15, 28]) instants.push(Date.UTC(y, m, d, Math.floor(rnd() * 24), Math.floor(rnd() * 60), Math.floor(rnd() * 60)))
// the switches: an hour either side of each
for (const y of [2025, 2026, 2027]) for (const [m, d] of [[2, 8], [2, 9], [2, 14], [2, 28], [2, 29], [2, 30], [9, 25], [9, 26], [9, 31], [10, 1], [10, 2], [10, 7], [10, 8]]) for (const h of [0, 1, 2, 3, 6, 7, 8, 9, 10])
  instants.push(Date.UTC(y, m, d, h, 59, 30), Date.UTC(y, m, d, h, 0, 0))
instants.push(Date.UTC(2026, 5, 1, 0, 0, 0), Date.UTC(2026, 5, 1, 12, 0, 0), Date.UTC(2026, 11, 15, 23, 59, 59))
for (const ms of instants) for (const tz of ZONES) {
  const t = clockTime(new Date(ms), tz), a = handAngles(t)
  lines.push(JSON.stringify({ kind: 'time', ms, tz, h: t.h, m: t.m, hour: a.hour, minute: a.minute }))
}

const engine = new NullEngine()
const scene = new Scene(engine)
const host = new Mesh('host', scene)
const mat = new StandardMaterial('m', scene)
const clocks = new Clocks(scene, mat, 'Europe/Paris')
const mb = new MeshBuilder()
mb.clocks.push({ x: 10.5, y: 4.2, z: -3.25, nx: 1, nz: 0, r: 0.36 }, { x: -2, y: 9, z: 7.5, nx: 0.6, nz: -0.8, r: 1.4, hands: [0.3, 0.2, 0.1] },
  { x: 0, y: 30, z: 0, nx: 0, nz: 1, r: 3.1 }, { x: 40.123, y: 5, z: 12.5, nx: -0.7071067811865476, nz: -0.7071067811865476, r: 0.36 })
clocks.raise(mb.clocks, host, 'golden')
const hands = host.getChildMeshes().map((m) => ({ name: m.name, pos: [m.position.x, m.position.y, m.position.z], P: Array.from(m.getVerticesData('position')!), N: Array.from(m.getVerticesData('normal')!), C: Array.from(m.getVerticesData('color') ?? []) }))
lines.push(JSON.stringify({ kind: 'hands', clocks: mb.clocks, hands }))
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(OUT, lines.length, 'lines')
process.exit(0)
