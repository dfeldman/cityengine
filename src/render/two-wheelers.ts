/**
 * THE TRAFFIC'S TWO-WHEELERS (sim/two-wheelers.ts): kick scooters, vespa-style step-throughs and motorcycles, each
 * with an avatar-kit rider. render/street-fleet.ts hands over every vehicle with a `ride` instead of giving it a car.
 *
 *  - The machines are procedural (render/models.ts parts), one thin-instanced mesh per type, painted per vehicle.
 *  - The poses, the fit and the machines are avatarkit's (anim/ride.ts `addRideClips`, render/two-wheeler.ts): a standing
 *    scooter pose and the seated `Driving_Loop`; the posed body is measured and the deck, seat and bars are built where
 *    its feet, hips and hands land. avatarkit gives the machine as boxes, struts and wheels; here they become one
 *    render/models.ts mesh per type in the cartoon material, thin-instanced and painted per vehicle.
 *  - The riders are cable-riders' machinery: a few low-quality kit bodies per pose, baked with VertexAnimationBaker
 *    and thin-instanced with each rider's own colours.
 */
import { quietBuild, sharedGeometry } from './avatar-geometry.ts'
import { Avatar, RIDE_CLIPS, TWO_WHEEL_POSE, addRideClips, cloneSpec, loadClips, measureRideFit, mountFor, normalizeSpec,
  randomSpec, twoWheelerParts, type AvatarSpec, type ClipSet, type Mount, type PartRole, type RideFit, type RidePose } from 'avatarkit'
import { BakedVertexAnimationManager } from '@babylonjs/core/BakedVertexAnimation/bakedVertexAnimationManager'
import { VertexAnimationBaker } from '@babylonjs/core/BakedVertexAnimation/vertexAnimationBaker'
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { Scene } from '@babylonjs/core/scene'
import { BASE_SKIN, cityClothes, instancedParts, peopleLights, type Part } from './crowd-baked.ts'
import { MeshBuilder } from './buildings.ts'
import { BODY, FIXED, box, strut, tube, wheel, type Rgb } from './models.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import { nearLevel } from '../city/terrain.ts'
import { initAssets } from '../assets.ts'
import type { Vehicle } from '../sim/traffic.ts'
import { TWO_SIZE, TWO_WHEELS, type TwoWheel } from '../sim/two-wheelers.ts'

// ---- tunables ----
/** two-wheelers further than this from the camera are not drawn (people are small; the traffic ends ~230 m out). 2026-12-08 (docs/PERF-PLAN.md phase 3): 200 → 120 */
const RANGE = 120
/** kit bodies per pose: each is ~5 draw calls. 2026-12-08 (phase 3): 2 → 1, the riders' own colours still vary per vehicle */
const VARIANTS: Record<Pose, number> = { stand: 1, seat: 1, moto: 1 }
const FRAMES = 16
/** lean into a turn: roll = LEAN · speed · turn rate / g, at most LEAN_MAX */
const LEAN = 0.7
const LEAN_MAX = 0.25
/** paints per type, by vehicle id */
const PAINT: Record<TwoWheel, Rgb[]> = {
  kick: [[0.12, 0.12, 0.13], [0.2, 0.6, 0.35], [0.85, 0.85, 0.82], [0.9, 0.35, 0.1]],
  vespa: [[0.62, 0.82, 0.72], [0.85, 0.1, 0.1], [0.94, 0.92, 0.86], [0.2, 0.3, 0.55], [0.14, 0.14, 0.15], [0.95, 0.75, 0.2]],
  moto: [[0.1, 0.1, 0.11], [0.7, 0.08, 0.08], [0.2, 0.25, 0.5], [0.55, 0.56, 0.58], [0.9, 0.5, 0.1]],
  cruiser: [[0.08, 0.08, 0.09], [0.45, 0.06, 0.08], [0.85, 0.85, 0.83], [0.12, 0.18, 0.3], [0.35, 0.36, 0.38]],
}
// the riders' colours (cable-riders')
const SKINS: Rgb[] = [[0.96, 0.8, 0.69], [0.92, 0.72, 0.58], [0.82, 0.6, 0.45], [0.66, 0.45, 0.32], [0.48, 0.32, 0.22], [0.36, 0.23, 0.16]]
const HAIRS: Rgb[] = [[0.1, 0.08, 0.07], [0.24, 0.16, 0.1], [0.45, 0.32, 0.2], [0.75, 0.6, 0.38], [0.55, 0.25, 0.12], [0.6, 0.6, 0.6]]
const TOPS: Rgb[] = [[0.8, 0.2, 0.2], [0.2, 0.35, 0.7], [0.95, 0.85, 0.3], [0.92, 0.92, 0.92], [0.15, 0.15, 0.18], [0.3, 0.6, 0.35], [0.55, 0.4, 0.3], [0.9, 0.55, 0.2]]
const BOTTOMS: Rgb[] = [[0.18, 0.22, 0.35], [0.12, 0.12, 0.14], [0.55, 0.5, 0.42], [0.3, 0.3, 0.32]]

