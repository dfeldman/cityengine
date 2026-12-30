// AVATARKIT ANIMATION GOLDEN (avatarkit/src/anim/*, render/avatar.ts skeleton, cityengine src/render/crowd-baked.ts bake + merge) for the C++ port (runtime/geo/avatarkit/anim.hpp,
// crowd_baked.hpp).   npx vite-node runtime/golden/avatarkit-anim.ts      (from /Users/dfeldman/cityengine)
// Writes runtime/golden/out/avatarkit/anim.json:
//   prim[]   Babylon Vector3/Quaternion/Matrix primitives bjs.hpp uses: inputs and outputs (float64 / float32 LE bytes, base64)
//   crowd[]  per variant (spec, kind walk/run/cycle, pace): rig, BikeFit, the inverse bind matrices, the bind-pose skinning matrices, then for every baked frame the 22 skinning
//            matrices exactly as crowd-baked.ts variant() records them (33 frames), the node poses (21 quaternions + hips position), and the merged mesh (mergedVariant) buffers' FNV
//   rider[]  a rider's avatar.update() sequence: cycle at 8 crank angles (effort 0.45 / 0.15), a walk ramp from idle (the hip table's toFixed key changing), a run
import { mkdirSync, writeFileSync } from 'node:fs'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { BakedVertexAnimationManager } from '@babylonjs/core/BakedVertexAnimation/bakedVertexAnimationManager'
import { Avatar, PRESETS, loadClips, cloneSpec, normalizeSpec, randomSpec } from '/Users/dfeldman/avatarkit/src/index.ts'
import { preloadAssets } from '/Users/dfeldman/avatarkit/src/body/build.ts'
import { setAssetBase } from '/Users/dfeldman/avatarkit/src/body/mhassets.ts'
import { BONES } from '/Users/dfeldman/avatarkit/src/body/rig.ts'
import { cityClothes, mergedVariant, mergeCrowdGeometry, packRgb, wardrobeFor } from '/Users/dfeldman/cityengine/src/render/crowd-baked.ts'

setAssetBase('/Users/dfeldman/avatarkit/public/mh/')
const scene = new Scene(new NullEngine())
const warn = console.warn; console.warn = () => {}

const b64 = (a: ArrayBufferView): string => Buffer.from(a.buffer, a.byteOffset, a.byteLength).toString('base64')
function fnv(a: ArrayBufferView): number {
  const b = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < b.length; i++) { h ^= b[i]; h = Math.imul(h, 0x01000193) >>> 0 }
  return h >>> 0
}
const BAKE_SPEED = 1.35, FRAMES = 32, CYCLE_CADENCE = 70, CYCLE_SPEED = 4.2

// crowd-baked.ts strideOf (not exported): one stride of the walk, found by watching the gait phase wrap
function strideOf(avatar: Avatar, pace: number): number {
  avatar.setMotion({ mode: 'walk', speed: pace })
  avatar.animator.snap()
  for (let i = 0; i < 90; i++) avatar.update(1 / 60)
  const step = 1 / 600
  let t = 0, wraps = 0, start = 0, last = avatar.animator.gaitPhase
  while (wraps < 2 && t < 5) {
    avatar.update(step)
    t += step
    const p = avatar.animator.gaitPhase
    if (p < last) { wraps++; if (wraps === 1) start = t }
    last = p
  }
  return t - start
}
const nodesOf = (a: Avatar): Float64Array => {
  const o = new Float64Array(BONES.length * 4 + 3)
  BONES.forEach((b, i) => { const q = a.nodes.get(b)!.rotationQuaternion!; o.set([q.x, q.y, q.z, q.w], i * 4) })
  const h = a.nodes.get('hips')!.position
  o.set([h.x, h.y, h.z], BONES.length * 4)
  return o
}
const fitOf = (a: Avatar): number[] => { const f: any = a.animator.fit; const v = (p: any) => [p.x, p.y, p.z]; return [f.k, ...v(f.bb), f.crank, f.qFactor, ...v(f.hip), ...v(f.saddle), ...v(f.grip), ...v(f.wrist), f.lean, f.pelvisTilt, f.wheelRadius, f.rearZ, f.frontZ] }
const rigOf = (a: Avatar): any => ({ ...a.rig, joints: a.rig.joints })

