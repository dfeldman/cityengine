/**
 * GOLDEN: src/render/sf/street-lights.ts, src/render/us-furniture.ts, src/render/signal-models.ts (+ lamps.ts signalLamps) — every exported builder,
 * varied args. One line per case: `{case, nv, ni, hP, hN, hU, hC, hI, aff}` (FNV-1a 32 of the Float32 LE bytes of the vertex streams and the Uint32 indices;
 * aff = the builder's affiche faces); signal cases `sig|style|half|reach` carry the chosen model's name and mesh hashes, signalFor's lamps and signalLamps's list.
 *   npx vite-node runtime/golden/us-furniture.ts -- [out=runtime/golden/out/us-furniture.jsonl]
 * The C++ side (tests/us_furniture_test.cpp) defines the SAME case list.
 */
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { LAMP_LIGHTS } from '../../src/render/models.ts'
import * as SL from '../../src/render/sf/street-lights.ts'
import * as US from '../../src/render/us-furniture.ts'
import * as SG from '../../src/render/signal-models.ts'
import { signalLamps } from '../../src/render/lamps.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/us-furniture.jsonl')
const fnv = (arr: ArrayLike<number>, f32: boolean): string => {
  const a = f32 ? new Float32Array(arr as number[]) : new Uint32Array(arr as number[])
  const u8 = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 0x01000193) }
  return (h >>> 0).toString(16).padStart(8, '0')
}
const hashes = (o: MeshBuilder): Record<string, unknown> => ({ nv: o.positions.length / 3, ni: o.indices.length, hP: fnv(o.positions, true), hN: fnv(o.normals, true), hU: fnv(o.uvs, true), hC: fnv(o.colors, true), hI: fnv(o.indices, false) })
const faces = (o: MeshBuilder): unknown[] => (o as any).affiches.map((f: any) => [f.x, f.y, f.z, f.nx, f.nz, f.hw, f.hh, f.family, f.lit, f.seed, f.k, f.tilt ?? null, f.kind ?? null])

const lines: string[] = []
const add = (name: string, f: (o: MeshBuilder) => unknown): void => {
  const o = new MeshBuilder()
  const ret = f(o)
  const r: Record<string, unknown> = { case: name, ...hashes(o), aff: faces(o) }
  if (ret !== undefined) r.ret = ret
  lines.push(JSON.stringify(r))
}

// ---- street-lights ----
for (const a of [[0, 0, 0, 1], [1.5, 8, -0.3, 1.2], [-2, 5, 1, 0.7], [0.4, 9.1, 0.2]] as const) add(`cobraHead.${a.join(',')}`, (o) => SL.cobraHead(o, a[0], a[1], a[2], a[3]))
add('cobraHead.default', (o) => SL.cobraHead(o, 3, 4, 5))
add('cobraHeadArm', (o) => SL.cobraHeadArm(o))
add('sfConcreteLight', (o) => SL.sfConcreteLight(o))
add('sfSteelLight', (o) => SL.sfSteelLight(o))
add('dragonLamp', (o) => SL.dragonLamp(o))
lines.push(JSON.stringify({ case: 'consts.lights', COBRA: SL.COBRA_ON_POLE_LIGHT, CONC: SL.SF_CONCRETE_LIGHT, STEEL: SL.SF_STEEL_LIGHT,
  lamps: { sfConcreteLight: LAMP_LIGHTS.get(SL.sfConcreteLight), sfSteelLight: LAMP_LIGHTS.get(SL.sfSteelLight), dragonLamp: LAMP_LIGHTS.get(SL.dragonLamp), pathOfGold: LAMP_LIGHTS.get(US.pathOfGold),
    stopSign: LAMP_LIGHTS.get(US.stopSign) ?? null, sfPost: LAMP_LIGHTS.get(SG.sfPost) ?? null } }))

// ---- us-furniture ----
for (const n of ['stopSign', 'muniStop', 'plainStop', 'uspsBox', 'sfFireAlarmBox', 'nycFireAlarmBox', 'parkingMeter', 'pathOfGold', 'mapKiosk'] as const) add(n, (o) => (US as any)[n](o))
const SEEDS = [0, 1, 2, 3, 7, 42, 99, 12345, -5, 4294967297, 1e9]
for (const s of [0, 1, 77, 4242]) add(`busShelter.${s}`, (o) => US.busShelter(o, s))
add('busShelter.default', (o) => US.busShelter(o))
for (const s of [0, 5, 123, 98765]) add(`billboard.${s}`, (o) => US.billboard(o, s))
for (const s of SEEDS) add(`newsRacks.${s}`, (o) => US.newsRacks(o, s))
add('newsRacks.default', (o) => US.newsRacks(o))
for (const s of [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 100, 12345, -4, -7, -9, 4294967296, 4294967301]) add(`utilityPole.${s}`, (o) => US.utilityPole(o, s))
add('utilityPole.default', (o) => US.utilityPole(o))
for (const s of [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 77, 31337]) add(`bikeRack.${s}`, (o) => US.bikeRack(o, s))
for (const s of [0, 3, 99, 12345]) add(`tripleBin.${s}`, (o) => US.tripleBin(o, s))
for (const s of [0, 1, 9, 555]) add(`posterBoard.${s}`, (o) => US.posterBoard(o, s))
for (const s of [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 77, 31337]) add(`cafeSet.${s}`, (o) => US.cafeSet(o, s))
for (const s of [0, 1, 2, 3, 4, 77, 31337]) add(`planterBox.${s}`, (o) => US.planterBox(o, s))

// ---- signal-models ----
add('sfPost', (o) => SG.sfPost(o))
add('parisSignal', (o) => SG.parisSignal(o))
for (const r of [0, 1, 2, 3, 6, 9, 14, 20.5]) add(`sfMast.${r}`, (o) => SG.sfMast(r)(o))
const STYLES: (string | undefined)[] = ['mastArm', 'paris', 'other', '', undefined]
const HALVES = [2, 5.4, 5.5, 6, 9, 14], REACHES = [3, 6, 9, 14, 1, 5.5]
for (const st of STYLES) for (const h of HALVES) for (const r of REACHES) {
  const own = SG.signalFor(st, h, r)
  let model: string | null = null, mh: unknown = null
  if (own) {
    model = own.model === SG.sfPost ? 'sfPost' : own.model === SG.parisSignal ? 'parisSignal' : 'sfMast'
    const m = new MeshBuilder(); own.model(m); mh = hashes(m)
  }
  lines.push(JSON.stringify({ case: `sig|${st ?? 'undefined'}|${h}|${r}`, model, mh, lamps: own ? own.lamps : null, sl: signalLamps(st, h, r) }))
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} cases -> ${OUT}`)
