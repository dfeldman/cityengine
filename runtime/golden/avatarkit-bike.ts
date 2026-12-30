// AVATARKIT BIKE GOLDEN (avatarkit src/render/bike.ts, cityengine src/render/{crowd-baked,rider,skateboard,wheelchair}.ts prop geometry) for runtime/geo/avatarkit/bike.hpp.
//   npx vite-node runtime/golden/avatarkit-bike.ts      (from /Users/dfeldman/cityengine)
// Writes runtime/golden/out/avatarkit/bike.json:
//   prim[]    MeshBuilder tubes/torus/cylinder/sphere/box with fixed arguments: counts, array kind (Float32Array or plain Array), FNV of the float32 bytes of positions/normals, indices
//   bikes[]   per BikeFit (real avatars' fits + synthetic) and colours: every mesh of getMeshes() in order (name, parent, material, geometry hashes, world matrix at rest and after update/steer),
//             the crowd's rigid props (crowd-baked.ts MERGE_PARTS loop, as MergeSource buffers), and rider.ts mergeBike's merged parts
//   cyclists[] the crowd cycle variants' mergedVariant() with the bike as props (the whole merged mesh)
//   props[]   skateboard and wheelchair: the merged meshes' hashes
import { mkdirSync, writeFileSync } from 'node:fs'
import { NullEngine } from '@babylonjs/core/Engines/nullEngine'
import { Scene } from '@babylonjs/core/scene'
import { MeshBuilder } from '@babylonjs/core/Meshes/meshBuilder'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Matrix, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { TransformNode } from '@babylonjs/core/Meshes/transformNode'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { BakedVertexAnimationManager } from '@babylonjs/core/BakedVertexAnimation/bakedVertexAnimationManager'
import { Avatar, cloneSpec, normalizeSpec, randomSpec, Bike } from '/Users/dfeldman/avatarkit/src/index.ts'
import { preloadAssets } from '/Users/dfeldman/avatarkit/src/body/build.ts'
import { setAssetBase } from '/Users/dfeldman/avatarkit/src/body/mhassets.ts'
import { cityClothes, mergedVariant, wardrobeFor } from '/Users/dfeldman/cityengine/src/render/crowd-baked.ts'
import { buildSkateboard } from '/Users/dfeldman/cityengine/src/render/skateboard.ts'
import { buildWheelchair } from '/Users/dfeldman/cityengine/src/render/wheelchair.ts'

setAssetBase('/Users/dfeldman/avatarkit/public/mh/')
const scene = new Scene(new NullEngine())
console.warn = () => {}

const b64 = (a: ArrayBufferView): string => Buffer.from(a.buffer, a.byteOffset, a.byteLength).toString('base64')
function fnv(a: ArrayBufferView): number {
  const b = new Uint8Array(a.buffer, a.byteOffset, a.byteLength)
  let h = 0x811c9dc5
  for (let i = 0; i < b.length; i++) { h ^= b[i]; h = Math.imul(h, 0x01000193) >>> 0 }
  return h >>> 0
}
const hv = (a: ArrayLike<number>): any => { const f = Float32Array.from(a); return { n: f.length, fnv: fnv(f), head: Array.from(f.slice(0, 6)) } }
const hi = (a: ArrayLike<number>): any => { const f = Uint32Array.from(a); return { n: f.length, fnv: fnv(f) } }
const kind = (m: Mesh): any => ({ f32: m.getVerticesData('position')! instanceof Float32Array, fn: m.getVerticesData('normal')! instanceof Float32Array })
const geom = (m: Mesh): any => ({ ...kind(m), pos: hv(m.getVerticesData('position')!), nor: hv(m.getVerticesData('normal')!), idx: hi(m.getIndices()!) })
const v3 = (x: number, y: number, z: number): Vector3 => new Vector3(x, y, z)

