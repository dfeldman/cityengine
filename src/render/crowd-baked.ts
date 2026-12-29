/**
 * Every stranger a real avatar-kit body, at every distance.
 *
 * The box stand-ins were the most jarring thing on the pavement, and handing a dozen real bodies round the
 * nearest walkers made it worse, not better: people changed from blocks into humans as the rider came
 * close. The only way to have NO stand-ins is to make a real body cheap enough to draw two hundred times.
 *
 * **Baked vertex animation** does that. A handful of low-quality kit bodies are built once, off to one side,
 * and walked through exactly one stride by the kit's own animator. The skinning matrices of every frame of
 * that stride are written into a texture. After that a body never needs its skeleton again: the vertex
 * shader reads its bones for the current frame straight out of the texture, so each variant — body,
 * clothes, hair — is drawn as thin instances, one draw call for the whole crowd (its parts and props merged into one
 * mesh, `MERGE_PARTS`; it was one per part), and each instance
 * carries its own place in the cycle, its own pace and its own colours.
 *
 * Colours. The variants are built dressed in white, with neutral hair and a mid skin tone, and each
 * instance multiplies its own in: top, bottoms, skin and hair are the walker's `look`, the same colours the
 * walker has always had. The kit's garments are authored white or grey precisely so they can take a
 * colour, so a multiply is what the kit itself does.
 */
import { keepGeometry } from './keep-geometry.ts'
import { quietBuild, sharedGeometry } from './avatar-geometry.ts'
import {
  Avatar,
  Bike,
  cloneSpec,
  loadClips,
  normalizeSpec,
  randomSpec,
  type AvatarSpec,
} from 'avatarkit'
import { BakedVertexAnimationManager } from '@babylonjs/core/BakedVertexAnimation/bakedVertexAnimationManager'
import { VertexAnimationBaker } from '@babylonjs/core/BakedVertexAnimation/vertexAnimationBaker'
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { PBRMaterial } from '@babylonjs/core/Materials/PBR/pbrMaterial'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { MaterialPluginBase } from '@babylonjs/core/Materials/materialPluginBase'
import type { Material } from '@babylonjs/core/Materials/material'
import type { MaterialDefines } from '@babylonjs/core/Materials/materialDefines'
import type { BaseTexture } from '@babylonjs/core/Materials/Textures/baseTexture'
import type { UniformBuffer } from '@babylonjs/core/Materials/uniformBuffer'
import { VertexBuffer } from '@babylonjs/core/Buffers/buffer'
import { HemisphericLight } from '@babylonjs/core/Lights/hemisphericLight'
import { DirectionalLight } from '@babylonjs/core/Lights/directionalLight'
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { DAYLIGHT, OVERCAST } from './facade-material.ts'
import { PEOPLE } from './layers.ts'
import type { Scene } from '@babylonjs/core/scene'
import type { Walker } from '../sim/crowd.ts'
import { distance, type Point } from '../city/geo.ts'
import { nearLevel, type Terrain } from '../city/terrain.ts'
import { initAssets } from '../assets.ts'
import { buildWheelchair, CHAIR } from './wheelchair.ts'
import { buildPram } from './pram.ts'
import { buildSkateboard, BOARD_TOP } from './skateboard.ts'
import type { TransformNode } from '@babylonjs/core/Meshes/transformNode'

/** The pace the stride is baked at; each walker's playback is scaled to their own speed from it. */
const BAKE_SPEED = 1.35
/** Frames in one baked stride. The last repeats the first, which is what makes the loop seamless. */
const FRAMES = 32
/** How far away strangers are drawn at all; they grow in over the last stretch rather than popping. */
const RANGE = 115
const GROW = 15
/** Inside this, the small parts that only show close up — eyes, brows — are drawn too. */
const NEAR = 22
/** Inside this, shoes: beyond it the feet are the skin's colour, a few pixels nobody can tell apart. */
const SHOES = 40
/** The cyclists' baked pedalling: this cadence at this speed; playback scales with each cyclist's speed. */
const CYCLE_CADENCE = 70
const CYCLE_SPEED = 4.2
/** How many of the variants are cyclists, built early so the first cyclist in the road is not a box. */
const CYCLISTS = 2
/** pram pushers' bodies (walk variants with their hands on a handle) */
const PRAM_BODIES = 2
/** the handle: this far ahead of the shoulders, this far above the hips' joint, hands this far apart */
const PRAM_REACH = 0.3
const PRAM_HANDLE_UP = 0.08
const PRAM_HANDS = 0.4
/** the wrist sits this far behind and above the bar, so the hand (wrist to knuckles) closes over it */
const PRAM_WRIST_BACK = 0.065
const PRAM_WRIST_UP = 0.025
/** pram bodies and hoods: navy, black, charcoal, grey, olive, camel, bordeaux, a soft blue */
const PRAM_COLOURS: [number, number, number][] = [[0.1, 0.12, 0.22], [0.07, 0.07, 0.08], [0.2, 0.2, 0.22], [0.45, 0.46, 0.48],
  [0.3, 0.33, 0.24], [0.62, 0.5, 0.35], [0.4, 0.1, 0.14], [0.45, 0.58, 0.72]]
/** skaters' bodies, the clip under their stance, and the stance (crowd-baked.ts `skateStance`; metres, radians) */
const SKATE_BODIES = 2
/** the body turned side-on to its travel: the way it rolls is then the body's −x, which the stance looks along */
const SKATE_YAW = Math.PI / 2
const SKATE_CLIP = 'Idle_Loop'
const SKATE = { crouch: 0.1, feet: 0.46, deck: BOARD_TOP, armOut: 0.42, armDrop: 0.42, spineYaw: -0.25, lookYaw: -1.1 }
/** decks: natural maple, black, red, a print or two */
const DECK_COLOURS: [number, number, number][] = [[0.78, 0.62, 0.42], [0.08, 0.08, 0.08], [0.7, 0.12, 0.1], [0.12, 0.35, 0.6],
  [0.9, 0.75, 0.15], [0.2, 0.5, 0.3]]
/** wheelchair users' bodies (built last: they are rare) and the sit clip they are baked in */
const CHAIR_BODIES = 2
const CHAIR_CLIP = 'Sitting_Idle_Loop'
/** the hips sit this far above the seat's top, and this far behind the seat's centre */
const CHAIR_HIP_UP = 0.1
const CHAIR_HIP_BACK = 0.06
/** wheelchair frames: black, silver, graphite, and now and then a colour */
const CHAIR_FRAMES: [number, number, number][] = [[0.08, 0.08, 0.09], [0.08, 0.08, 0.09], [0.7, 0.71, 0.73], [0.7, 0.71, 0.73],
  [0.3, 0.31, 0.33], [0.1, 0.25, 0.6], [0.6, 0.08, 0.1], [0.35, 0.15, 0.5]]
/*
 * One mesh, one draw, per variant (2026-12-08, docs/PERF-PLAN.md phase 3; owner: "you can barely see their skin or
 * faces anyway"). The game is CPU-bound on draw submission, and a variant was 7 thin-instanced parts (body, eyes, brows,
 * hair, top, bottom, shoes) plus 2-4 prop meshes (bike, chair, pram, board): up to 146 crowd draws per pass. Merged, it
 * is 18. Every part already shares the body's skeleton and bake texture; the rigid props ride the bake's identity
 * matrix (the slot after the last bone). The part each vertex belongs to is in its colour's alpha, and each instance's
 * skin/top/bottom/hair colours are packed one per float into its instance colour (frame colour in `crowdFrame`), so
 * the shader picks the right one. No textures but the hair's, kept only for its cut-out (`MERGE_HAIR_CUT`).
 * `MERGE_PARTS = false` puts back the old per-part path, for a same-session A/B.
 */
const MERGE_PARTS = true
/** hair cut out by its own texture's alpha (and shaded by it); false: solid hair-coloured cards, no texture at all */
const MERGE_HAIR_CUT = true
/** the hair texture's alpha below this is cut away (the kit's own cut-off) */
const MERGE_HAIR_ALPHA = 0.4
/** the eyeballs kept as a flat dark part (free once merged; no hollow sockets close by); the brows are dropped */
const MERGE_EYES = true
const EYE_COLOUR: [number, number, number] = [0.12, 0.1, 0.09]
/** shoes (and any other unnamed garment): one dark colour, everyone */
const SHOE_COLOUR: [number, number, number] = [0.07, 0.065, 0.06]
/** what replaces each untinted part's texture: the garments are authored white-to-grey; skin keeps the body's AO */
const CLOTH_SHADE = 0.85
const SKIN_SHADE = 1
/** hair the texture can't shade (`MERGE_HAIR_CUT` false) */
const HAIR_SHADE = 0.8
/** both faces drawn and lit (hair cards, skirts seen from below); false: back faces culled */
const MERGE_TWO_SIDED = true
/** the baked variants' skeletons stop recomputing their bones every frame: nothing moves them after the bake */
const FREEZE_SKELETONS = true
/**
 * The most walking/running bodies baked (the tier's `bodies`, 10 on desktop, is capped to this); each is one draw per
 * pass once merged, and colours now carry most of the variety. Infinity: the tier decides.
 */
