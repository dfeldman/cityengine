// GOLDEN: runtime/geo/avatarkit/ride_fit.hpp (+ two_wheelers.hpp mountFor(kind, fit), hash01, riderLook) <- avatarkit src/render/two-wheeler.ts measureRideFit / mountFor and
// cityengine src/render/two-wheelers.ts variant() (the rider body baked over its ride clip after its fit is measured).
//   npx vite-node runtime/golden/ride-fit.ts   -> runtime/golden/out/ride-fit.json
// Per case (seed, wardrobe index, pose): the fit (low, hip, hand, foot) float64 bytes, the mounts of the four machines for that fit, the body's world matrix and the root's absolute
// position (the C++ assumes both are identity / zero), and the ride clip baked over 16 frames after the measure (bone matrices float32, node poses float64).
import { mkdirSync, writeFileSync } from 'node:fs'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { Avatar, RIDE_CLIPS, TWO_WHEEL_POSE, addRideClips, cloneSpec, loadClips, measureRideFit, mountFor, normalizeSpec, randomSpec } from '/Users/dfeldman/avatarkit/src/index.ts'
import { preloadAssets } from '/Users/dfeldman/avatarkit/src/body/build.ts'
import { setAssetBase } from '/Users/dfeldman/avatarkit/src/body/mhassets.ts'
import { BONES } from '/Users/dfeldman/avatarkit/src/body/rig.ts'
import { cityClothes, wardrobeFor } from '/Users/dfeldman/cityengine/src/render/crowd-baked.ts'

setAssetBase('/Users/dfeldman/avatarkit/public/mh/')
const scene = new Scene(new NullEngine())
const warn = console.warn; console.warn = () => {}
const b64 = (a: ArrayBufferView): string => Buffer.from(a.buffer, a.byteOffset, a.byteLength).toString('base64')
const FR = 16
const KINDS = ['kick', 'vespa', 'moto', 'cruiser'] as const
const nodesOf = (a: Avatar): Float64Array => {
  const o = new Float64Array(BONES.length * 4 + 3)
  BONES.forEach((b, i) => { const q = a.nodes.get(b)!.rotationQuaternion!; o.set([q.x, q.y, q.z, q.w], i * 4) })
  const h = a.nodes.get('hips')!.position
  o.set([h.x, h.y, h.z], BONES.length * 4)
  return o
}

async function fitCase(tag: string, seed: number, index: number, pose: 'stand' | 'seat' | 'moto'): Promise<any> {
  wardrobeFor('paris')
  const spec = cloneSpec(normalizeSpec(cityClothes(randomSpec(seed), seed, index)))
  await preloadAssets(spec, 'low')
  const set = addRideClips(await loadClips())
  const avatar = new Avatar(scene, spec, { quality: 'low', name: `r${tag}` })
  const clip = RIDE_CLIPS[pose]
  avatar.animator.useClips(set)
  avatar.animator.play(clip)
  for (let i = 0; i < 40; i++) avatar.update(1 / 60)
  const loop = Math.min(4, Math.max(1, (set.clips[clip]?.frames ?? 60) / set.fps))
  const meshes = avatar.getMeshes()
  const body = meshes.find((m) => m.name.endsWith('.body')) ?? meshes[0]
  const skeleton = body.skeleton!
  const fit = measureRideFit(avatar)!
  const world = body.getWorldMatrix().m
  const rootAbs = avatar.root.getAbsolutePosition()
  const identity = world.every((v: number, i: number) => v === (i % 5 === 0 ? 1 : 0)) && rootAbs.x === 0 && rootAbs.y === 0 && rootAbs.z === 0
  const fpf = (skeleton.bones.length + 1) * 16
  const data = new Float32Array(fpf * (FR + 1))
  const nodes = new Float64Array(87 * (FR + 1))
  for (let f = 0; f <= FR; f++) {
    if (f > 0) avatar.update(loop / FR)
    skeleton.prepare(true)
    data.set(skeleton.getTransformMatrices(body), f * fpf)
    nodes.set(nodesOf(avatar), f * 87)
  }
  const mounts: Record<string, string> = {}
  for (const k of KINDS) { const m = mountFor(k, fit); mounts[k] = b64(new Float64Array([...m.root.asArray(), ...m.grip.asArray(), ...m.foot.asArray()])) }
  const out = { tag, spec, pose, clip, loop, identity, fit: b64(new Float64Array([fit.low, ...fit.hip.asArray(), ...fit.hand.asArray(), ...fit.foot.asArray()])), mounts, frames: FR, mats: b64(data), nodes: b64(nodes) }
  avatar.dispose()
  return out
}

async function main(): Promise<void> {
  const cases: any[] = []
  let n = 0
  const poses = ['stand', 'seat', 'moto'] as const
  // two-wheelers.ts:134 seed = 0x2545f491 ^ Math.imul(i + 1, 0x9e3779b9), cityClothes(randomSpec(seed), seed, 3 + i); i counts the poses in order, VARIANTS 1 each; then every other pose for two of them
  for (let i = 0; i < 3; i++) for (const pose of i < 2 ? poses : [poses[i]]) {
    const seed = 0x2545f491 ^ Math.imul(i + 1, 0x9e3779b9)
    cases.push(await fitCase(`${n++}`, seed, 3 + i, pose))
  }
  // mountFor(kind, null) and the pose map, and hash01 / pick for a run of vehicle ids
  const nulls: Record<string, string> = {}
  for (const k of KINDS) { const m = mountFor(k, null); nulls[k] = b64(new Float64Array([...m.root.asArray(), ...m.grip.asArray(), ...m.foot.asArray()])) }
  const hash01 = (a: number, b: number): number => { const v = Math.sin(a * 127.1 + b * 311.7) * 43758.5453; return v - Math.floor(v) }
  const hashes: number[] = []
  for (let id = 0; id < 400; id++) for (const k of [1, 2, 3, 4, 5, 9]) hashes.push(hash01(id * 7 + 1, k))
  mkdirSync('runtime/golden/out', { recursive: true })
  writeFileSync('runtime/golden/out/ride-fit.json', JSON.stringify({ cases, nulls, pose: KINDS.map((k) => TWO_WHEEL_POSE[k]), hashes: b64(new Float64Array(hashes)) }))
  console.warn = warn
  console.log('ride fit golden:', cases.length, 'cases, identity', cases.every((c) => c.identity))
  process.exit(0)
}
main().catch((e) => { console.error(e); process.exit(1) })
