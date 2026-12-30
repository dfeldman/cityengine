/**
 * GOLDEN: runtime/geo/dogs.hpp <- src/render/dog-walks.ts + assetkit/dogkit (spec, rig, anim).   (stage A: no mesh)
 *
 *   npx vite-node runtime/golden/dogs.ts -- [out=runtime/golden/out/dogs.jsonl]
 *
 * The REAL DogWalks runs, unpatched, on a NullEngine scene with every breed's real geometry handed in (the worker is not there in node). MeshBuilder.CreateTube is wrapped to record each lead's path.
 * Lines: { kind:'breed', name, spec, bones } | { kind:'in', i, rider, drawn, walkers } | { kind:'frame', i, n, dogs }.
 */
import { writeFileSync, mkdirSync } from 'node:fs'
import { dirname, resolve } from 'node:path'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { MeshBuilder } from '@babylonjs/core/Meshes/meshBuilder'
import { PARAMS, buildDogGeometry } from 'dogkit'
import { DogWalks } from '../../src/render/dog-walks.ts'

const arg = (k: string, d: string): string => process.argv.find((a) => a.startsWith(k + '='))?.slice(k.length + 1) ?? d
const OUT = arg('out', 'runtime/golden/out/dogs.jsonl')
const lines: string[] = []
const emit = (o: unknown) => lines.push(JSON.stringify(o))

const engine = new NullEngine()
const scene = new Scene(engine)
const paths = new Map<string, number[]>()
const origTube = MeshBuilder.CreateTube
;(MeshBuilder as any).CreateTube = (name: string, opts: any, sc: any) => {
  if (opts.instance) paths.set(opts.instance.name, opts.path.flatMap((p: any) => [p.x, p.y, p.z]))
  return origTube.call(MeshBuilder, name, opts, sc)
}
const origWarn = console.warn
console.warn = () => {}
const walks: any = new DogWalks(scene, 'paris')
console.warn = origWarn

// ---- every breed (the roster and the mutts): its spec and the rig's bones (ears.ts's chains are not ported yet: ear bones skipped)
for (const b of walks.breeds) {
  b.geometry = buildDogGeometry(b.spec, { quality: 'low' })
  emit({
    kind: 'breed', name: b.name, w: b.weights, spec: [b.spec.seed, ...PARAMS.map((q) => (b.spec as any)[q.key])],
    bones: b.geometry.bones.filter((x: any) => !x.name.startsWith('ear')).map((x: any) => [x.name, x.parent, ...x.position]),
  })
}

// ---- a street of dog walkers, a rider passing through them (so dogs grow in, leave, and come back from the pool)
let seedState = 12345
const rnd = () => { seedState = (Math.imul(seedState, 1664525) + 1013904223) | 0; return (seedState >>> 0) / 4294967296 }
interface W { id: number; at: { x: number; z: number }; heading: number; height: number; speed: number; turn: number; dog?: { seed: number; side: 1 | -1; across: number }; dogAt?: { x: number; z: number }; dogLead?: number; y?: number; park?: boolean; level?: number; front: boolean }
const W_N = 34
const ws: W[] = []
for (let i = 0; i < W_N; i++) {
  const a = rnd() * Math.PI * 2, r = 4 + rnd() * 110
  ws.push({
    id: 100 + i * 3, at: { x: Math.cos(a) * r, z: Math.sin(a) * r }, heading: rnd() * Math.PI * 2, height: 0.85 + rnd() * 0.3, speed: i % 7 === 3 ? 0 : 0.7 + rnd() * 1.1, turn: (rnd() - 0.5) * 0.4,
    dog: i % 9 === 8 ? undefined : { seed: Math.floor(rnd() * 100000), side: rnd() < 0.5 ? 1 : -1, across: 0 }, front: i % 5 === 1, y: i % 11 === 4 ? 3.2 : undefined, park: i % 6 === 5, level: i % 8 === 2 ? 9 : undefined,
  })
}
const terrain: any = { heightAt: (x: number, z: number) => 1.5 + 0.4 * Math.sin(x * 0.07), rawHeightAt: (x: number, z: number) => 2 + 0.3 * Math.cos(z * 0.05) }
const FRAMES = 540, DT = 1 / 30
for (let i = 0; i < FRAMES; i++) {
  const rider = { x: -60 + i * 0.3 * 2.2, z: 10 * Math.sin(i * 0.02) }
  for (const w of ws) {
    w.heading += w.turn * DT
    w.at.x += Math.sin(w.heading) * w.speed * DT; w.at.z += Math.cos(w.heading) * w.speed * DT
    if (w.dog) {
      const rx = Math.cos(w.heading), rz = -Math.sin(w.heading)
      w.dogAt = w.front ? { x: w.at.x, z: w.at.z } : { x: w.at.x + rx * w.dog.side * 0.9, z: w.at.z + rz * w.dog.side * 0.9 }
      w.dogLead = w.front ? 0.8 : 0
    }
  }
  const drawn = i % 90 > 60 ? new Set(ws.filter((w) => w.id % 2 === 0).map((w) => w.id)) : undefined
  const dt = i === 200 ? 0 : DT
  emit({
    kind: 'in', i, dt, rider: [rider.x, rider.z], drawn: drawn ? [...drawn] : null,
    walkers: ws.map((w) => [w.id, w.at.x, w.at.z, w.heading, w.height, w.y ?? null, w.park ? 1 : 0, w.level ?? null, w.dog ? 1 : 0, w.dog?.seed ?? 0, w.dog?.side ?? 1, w.dogAt ? 1 : 0, w.dogAt?.x ?? 0, w.dogAt?.z ?? 0, w.dogLead ?? null]),
  })
  walks.update(dt, ws.map((w) => ({ ...w, at: { ...w.at } })), rider, terrain, drawn)
  if (i % 3 === 0) {
    const dogs: unknown[] = []
    for (const w of ws) {
      const where = walks.where(w.id)
      if (!where) continue
      const k = walks.walking.get(w.id)
      dogs.push({ id: w.id, x: where.x, z: where.z, heading: where.heading, hand: where.hand, lead: k.lead, path: paths.get(`leash.${w.id}`), breed: k.breed.name })
    }
    emit({ kind: 'frame', i, n: walks.drawnCount, dogs })
  }
}
mkdirSync(dirname(resolve(OUT)), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log('wrote', lines.length, 'lines to', OUT)
process.exit(0)