const BODY_CAP = Infinity
/** the part ids written into the merged mesh's vertex colour alpha (the shader's `crowdPart`) */
const P_SKIN = 0, P_TOP = 1, P_BOTTOM = 2, P_HAIR = 3, P_PLAIN = 4, P_FRAME = 5
/** The skin tone the variants are built with; each walker's own is multiplied in relative to it. */
export const BASE_SKIN = [0xdc / 255, 0x9c / 255, 0x70 / 255] as const

export type Part = 'skin' | 'top' | 'bottom' | 'hair' | 'plain' | 'frame'

interface Variant {
  /** `near`: the distance a part is drawn out to (metres; Infinity for the whole crowd) */
  meshes: { mesh: Mesh; part: Part; near: number }[]
  /** one stride's worth of frames per second, at the baked pace */
  fps: number
  /**
   * The instance buffers, kept and given to the meshes once (grown to the next power of two when the crowd outgrows
   * them), then refilled in place each frame — not a new array and a new GPU buffer per mesh per frame, which on iOS
   * could leave a mesh drawn with another's buffers (life.ts `Pool`, 2026-10-14).
   */
  buf?: { cap: number; matrices: Float32Array; settings: Float32Array; colours: Record<Part, Float32Array>; packed: Float32Array; frame: Float32Array }
  /** one merged mesh (`MERGE_PARTS`): its instance colour is the four packed colours, `crowdFrame` the fifth */
  packed?: boolean
  manager: BakedVertexAnimationManager
  /** the gait baked: walkers get walk variants, runners run variants, cyclists pedal on a kit bike */
  gait: 'walk' | 'run' | 'cycle' | 'chair' | 'pram' | 'skate'
  /** the pace it was baked at */
  pace: number
  /** the root's height over the ground (a walker's feet are 0.155 under it; a chair's body is lifted onto its seat) */
  lift?: number
}

/** a variant's bake: frames between yields to the renderer, and the longest wait for a frame (ms) */
const VARIANT_BAKE_CHUNK = 12
const VARIANT_YIELD_MS = 50

export class BakedCrowd {
  private readonly scene: Scene
  private readonly variants: Variant[] = []
  /** the walkers drawn this frame, by id, so the box renderer skips them */
  readonly drawn = new Set<number>()
  private time = 0
  ready: Promise<void>
  /** build without waiting for a drawn frame between steps (game.ts sets it: true while the loading screen is up) */
  hurry: () => boolean = () => false

  /** `extras: false` (the street crowd is off): no pram, skater or wheelchair bodies either */
  constructor(scene: Scene, count = 10, extras = true) {
    this.scene = scene
    this.ready = this.build(count, extras)
  }

  /*
   * The rest of a frame before the next step of a variant's bake: a variant was one block of 30-60 ms of main thread (the body's build,
   * the stride, the bake, the instanced parts, the bike), the biggest share of the first minute's hitches (the Louvre's profile,
   * 2026-12-08). After the next frame drawn, or VARIANT_YIELD_MS if none is (the render loop not running yet must not hold `ready`).
   */
  private breathe(): Promise<void> {
    // (under the loading screen nobody sees a frame, so only the other tasks get a turn: game.ts START_HOLD, 2026-12-09)
    if (this.hurry()) return new Promise((done) => setTimeout(done, 0))
    return new Promise((done) => {
      let fin = false
      const go = (): void => { if (!fin) { fin = true; clearTimeout(t); this.scene.onAfterRenderObservable.removeCallback(go); done() } }
      const t = setTimeout(go, VARIANT_YIELD_MS)
      this.scene.onAfterRenderObservable.addOnce(go)
    })
  }

  private async build(count: number, extras: boolean): Promise<void> {
    count = Math.min(count, BODY_CAP)
    // one at a time: the kit builds bodies on a worker, and eight at once would stall the ride
    // the cyclists go in third and fifth: a walker and a runner first, so the pavements fill before the road
    const plan: { i: number; cycle: boolean }[] = []
    for (let i = 0; i < count; i++) {
      plan.push({ i, cycle: false })
      if (i === 1 || i === 3) plan.push({ i: 100 + i, cycle: true })
    }
    for (const { i, cycle } of plan.slice(0, count + CYCLISTS)) {
      try {
        const seed = 0x6a09e667 ^ (i * 0x9e3779b9)
        const v = await this.variant(cityClothes(randomSpec(seed), seed, cycle ? -1 : i), i, cycle)
        if (v) this.variants.push(v)
      } catch (e) {
        console.warn('crowd variant', i, e instanceof Error ? e.message : String(e))
      }
    }
    /*
     * With the street crowd off (ultra: every phone) the prams, skaters and wheelchairs were still built — full kit
     * bodies with their textures on a tab Safari kills (docs/IOS_MEMORY.md, December).
     */
    if (!extras) return
    for (let i = 0; i < PRAM_BODIES; i++) {
      try {
        const seed = 0xa54ff53a ^ Math.imul(i + 1, 0x9e3779b9)
        const v = await this.variant(cityClothes(randomSpec(seed), seed, 4 + i), 200 + i, false, true)
        if (v) this.variants.push(v)
      } catch (e) {
        console.warn('crowd pram variant', i, e instanceof Error ? e.message : String(e))
      }
    }
    for (let i = 0; i < SKATE_BODIES; i++) {
      try {
        const seed = 0x510e527f ^ Math.imul(i + 1, 0x9e3779b9)
        const v = await this.chairVariant(cityClothes(randomSpec(seed), seed, 8 + i), 300 + i, 'skate')
        if (v) this.variants.push(v)
      } catch (e) {
        console.warn('crowd skate variant', i, e instanceof Error ? e.message : String(e))
      }
    }
    for (let i = 0; i < CHAIR_BODIES; i++) {
      try {
        const seed = 0x3c6ef372 ^ Math.imul(i + 1, 0x9e3779b9)
        const v = await this.chairVariant(cityClothes(randomSpec(seed), seed, 6 + i), i)
        if (v) this.variants.push(v)
      } catch (e) {
        console.warn('crowd chair variant', i, e instanceof Error ? e.message : String(e))
      }
    }
  }