// ---- primitives
const prim: any[] = []
const tubes: [string, number[][], number, number, number][] = [
  ['two-cap', [[0, 0, 0], [0.3, 0.5, 0.9]], 0.022, 10, Mesh.CAP_ALL],
  ['vertical', [[0, 0, 0], [0, 1, 0]], 0.01, 6, Mesh.CAP_ALL],
  ['along-x', [[-0.3, 0.2, 0], [0.4, 0.2, 0]], 0.012, 10, Mesh.CAP_ALL],
  ['along-z', [[0, 0.2, -0.3], [0, 0.2, 0.4]], 0.012, 10, Mesh.CAP_ALL],
  ['spoke', [[0, 0, 0], [0, 0.3, 0.2]], 0.0035, 4, Mesh.NO_CAP],
  ['bar', [[-0.25, 1, 0.3], [-0.2, 1, 0.3], [-0.14, 1.02, 0.28], [-0.06, 1.02, 0.3], [0.06, 1.02, 0.3], [0.14, 1.02, 0.28], [0.2, 1, 0.3], [0.25, 1, 0.3]], 0.012, 10, Mesh.CAP_ALL],
  ['bent', [[0, 0, 0], [0.1, 0.2, 0.05], [0.3, 0.3, 0.3], [0.2, 0.9, 0.5]], 0.02, 8, Mesh.CAP_ALL],
  ['dup-point', [[0, 0, 0], [0, 0, 0], [0.2, 0.1, 0.1]], 0.02, 6, Mesh.CAP_ALL],
]
for (const [id, p, r, t, cap] of tubes) {
  const m = MeshBuilder.CreateTube('t', { path: p.map((q) => v3(q[0], q[1], q[2])), radius: r, tessellation: t, cap }, scene)
  prim.push({ kind: 'tube', id, path: p, radius: r, tess: t, cap, ...geom(m) })
}
for (const [d, th, t] of [[1, 0.5, 16], [0.62, 0.036, 40], [0.5, 0.016, 28], [0.3, 0.012, 20]] as const) {
  prim.push({ kind: 'torus', d, th, tess: t, ...geom(MeshBuilder.CreateTorus('t', { diameter: d, thickness: th, tessellation: t }, scene)) })
}
for (const [d, h, t] of [[0.04, 0.1, 12], [0.19, 0.008, 28], [1, 2, 24], [0.2, 0.05, 10]] as const) {
  prim.push({ kind: 'cylinder', d, h, tess: t, ...geom(MeshBuilder.CreateCylinder('t', { diameter: d, height: h, tessellation: t }, scene)) })
}
for (const [d, s] of [[1, 12], [0.4, 8]] as const) prim.push({ kind: 'sphere', d, seg: s, ...geom(MeshBuilder.CreateSphere('t', { segments: s, diameter: d }, scene)) })
for (const [w, h, d] of [[0.09, 0.018, 0.075], [1, 1, 1], [0.21, 0.014, 0.4]] as const) prim.push({ kind: 'box', w, h, d, ...geom(MeshBuilder.CreateBox('t', { width: w, height: h, depth: d }, scene)) })