type Pose = RidePose
const POSE = TWO_WHEEL_POSE
interface Variant { meshes: { mesh: Mesh; part: Part }[]; manager: BakedVertexAnimationManager; fps: number; pose: Pose; fit: RideFit }

const hash01 = (a: number, b: number): number => { const v = Math.sin(a * 127.1 + b * 311.7) * 43758.5453; return v - Math.floor(v) }
const pick = <T>(list: readonly T[], h: number): T => list[Math.floor(h * list.length) % list.length]

class Pool {
  readonly mesh: Mesh
  private readonly matrices: Float32Array
  private readonly colours: Float32Array
  private used = 0
  constructor(scene: Scene, name: string, data: MeshBuilder, capacity: number) {
    this.mesh = new Mesh(name, scene)
    data.toVertexData().applyToMesh(this.mesh)
    this.mesh.material = cartoonMaterial(scene)
    this.mesh.isPickable = false
    this.mesh.alwaysSelectAsActiveMesh = true
    this.mesh.renderingGroupId = 3
    this.mesh.setEnabled(false)
    this.matrices = new Float32Array(capacity * 16)
    this.colours = new Float32Array(capacity * 4)
    this.mesh.thinInstanceSetBuffer('matrix', this.matrices, 16, false)
    this.mesh.thinInstanceSetBuffer('instColor', this.colours, 4, false)
    this.mesh.thinInstanceCount = 0
  }
  begin(): void { this.used = 0 }
  push(m: Matrix, c: Rgb): boolean {
    if ((this.used + 1) * 16 > this.matrices.length) return false
    m.copyToArray(this.matrices, this.used * 16)
    this.colours.set([c[0], c[1], c[2], 1], this.used * 4)
    this.used++
    return true
  }
  end(): void {
    // (an empty thin-instanced mesh is drawn once with garbage instance attributes: switched off instead)
    this.mesh.setEnabled(this.used > 0)
    this.mesh.thinInstanceCount = this.used
    if (!this.used) return
    this.mesh.thinInstancePartialBufferUpdate('matrix', this.used, 0)
    this.mesh.thinInstancePartialBufferUpdate('instColor', this.used, 0)
  }
}

const ROLE: Record<PartRole, { c: Rgb; tag: number }> = {
  paint: { c: [1, 1, 1], tag: BODY }, dark: { c: [0.16, 0.16, 0.17], tag: FIXED },
  tyre: { c: [0.07, 0.07, 0.08], tag: FIXED }, alloy: { c: [0.62, 0.63, 0.65], tag: FIXED },
  lamp: { c: [1, 0.96, 0.82], tag: FIXED }, glass: { c: [0.32, 0.38, 0.42], tag: FIXED },
}

/** avatarkit's machine as one mesh: its boxes, struts and wheels in render/models.ts parts */
function machine(w: TwoWheel, mount: Mount): MeshBuilder {
  const o = new MeshBuilder()
  for (const p of twoWheelerParts(w, mount)) {
    const { c, tag } = ROLE[p.role]
    if (p.shape === 'box') box(o, ...p.centre, ...p.half, c, tag)
    else if (p.shape === 'strut') strut(o, p.a, p.b, p.w, p.h, c, tag)
    else if (p.shape === 'tube') tube(o, p.path, p.r, p.sides, c, tag)
    else wheel(o, ...p.centre, p.r, p.halfWidth, c, p.segments)
  }
  return o
}

export class TwoWheelers {
  private readonly scene: Scene
  private readonly variants: Variant[] = []
  private readonly pools = new Map<TwoWheel, Pool>()
  private readonly mounts = new Map<TwoWheel, Mount>()
  private readonly roots = new Map<string, Vector3>()
  /** per vehicle: its last heading and its lean (exposed for probes as globalThis.__twoWheelers) */
  readonly lean = new Map<number, { heading: number; roll: number; seen: number }>()
  private time = 0
  private frame = 0
  private buf: { cap: number; matrices: Float32Array; settings: Float32Array; colours: Record<Part, Float32Array> }[] = []
  readonly ready: Promise<void>

  constructor(scene: Scene) {
    this.scene = scene
    ;(globalThis as unknown as { __twoWheelers?: unknown }).__twoWheelers = this
    this.ready = this.build().catch((e) => console.warn('two-wheelers', e instanceof Error ? e.message : String(e)))
  }