  /**
   * A body sat in a wheelchair (owner, 2026-11-28: "very occasional people in wheelchairs"): the kit's chair sit
   * baked over its idle loop, as the café diners are, lifted onto a wheelchair built under its hips.
   */
  private async chairVariant(seedSpec: AvatarSpec, index: number, kind: 'chair' | 'skate' = 'chair'): Promise<Variant | null> {
    const skate = kind === 'skate'
    const clip = skate ? SKATE_CLIP : CHAIR_CLIP
    const set = await loadClips()
    const spec = cloneSpec(normalizeSpec(seedSpec))
    spec.skin.color = '#dc9c70'
    spec.hair.color = '#ffffff'
    for (const c of spec.clothes) c.color = '#ffffff'
    if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
    await initAssets()
    const geometry = await sharedGeometry().request(spec, 'low')
    if (!geometry) return null
    const avatar = quietBuild(this.scene, () => new Avatar(this.scene, spec, { geometry, quality: 'low', name: `${skate ? 'crowdSkater' : 'crowdChair'}${index}` }))
    avatar.root.setEnabled(false)
    await avatar.whenReady()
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
    const stance = skate ? skateStance(avatar.root, nodes) : null
    if (skate && !stance) return null
    const hips = skeleton.bones.find((b) => /hips|pelvis/i.test(b.name)) ?? skeleton.bones[0]
    const hip = new Vector3()
    let feetZ = -Infinity
    for (let f = 0; f <= FRAMES; f++) {
      if (f > 0) avatar.update(loop / FRAMES)
      avatar.root.computeWorldMatrix(true)
      for (const n of nodes) n.computeWorldMatrix(true)
      if (stance) { stance.apply(); for (const n of nodes) n.computeWorldMatrix(true) }
      for (const m of meshes) m.computeWorldMatrix(true)
      skeleton.prepare(true)
      data.set(skeleton.getTransformMatrices(body), f * floatsPerFrame)
      if (f === 0) {
        hip.copyFrom(hips.getAbsolutePosition(body))
        body.refreshBoundingInfo({ applySkeleton: true })
        const bb = body.getBoundingInfo().boundingBox
        feetZ = bb.maximumWorld.z
      }
    }
    body.refreshBoundingInfo()
    // onto the seat: the hips this far over its top
    // (a skater's feet keep the walkers' 0.155 under the root; the board's ground is there)
    const lift = skate ? 0.155 : CHAIR.seatY + CHAIR_HIP_UP - hip.y
    const manager = new BakedVertexAnimationManager(this.scene)
    manager.texture = new VertexAnimationBaker(this.scene, body).textureFromBakedVertexData(data)
    // the chair, in the root's frame: built with feet on y = 0, then moved down by the body's lift
    const chair = skate ? null : buildWheelchair(this.scene, `crowdChair${index}`, hip.x, hip.z + CHAIR_HIP_BACK + CHAIR.seatD / 2 - 0.06,
      Number.isFinite(feetZ) ? feetZ - 0.1 : undefined)
    const board = skate ? buildSkateboard(this.scene, `crowdSkater${index}`) : null
    const props = chair ? [[chair.frame, 'frame'], [chair.dark, 'plain']] as const : board ? [[board.deck, 'frame'], [board.gear, 'plain']] as const : null
    if (!props) return null
    for (const [mesh] of props) {
      mesh.position.y = -lift
      mesh.bakeCurrentTransformIntoVertices()
    }
    peopleLights(this.scene)
    avatar.root.position.setAll(0)
    avatar.root.rotationQuaternion = Quaternion.Identity()
    if (MERGE_PARTS) {
      const mesh = mergedVariant(this.scene, `${skate ? 'crowdSkater' : 'crowdChair'}${index}.merged`, meshes, spec, manager, props.map(([m, part]) => ({ mesh: m, part })))
      if (!mesh) return null
      return { meshes: [{ mesh, part: 'skin', near: Infinity }], fps: FRAMES / loop, manager, gait: kind, pace: 1, lift, packed: true }
    }
    const parts = instancedParts(this.scene, meshes, spec, manager)
    for (const [mesh, part] of props) parts.push({ mesh: instancedProp(mesh), part, near: Infinity })
    avatar.root.setEnabled(true)
    for (const { mesh } of parts) mesh.setEnabled(false)
    return { meshes: parts, fps: FRAMES / loop, manager, gait: kind, pace: 1, lift }
  }

  private async variant(seedSpec: AvatarSpec, index: number, cycle = false, pram = false): Promise<Variant | null> {
    // the athletic variants (cityClothes gives the first two kit) are baked running
    const gait: Variant['gait'] = pram ? 'pram' : cycle ? 'cycle' : index % 10 < 2 ? 'run' : 'walk'
    const pace = gait === 'cycle' ? CYCLE_SPEED : gait === 'run' ? 3.0 : BAKE_SPEED
    // dressed to be tinted: white clothes, neutral hair, a mid skin tone
    const spec = cloneSpec(normalizeSpec(seedSpec))
    spec.skin.color = '#dc9c70'
    spec.hair.color = '#ffffff'
    for (const c of spec.clothes) c.color = '#ffffff'
    // one plain shoe for everyone: the wardrobe's range from 2 000 to 8 000 triangles a pair is invisible
    // at crowd distance and multiplied by two hundred pairs of feet
    if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
    await initAssets()
    const geometry = await sharedGeometry().request(spec, 'low')
    if (!geometry) return null
    await this.breathe()
    const avatar = quietBuild(this.scene, () => new Avatar(this.scene, spec, { geometry, quality: 'low', name: `crowd${index}` }))
    avatar.root.setEnabled(false)
    await avatar.whenReady()
    await this.breathe()

    /*
     * A cyclist's "stride" is one turn of the cranks, and the crank angle is set outright for every frame
     * rather than integrated from a cadence, so frame 0 and frame FRAMES are exactly the same pose and the
     * loop has no seam.
     */
    const stride = cycle ? 60 / CYCLE_CADENCE : await strideOf(avatar, pace)
    if (!(stride > 0.2 && stride < 3)) return null
    const pose = (f: number): void => {
      if (cycle) avatar.setMotion({ mode: 'cycle', speed: pace, cadence: CYCLE_CADENCE, crank: (f / FRAMES) * Math.PI * 2, effort: 0.3 })
    }
    if (cycle) {
      pose(0)
      avatar.animator.snap()
      for (let i = 0; i < 90; i++) { pose(i % FRAMES); avatar.update(1 / 60) }
      pose(0)
      avatar.update(1 / 600)
    }

    const meshes = avatar.getMeshes()
    const body = meshes.find((m) => m.name.endsWith('.body')) ?? meshes[0]
    const skeleton = body.skeleton
    if (!skeleton) return null
    const floatsPerFrame = (skeleton.bones.length + 1) * 16
    const data = new Float32Array(floatsPerFrame * (FRAMES + 1))
    const dt = stride / FRAMES
    const nodes = avatar.root.getChildTransformNodes(false)
    const hold = pram ? handleHold(avatar.root, nodes) : null
    await this.breathe()
    for (let f = 0; f <= FRAMES; f++) {
      if (f > 0 && f % VARIANT_BAKE_CHUNK === 0) await this.breathe()
      if (f > 0) { pose(f); avatar.update(dt) }
      avatar.root.computeWorldMatrix(true)
      for (const n of nodes) n.computeWorldMatrix(true)
      if (hold) { hold.apply(); for (const n of nodes) n.computeWorldMatrix(true) }
      for (const m of meshes) m.computeWorldMatrix(true)
      skeleton.prepare(true)
      data.set(skeleton.getTransformMatrices(body), f * floatsPerFrame)
    }

    await this.breathe()
    const baker = new VertexAnimationBaker(this.scene, body)
    const manager = new BakedVertexAnimationManager(this.scene)
    manager.texture = baker.textureFromBakedVertexData(data)

    await this.breathe()
    /*
     * The kit's own bike, fitted to this body so the feet meet the pedals, frozen with its cranks level and
     * merged by material into a few meshes, instanced with the rider. The legs pedal; the cranks do not turn
     * with them, which nobody sees at crowd distance. The frame takes the cyclist's colour.
     */
    const props: { mesh: Mesh; part: 'frame' | 'plain' }[] = []
    let bike: Bike | null = null
    if (cycle) {
      await this.breathe()
      bike = new Bike(this.scene, avatar.animator.fit, { name: `crowdBike${index}`, color: '#ffffff', accent: '#e8e4da' })
      bike.update(Math.PI / 2, 0)
      bike.root.computeWorldMatrix(true)
      const byMaterial = new Map<unknown, Mesh[]>()
      for (const m of bike.getMeshes()) {
        m.computeWorldMatrix(true)
        const list = byMaterial.get(m.material) ?? []
        list.push(m)
        byMaterial.set(m.material, list)
      }
      for (const [material, list] of byMaterial) {
        // (merged one mesh, every bike mesh can go in as it is; the old path wants one mesh per material)
        const merged = MERGE_PARTS ? null : Mesh.MergeMeshes(list, false, true)
        const std = material as StandardMaterial
        const part = std.name.endsWith('.frame') ? 'frame' : 'plain'
        if (MERGE_PARTS) { for (const m of list) props.push({ mesh: m, part }); continue }
        if (!merged) continue
        merged.parent = null
        merged.name = `crowdBike${index}.${props.length}`
        merged.material = std
        props.push({ mesh: merged, part })
      }
    }
    if (hold) {
      const pr = buildPram(this.scene, `crowdPram${index}`, hold.handle.y + 0.155, hold.handle.z)
      if (!pr) return null
      for (const [mesh, part] of [[pr.body, 'frame'], [pr.dark, 'plain']] as const) {
        // built with the feet on y = 0; the body's root is 0.155 above its feet
        mesh.position.y = -0.155
        mesh.bakeCurrentTransformIntoVertices()
        props.push({ mesh, part })
      }
    }
    peopleLights(this.scene)
    // the meshes stay parented to the kit's root, which stays at the origin; the instances place them
    avatar.root.position.setAll(0)
    avatar.root.rotationQuaternion = Quaternion.Identity()
    if (MERGE_PARTS) {
      // the bike keeps the name the tools look for (tools/look-cyclist.ts)
      // (the bike's materials are shared among its meshes, so they are gathered before the meshes go)
      const bikeMats = new Set(bike?.getMeshes().map((m) => m.material))
      const mesh = mergedVariant(this.scene, cycle ? `crowdBike${index}.merged` : hold ? `crowdPram${index}.merged` : `crowd${index}.merged`, meshes, spec, manager, props)
      bike?.root.dispose()
      for (const m of bikeMats) m?.dispose()
      if (!mesh) return null
      return { meshes: [{ mesh, part: 'skin', near: Infinity }], fps: FRAMES / stride, manager, gait, pace, packed: true }
    }
    const parts = instancedParts(this.scene, meshes, spec, manager)
    for (const { mesh, part } of props) parts.push({ mesh: instancedProp(mesh), part, near: Infinity })
    bike?.root.dispose()
    avatar.root.setEnabled(true)
    for (const { mesh } of parts) mesh.setEnabled(false)
    return { meshes: parts, fps: FRAMES / stride, manager, gait, pace }
  }

