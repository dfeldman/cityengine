/**
 * PEOPLE AT THE CAFÉ TABLES (owner, 2026-11-28: "add people eating at sidewalk cafes (very common in Paris)"): the
 * terraces of render/terraces.ts, with somebody in about half their chairs — mostly in pairs, both looking out at the
 * street, a cup, a glass or a plate on the table in front of each.
 *
 * The beach crowd's machinery (render/beach-crowd.ts): a handful of low-quality avatar-kit bodies in city clothes, each
 * posed by the kit's chair sit (`Sitting_Idle_Loop`) baked over a few seconds of its breathing, and thin-instanced with
 * each diner's own colours. The terraces layer decides who sits where (`Seat`, from the same pass that sets the chairs
 * out) and hands each tile's seats here; only the diners within `RANGE` of the eye are drawn, re-picked when the eye
 * has moved `REPICK` metres, so a dense quarter of cafés stays a few hundred bodies.
 */
import { quietBuild, sharedGeometry } from './avatar-geometry.ts'
import { Avatar, cloneSpec, loadClips, normalizeSpec, randomSpec, type AvatarSpec } from 'avatarkit'
import { BakedVertexAnimationManager } from '@babylonjs/core/BakedVertexAnimation/bakedVertexAnimationManager'
import { VertexAnimationBaker } from '@babylonjs/core/BakedVertexAnimation/vertexAnimationBaker'
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import type { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { Scene } from '@babylonjs/core/scene'
import { BASE_SKIN, cityClothes, instancedParts, peopleLights, type Part } from './crowd-baked.ts'
import { initAssets } from '../assets.ts'

type Rgb = [number, number, number]

/** A taken chair: where its seat is (the chair's foot point), and the way the chair faces. */
export interface Seat { x: number; y: number; z: number; yaw: number }

/** frames baked over the clip's loop */
const FRAMES = 16
/** body variants baked (each a full kit body: memory) */
const VARIANTS = 5
/** diners further than this from the eye are not drawn; the set is re-picked when the eye has moved REPICK m */
const RANGE = 140
const REPICK = 20
/** the body's root from the chair's foot point: back along the chair's facing, and up (the clip's own feet are the floor) */
// measured (`__diners().pose`): the kit's chair sit has its hip joints 0.41 m behind the root and 0.66 m up, for a seat
// a little higher than a bistro chair's; forward so the hips are over the seat, and a few cm down
export const SEAT_BACK = -0.38
export const SEAT_UP = -0.03

const SKINS: Rgb[] = [[0.96, 0.8, 0.69], [0.92, 0.72, 0.58], [0.82, 0.6, 0.45], [0.66, 0.45, 0.32], [0.48, 0.32, 0.22], [0.36, 0.23, 0.16]]
const HAIRS: Rgb[] = [[0.1, 0.08, 0.07], [0.24, 0.16, 0.1], [0.45, 0.32, 0.2], [0.75, 0.6, 0.38], [0.55, 0.25, 0.12], [0.6, 0.6, 0.6]]
// Paris dresses dark: navy, black, camel, grey, a stripe of colour now and then
const TOPS: Rgb[] = [[0.12, 0.14, 0.22], [0.1, 0.1, 0.11], [0.62, 0.48, 0.32], [0.45, 0.45, 0.47], [0.92, 0.91, 0.88], [0.55, 0.14, 0.14],
  [0.2, 0.32, 0.5], [0.3, 0.36, 0.26], [0.78, 0.6, 0.5]]
const BOTTOMS: Rgb[] = [[0.16, 0.2, 0.32], [0.1, 0.1, 0.12], [0.5, 0.45, 0.38], [0.28, 0.28, 0.3], [0.2, 0.26, 0.42]]

interface Variant { meshes: { mesh: Mesh; part: Part }[]; manager: BakedVertexAnimationManager; fps: number; lift: number }

const hash = (a: number, b: number, k: number): number => { const v = Math.sin(a * 127.1 + b * 311.7 + k * 74.7) * 43758.5453; return v - Math.floor(v) }
const pick = <T>(list: T[], h: number): T => list[Math.floor(h * list.length) % list.length]

export class CafeDiners {
  private readonly scene: Scene
  private readonly variants: Variant[] = []
  private readonly byTile = new Map<string, Seat[]>()
  private dirty = false
  private time = 0
  private at: { x: number; z: number } | null = null
  private started: Promise<void> | null = null
  private drawn = 0
  private pose: string[] = []

  private readonly clip: string
  private readonly name: string
  private readonly count: number

  /** `clip`: the kit's pose (the café's chair sit; `Idle_Loop` stands the market's sellers and customers) */
  constructor(scene: Scene, o: { clip?: string; name?: string; variants?: number } = {}) {
    this.scene = scene
    this.clip = o.clip ?? 'Sitting_Idle_Loop'
    this.name = o.name ?? 'cafeDiner'
    this.count = o.variants ?? VARIANTS
  }

  /** Bake the bodies (after the street crowd has built its own: one body at a time). */
  start(): Promise<void> {
    this.started ??= this.build()
    return this.started
  }

  private async build(): Promise<void> {
    const set = await loadClips()
    for (let i = 0; i < this.count; i++) {
      try {
        const seed = 0x6a09e667 ^ Math.imul(i + 1 + (this.name === 'cafeDiner' ? 0 : 17), 0x9e3779b9)
        const v = await this.variant(cityClothes(randomSpec(seed), seed, 5 + i), i, set)
        if (v) { this.variants.push(v); this.dirty = true }
      } catch (e) {
        console.warn(this.name, 'variant', i, e instanceof Error ? e.message : String(e))
      }
    }
  }

  private async variant(seedSpec: AvatarSpec, index: number, set: Awaited<ReturnType<typeof loadClips>>): Promise<Variant | null> {
    const spec = cloneSpec(normalizeSpec(seedSpec))
    spec.skin.color = '#dc9c70'
    spec.hair.color = '#ffffff'
    for (const c of spec.clothes) c.color = '#ffffff'
    if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
    await initAssets()
    const geometry = await sharedGeometry().request(spec, 'low')
    if (!geometry) return null
    const avatar = quietBuild(this.scene, () => new Avatar(this.scene, spec, { geometry, quality: 'low', name: `${this.name}${index}` }))
    avatar.root.setEnabled(false)
    await avatar.whenReady()
    const clip = this.clip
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
    let low = Infinity
    for (let f = 0; f <= FRAMES; f++) {
      if (f > 0) avatar.update(loop / FRAMES)
      avatar.root.computeWorldMatrix(true)
      for (const n of nodes) n.computeWorldMatrix(true)
      for (const m of meshes) m.computeWorldMatrix(true)
      skeleton.prepare(true)
      data.set(skeleton.getTransformMatrices(body), f * floatsPerFrame)
      if (f % 4 === 0) {
        body.refreshBoundingInfo({ applySkeleton: true })
        low = Math.min(low, body.getBoundingInfo().boundingBox.minimumWorld.y - avatar.root.getAbsolutePosition().y)
      }
    }
    // the pose's joints from the root (for fitting it to the chair: `window.__diners().pose`)
    const rootY = avatar.root.getAbsolutePosition().y
    this.pose = skeleton.bones.filter((b) => /hip|pelvis|knee|thigh|calf|shin|leg|spine01|foot/i.test(b.name)).slice(0, 14).map((b) => {
      const p = b.getAbsolutePosition(body)
      return `${b.name} y${(p.y - rootY).toFixed(2)} z${p.z.toFixed(2)} x${p.x.toFixed(2)}`
    })
    body.refreshBoundingInfo()
    const lift = Number.isFinite(low) ? -low : 0.155
    const manager = new BakedVertexAnimationManager(this.scene)
    manager.texture = new VertexAnimationBaker(this.scene, body).textureFromBakedVertexData(data)
    const parts = instancedParts(this.scene, meshes, spec, manager).map(({ mesh, part }) => ({ mesh, part }))
    peopleLights(this.scene)
    avatar.root.position.setAll(0)
    avatar.root.rotationQuaternion = Quaternion.Identity()
    avatar.root.setEnabled(true)
    for (const { mesh } of parts) mesh.setEnabled(false)
    return { meshes: parts, manager, fps: FRAMES / loop, lift }
  }

  /** A tile's taken chairs (from the terraces layer), and their release when the tile goes. */
  setTile(key: string, seats: Seat[]): void {
    if (seats.length) this.byTile.set(key, seats)
    else if (!this.byTile.delete(key)) return
    this.dirty = true
  }

  dropTile(key: string): void {
    if (this.byTile.delete(key)) this.dirty = true
  }

  /** Every placed seat (debug: the ground survey). */
  allSeats(): Seat[] { return [...this.byTile.values()].flat() }

  /** How many diners are placed, and how many drawn (for `window.__diners`). */
  stats(): { placed: number; variants: number; drawn: number; at: { x: number; z: number } | null; first: Seat | null; pose: string[]; lift: number[] } {
    let placed = 0
    for (const s of this.byTile.values()) placed += s.length
    return { placed, variants: this.variants.length, drawn: this.drawn, at: this.at, first: [...this.byTile.values()][0]?.[0] ?? null, pose: this.pose, lift: this.variants.map((v) => v.lift) }
  }

  /** Once a frame: the clock, and the instance buffers when the seats changed or the eye moved on. */
  update(dt: number, eye: { x: number; z: number }): void {
    this.time += dt
    for (const v of this.variants) v.manager.time = this.time
    if (!this.variants.length) return
    if (!this.at || Math.hypot(eye.x - this.at.x, eye.z - this.at.z) > REPICK) { this.at = { x: eye.x, z: eye.z }; this.dirty = true }
    if (!this.dirty) return
    this.dirty = false
    const near: Seat[] = []
    for (const seats of this.byTile.values()) {
      for (const s of seats) if (Math.hypot(s.x - this.at.x, s.z - this.at.z) < RANGE) near.push(s)
    }
    const nv = this.variants.length
    const groups: Seat[][] = this.variants.map(() => [])
    this.drawn = near.length
    for (const s of near) groups[Math.floor(hash(s.x, s.z, 1) * nv) % nv].push(s)
    const m = new Matrix()
    const one = new Vector3(1, 1, 1)
    this.variants.forEach((v, vi) => {
      const list = groups[vi]
      const n = list.length
      const matrices = new Float32Array(n * 16)
      const settings = new Float32Array(n * 4)
      const colours: Record<Part, Float32Array> = {
        skin: new Float32Array(n * 4), top: new Float32Array(n * 4), bottom: new Float32Array(n * 4),
        hair: new Float32Array(n * 4), plain: new Float32Array(n * 4).fill(1), frame: new Float32Array(n * 4).fill(1),
      }
      list.forEach((s, i) => {
        const bx = s.x - Math.sin(s.yaw) * SEAT_BACK, bz = s.z - Math.cos(s.yaw) * SEAT_BACK
        Matrix.ComposeToRef(one, Quaternion.RotationYawPitchRoll(s.yaw, 0, 0), new Vector3(bx, s.y + v.lift + SEAT_UP, bz), m)
        m.copyToArray(matrices, i * 16)
        settings.set([0, FRAMES, hash(s.x, s.z, 2) * FRAMES, v.fps], i * 4)
        const skin = pick(SKINS, hash(s.x, s.z, 3)), top = pick(TOPS, hash(s.x, s.z, 4)), bottom = pick(BOTTOMS, hash(s.x, s.z, 5)), hair = pick(HAIRS, hash(s.x, s.z, 6))
        colours.skin.set([skin[0] / BASE_SKIN[0], skin[1] / BASE_SKIN[1], skin[2] / BASE_SKIN[2], 1], i * 4)
        colours.top.set([...top, 1], i * 4)
        colours.bottom.set([...bottom, 1], i * 4)
        colours.hair.set([...hair, 1], i * 4)
      })
      for (const { mesh, part } of v.meshes) {
        if (n === 0) { mesh.setEnabled(false); continue }
        mesh.thinInstanceSetBuffer('matrix', matrices, 16, false)
        if (mesh.bakedVertexAnimationManager) mesh.thinInstanceSetBuffer('bakedVertexAnimationSettingsInstanced', settings, 4, false)
        mesh.thinInstanceSetBuffer('color', colours[part], 4, false)
        mesh.setEnabled(true)
      }
    })
  }
}