async function crowdCase(tag: string, region: string, seed: number, index: number, kind: 'walk' | 'run' | 'cycle'): Promise<any> {
  wardrobeFor(region)
  const spec = cloneSpec(normalizeSpec(cityClothes(randomSpec(seed), seed, index)))
  spec.skin.color = '#dc9c70'; spec.hair.color = '#ffffff'
  for (const c of spec.clothes) c.color = '#ffffff'
  if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
  await preloadAssets(spec, 'low')
  const avatar = new Avatar(scene, spec, { quality: 'low', name: `c${tag}` })
  const cycle = kind === 'cycle'
  const pace = cycle ? CYCLE_SPEED : kind === 'run' ? 3.0 : BAKE_SPEED
  const meshes = avatar.getMeshes()
  const body = meshes.find((m) => m.name.endsWith('.body')) ?? meshes[0]
  const skeleton = body.skeleton!
  // the bind pose: nodes at rest, before any update
  skeleton.prepare(true)
  const bindPose = Float32Array.from(skeleton.getTransformMatrices(body))
  const invBind = new Float32Array(skeleton.bones.length * 16)
  skeleton.bones.forEach((b, i) => invBind.set(b.getAbsoluteInverseBindMatrix().m, i * 16))
  const stride = cycle ? 60 / CYCLE_CADENCE : strideOf(avatar, pace)
  const pose = (f: number): void => { if (cycle) avatar.setMotion({ mode: 'cycle', speed: pace, cadence: CYCLE_CADENCE, crank: (f / FRAMES) * Math.PI * 2, effort: 0.3 }) }
  if (cycle) {
    pose(0); avatar.animator.snap()
    for (let i = 0; i < 90; i++) { pose(i % FRAMES); avatar.update(1 / 60) }
    pose(0); avatar.update(1 / 600)
  }
  const fpf = (skeleton.bones.length + 1) * 16
  const data = new Float32Array(fpf * (FRAMES + 1))
  const nodes = new Float64Array(87 * (FRAMES + 1))
  const dt = stride / FRAMES
  for (let f = 0; f <= FRAMES; f++) {
    if (f > 0) { pose(f); avatar.update(dt) }
    skeleton.prepare(true)
    data.set(skeleton.getTransformMatrices(body), f * fpf)
    nodes.set(nodesOf(avatar), f * 87)
  }
  const rig = rigOf(avatar), fit = fitOf(avatar)
  // the merged mesh, by the game's own mergedVariant (no props; the identity bone is the skeleton's bone count)
  const manager = new BakedVertexAnimationManager(scene)
  const nb = skeleton.bones.length
  const merged = mergedVariant(scene, `m${tag}`, meshes, spec, manager, [])
  const g: any = {}
  if (merged) {
    const P = merged.getVerticesData('position')!, N = merged.getVerticesData('normal')!, C = merged.getVerticesData('color')!
    const BI = merged.getVerticesData('matricesIndices')!, BW = merged.getVerticesData('matricesWeights')!, UV = merged.getVerticesData('crowdUV')!
    const IX = Uint32Array.from(merged.getIndices()!)
    for (const [k, a] of Object.entries({ positions: P, normals: N, colours: C, boneIndices: BI, boneWeights: BW, uvs: UV, indices: IX })) g[k] = { n: (a as any).length, fnv: fnv(a as any) }
  }
  avatar.dispose()
  return { tag, region, seed, index, kind, spec, pace, stride, rig, fit, nb, invBind: b64(invBind), bindPose: b64(bindPose), mats: b64(data), nodes: b64(nodes), merged: g }
}