  /** a walker's body: a running variant for a runner, a pedalling one for a cyclist, a walking one otherwise */
  private variantFor(w: Walker): number {
    const want = w.chair ? 'chair' : w.pram ? 'pram' : w.skate ? 'skate' : w.kind
    const pool = this.variants.map((v, i) => (v.gait === want ? i : -1)).filter((i) => i >= 0)
    // no variant of that gait built yet: the box renderer keeps them (a walker falls back to any body)
    if (pool.length === 0) return want === 'walk' ? 0 : want === 'chair' || want === 'pram' || want === 'skate' ? -2 : -1
    let h = Math.imul(w.id ^ 0x85ebca6b, 0xc2b2ae35) >>> 0
    h = (h ^ (h >>> 16)) >>> 0
    return pool[h % pool.length]
  }

  update(dt: number, walkers: readonly Walker[], rider: Point, terrain?: Terrain): void {
    this.drawn.clear()
    if (this.variants.length === 0) return
    this.time += dt

    const groups: { w: Walker; d: number }[][] = this.variants.map(() => [])
    for (const w of walkers) {
      const d = distance(w.at, rider)
      if (d > RANGE) continue
      const vi = this.variantFor(w)
      if (vi === -2) { this.drawn.add(w.id); continue }   // no chair built yet: nobody, rather than a walking box
      if (vi < 0) continue            // no body of that gait yet: the box renderer draws them
      groups[vi].push({ w, d })
      this.drawn.add(w.id)
    }

    const m = new Matrix()
    const one = new Vector3()
    this.variants.forEach((v, vi) => {
      v.manager.time = this.time
      // near first, so the close-up parts can take a prefix of the same buffers
      const list = groups[vi].sort((a, b) => a.d - b.d)
      const n = list.length
      // how many walkers are inside a part's range: a prefix of the sorted list
      const within = (r: number): number => {
        if (r === Infinity) return n
        let k = 0
        while (k < n && list[k].d < r) k++
        return k
      }
      if (!v.buf || v.buf.cap < n) {
        let cap = 16
        while (cap < n) cap *= 2
        v.buf = { cap, matrices: new Float32Array(cap * 16), settings: new Float32Array(cap * 4), colours: {
          skin: new Float32Array(cap * 4), top: new Float32Array(cap * 4), bottom: new Float32Array(cap * 4),
          hair: new Float32Array(cap * 4), plain: new Float32Array(cap * 4).fill(1), frame: new Float32Array(cap * 4),
        }, packed: new Float32Array(cap * 4), frame: new Float32Array(cap) }
        for (const { mesh, part } of v.meshes) {
          mesh.thinInstanceSetBuffer('matrix', v.buf.matrices, 16, false)
          if (mesh.bakedVertexAnimationManager) mesh.thinInstanceSetBuffer('bakedVertexAnimationSettingsInstanced', v.buf.settings, 4, false)
          mesh.thinInstanceSetBuffer('color', v.packed ? v.buf.packed : v.buf.colours[part], 4, false)
          if (v.packed) mesh.thinInstanceSetBuffer('crowdFrame', v.buf.frame, 1, false)
          mesh.thinInstanceCount = 0
        }
      }
      const { matrices, settings, colours, packed, frame } = v.buf
      list.forEach(({ w, d }, i) => {
        // a walker's feet are 0.155 m under the kit's root; a bike's wheels stand on it
        const y = (w.y ?? (w.park ? (terrain?.rawHeightAt(w.at.x, w.at.z) ?? 0) : nearLevel(terrain?.heightAt(w.at.x, w.at.z) ?? 0, w.level))) + (v.lift ?? (v.gait === 'cycle' ? 0 : 0.155))
        // the kit's bodies are life-size already; the walker's height varies them a little around it, and
        // at the edge of the drawn range they grow in from nothing instead of appearing whole
        const grow = Math.min(1, Math.max(0, (RANGE - d) / GROW))
        const s = (0.94 + (w.height - 0.9) * 0.5) * grow
        one.set(s, s, s)
        Matrix.ComposeToRef(one, Quaternion.RotationYawPitchRoll(w.heading + (v.gait === 'skate' ? SKATE_YAW : 0), 0, 0), new Vector3(w.at.x, y, w.at.z), m)
        m.copyToArray(matrices, i * 16)
        // each walker somewhere different in the stride, at a pace that matches their speed, so feet
        // do not slide and nobody marches in step
        const offset = (w.id * 7.31) % FRAMES
        // (a chair's body sits still and breathes: its idle loop plays at its own pace)
        settings.set([0, FRAMES, offset, v.gait === 'chair' || v.gait === 'skate' ? v.fps : v.fps * (w.speed / v.pace)], i * 4)
        // the bike's frame: the box renderer's colour for it, a darker take on the shirt
        const tint = v.gait === 'chair' ? CHAIR_FRAMES : v.gait === 'pram' ? PRAM_COLOURS : v.gait === 'skate' ? DECK_COLOURS : null
        const cf = tint ? tint[(w.id * 2654435761 >>> 0) % tint.length] : null
        if (v.packed) {
          // the merged mesh: the colours themselves, one per float (the shader picks by part); skin is the walker's own
          packed[i * 4] = packRgb(w.skin[0], w.skin[1], w.skin[2])
          packed[i * 4 + 1] = packRgb(w.shirt[0], w.shirt[1], w.shirt[2])
          packed[i * 4 + 2] = packRgb(w.trousers[0], w.trousers[1], w.trousers[2])
          packed[i * 4 + 3] = packRgb(w.hair[0], w.hair[1], w.hair[2])
          frame[i] = cf ? packRgb(cf[0], cf[1], cf[2]) : packRgb(w.shirt[0] * 0.5 + 0.1, w.shirt[1] * 0.5 + 0.1, w.shirt[2] * 0.5 + 0.1)
          return
        }
        colours.skin.set([w.skin[0] / BASE_SKIN[0], w.skin[1] / BASE_SKIN[1], w.skin[2] / BASE_SKIN[2], 1], i * 4)
        colours.top.set([w.shirt[0], w.shirt[1], w.shirt[2], 1], i * 4)
        colours.bottom.set([w.trousers[0], w.trousers[1], w.trousers[2], 1], i * 4)
        colours.hair.set([w.hair[0], w.hair[1], w.hair[2], 1], i * 4)
        colours.frame.set(cf ? [cf[0], cf[1], cf[2], 1] : [w.shirt[0] * 0.5 + 0.1, w.shirt[1] * 0.5 + 0.1, w.shirt[2] * 0.5 + 0.1, 1], i * 4)
      })
      for (const { mesh, near: range } of v.meshes) {
        const count = within(range)
        mesh.thinInstanceCount = count
        if (count === 0) { mesh.setEnabled(false); continue }
        mesh.thinInstancePartialBufferUpdate('matrix', count, 0)
        if (mesh.bakedVertexAnimationManager) mesh.thinInstancePartialBufferUpdate('bakedVertexAnimationSettingsInstanced', count, 0)
        mesh.thinInstancePartialBufferUpdate('color', count, 0)
        if (v.packed) mesh.thinInstancePartialBufferUpdate('crowdFrame', count, 0)
        mesh.setEnabled(true)
      }
    })
  }
}


/**
 * A baked kit body's meshes made ready to thin-instance: the tiny transparent layers dropped, each part named for
 * the colour it takes (skin, top, bottom, hair, or plain), the baked animation and per-instance colour attributes
 * registered, and a plain lit material in place of the kit's PBR one. Shared with the beach (render/beach-crowd.ts).
 */