// ---- bikes
const m16 = (m: Matrix): string => b64(Float32Array.from(m.m))
const nameOf = (n: any): string => (n ? n.name : '')
function meshRecords(bike: Bike, withGeom: boolean): any[] {
  return bike.getMeshes().map((m) => {
    m.computeWorldMatrix(true)
    const o: any = { name: m.name, parent: nameOf(m.parent), mat: (m.material as StandardMaterial).name, world: m16(m.getWorldMatrix()) }
    if (withGeom) Object.assign(o, geom(m))
    return o
  })
}
// crowd-baked.ts variant()/mergedVariant() prop loop, as MergeSource buffers
function crowdSources(bike: Bike): any[] {
  bike.update(Math.PI / 2, 0)
  bike.root.computeWorldMatrix(true)
  const byMaterial = new Map<unknown, Mesh[]>()
  for (const m of bike.getMeshes()) {
    m.computeWorldMatrix(true)
    const list = byMaterial.get(m.material) ?? []
    list.push(m)
    byMaterial.set(m.material, list)
  }
  const out: any[] = []
  for (const [material, list] of byMaterial) {
    const std = material as StandardMaterial
    const part = std.name.endsWith('.frame') ? 'frame' : 'plain'
    for (const mesh of list) {
      mesh.computeWorldMatrix(true)
      const pos = Float32Array.from(mesh.getVerticesData('position')!), nor = Float32Array.from(mesh.getVerticesData('normal')!)
      const w = mesh.getWorldMatrix()
      const p = new Vector3(), q = new Vector3()
      for (let v = 0; v < pos.length; v += 3) {
        Vector3.TransformCoordinatesFromFloatsToRef(pos[v], pos[v + 1], pos[v + 2], w, p)
        Vector3.TransformNormalFromFloatsToRef(nor[v], nor[v + 1], nor[v + 2], w, q)
        q.normalize()
        pos[v] = p.x; pos[v + 1] = p.y; pos[v + 2] = p.z
        nor[v] = q.x; nor[v + 1] = q.y; nor[v + 2] = q.z
      }
      const c = std.diffuseColor
      out.push({ name: mesh.name, part, colour: [c.r, c.g, c.b], pos: hv(pos), nor: hv(nor), idx: hi(mesh.getIndices()!) })
    }
  }
  return out
}
// rider.ts mergeBike() (RIDER_PERF.mergeBike, bikeOneMaterial false), copied, recording each group as it is made
function refreshDown(n: TransformNode): void {
  const chain: TransformNode[] = []
  for (let p: any = n; p; p = p.parent) if (p instanceof TransformNode) chain.push(p)
  for (let i = chain.length - 1; i >= 0; i--) chain[i].computeWorldMatrix(true)
}
function riderParts(bike: Bike): any[] {
  const groups = new Map<TransformNode, Mesh[]>()
  for (const m of bike.getMeshes()) {
    const p = m.parent
    if (!(p instanceof TransformNode) || m.getChildren().length || !m.material) continue
    let g = groups.get(p)
    if (!g) groups.set(p, (g = []))
    g.push(m)
  }
  const out: any[] = []
  for (const [node, meshes] of groups) {
    if (meshes.length < 2) { out.push({ node: node.name, merged: false, ...geom(meshes[0]) }); continue }
    refreshDown(node)
    for (const m of meshes) m.computeWorldMatrix(true)
    meshes.sort((a, b) => a.material!.uniqueId - b.material!.uniqueId)
    const multi = new Set(meshes.map((m) => m.material)).size > 1
    const merged = Mesh.MergeMeshes(meshes, true, true, undefined, false, multi)!
    merged.bakeTransformIntoVertices(Matrix.Invert(node.getWorldMatrix()))
    out.push({ node: node.name, merged: true, ...geom(merged) })
  }
  return out
}

const fitArr = (f: any): number[] => { const v = (p: any) => [p.x, p.y, p.z]; return [f.k, ...v(f.bb), f.crank, f.qFactor, ...v(f.hip), ...v(f.saddle), ...v(f.grip), ...v(f.wrist), f.lean, f.pelvisTilt, f.wheelRadius, f.rearZ, f.frontZ] }
const fitOf = (a: number[]): any => {
  const v = (i: number) => new Vector3(a[i], a[i + 1], a[i + 2])
  return { k: a[0], bb: v(1), crank: a[4], qFactor: a[5], hip: v(6), saddle: v(9), grip: v(12), wrist: v(15), lean: a[18], pelvisTilt: a[19], wheelRadius: a[20], rearZ: a[21], frontZ: a[22] }
}
const bikes: any[] = []
const fits: number[][] = []
for (const seed of [1, 2, 3, 4, 5, 6]) {
  const spec = cloneSpec(normalizeSpec(randomSpec(seed)))
  await preloadAssets(spec, 'low')
  const avatar = new Avatar(scene, spec, { quality: 'low', name: `f${seed}` })
  fits.push(fitArr(avatar.animator.fit))
  avatar.dispose()
}
// synthetic: a child-size bike and an oversize one, from the first real fit
for (const s of [0.7, 1.15]) { const f = fits[0].slice(); for (let i = 0; i < f.length; i++) if (i !== 0 && i !== 4 && i !== 5 && i !== 18 && i !== 19) f[i] *= s; f[0] *= s; fits.push(f) }
const COLOURS: [string, string][] = [['#ff4d6d', '#ffffff'], ['#c8482f', '#f6f3ea'], ['#ffffff', '#e8e4da']]
let bi = 0
for (const f of fits) {
  const [color, accent] = COLOURS[bi % COLOURS.length]
  const mk = (): Bike => new Bike(scene, fitOf(f), { name: 'bk', color, accent })
  const rec: any = { id: bi, fit: f, color, accent }
  let bike = mk()
  rec.mats = [...new Set(bike.getMeshes().map((m) => m.material as StandardMaterial))].map((m) => ({ name: m.name, diffuse: [m.diffuseColor.r, m.diffuseColor.g, m.diffuseColor.b] }))
  rec.rest = meshRecords(bike, true)
  bike.update(1.234, 0.75); bike.update(2.5, 1.1)
  bike.steer(0.2)
  rec.posed = meshRecords(bike, false)
  bike.root.dispose()
  bike = mk()
  rec.crowd = crowdSources(bike)
  bike.root.dispose()
  bike = mk()
  rec.rider = riderParts(bike)
  bike.root.dispose()
  bikes.push(rec)
  bi++
}