  private async build(): Promise<void> {
    const set = addRideClips(await loadClips())
    let i = 0
    for (const pose of ['stand', 'seat', 'moto'] as Pose[]) {
      for (let k = 0; k < VARIANTS[pose]; k++, i++) {
        try {
          const seed = 0x2545f491 ^ Math.imul(i + 1, 0x9e3779b9)
          const v = await this.variant(cityClothes(randomSpec(seed), seed, 3 + i), i, pose, set)
          if (v) this.variants.push(v)
        } catch (e) {
          console.warn('two-wheel rider', i, e instanceof Error ? e.message : String(e))
        }
      }
    }
    // the machines, fitted to the first body of each pose
    for (const w of TWO_WHEELS) {
      const fit = this.variants.find((v) => v.pose === POSE[w])?.fit ?? null
      const mount = mountFor(w, fit)
      this.mounts.set(w, mount)
      this.pools.set(w, new Pool(this.scene, `twoWheel:${w}`, machine(w, mount), 96))
    }
    ;(globalThis as unknown as { __twoWheelFit?: unknown }).__twoWheelFit = this.variants.map((v) => ({ pose: v.pose, low: v.fit.low, hip: v.fit.hip.asArray(), hand: v.fit.hand.asArray() }))
  }

  private async variant(seedSpec: AvatarSpec, index: number, pose: Pose, set: ClipSet): Promise<Variant | null> {
    const spec = cloneSpec(normalizeSpec(seedSpec))
    spec.skin.color = '#dc9c70'
    spec.hair.color = '#ffffff'
    for (const c of spec.clothes) c.color = '#ffffff'
    if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
    await initAssets()
    const geometry = await sharedGeometry().request(spec, 'low')
    if (!geometry) return null
    const avatar = quietBuild(this.scene, () => new Avatar(this.scene, spec, { geometry, quality: 'low', name: `twoWheelRider${index}` }))
    avatar.root.setEnabled(false)
    await avatar.whenReady()
    const clip = RIDE_CLIPS[pose]
    avatar.animator.useClips(set)
    avatar.animator.play(clip)
    for (let i = 0; i < 40; i++) avatar.update(1 / 60)
    const loop = Math.min(4, Math.max(1, (set.clips[clip]?.frames ?? 60) / set.fps))
    const meshes = avatar.getMeshes()
    const body = meshes.find((m) => m.name.endsWith('.body')) ?? meshes[0]
    const skeleton = body.skeleton
    if (!skeleton) return null
    const floatsPerFrame = (skeleton.bones.length + 1) * 16
    const data = new Float32Array(floatsPerFrame * (FRAMES + 1))
    const nodes = avatar.root.getChildTransformNodes(false)
    // the body measured as posed (feet, hips, wrists), before the bake runs the clip on
    const fit = measureRideFit(avatar)
    if (!fit) return null
    for (let f = 0; f <= FRAMES; f++) {
      if (f > 0) avatar.update(loop / FRAMES)
      avatar.root.computeWorldMatrix(true)
      for (const n of nodes) n.computeWorldMatrix(true)
      for (const m of meshes) m.computeWorldMatrix(true)
      skeleton.prepare(true)
      data.set(skeleton.getTransformMatrices(body), f * floatsPerFrame)
    }
    const manager = new BakedVertexAnimationManager(this.scene)
    manager.texture = new VertexAnimationBaker(this.scene, body).textureFromBakedVertexData(data)
    const parts = instancedParts(this.scene, meshes, spec, manager).map(({ mesh, part }) => ({ mesh, part }))
    peopleLights(this.scene)
    avatar.root.position.setAll(0)
    avatar.root.rotationQuaternion = Quaternion.Identity()
    avatar.root.setEnabled(true)
    for (const { mesh } of parts) mesh.setEnabled(false)
    return { meshes: parts, manager, fps: FRAMES / loop, pose, fit }
  }