export function instancedParts(scene: Scene, meshes: Mesh[], spec: AvatarSpec, manager: BakedVertexAnimationManager): { mesh: Mesh; part: Part; near: number }[] {
  const parts: { mesh: Mesh; part: Part; near: number }[] = []
  const topId = spec.clothes[0]?.id
  const bottomId = spec.clothes[1]?.id
  for (const m of meshes) {
    const n = m.name
    /*
     * The morph targets go first, whatever becomes of the mesh.
     *
     * No expressions on a stranger: they cost per vertex, per instance, for nothing, and the pose is baked
     * into a texture by now anyway, so nothing would move them. But they have to be DISPOSED, not just
     * unhooked — a MorphTargetManager keeps its targets in a float texture array on the GPU and registers
     * itself on the scene, so dropping the mesh's reference (or disposing the mesh, which does not take the
     * manager with it) leaves the texture uploaded for the life of the ride with nothing able to draw it.
     * Measured on the iOS tier before this: 61 orphaned managers, 23.7 MB of unreachable GPU texture, most
     * of it belonging to the eyelashes, teeth and tongue that the next few lines throw away outright.
     */
    const mgr = m.morphTargetManager
    m.morphTargetManager = null
    mgr?.dispose()
    // the tiny transparent layers are not worth a draw call each at crowd distance
    if (n.endsWith('.cornea') || n.includes('.eyelashes.') || n.includes('.tongue.') || n.includes('.teeth.')) {
      m.dispose()
      continue
    }
    const part: Part = n.endsWith('.body') ? 'skin'
      : n.includes('.hair.') || n.includes('.eyebrows.') ? 'hair'
      : topId && n.endsWith(`.clothes.${topId}`) ? 'top'
      : bottomId && n.endsWith(`.clothes.${bottomId}`) ? 'bottom'
      : 'plain'
    m.bakedVertexAnimationManager = manager
    m.thinInstanceRegisterAttribute('bakedVertexAnimationSettingsInstanced', 4)
    m.thinInstanceRegisterAttribute('color', 4)
    m.thinInstanceCount = 0
    m.alwaysSelectAsActiveMesh = true
    m.isPickable = false
    // with the buildings: the ground layers clear depth, and group 0 would be painted over
    m.renderingGroupId = 3
    /*
     * A plain lit material in place of the kit's physically based one. The kit's skin takes part in a
     * scene-wide subsurface-scattering pass at its high quality tier, and eight crowd bodies' worth of
     * those materials — each with baked animation and instancing on top — was enough shader variants to
     * take the whole tab down on a machine that picks the high tier. A stranger at twenty metres needs
     * their texture and their colour, not film skin; this keeps both and costs far less to draw.
     *
     * Cut-outs, not blending, for the same reason as the trees: a thin-instanced mesh is sorted once as a
     * single object, and blended hair on two hundred heads sorted as one would draw over everything.
     */
    const kit = m.material as PBRMaterial | null
    const mat = new StandardMaterial(`${n}.crowd`, scene)
    if (kit) {
      mat.diffuseTexture = kit.albedoTexture
      mat.diffuseColor = kit.albedoColor.clone()
      if (kit.albedoTexture && kit.albedoTexture.hasAlpha) {
        mat.transparencyMode = 1
        mat.alphaCutOff = 0.5
        mat.useAlphaFromDiffuseTexture = true
      }
      mat.backFaceCulling = kit.backFaceCulling
    }
    mat.specularColor.set(0.08, 0.08, 0.08)
    mat.emissiveColor.set(0.08, 0.075, 0.07)   // a little lift, so the shaded side is not a silhouette
    m.material = mat
    m.layerMask = 0x0fffffff | PEOPLE
    kit?.dispose(false, false)
    // eyes and brows only close up; shoes only to SHOES (past it a foot is a few pixels, and the plainest pair is
    // 2 000 triangles: 358 k of the park crowd's 2.1 M, perf audit 2026-10-05)
    parts.push({ mesh: m, part, near: n.endsWith('.eyes') || n.includes('.eyebrows.') ? NEAR : n.includes('.clothes.shoes') ? SHOES : Infinity })
  }
  return parts
}

/** a prop (bike, chair, pram, board) made ready to thin-instance beside the body's parts: the old path's per-mesh draw */
function instancedProp(mesh: Mesh): Mesh {
  mesh.thinInstanceRegisterAttribute('color', 4)
  mesh.thinInstanceCount = 0
  mesh.alwaysSelectAsActiveMesh = true
  mesh.isPickable = false
  mesh.renderingGroupId = 3
  mesh.layerMask = 0x0fffffff | PEOPLE
  return mesh
}

/** an 8-bit-per-channel colour in one float, r + 256 g + 65536 b: exact in a float32, unpacked by the crowd's shader */
export function packRgb(r: number, g: number, b: number): number {
  const q = (x: number): number => Math.round(Math.min(1, Math.max(0, x)) * 255)
  return q(r) + 256 * q(g) + 65536 * q(b)
}

type Floats = Float32Array | number[]
/** one part going into a merged variant: in the body's local frame; `bones` absent for a rigid prop */
export interface MergeSource {
  positions: Floats
  normals: Floats
  indices: ArrayLike<number>
  bones?: { indices: Floats; weights: Floats }
  /** a flat colour, or one rgba per vertex (the body's occlusion), times `shade` */
  colour: readonly [number, number, number] | Floats
  shade?: number
  part: number
  uvs?: Floats | null
}

/**
 * Parts' geometry concatenated into one: positions, normals, four bone influences (a rigid prop's vertices take
 * `identityBone` with weight 1, the bake's identity matrix), rgb base colour with the part id in alpha, and the
 * hair's UVs (zero elsewhere). Pure, so it can be checked off-line.
 */
export function mergeCrowdGeometry(sources: MergeSource[], identityBone: number): {
  positions: Float32Array; normals: Float32Array; colours: Float32Array; boneIndices: Float32Array; boneWeights: Float32Array
  uvs: Float32Array; indices: Uint32Array
} {
  let nv = 0, ni = 0
  for (const s of sources) { nv += s.positions.length / 3; ni += s.indices.length }
  const positions = new Float32Array(nv * 3), normals = new Float32Array(nv * 3), colours = new Float32Array(nv * 4)
  const boneIndices = new Float32Array(nv * 4), boneWeights = new Float32Array(nv * 4), uvs = new Float32Array(nv * 2)
  const indices = new Uint32Array(ni)
  let v0 = 0, i0 = 0
  for (const s of sources) {
    const n = s.positions.length / 3
    positions.set(s.positions, v0 * 3)
    if (s.normals.length === n * 3) normals.set(s.normals, v0 * 3)
    if (s.bones) { boneIndices.set(s.bones.indices, v0 * 4); boneWeights.set(s.bones.weights, v0 * 4) }
    if (s.uvs && s.uvs.length === n * 2) uvs.set(s.uvs, v0 * 2)
    const k = s.shade ?? 1
    const flat = s.colour.length === 3
    for (let v = 0; v < n; v++) {
      const o = (v0 + v) * 4
      if (!s.bones) { boneIndices[o] = identityBone; boneWeights[o] = 1 }
      const c = flat ? 0 : v * 4
      colours[o] = s.colour[c] * k
      colours[o + 1] = s.colour[c + 1] * k
      colours[o + 2] = s.colour[c + 2] * k
      colours[o + 3] = s.part
    }
    for (let i = 0; i < s.indices.length; i++) indices[i0 + i] = s.indices[i] + v0
    v0 += n
    i0 += s.indices.length
  }
  return { positions, normals, colours, boneIndices, boneWeights, uvs, indices }
}

/**
 * The crowd's tint, on a plain StandardMaterial (so Babylon's fog and the PEOPLE lights are what they were): the vertex
 * shader picks the instance's colour for the vertex's part out of its packed instance colour and writes it, times the
 * part's baked base colour, into `vColor`, which the material already multiplies in. Hair is cut out by its texture.
 */