// ---- cyclists: the crowd's cycle variants with their bike (crowd-baked.ts variant() + mergedVariant())
const cyclists: any[] = []
for (const [region, seed, index] of [['city', 4, 3], ['paris', 6, 6], ['paris', 9, 8]] as const) {
  wardrobeFor(region)
  const spec = cloneSpec(normalizeSpec(cityClothes(randomSpec(seed), seed, index)))
  spec.skin.color = '#dc9c70'; spec.hair.color = '#ffffff'
  for (const c of spec.clothes) c.color = '#ffffff'
  if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
  await preloadAssets(spec, 'low')
  const avatar = new Avatar(scene, spec, { quality: 'low', name: `cy${seed}` })
  const meshes = avatar.getMeshes()
  const skeleton = (meshes.find((m) => m.name.endsWith('.body')) ?? meshes[0]).skeleton!
  const bike = new Bike(scene, avatar.animator.fit, { name: `crowdBike${index}`, color: '#ffffff', accent: '#e8e4da' })
  bike.update(Math.PI / 2, 0)
  bike.root.computeWorldMatrix(true)
  const byMaterial = new Map<unknown, Mesh[]>()
  for (const m of bike.getMeshes()) { m.computeWorldMatrix(true); const l = byMaterial.get(m.material) ?? []; l.push(m); byMaterial.set(m.material, l) }
  const props: { mesh: Mesh; part: 'frame' | 'plain' }[] = []
  for (const [material, list] of byMaterial) { const part = (material as StandardMaterial).name.endsWith('.frame') ? 'frame' : 'plain'; for (const m of list) props.push({ mesh: m, part }) }
  const manager = new BakedVertexAnimationManager(scene)
  const merged = mergedVariant(scene, `cy${seed}`, meshes, spec, manager, props)!
  const g: any = {}
  for (const [k, a] of Object.entries({ positions: merged.getVerticesData('position')!, normals: merged.getVerticesData('normal')!, colours: merged.getVerticesData('color')!,
    boneIndices: merged.getVerticesData('matricesIndices')!, boneWeights: merged.getVerticesData('matricesWeights')!, uvs: merged.getVerticesData('crowdUV')!, indices: Uint32Array.from(merged.getIndices()!) }))
    g[k] = { n: (a as any).length, fnv: fnv(a as any) }
  cyclists.push({ region, seed, index, spec, fit: fitArr(avatar.animator.fit), nb: skeleton.bones.length, merged: g })
  avatar.dispose()
}

// ---- props
const props: any[] = []
const sb = buildSkateboard(scene, 'sk')!
props.push({ kind: 'skateboard', deck: { ...geom(sb.deck), name: sb.deck.name }, gear: { ...geom(sb.gear), name: sb.gear.name } })
for (const [cx, cz, feetZ] of [[0, 0, undefined], [0.05, -0.1, 0.5], [0, 0.2, 0.2]] as const) {
  const wc = buildWheelchair(scene, 'wc', cx, cz, feetZ)!
  props.push({ kind: 'wheelchair', cx, cz, feetZ: feetZ ?? null, frame: geom(wc.frame), dark: geom(wc.dark) })
}

mkdirSync('/Users/dfeldman/cityengine/runtime/golden/out/avatarkit', { recursive: true })
writeFileSync('/Users/dfeldman/cityengine/runtime/golden/out/avatarkit/bike.json', JSON.stringify({ prim, bikes, cyclists, props }))
console.log(`bike golden: ${prim.length} prims, ${bikes.length} bikes, ${cyclists.length} cyclists, ${props.length} props`)