// crowd-baked.ts chairVariant / cafe-diners.ts variant: a kit clip baked over its loop (FR frames), the bone matrices of every frame
async function clipCase(tag: string, seed: number, index: number, clip: string, FR: number): Promise<any> {
  wardrobeFor('paris')
  const spec = cloneSpec(normalizeSpec(cityClothes(randomSpec(seed), seed, index)))
  await preloadAssets(spec, 'low')
  const set = await loadClips()
  const avatar = new Avatar(scene, spec, { quality: 'low', name: `k${tag}` })
  avatar.animator.useClips(set)
  avatar.animator.play(clip)
  for (let i = 0; i < 40; i++) avatar.update(1 / 60)
  const loop = Math.min(4, Math.max(1, (set.clips[clip]?.frames ?? 60) / set.fps))
  const meshes = avatar.getMeshes()
  const body = meshes.find((m) => m.name.endsWith('.body')) ?? meshes[0]
  const skeleton = body.skeleton!
  const fpf = (skeleton.bones.length + 1) * 16
  const data = new Float32Array(fpf * (FR + 1))
  const nodes = new Float64Array(87 * (FR + 1))
  for (let f = 0; f <= FR; f++) {
    if (f > 0) avatar.update(loop / FR)
    skeleton.prepare(true)
    data.set(skeleton.getTransformMatrices(body), f * fpf)
    nodes.set(nodesOf(avatar), f * 87)
  }
  const out = { tag, spec, clip, frames: FR, loop, mats: b64(data), nodes: b64(nodes) }
  avatar.dispose()
  return out
}

async function riderCase(tag: string, spec: any, quality: 'low' | 'medium', script: string): Promise<any> {
  spec = normalizeSpec(spec)
  await preloadAssets(spec, quality)
  const avatar = new Avatar(scene, spec, { quality, name: `r${tag}` })
  const skeleton = avatar.skeleton!
  const frames: Float32Array[] = [], nodes: Float64Array[] = [], crank: number[] = []
  const grab = (): void => {
    skeleton.prepare(true)
    frames.push(Float32Array.from(skeleton.getTransformMatrices(avatar.body!)))
    nodes.push(nodesOf(avatar)); crank.push(avatar.animator.crank)
  }
  if (script === 'cycle') {
    // rider.ts:176 (the mount), then :551 (every frame: the ride model's crank, an effort, a speed)
    avatar.setMotion({ mode: 'cycle', cadence: 0, speed: 0 }); avatar.animator.snap()
    for (let i = 0; i < 30; i++) avatar.update(1 / 60)
    for (let i = 0; i < 16; i++) {
      const c = ((i % 8) / 8) * Math.PI * 2 + (i >= 8 ? 0.3 : 0)
      const working = i % 3 !== 2
      avatar.setMotion({ mode: 'cycle', speed: 4 + 0.1 * i, crank: c, cadence: working ? 60 : 0, effort: working ? 0.45 : 0.15 })
      avatar.update(1 / 60)
      grab()
    }
  } else if (script === 'ramp') {
    // walking from a standstill to a run: the speed passes many toFixed(2) keys (the hip table is rebuilt at each)
    avatar.setMotion({ mode: 'idle', speed: 0 }); avatar.animator.snap()
    for (let i = 0; i < 20; i++) avatar.update(1 / 60)
    for (let i = 0; i < 240; i++) {
      avatar.setMotion({ mode: 'walk', speed: Math.min(3.4, i * 0.02), effort: 0.3 })
      avatar.update(1 / 60)
      if (i % 4 === 0) grab()
    }
    avatar.setMotion({ mode: 'idle', speed: 0 })
    for (let i = 0; i < 60; i++) { avatar.update(1 / 30); if (i % 6 === 0) grab() }
  } else if (script === 'run') {
    avatar.setMotion({ mode: 'run', speed: 2, effort: 0.5 })
    for (let i = 0; i < 120; i++) { avatar.update(1 / 60); if (i % 5 === 0) grab() }
  }
  const cat = (xs: ArrayBufferView[], T: any) => { const n = xs.reduce((s, a: any) => s + a.length, 0); const o = new T(n); let k = 0; for (const a of xs as any[]) { o.set(a, k); k += a.length } return o }
  const out = { tag, script, quality, spec, rig: rigOf(avatar), fit: fitOf(avatar), n: frames.length, crank, mats: b64(cat(frames, Float32Array)), nodes: b64(cat(nodes, Float64Array)) }
  avatar.dispose()
  return out
}