class CrowdTint extends MaterialPluginBase {
  private readonly hair: BaseTexture | null
  constructor(material: Material, hair: BaseTexture | null) {
    super(material, 'CrowdTint', 210, { CROWD_HAIRCUT: false }, true, true)
    this.hair = hair
  }
  override getClassName(): string { return 'CrowdTint' }
  override prepareDefines(defines: MaterialDefines): void { defines['CROWD_HAIRCUT'] = !!this.hair }
  override isReadyForSubMesh(): boolean { return !this.hair || this.hair.isReady() }
  override getAttributes(attributes: string[]): void { attributes.push('crowdUV', 'crowdFrame') }
  override getSamplers(samplers: string[]): void { if (this.hair) samplers.push('crowdHairSampler') }
  override getActiveTextures(list: BaseTexture[]): void { if (this.hair) list.push(this.hair) }
  override hasTexture(t: BaseTexture): boolean { return t === this.hair }
  override bindForSubMesh(ub: UniformBuffer): void { if (this.hair) ub.setTexture('crowdHairSampler', this.hair) }
  override getCustomCode(shaderType: string): { [pointName: string]: string } | null {
    if (shaderType === 'vertex') {
      return {
        CUSTOM_VERTEX_DEFINITIONS: `
attribute vec2 crowdUV;
attribute float crowdFrame;
varying vec2 vCrowdUV;
varying float vCrowdPart;
vec3 crowdUnpack(float p) { return vec3(mod(p, 256.0), mod(floor(p / 256.0), 256.0), floor(p / 65536.0)) / 255.0; }
`,
        CUSTOM_VERTEX_MAIN_END: `
#if defined(VERTEXCOLOR) && defined(INSTANCESCOLOR) && defined(INSTANCES)
float crowdPart = color.a;
float crowdPacked = crowdPart < 0.5 ? instanceColor.x : crowdPart < 1.5 ? instanceColor.y : crowdPart < 2.5 ? instanceColor.z
  : crowdPart < 3.5 ? instanceColor.w : crowdPart > 4.5 ? crowdFrame : 16777215.0;
vColor = vec4(color.rgb * crowdUnpack(crowdPacked), 1.0);
vCrowdPart = crowdPart;
#else
vCrowdPart = -1.0;
#endif
vCrowdUV = crowdUV;
`,
      }
    }
    if (shaderType === 'fragment') {
      return {
        CUSTOM_FRAGMENT_DEFINITIONS: `
varying vec2 vCrowdUV;
varying float vCrowdPart;
#ifdef CROWD_HAIRCUT
uniform sampler2D crowdHairSampler;
#endif
`,
        CUSTOM_FRAGMENT_UPDATE_DIFFUSE: `
#ifdef CROWD_HAIRCUT
vec4 crowdHair = texture2D(crowdHairSampler, vCrowdUV);
if (abs(vCrowdPart - ${P_HAIR.toFixed(1)}) < 0.5) {
  if (crowdHair.a < ${MERGE_HAIR_ALPHA.toFixed(3)}) discard;
  baseColor.rgb *= crowdHair.rgb;
}
#endif
`,
      }
    }
    return null
  }
}

/**
 * A baked variant's kit meshes and props as ONE thin-instanced mesh (`MERGE_PARTS`): the face's small parts dropped,
 * the eyes and shoes flat dark, the textures gone but the hair's, the kit's meshes and the props disposed. Disabled
 * until `update` gives it instances.
 */
export function mergedVariant(scene: Scene, name: string, meshes: Mesh[], spec: AvatarSpec, manager: BakedVertexAnimationManager,
  props: { mesh: Mesh; part: 'frame' | 'plain' }[]): Mesh | null {
  const body = meshes.find((m) => m.name.endsWith('.body')) ?? meshes[0]
  const skeleton = body?.skeleton
  if (!body || !skeleton) return null
  const topId = spec.clothes[0]?.id
  const bottomId = spec.clothes[1]?.id
  const sources: MergeSource[] = []
  let hair: BaseTexture | null = null
  const f32 = (d: ArrayLike<number> | null): Float32Array | null => (d ? Float32Array.from(d) : null)
  for (const m of meshes) {
    const n = m.name
    // (instancedParts says why the morph managers must be disposed, not dropped)
    const mgr = m.morphTargetManager
    m.morphTargetManager = null
    mgr?.dispose()
    const isHair = n.includes('.hair.')
    const isEyes = n.endsWith('.eyes')
    const part = n.endsWith('.body') ? P_SKIN
      : isHair ? P_HAIR
      : isEyes ? (MERGE_EYES ? P_PLAIN : -1)
      : n.endsWith('.cornea') || n.includes('.eyebrows.') || n.includes('.eyelashes.') || n.includes('.tongue.') || n.includes('.teeth.') ? -1
      : topId && n.endsWith(`.clothes.${topId}`) ? P_TOP
      : bottomId && n.endsWith(`.clothes.${bottomId}`) ? P_BOTTOM
      : P_PLAIN
    const pos = f32(m.getVerticesData(VertexBuffer.PositionKind)), nor = f32(m.getVerticesData(VertexBuffer.NormalKind))
    const bi = f32(m.getVerticesData(VertexBuffer.MatricesIndicesKind)), bw = f32(m.getVerticesData(VertexBuffer.MatricesWeightsKind))
    const idx = m.getIndices()
    const kit = m.material as PBRMaterial | null
    if (part >= 0 && pos && nor && idx && bi && bw) {
      const ao = part === P_SKIN ? f32(m.getVerticesData(VertexBuffer.ColorKind)) : null
      const colour: MergeSource['colour'] = part === P_SKIN ? (ao && ao.length === (pos.length / 3) * 4 ? ao : [1, 1, 1])
        : part === P_PLAIN ? (isEyes ? EYE_COLOUR : SHOE_COLOUR) : [1, 1, 1]
      const shade = part === P_SKIN ? SKIN_SHADE : part === P_TOP || part === P_BOTTOM ? CLOTH_SHADE : part === P_HAIR ? (MERGE_HAIR_CUT ? 1 : HAIR_SHADE) : 1
      const cut = isHair && MERGE_HAIR_CUT && kit?.albedoTexture ? kit.albedoTexture : null
      if (cut) hair = cut
      sources.push({ positions: pos, normals: nor, indices: idx, bones: { indices: bi, weights: bw }, colour, shade, part,
        uvs: cut ? f32(m.getVerticesData(VertexBuffer.UVKind)) : null })
    }
    // the kit's proxies (clothes, hair, brows…) each loaded their own textures (avatarkit render/avatar.ts proxyMaterial);
    // the body's and eyes' come from the kit's shared materials, so those are left alone, as instancedParts does
    const proxy = n.includes('.clothes.') || isHair || n.includes('.eyebrows.') || n.includes('.eyelashes.') || n.includes('.teeth.') || n.includes('.tongue.')
    if (kit && proxy) {
      if (kit.albedoTexture && kit.albedoTexture !== hair) kit.albedoTexture.dispose()
      kit.bumpTexture?.dispose()
    }
    kit?.dispose(false, false)
    m.dispose(false, false)
  }
  for (const { mesh, part } of props) {
    mesh.computeWorldMatrix(true)
    const pos = f32(mesh.getVerticesData(VertexBuffer.PositionKind)), nor = f32(mesh.getVerticesData(VertexBuffer.NormalKind))
    const idx = mesh.getIndices()
    if (pos && nor && idx) {
      const w = mesh.getWorldMatrix()
      const p = new Vector3(), q = new Vector3()
      for (let v = 0; v < pos.length; v += 3) {
        Vector3.TransformCoordinatesFromFloatsToRef(pos[v], pos[v + 1], pos[v + 2], w, p)
        Vector3.TransformNormalFromFloatsToRef(nor[v], nor[v + 1], nor[v + 2], w, q)
        q.normalize()
        pos[v] = p.x; pos[v + 1] = p.y; pos[v + 2] = p.z
        nor[v] = q.x; nor[v + 1] = q.y; nor[v + 2] = q.z
      }
      // a prop's base colour is its material's (white for the tinted frame)
      const c = (mesh.material as StandardMaterial | null)?.diffuseColor
      sources.push({ positions: pos, normals: nor, indices: idx, colour: c ? [c.r, c.g, c.b] : [1, 1, 1], part: part === 'frame' ? P_FRAME : P_PLAIN })
    }
    const mat = mesh.material
    mesh.dispose(false, false)
    // (a bike's materials are shared among its meshes: the caller disposes those)
    if (!mesh.name.startsWith('crowdBike')) mat?.dispose()
  }
  if (sources.length === 0) return null
  const g = mergeCrowdGeometry(sources, skeleton.bones.length)
  const mesh = new Mesh(name, scene)
  mesh.setVerticesData(VertexBuffer.PositionKind, g.positions, false, 3)
  mesh.setVerticesData(VertexBuffer.NormalKind, g.normals, false, 3)
  mesh.setVerticesData(VertexBuffer.ColorKind, g.colours, false, 4)
  mesh.setVerticesData(VertexBuffer.MatricesIndicesKind, g.boneIndices, false, 4)
  mesh.setVerticesData(VertexBuffer.MatricesWeightsKind, g.boneWeights, false, 4)
  mesh.setVerticesData('crowdUV', g.uvs, false, 2)
  mesh.setIndices(g.indices, g.positions.length / 3)
  // the part id rides in the colour's alpha: it is not transparency
  mesh.hasVertexAlpha = false
  mesh.skeleton = skeleton
  mesh.numBoneInfluencers = 4
  mesh.bakedVertexAnimationManager = manager
  mesh.thinInstanceRegisterAttribute('bakedVertexAnimationSettingsInstanced', 4)
  mesh.thinInstanceRegisterAttribute('color', 4)
  mesh.thinInstanceRegisterAttribute('crowdFrame', 1)
  mesh.thinInstanceCount = 0
  mesh.alwaysSelectAsActiveMesh = true
  mesh.isPickable = false
  mesh.renderingGroupId = 3
  mesh.layerMask = 0x0fffffff | PEOPLE
  const mat = new StandardMaterial(`${name}.crowd`, scene)
  mat.diffuseColor.set(1, 1, 1)
  mat.specularColor.set(0.08, 0.08, 0.08)
  mat.emissiveColor.set(0.08, 0.075, 0.07)   // a little lift, so the shaded side is not a silhouette
  mat.backFaceCulling = !MERGE_TWO_SIDED
  mat.twoSidedLighting = MERGE_TWO_SIDED
  new CrowdTint(mat, hair)
  mesh.material = mat
  if (FREEZE_SKELETONS) {
    // the bake holds every pose it needs and nothing moves these bones again: no recomputing them each frame
    skeleton.getTransformMatrices(mesh)
    skeleton.prepare = (): void => {}
  }
  mesh.setEnabled(false)
  // (built once and never read back: the CPU copy dropped once uploaded where no lost context is restored — docs/MAP-MEMORY.md)
  if (!keepGeometry()) mesh.geometry?.clearCachedData()
  return mesh
}

