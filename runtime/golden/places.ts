// places.ts — where the TypeScript game places a city's landmarks: its own Landmarks class, given the map's buildings that
// `world_snap places CITY BUILDINGS` wrote. The builders are left out (they draw nothing here): this is about places and headings.
//   TS_REPO=$PWD CITY=san-francisco IN=buildings OUT=list vite-node --config runtime/golden/vite-node.config.mjs runtime/golden/places.ts
// Same lines as world_snap: placed, builder, name, x, z, heading, half-width, half-depth (of the footprint as fitted).
import { readFileSync, writeFileSync } from 'node:fs'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { FreeCamera } from '@babylonjs/core/Cameras/freeCamera'
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Landmarks, type LandmarkEntry } from '../../src/render/landmarks.ts'
import { PROCEDURAL } from '../../src/render/landmarks/procedural.ts'

const TS = process.env.TS_REPO!, CITY = process.env.CITY!
const read = (f: string): any => JSON.parse(readFileSync(f, 'utf8'))
const manifest = (f: string): any[] => read(`${TS}/public/landmarks/${f}`).flatMap((e: any) => e.include ? manifest(e.include) : [e])
const index = read(`${TS}/public/cities/${CITY}/v3/index.json`)
const entries: LandmarkEntry[] = manifest(CITY === 'san-francisco' ? 'san-francisco.json' : 'paris.json')
for (const k of Object.keys(PROCEDURAL)) (PROCEDURAL as any)[k] = () => {}

const scene = new Scene(new NullEngine())
scene.activeCamera = new FreeCamera('c', Vector3.Zero(), scene)
const flat = { heightAt: () => 0, rawHeightAt: () => 0 }
const pkg = { origin: index.origin ?? index.legacy.origin, landmarks: index.legacy.landmarks, seaLevel: 0, region: index.region }
console.warn = (...a) => process.stderr.write(a.join(' ') + '\n')
const lm = new Landmarks(scene, pkg as any, entries, flat as any, '')
const left = (): LandmarkEntry[] => (lm as any).pending
const builder = new Map<object, string>()   // the record of a placed entry -> its builder
const step = (lm as any).stepPlace.bind(lm)
;(lm as any).stepPlace = (f: any) => { const done = step(f); if (done && f.got.rec) builder.set(f.got.rec, f.e.procedural); return done }
for (const line of readFileSync(process.env.IN!, 'utf8').split('\n')) if (line) lm.addTile({ fringe: [], ...JSON.parse(line) })
const n = (v: number): string => v.toFixed(2)
writeFileSync(process.env.OUT!, [
  ...left().map((e) => ['waiting', e.procedural, e.name].join('\t')),
  ...lm.placed.map((p: any) => ['placed', builder.get(p), p.name, n(p.x), n(p.z), n((p.rotation * 180) / Math.PI), n(p.hx), n(p.hz)].join('\t')),
].join('\n') + '\n')