  /**
   * Every frame: the two-wheelers among the traffic (`rides`), on `groundAt`, each with its rider; `shadow` as
   * StreetFleet's.
   */
  update(dt: number, rides: readonly Vehicle[], groundAt: (x: number, z: number) => number,
         shadow: (at: { x: number; z: number }, heading: number, long: number, wide: number, tall: number) => void): void {
    this.time += dt
    this.frame++
    if (!this.pools.size) return
    const cam = this.scene.activeCamera?.globalPosition
    for (const p of this.pools.values()) p.begin()
    const groups: { m: Matrix; seed: number }[][] = this.variants.map(() => [])
    const byPose: Record<Pose, number[]> = { stand: [], seat: [], moto: [] }
    this.variants.forEach((v, i) => byPose[v.pose].push(i))
    const one = new Vector3(1, 1, 1)
    for (const v of rides) {
      const w = v.ride!
      if (cam && Math.hypot(v.at.x - cam.x, v.at.z - cam.z) > RANGE) continue
      const size = TWO_SIZE[w]
      const fx = Math.sin(v.heading), fz = Math.cos(v.heading)
      const g = (x: number, z: number): number => nearLevel(groundAt(x, z), v.level)
      let y: number, pitch: number
      if (v.y !== undefined) { y = v.y; pitch = -Math.atan(v.slope ?? 0) }
      else {
        const h = size.len / 2
        const gb = g(v.at.x - fx * h, v.at.z - fz * h), gf = g(v.at.x + fx * h, v.at.z + fz * h)
        y = (gb + gf) / 2
        pitch = -Math.atan2(gf - gb, size.len)
      }
      // leaning into the turn, from the heading's change frame to frame (smoothed)
      let t = this.lean.get(v.id)
      if (!t) { t = { heading: v.heading, roll: 0, seen: 0 }; this.lean.set(v.id, t) }
      let dh = v.heading - t.heading
      while (dh > Math.PI) dh -= Math.PI * 2
      while (dh < -Math.PI) dh += Math.PI * 2
      const want = dt > 0 && Math.abs(dh) < 0.5 ? Math.max(-LEAN_MAX, Math.min(LEAN_MAX, -LEAN * v.speed * (dh / dt) / 9.8)) : 0
      t.roll += (want - t.roll) * Math.min(1, dt * 4)
      t.heading = v.heading
      t.seen = this.frame
      const m = Matrix.Compose(one, Quaternion.RotationYawPitchRoll(v.heading, pitch, t.roll), new Vector3(v.at.x, y, v.at.z))
      const pool = this.pools.get(w)!
      if (!pool.push(m, pick(PAINT[w], hash01(v.id, 5)))) continue
      shadow(v.at, v.heading, size.len, size.wid * 0.8, 1.5)
      // the rider: from the vehicle's id, one of its pose's bodies
      const list = byPose[POSE[w]]
      if (!list.length) continue
      const vi = list[Math.floor(hash01(v.id, 9) * list.length) % list.length]
      // (each body sits by its own measure: hips on the seat, feet on the deck; the bars are fitted to the first)
      const key = `${vi}:${w}`
      let root = this.roots.get(key)
      if (!root) { root = mountFor(w, this.variants[vi].fit).root; this.roots.set(key, root) }
      groups[vi].push({ m: Matrix.Translation(root.x, root.y, root.z).multiply(m), seed: v.id })
    }
    for (const p of this.pools.values()) p.end()
    for (const [id, t] of this.lean) if (t.seen !== this.frame) this.lean.delete(id)

    this.variants.forEach((v, vi) => {
      v.manager.time = this.time
      const list = groups[vi]
      const n = list.length
      if (!this.buf[vi] || this.buf[vi].cap < n) {
        let cap = 16
        while (cap < n) cap *= 2
        this.buf[vi] = { cap, matrices: new Float32Array(cap * 16), settings: new Float32Array(cap * 4), colours: {
          skin: new Float32Array(cap * 4), top: new Float32Array(cap * 4), bottom: new Float32Array(cap * 4),
          hair: new Float32Array(cap * 4), plain: new Float32Array(cap * 4).fill(1), frame: new Float32Array(cap * 4).fill(1),
        } }
        for (const { mesh, part } of v.meshes) {
          mesh.thinInstanceSetBuffer('matrix', this.buf[vi].matrices, 16, false)
          if (mesh.bakedVertexAnimationManager) mesh.thinInstanceSetBuffer('bakedVertexAnimationSettingsInstanced', this.buf[vi].settings, 4, false)
          mesh.thinInstanceSetBuffer('color', this.buf[vi].colours[part], 4, false)
        }
      }
      const { matrices, settings, colours } = this.buf[vi]
      list.forEach(({ m, seed }, i) => {
        m.copyToArray(matrices, i * 16)
        settings.set([0, FRAMES, (seed * 3.7) % FRAMES, v.fps], i * 4)
        const skin = pick(SKINS, hash01(seed, 1)), top = pick(TOPS, hash01(seed, 2)), bottom = pick(BOTTOMS, hash01(seed, 3)), hair = pick(HAIRS, hash01(seed, 4))
        colours.skin.set([skin[0] / BASE_SKIN[0], skin[1] / BASE_SKIN[1], skin[2] / BASE_SKIN[2], 1], i * 4)
        colours.top.set([...top, 1], i * 4)
        colours.bottom.set([...bottom, 1], i * 4)
        colours.hair.set([...hair, 1], i * 4)
      })
      for (const { mesh } of v.meshes) {
        mesh.thinInstanceCount = n
        if (n === 0) { mesh.setEnabled(false); continue }
        mesh.thinInstancePartialBufferUpdate('matrix', n, 0)
        if (mesh.bakedVertexAnimationManager) mesh.thinInstancePartialBufferUpdate('bakedVertexAnimationSettingsInstanced', n, 0)
        mesh.thinInstancePartialBufferUpdate('color', n, 0)
        mesh.setEnabled(true)
      }
    })
  }
}