/**
 * Both hands on a pram's handle: after the walk has posed the body, each arm is turned (a two-bone reach, the elbows
 * dropped down and out) so its hand meets the handle, which rides with the root. The kit's bones rest with identity
 * rotations, so a bone's rest direction is its child's offset, and its world turn is just the turn onto the new one.
 */
function handleHold(root: TransformNode, nodes: TransformNode[]): { handle: Vector3; apply: () => void } | null {
  const by = (b: string): TransformNode | undefined => nodes.find((n) => n.name.endsWith(`.${b}`))
  const hips = by('hips')
  const arms = limbs(nodes, 'shoulder', 'upperArm', 'forearm', 'hand')
  if (!hips || !arms) return null
  root.computeWorldMatrix(true)
  for (const n of nodes) n.computeWorldMatrix(true)
  const sh = arms[0].upper.getAbsolutePosition()
  const handle = new Vector3(0, hips.getAbsolutePosition().y + PRAM_HANDLE_UP, sh.z + PRAM_REACH)
  const apply = (): void => {
    for (const a of arms) {
      // the hand on its own side of the handle (+x is the body's left, the kit's .L side)
      const side = Math.sign(a.upper.getAbsolutePosition().x) || a.s
      twoBone(a, new Vector3(side * PRAM_HANDS / 2, handle.y + PRAM_WRIST_UP, handle.z - PRAM_WRIST_BACK), new Vector3(side * 0.6, -1, -0.5))
    }
  }
  return { handle, apply }
}

type Limb = { s: 1 | -1; parent: TransformNode; upper: TransformNode; fore: TransformNode; end: TransformNode }

/** a pair of limbs (left, right) by the kit's bone names: the parent each hangs from, its two bones and its end */
function limbs(nodes: TransformNode[], parent: string, upper: string, fore: string, end: string): Limb[] | null {
  const by = (b: string): TransformNode | undefined => nodes.find((n) => n.name.endsWith(`.${b}`))
  const out: Limb[] = []
  for (const s of [1, -1] as const) {
    const k = s > 0 ? 'L' : 'R'
    const p = by(parent.includes('.') || parent === 'hips' ? parent : `${parent}.${k}`), u = by(`${upper}.${k}`), f = by(`${fore}.${k}`), e = by(`${end}.${k}`)
    if (!p || !u || !f || !e) return null
    out.push({ s, parent: p, upper: u, fore: f, end: e })
  }
  return out
}

/**
 * A two-bone reach: turn `upper` and `fore` so `end` meets `T` (root frame), the middle joint bent toward `pole`. The
 * kit's bones rest with identity rotations, so a bone's rest direction is its child's offset, and its world turn is
 * just the turn onto the new one; each local is that under its parent's world turn.
 */
function twoBone(l: Limb, T: Vector3, poleDir: Vector3): void {
  const { upper, fore, end } = l
  const S = upper.getAbsolutePosition().clone()
  const Lu = fore.position.length(), Lf = end.position.length()
  const toT = T.subtract(S)
  const d = Math.max(0.05, Math.min(toT.length(), (Lu + Lf) * 0.999))
  const u = toT.normalize()
  const along = (Lu * Lu - Lf * Lf + d * d) / (2 * d)
  const h = Math.sqrt(Math.max(0, Lu * Lu - along * along))
  const pole = poleDir.clone()
  pole.subtractInPlace(u.scale(Vector3.Dot(pole, u))).normalize()
  const E = S.add(u.scale(along)).add(pole.scale(h))
  const qU = new Quaternion(), qF = new Quaternion(), tmp = new Quaternion(), inv = new Quaternion()
  Quaternion.FromUnitVectorsToRef(fore.position.normalizeToNew(), E.subtract(S).normalize(), qU)
  const restF = end.position.normalizeToNew().applyRotationQuaternion(qU)
  Quaternion.FromUnitVectorsToRef(restF, T.subtract(E).normalize(), tmp)
  tmp.multiplyToRef(qU, qF)
  l.parent.absoluteRotationQuaternion.conjugateToRef(inv)
  inv.multiplyToRef(qU, upper.rotationQuaternion!)
  qU.conjugateToRef(inv)
  inv.multiplyToRef(qF, fore.rotationQuaternion!)
  upper.computeWorldMatrix(true)
  fore.computeWorldMatrix(true)
  end.computeWorldMatrix(true)
}

/**
 * A skater's stance on the board (render/skateboard.ts): the body side-on to the way it rolls (travel is its −x), hips
 * dropped into a crouch, feet wide on the deck over the trucks, knees forward, arms a little out for balance, and the
 * head and neck turned to look where it is going. Applied over the kit's idle loop each baked frame.
 */
function skateStance(root: TransformNode, nodes: TransformNode[]): { apply: () => void } | null {
  const by = (b: string): TransformNode | undefined => nodes.find((n) => n.name.endsWith(`.${b}`))
  const hips = by('hips'), neck = by('neck'), head = by('head'), spine = by('spine')
  const legs = limbs(nodes, 'hips', 'thigh', 'shin', 'foot')
  const arms = limbs(nodes, 'shoulder', 'upperArm', 'forearm', 'hand')
  if (!hips || !legs || !arms) return null
  root.computeWorldMatrix(true)
  for (const n of nodes) n.computeWorldMatrix(true)
  // the ankles' height over the ground standing, so they keep it over the deck
  const ankle = Math.min(...legs.map((l) => l.end.getAbsolutePosition().y))
  const twist = (n: TransformNode | undefined, yaw: number, roll = 0): void => {
    if (!n) return
    n.rotationQuaternion!.multiplyInPlace(Quaternion.RotationYawPitchRoll(yaw, 0, roll))
  }
  const apply = (): void => {
    hips.position.y -= SKATE.crouch
    twist(spine, SKATE.spineYaw)
    twist(neck, SKATE.lookYaw * 0.4)
    twist(head, SKATE.lookYaw * 0.6)
    hips.computeWorldMatrix(true)
    for (const n of nodes) n.computeWorldMatrix(true)
    for (const l of legs) {
      // +x is the body's left: the left foot on the deck's +x end
      const side = Math.sign(l.upper.getAbsolutePosition().x) || l.s
      twoBone(l, new Vector3(side * SKATE.feet / 2, ankle + SKATE.deck, 0.02), new Vector3(side * 0.3, 0, 1))
    }
    for (const a of arms) {
      const side = Math.sign(a.upper.getAbsolutePosition().x) || a.s
      const sh = a.upper.getAbsolutePosition()
      twoBone(a, new Vector3(side * SKATE.armOut, sh.y - SKATE.armDrop, sh.z + (side > 0 ? 0.12 : -0.08)), new Vector3(0, -0.6, -1))
    }
  }
  return { apply }
}