function prim(): any[] {
  // deterministic inputs (mulberry32), outputs from Babylon itself
  let s = 12345
  const rnd = (): number => { s = (s + 0x6d2b79f5) | 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
  const r = (a = -2, b = 2): number => a + (b - a) * rnd()
  const out: any[] = []
  for (let i = 0; i < 300; i++) {
    const v = new Vector3(r(), r(), r()), w = new Vector3(r(), r(), r())
    const qa = new Quaternion(r(), r(), r(), r()).normalize(), qb = new Quaternion(r(), r(), r(), r()).normalize()
    const axis = new Vector3(r(), r(), r()), ang = r(-7, 7), amount = rnd()
    const tmp = new Quaternion()
    const m1 = Matrix.Compose(new Vector3(1, 1, 1), qa, v), m2 = Matrix.Compose(new Vector3(1, 1, 1), qb, w)
    const mm = m1.multiply(m2), inv = new Matrix(); m1.invertToRef(inv)
    const arr = (...xs: number[]) => Float64Array.from(xs)
    const o = {
      v: b64(arr(v.x, v.y, v.z, w.x, w.y, w.z, axis.x, axis.y, axis.z, ang, amount)), qa: b64(arr(qa.x, qa.y, qa.z, qa.w, qb.x, qb.y, qb.z, qb.w)),
      cross: b64(arr(...Vector3.Cross(v, w).asArray())), norm: b64(arr(...v.normalizeToNew().asArray())), dist: b64(arr(Vector3.Distance(v, w), Vector3.Dot(v, w))),
      lerp: b64(arr(...Vector3.Lerp(v, w, amount).asArray())),
      qmul: b64(arr(...qa.multiply(qb).asArray())), qinv: b64(arr(...Quaternion.Inverse(qa).asArray())),
      qaxis: b64(arr(...Quaternion.RotationAxis(axis, ang).asArray())), qslerp: b64(arr(...Quaternion.SlerpToRef(qa, qb, amount, tmp).asArray())),
      qfrom: b64(arr(...Quaternion.FromUnitVectorsToRef(v.normalizeToNew(), w.normalizeToNew(), tmp).asArray())),
      rot: b64(arr(...v.rotateByQuaternionToRef(qa, new Vector3()).asArray())),
      compose: b64(Float32Array.from(m1.m)), mul: b64(Float32Array.from(mm.m)), inv: b64(Float32Array.from(inv.m)),
      trans: b64(Float32Array.from(Matrix.Translation(v.x, v.y, v.z).m)), qm: b64(Float32Array.from(Matrix.FromQuaternionToRef(qa, new Matrix()).m)),
    }
    out.push(o)
  }
  return out
}

// the rigid-prop branch of mergeCrowdGeometry (a bike / pram / chair: no bones, the identity bone) and the odd shapes: normals missing, a per-vertex rgba colour
function mergeCase(): any {
  let st = 99
  const rnd = (): number => { st = (st + 0x6d2b79f5) | 0; let t = Math.imul(st ^ (st >>> 15), 1 | st); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
  const f = (n: number): Float32Array => Float32Array.from({ length: n }, () => Math.fround(rnd() * 2 - 1))
  const idx = (a: number[]): Uint32Array => Uint32Array.from(a)
  const sources: any[] = [
    { positions: f(15), normals: f(15), indices: idx([0, 1, 2, 2, 3, 4]), bones: { indices: f(20), weights: f(20) }, colour: [0.3, 0.5, 0.7], shade: 0.85, part: 1, uvs: f(10) },
    { positions: f(12), normals: f(9), indices: idx([0, 1, 2, 1, 2, 3]), colour: f(16), part: 5 },
    { positions: f(6), normals: f(6), indices: idx([0, 1, 1]), colour: [0.07, 0.065, 0.06], part: 4 },
    { positions: f(9), normals: f(9), indices: idx([2, 1, 0]), bones: { indices: f(12), weights: f(12) }, colour: f(12), shade: 1, part: 0, uvs: f(4) },
  ]
  const g = mergeCrowdGeometry(sources, 21)
  const enc = (a: any) => b64(a instanceof Uint32Array || a instanceof Float32Array ? a : Float32Array.from(a))
  return {
    sources: sources.map((x) => ({ positions: enc(x.positions), normals: enc(x.normals), indices: enc(x.indices), bi: x.bones ? enc(x.bones.indices) : null, bw: x.bones ? enc(x.bones.weights) : null,
      colour: x.colour.length === 3 ? x.colour : enc(x.colour), flat: x.colour.length === 3, shade: x.shade ?? 1, hasShade: x.shade !== undefined, part: x.part, uvs: x.uvs ? enc(x.uvs) : null })),
    out: { positions: b64(g.positions), normals: b64(g.normals), colours: b64(g.colours), boneIndices: b64(g.boneIndices), boneWeights: b64(g.boneWeights), uvs: b64(g.uvs), indices: b64(g.indices) },
  }
}
const packCases = (): any[] => Array.from({ length: 60 }, (_, i) => { const a = [i / 59, (i * 7 % 60) / 59 * 1.2 - 0.1, (i * 13 % 60) / 59, 0.5 + (i % 3) * 0.1].slice(0, 3); return { in: a, out: packRgb(a[0], a[1], a[2]) } })

async function main() {
  const crowd: any[] = []
  let n = 0
  for (const [region, seed, index, kind] of [
    ['city', 1, 2, 'walk'], ['city', 2, 5, 'walk'], ['paris', 3, 3, 'walk'], ['paris', 5, 11, 'walk'], ['city', 8, 4, 'walk'], ['paris', 13, 7, 'walk'], ['paris', 21, 9, 'walk'],
    ['city', 1, 0, 'run'], ['paris', 2, 1, 'run'], ['paris', 7, 10, 'run'],
    ['city', 4, 3, 'cycle'], ['paris', 6, 6, 'cycle'], ['paris', 9, 8, 'cycle'],
  ] as const) crowd.push(await crowdCase(`${n++}`, region, seed, index, kind))
  const clips: any[] = []
  for (const [seed, index, clip, fr] of [[2, 3, 'Sitting_Idle_Loop', 16], [5, 4, 'Idle_Loop', 16], [8, 6, 'Sitting_Idle_Loop', 32], [3, 1, 'Sitting_Talking_Loop', 32]] as const) clips.push(await clipCase(`${n++}`, seed, index, clip, fr))
  const rider: any[] = []
  const sam = (PRESETS as any[])[0].spec
  for (const script of ['cycle', 'ramp', 'run']) rider.push(await riderCase(`sam-${script}`, sam, 'medium', script))
  rider.push(await riderCase('r4-cycle', randomSpec(4), 'medium', 'cycle'))
  rider.push(await riderCase('r9-ramp', randomSpec(9), 'low', 'ramp'))
  mkdirSync('runtime/golden/out/avatarkit', { recursive: true })
  writeFileSync('runtime/golden/out/avatarkit/anim.json', JSON.stringify({ prim: prim(), merge: mergeCase(), pack: packCases(), crowd, clips, rider }))
  console.warn = warn
  console.log('avatarkit anim golden:', crowd.length, 'crowd,', clips.length, 'clips,', rider.length, 'rider')
  process.exit(0)
}
main().catch((e) => { console.error(e); process.exit(1) })