/** One stride of the kit's walk (or run) at this pace, found by watching its gait phase wrap: 0..1 per stride. */
async function strideOf(avatar: Avatar, pace: number): Promise<number> {
  // walk, and settle into it before recording: the animator eases its speed and its gait blend
  // the kit's walk becomes a run of its own accord above about 2.6 m/s
  avatar.setMotion({ mode: 'walk', speed: pace })
  avatar.animator.snap()
  for (let i = 0; i < 90; i++) avatar.update(1 / 60)
  const step = 1 / 600
  let t = 0
  let wraps = 0
  let start = 0
  let last = avatar.animator.gaitPhase
  while (wraps < 2 && t < 5) {
    avatar.update(step)
    t += step
    const p = avatar.animator.gaitPhase
    if (p < last) {
      wraps++
      if (wraps === 1) start = t
    }
    last = p
  }
  return t - start
}

/**
 * The strangers' own light: the same sun as everything else, but a sky term washed toward white and a warm
 * bounce from the street below, instead of the trees' saturated blue sky — which, in shade, turned light
 * skin green (see layers.ts). Created once per scene; lights only meshes carrying the PEOPLE bit.
 */
export function peopleLights(scene: Scene): void {
  if (scene.lights.some((l) => l.name === 'people')) return
  const sky = new HemisphericLight('people', new Vector3(0, 1, 0), scene)
  const s = DAYLIGHT.skyColour
  sky.diffuse = new Color3(0.55 + s.r * 0.35, 0.55 + s.g * 0.3, 0.55 + s.b * 0.22)
  sky.groundColor = new Color3(0.42, 0.37, 0.33)
  sky.specular = new Color3(0, 0, 0)
  // balanced so a light skin in full sun peaks just under white: over-lit, red AND green clip and it reads yellow
  sky.intensity = 0.5 * (1 - 0.3 * OVERCAST)
  sky.includeOnlyWithLayerMask = PEOPLE
  const sun = new DirectionalLight('people-sun', DAYLIGHT.sun.clone(), scene)
  sun.diffuse = new Color3(DAYLIGHT.sunColour.r, DAYLIGHT.sunColour.g, DAYLIGHT.sunColour.b)
  sun.intensity = 0.62 * (0.2 + 0.8 * Math.min(1, DAYLIGHT.sunColour.r))
  sun.specular = new Color3(0.04, 0.04, 0.04)
  sun.includeOnlyWithLayerMask = PEOPLE
}

/**
 * What people wear in a city street. The kit's random wardrobe is a beach's — swimming trunks, short denim
 * shorts, crop tops — and a crowd of strangers in what read, at twenty metres, as bikini bottoms is not a
 * Paris street (user report, 2026-09-21). So the top and the bottoms are replaced — mostly from everyday
 * clothes, two variants in ten from athletic kit (someone out for a run), and one woman in three in a dress over
 * tights. The body, face and hair stay the kit's.
 */
const CITY_WARDROBE = {
  // Mostly a plain t-shirt in a colour (the top is tinted with the walker's colour), by repetition: a pick is
  // uniform. The striped "shirt" is a long-sleeved CROP top and the peasant blouses sit above the waist: a street
  // where one woman in three — and some men — showed a midriff read as a beach (BUGS.md #51). One blouse in the
  // list, for a little variety; no crop tops at all.
  topsF: ['joepal_crude_t-shirt_female', 'joepal_crude_t-shirt_female', 'joepal_crude_t-shirt_female', 'joepal_crude_t-shirt_female',
    'joepal_crude_t-shirt_female', 'mindfront_knitted_sweater_01', 'mindfront_knitted_sweater_02', 'elvs_hooded_sweat_jacket1',
    'janexx_old_female_sweater', 'punkduck_lace_up_blouse'],
  topsM: ['elvs_crude_t-shirt_male', 'elvs_crude_t-shirt_male', 'elvs_crude_t-shirt_male', 'toigo_basic_tucked_t-shirt',
    'toigo_basic_tucked_t-shirt', 'namuhekam_male_polo_shirt', 'mindfront_knitted_sweater_01', 'elvs_hooded_sweat_jacket1'],
  bottomsF: ['mindfront_female_trousers_1', 'punkduck_female_tight_jeans', 'elvs_gored_midi_skirt', 'elvs_pencil_skirt',
    'punkduck_jeans_skirt', 'elvs_asymmetrical_skirt'],
  bottomsM: ['mindfront_male_trousers_1', 'mindfront_male_trousers_2', 'punkduck_male_classic_jeans', 'cortu_cargo_pants'],
  athleticTops: ['mindfront_tank_top_01', 'elvs_male_logo_tshirt1', 'elvs_lara_tank1'],
  athleticBottoms: ['elvs_male_swim_shorts1'],
  // everyday dresses to the knee: the fluted halter was a floor-length gown and the "midi" nearly one, and
  // with so few variants baked one gown was a large share of the street (BUGS.md #13)
  dresses: ['toigo_shift_dress', 'mindfront_f_dress_11', 'mindfront_f_dress_02', 'elvs_halter_dress_knee_length',
    'toigo_camisole_dress_with_full_skirt', 'aethelraed_flapper_dress', 'toigo_halter_dress_knee_length'],
}

/**
 * …and in Paris, the coats: a winter coat on one woman in five and one man in six, a suit jacket on some of the men
 * (owner, 2026-10-29: Paris's "outfits on NPCs" are its own). Set by `wardrobeFor` (game.ts, by region).
 */
const PARIS_WARDROBE = {
  ...CITY_WARDROBE,
  /*
   * Not San Francisco's T-shirts (owner, 2026-10-29: "paris is not SF in clothing, people tend not to wear shorts and T
   * shirts, partly due to cold, partly due to dressier standards. except runners and cyclists of course"): sweaters,
   * cardigans, coats, a blouse, the Breton stripe, a suit jacket; one T-shirt in the lot. The bottoms are trousers, jeans
   * and skirts already, and the athletic kit is the runners' and the cyclists'.
   */
  topsF: ['mindfront_knitted_sweater_01', 'mindfront_knitted_sweater_02', 'mindfront_knitted_sweater_01', 'mindfront_cardigan_long_open_front',
    'mindfront_cardigan_long_open_front', 'punkduck_winter_coat', 'punkduck_winter_coat', 'punkduck_winter_coat', 'punkduck_lace_up_blouse',
    'janexx_old_female_sweater', 'ews_striped_shirt', 'joepal_crude_t-shirt_female'],
  topsM: ['mindfront_knitted_sweater_01', 'mindfront_knitted_sweater_02', 'toigo_fisherman_sweater', 'namuhekam_male_polo_shirt',
    'punkduck_winter_coat', 'punkduck_winter_coat', 'toigo_male_suit_tie_and_jacket', 'toigo_male_suit_tie_and_jacket',
    'ews_striped_shirt', 'elvs_crude_t-shirt_male'],
}
let wardrobe = CITY_WARDROBE
export function wardrobeFor(region: string | undefined): void { wardrobe = region === 'paris' ? PARIS_WARDROBE : CITY_WARDROBE }

/** women dressed so far, so one in three gets a dress — a fixed share, not a dice roll that can come up none */
let women = 0

export function cityClothes(spec: AvatarSpec, seed: number, index: number): AvatarSpec {
  let h = seed >>> 0
  const next = (): number => { h = (Math.imul(h ^ (h >>> 15), 0x2c1b3c6d) + 0x9e3779b9) >>> 0; return h / 4294967296 }
  const pick = <T>(list: readonly T[]): T => list[Math.floor(next() * list.length)]
  const fem = (spec.macros.Gender ?? 0.5) < 0.5
  const clothes = spec.clothes.slice()
  const kind = index % 10
  if (index < 0) {
    // a cyclist: everyday top, and trousers — a skirt's cloth hangs through the saddle
    clothes[0] = { ...clothes[0], id: pick(fem ? wardrobe.topsF : wardrobe.topsM) }
    clothes[1] = { ...clothes[1], id: pick(fem ? wardrobe.bottomsF.filter((b) => !b.includes('skirt')) : wardrobe.bottomsM) }
  } else if (kind < 2) {
    clothes[0] = { ...clothes[0], id: pick(wardrobe.athleticTops.filter((t) => fem || t !== 'elvs_lara_tank1')) }
    clothes[1] = { ...clothes[1], id: pick(wardrobe.athleticBottoms) }
  } else if (fem && women++ % 3 === 0) {
    // one woman in three in a dress
    // the dress is the "top" (tinted with the walker's top colour) and tights the "bottoms"
    clothes[0] = { ...clothes[0], id: pick(wardrobe.dresses) }
    clothes[1] = { ...clothes[1], id: 'kwnet_at_pantyhose01' }
  } else {
    clothes[0] = { ...clothes[0], id: pick(fem ? wardrobe.topsF : wardrobe.topsM) }
    clothes[1] = { ...clothes[1], id: pick(fem ? wardrobe.bottomsF : wardrobe.bottomsM) }
  }
  return { ...spec, clothes }
}
