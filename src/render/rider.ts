/**
 * The player, as the avatar kit's body on the avatar kit's bike.
 *
 * Not a hand-built one. `avatarkit` is the platform's own human — MakeHuman geometry, proper
 * skin and clothes, a cycling and a running gait — and it is what Trail Trainer and the rest of the platform
 * put on screen. A city game inventing its own box person would be both worse and inconsistent with every
 * other game the rider has played. The strangers on the pavement stay cheap (there are two hundred of them);
 * the player is one body and worth the cost.
 *
 * The body is built off the main thread and takes a moment, so `create` returns immediately and the rider
 * appears when it is ready. The ride runs either way — a city that is still streaming in should not also be
 * waiting on a face.
 *
 * The crank angle comes from the ride model rather than from a cadence invented here, which is what makes
 * coasting read: stop pedalling and the legs stop while the wheels keep turning.
 */
import { Color3, Material, Matrix, Plane, Quaternion, TransformNode, Vector3 } from '@babylonjs/core/Legacy/legacy'
import type { AbstractMesh, Scene } from '@babylonjs/core'
import {
  Avatar,
  Bike,
  GeometryService,
  PRESETS,
  suggestQuality,
  normalizeSpec,
  cloneSpec,
  type AvatarSpec,
  type Preset,
  type BikeFit,
} from 'avatarkit'
import { initAssets } from '../assets.ts'
import { aimBone, ik2, jointAt, levelFoot, ramp, refreshDown, setWorld, spline } from './rider-moves.ts'

/** what the body is doing: riding the bike, or on its feet */
export type RiderLoco = 'bike' | 'foot'
export interface Spot { x: number; z: number; heading: number }
export interface BikeLook { frame: string; accent?: string }

/**
 * Standalone the kit's assets sit next to the page (`public/mh` and `public/env` are symlinks into the kit);
 * on Dandyhorse the platform serves them at `/avatars/`, and this is the one place that changes.
 *
 * The base has to be an ABSOLUTE url. The kit builds bodies in a worker, and a relative `./mh/` there
 * resolves against the worker's own script rather than the page, which quietly fetches index.html and fails
 * with a JSON parse error.
 */
// (where the kit's assets come from, bucket or public/, is set up by initAssets: src/assets.ts)

/** a recolour: skin, hair, top and bottoms */
export interface RiderLook { skin: string; hair: string; top: string; bottom: string }

export interface RiderOptions {
  preset?: Preset
  spec?: AvatarSpec
  bikeColour?: string
  /** 'walk' is the gait for someone on the pavement; a runner uses the treadmill device */
  gait?: 'walk' | 'run'
  /** the kit's level of detail; the crowd uses 'low', the player whatever the machine can afford */
  quality?: 'low' | 'medium' | 'high'
  /**
   * Build the face's expression morph targets. Off on the phone tiers (tier.ts `expressions`): each one is
   * another copy of the whole body's vertices, and the rider is seen from behind.
   */
  expressions?: boolean
}

interface SwitchState {
  kind: 'off' | 'on'
  /** 'walk' to the bike, 'turn' to face along it, then 'move': the swing over the saddle */
  phase: 'walk' | 'turn' | 'move'
  t: number
  /** progress of the swing over the saddle: 0 seated, 1 standing beside the bike (a dismount runs 0 to 1, a mount 1 to 0) */
  p: number
  /** where the bike stands, and so where the swing happens */
  bike: Spot
  hide: boolean
  roll0: number
  crank: number
  wx: number; wz: number; wh: number
  /** pace of the walk to the bike, m/s; chosen on its first frame from the distance */
  walkV?: number
  motion: Parameters<Avatar['setMotion']>[0]
  done: (s: Spot | null) => void
}

export class Rider {
  private readonly scene: Scene
  private readonly root: TransformNode
  private readonly body: TransformNode
  private avatar?: Avatar
  private bike?: Bike
  private loco: RiderLoco
  private bikeColourDef = '#c8482f'
  private bikeHolder: TransformNode
  private sw: SwitchState | null = null
  private parked: Spot | null = null
  private ankleH = 0.08
  private spotOff = { x: 0, z: 0 }
  private override: { x: number; z: number; h: number; t: number } | null = null
  private pos = { x: 0, z: 0 }
  private hd = 0
  private lastAt = { x: 0, z: 0 }
  private lastHd = 0
  private lastGY = 0
  private travelled = 0
  private claimed = 0
  private gait: 'walk' | 'run' = 'run'

  private constructor(scene: Scene, mode: 'bike' | 'foot') {
    this.scene = scene
    this.loco = mode
    this.bikeHolder = new TransformNode('riderBikeHolder', scene)
    this.root = new TransformNode('rider', scene)
    this.body = new TransformNode('riderBody', scene)
    this.body.parent = this.root
  }

  /** Returns at once; the body turns up when it has been built. */
  static create(scene: Scene, device: 'bike' | 'treadmill' | 'foot', opts: RiderOptions = {}): Rider {
    const rider = new Rider(scene, device === 'bike' ? 'bike' : 'foot')
    rider.gait = opts.gait ?? 'run'
    rider.ready = rider.build(opts).catch((e: unknown) =>
      console.warn('rider:', e instanceof Error ? e.message : String(e)))
    return rider
  }

  /** Settles when the body is on screen (or has failed to build, which is logged). */
  ready: Promise<void> = Promise.resolve()

  private async build(opts: RiderOptions): Promise<void> {
    const spec = normalizeSpec(opts.spec ?? (opts.preset ?? PRESETS[0]).spec)
    const quality = opts.quality ?? suggestQuality(this.scene.getEngine())
    this.quality = quality
    await initAssets()
    const geometry = await new GeometryService().request(spec, quality)
    if (!geometry) return
    this.measure(geometry)
    const avatar = new Avatar(this.scene, spec, {
      geometry, quality, name: 'player', expressions: opts.expressions ?? true,
    })
    /**
     * Straight after the avatar is constructed, not after it is ready.
     *
     * The kit turns on ACES tone mapping for its own PBR skin, and that is right for a body lit by an HDRI
     * and wrong for everything else here: the buildings, the road and the sky are drawn by hand-written
     * shaders that already output display-ready colour, and running them through a film curve a second time
     * washes the whole city out. Doing this only once the body was ready left several seconds of washed-out
     * city at the start of every session — long enough to be the first thing a rider sees.
     */
    const ip = this.scene.imageProcessingConfiguration
    ip.toneMappingEnabled = false
    ip.exposure = 1
    /**
     * And, crucially, NOT as a post-process.
     *
     * The kit switches image processing to a full-screen pass so its PBR skin is graded consistently. That
     * pass then also runs over the buildings, the road and the sky — which are drawn by hand-written shaders
     * that already output display-ready colour — and puts them through a linear-to-sRGB conversion a second
     * time. The whole city came out about a third brighter and visibly flatter, with no setting anywhere
     * obviously wrong: tone mapping was off, exposure was 1, there were no post-processes on the camera, and
     * every shader uniform was identical. `applyByPostProcess` was the one bit of state that differed.
     *
     * Left off, Babylon applies image processing per material instead, which is what the avatar's own
     * materials want and what everything else here is indifferent to.
     */
    ip.applyByPostProcess = false
    this.scene.environmentIntensity = 0.85
    avatar.root.parent = this.body
    this.pendingAvatar = avatar
    this.bikeColourDef = opts.bikeColour ?? this.bikeColourDef
    this.ankleH = geometry.rig.ankleH
    this.makeBike()
    if (this.loco === 'foot') this.bike?.root.setEnabled(false)
    avatar.setMotion(this.loco === 'bike' ? { mode: 'cycle', cadence: 0, speed: 0 } : { mode: 'idle', speed: 0 })
    avatar.animator.snap()
    // held back until the skin and clothes are on, so it never appears half-painted
    avatar.root.setEnabled(false)
    await avatar.whenReady()
    avatar.root.setEnabled(true)
    this.avatar = avatar
    this.claimRenderingGroup()
    this.applyHead()
    this.base = cloneSpec(avatar.spec)
    if (this.look) this.dress(this.look)
    if (this.pendingWear) { const w = this.pendingWear; this.pendingWear = null; void this.wear(w) }
  }

  /** the kit builds the bike around this rider's own measurements, so the feet reach the pedals */
  private makeBike(): void {
    const av = this.avatar ?? this.pendingAvatar
    if (!av) return
    this.bike = new Bike(this.scene, av.animator.fit, {
      name: 'riderBike', color: this.bikeColourDef, accent: '#f6f3ea',
    })
    this.bike.root.parent = this.loco === 'bike' && !this.sw ? this.body : this.bikeHolder
    if (this.bikeLook) this.setBikeColour(this.bikeLook.frame, this.bikeLook.accent)
    this.claimed = -1
  }
  private pendingAvatar?: Avatar
  /** the avatar's bike measurements, for building more standing bikes that match; null until the body is built */
  get bikeFit(): BikeFit | null { return this.avatar?.animator.fit ?? null }

  /**
   * Put the rider in the same rendering group as the buildings.
   *
   * The city's ground is drawn as ordered layers and Babylon CLEARS THE DEPTH BUFFER between rendering
   * groups, so anything left in the default group 0 is drawn and then painted over by the road on top of it.
   * The kit's meshes arrive in group 0, so the rider was being buried by the street they were riding on —
   * only the limbs that happened to be drawn in the transparent pass survived, which is why a pair of arms
   * and legs floated down the road with no body between them.
   */
  private claimRenderingGroup(): void {
    for (const m of this.meshes()) m.renderingGroupId = 3
  }

  /**
   * And drawn AFTER the city, within that group: last in the scene's mesh list, which is the order opaque meshes are
   * drawn in. The skin's subsurface scattering is a screen-space pass over the pixels the pre-pass marked as skin, and
   * the city's own shaders do not write that mark — so a building drawn after the body, in front of it, left the
   * body's mark under the wall, and the skin was painted over the wall: a pale, bare rider showing through a building
   * the rider had clipped into, clothes and all gone (owner, 2026-10-14; reproduced on the iPhone tier). Drawn last,
   * the body behind a wall fails the depth test and marks nothing. Tiles stream in all the time and are appended
   * after the rider, so this is checked every frame and costs nothing while the rider is already last.
   */
  private drawLast(): void {
    const list = this.scene.meshes
    const mine = this.meshes()
    if (!mine.length || mine.includes(list[list.length - 1] as AbstractMesh)) return
    const own = new Set<unknown>(mine)
    const rest = list.filter((m) => !own.has(m))
    const ours = list.filter((m) => own.has(m))
    if (!ours.length) return
    list.length = 0
    list.push(...rest, ...ours)
  }

  private look: RiderLook | null = null
  /** the spec as built, before any dress() */
  private base: ReturnType<typeof cloneSpec> | null = null

  /*
   * FIRST PERSON (owner, 2026-11-27: "must show arms and bike itself, not just be body-less"). The avatar kit's
   * cycling pose is upright, with the hands ~0.65 m straight under the eyes, so from the true eye the arms and the
   * bike are out of any sane view — hence the viewmodel below.
   *
   * VIEWMODEL (owner chose it, 2026-11-27; "arms would either go out of frame or connect to the chest"): the camera
   * sits at the true eyes, and in first person only the bike is drawn `FPV_SHIFT` further forward and the arms are
   * re-posed to reach its grips from shoulders moved below the bottom of the frame (two-bone IK, elbows out and
   * down), so the arms come up into the picture from out of it, hands on the bars, as when a rider looks down.
   * The legs stay put (out of sight below); the rider's shadow shows the change. The skin the moved shoulders
   * stretch from the chest is clipped off (`FPV_CLIP_Z`), the cut drawn two-sided so nothing reads hollow.
   *
   * The head is collapsed (its bone scaled to nothing: skull, hair, eyes and all go with it) rather than hidden by
   * layer or clip plane, so it is out of every pass — the skin pre-pass and the AO depth too. Its shadow goes with it.
   */
  private eyeFromHead: Vector3 | null = null
  private firstPerson = false
  private lastRoll = 0
  /** the camera from the eyes, in the body's frame, m: behind them (+), and above */
  static FPV_BACK = 0
  static FPV_UP = 0
  /** the bike (and so the grips, and the hands on them) forward of where it really is, in first person, m */
  static FPV_SHIFT = 0.65
  /** the hands a little below the grips' shifted place, m: lower in the frame */
  static FPV_HAND_DROP = 0
  /** the shoulder joints moved forward, down and out, m (body frame): below the bottom of the frame, so the arms
   *  come up into the picture from out of it, as a real rider's do when they look down */
  static FPV_SH_FWD = 0.6
  static FPV_SH_DROP = 0.56
  static FPV_SH_OUT = 0.05
  /** where on the hand it holds the bar: this far from the wrist towards the fingers' roots (1 = at them) */
  static FPV_GRIP_ALONG = 0.8
  /** how much of the forearm's new slope the wrist follows, 0–1 */
  static FPV_WRIST_FOLLOW = 0.25
  /** which way the elbows bend: out (this much) and down */
  static FPV_ELBOW_OUT = 0.7
  /** in first person the body is drawn only forward of this, m (body frame): the arms, not the skin the moved
   *  shoulders stretch back to the chest */
  static FPV_CLIP_Z = 0.35
  private shoulderRest = new Map<string, Vector3>()
  private clip = new Plane(0, 0, 0, 0)
  private culled = new Map<Material, { cull: boolean; two: boolean }>()
  setFirstPerson(on: boolean): void {
    this.firstPerson = on
    this.applyHead()
    this.applyViewmodel()
  }
  /** after each `avatar.update`: the shoulders (and so the arms) and the bike moved for the viewmodel, or put back */
  private applyViewmodel(): void {
    const a = this.avatar
    if (!a) return
    const on = this.firstPerson && !this.standing && this.loco === 'bike' && !this.sw
    if (this.bike && this.bike.root.parent === this.body) this.bike.root.position.z = on ? Rider.FPV_SHIFT : 0
    if (on) {
      // this frame's placement (`update` has just moved the root): a frame stale is a quarter metre at speed
      this.root.computeWorldMatrix(true)
      const bw = this.body.computeWorldMatrix(true)
      const f = Vector3.TransformNormal(Vector3.Forward(), bw).normalize()
      const p0 = Vector3.TransformCoordinates(new Vector3(0, 0, Rider.FPV_CLIP_Z), bw)
      // Babylon drops what is on the plane's positive side: everything behind p0
      this.clip.normal.copyFromFloats(-f.x, -f.y, -f.z)
      this.clip.d = Vector3.Dot(f, p0)
    }
    for (const m of a.getMeshes()) {
      const mat = m.material as (Material & { twoSidedLighting?: boolean }) | null
      if (!mat) continue
      mat.clipPlane = on ? this.clip : null
      // the cut sleeves, seen into, lit like their outsides: they read as solid arms, not hollow tubes
      const was = this.culled.get(mat)
      if (on && !was) {
        this.culled.set(mat, { cull: mat.backFaceCulling, two: !!mat.twoSidedLighting })
        mat.backFaceCulling = false
        if ('twoSidedLighting' in mat) mat.twoSidedLighting = true
      } else if (!on && was) {
        mat.backFaceCulling = was.cull
        if ('twoSidedLighting' in mat) mat.twoSidedLighting = was.two
        this.culled.delete(mat)
      }
    }
    const bw = this.body.getWorldMatrix()
    const toW = (x: number, y: number, z: number) => Vector3.TransformNormal(new Vector3(x, y, z), bw)
    for (const side of ['L', 'R']) {
      const sh = a.nodes.get(`shoulder.${side}`)
      const ua = a.nodes.get(`upperArm.${side}`)
      const fa = a.nodes.get(`forearm.${side}`)
      const hd = a.nodes.get(`hand.${side}`)
      const chest = sh?.parent as TransformNode | null | undefined
      if (!sh || !ua || !fa || !hd || !chest) continue
      let rest = this.shoulderRest.get(side)
      if (!rest) { rest = sh.position.clone(); this.shoulderRest.set(side, rest) }
      sh.position.copyFrom(rest)
      if (!on) continue
      // the kit's own hand, and where the viewmodel wants it: on the shifted grip
      const sgn = side === 'L' ? -1 : 1
      refreshDown(hd)
      const H0 = hd.getAbsolutePosition().clone()
      const handW = hd.getWorldMatrix().clone()
      const kitFore = H0.subtract(fa.getAbsolutePosition()).normalize()
      // the palm's hold on the bar: out along the hand (towards its fingers' roots) from the wrist. It is that point,
      // not the wrist, that is pinned to the shifted grip, so turning the hand cannot lift it off the bar
      const kids = hd.getChildTransformNodes(true)
      const along = new Vector3()
      for (const k of kids) along.addInPlace(k.getAbsolutePosition())
      if (kids.length) along.scaleInPlace(1 / kids.length).subtractInPlace(H0)
      const gripOff = along.scale(Rider.FPV_GRIP_ALONG)
      const G = H0.add(gripOff).addInPlace(toW(0, -Rider.FPV_HAND_DROP, Rider.FPV_SHIFT))
      // the shoulder out of the picture
      sh.position.addInPlace(Vector3.TransformNormal(toW(sgn * Rider.FPV_SH_OUT, -Rider.FPV_SH_DROP, Rider.FPV_SH_FWD),
        Matrix.Invert(chest.getWorldMatrix())))
      refreshDown(hd)
      // two-bone IK from there to the grip, the elbow bending out and down
      const S = ua.getAbsolutePosition().clone()
      const E0 = fa.getAbsolutePosition().clone()
      const la = Vector3.Distance(S, E0)
      const lb = Vector3.Distance(E0, hd.getAbsolutePosition())
      // the hand turned part of the way the forearm turns (all of it and the fingers point off the bar; none and the
      // wrist bends double under the cuff), the forearm's new line taken as the shoulder's to the grip
      const turn = new Quaternion()
      Quaternion.FromUnitVectorsToRef(kitFore, G.subtract(S).normalize(), turn)
      const part = Quaternion.Slerp(Quaternion.Identity(), turn, Rider.FPV_WRIST_FOLLOW)
      const Ht = G.subtract(gripOff.applyRotationQuaternion(part))
      const toT = Ht.subtract(S)
      const d = Math.max(Math.abs(la - lb) + 1e-3, Math.min((la + lb) * 0.999, toT.length()))
      const dir = toT.normalize()
      const x = (la * la - lb * lb + d * d) / (2 * d)
      const h = Math.sqrt(Math.max(0, la * la - x * x))
      const pole = toW(sgn * Rider.FPV_ELBOW_OUT, -1, 0).normalize()
      pole.subtractInPlace(dir.scale(Vector3.Dot(pole, dir))).normalize()
      const E = S.add(dir.scale(x)).addInPlace(pole.scale(h))
      const H = S.add(dir.scale(d))
      aimBone(ua, S, E0, E)
      refreshDown(hd)
      aimBone(fa, E, hd.getAbsolutePosition(), H)
      refreshDown(hd)
      setWorld(hd, handW.multiply(Matrix.Translation(-H0.x, -H0.y, -H0.z))
        .multiply(Matrix.FromQuaternionToRef(part, new Matrix())).multiply(Matrix.Translation(H.x, H.y, H.z)))
    }
  }
  private applyHead(): void {
    const head = this.avatar?.nodes.get('head')
    if (head) head.scaling.setAll(this.firstPerson ? 1e-3 : 1)
  }

  /**
   * Where the first-person camera goes, for a rider put at `at`/`heading`/`lean` THIS frame (the pose itself is
   * last frame's: a 60th of a second of pedalling, where a frame of travel at speed would have put the camera
   * metres behind). Null until the body is built.
   */
  eyeAt(at: { x: number; z: number }, heading: number, lean: number, groundY: number, out = new Vector3()): Vector3 | null {
    const a = this.avatar
    const head = a?.nodes.get('head')
    if (!a || !head || !this.eyeFromHead) return null
    // the head joint, into the body's own frame as of last frame (the avatar faces +z there)…
    this.body.computeWorldMatrix(true)
    head.computeWorldMatrix(true)
    const local = Vector3.TransformCoordinates(head.getAbsolutePosition(), Matrix.Invert(this.body.getWorldMatrix()))
      .addInPlace(this.eyeFromHead).addInPlaceFromFloats(0, Rider.FPV_UP, -Rider.FPV_BACK)
    // …and back out through this frame's placement (the same as `update` will give the root and the body)
    // off the bike, or mid-switch: the body's own placement as of the last frame
    if (this.loco === 'foot' || this.sw) return out.copyFrom(Vector3.TransformCoordinates(local, this.body.getWorldMatrix()))
    const roll = this.standing ? 0 : this.tumbleT >= 0 ? this.lastRoll : Math.max(-0.35, Math.min(0.35, lean))
    const m = Matrix.RotationAxis(Vector3.Forward(), roll)
      .multiply(Matrix.RotationYawPitchRoll(heading, 0, 0))
      .multiply(Matrix.Translation(at.x, 0.05 + groundY, at.z))
    return out.copyFrom(Vector3.TransformCoordinates(local, m))
  }

  /**
   * Wear somebody's colours: skin, hair, top and bottoms. A recolour, not a rebuild — the kit keeps the
   * meshes and only repaints them — so a pooled body can take on each walker it is handed to at no cost,
   * and the walker who was a box a moment ago is recognisably the same person now. Before the body has
   * finished building, the look is held and applied when it arrives.
   */
  dress(look: RiderLook | null): void {
    this.look = look
    const a = this.avatar
    if (!a) return
    // null: back to the body as built (GTB's ZOÉ chapters dress the player as her, then hand JM back)
    if (!look) { if (this.base) a.setLook(cloneSpec(this.base)); return }
    const spec = cloneSpec(a.spec)
    spec.skin.color = look.skin
    spec.hair.color = look.hair
    if (spec.clothes[0]) spec.clothes[0].color = look.top
    if (spec.clothes[1]) spec.clothes[1].color = look.bottom
    a.setLook(spec)
  }

  /**
   * Become somebody else entirely: their build, hair and clothes, not only their colours (GTB's story leads: owner,
   * 2026-11-29, Zoé's colours painted on a random body came out with the wrong hair, a coat over the legs and a
   * made-up face). The body is rebuilt from the kit's geometry for `spec`; the bike under it is rebuilt to the new
   * measurements when the rider is on it. Resolves once worn (or given up: no body yet, or replaced meanwhile).
   */
  async wear(specIn: unknown): Promise<void> {
    const a = this.avatar
    if (!a) { this.pendingWear = specIn; return }
    const seq = ++this.wearSeq
    const spec = normalizeSpec(specIn)
    const geometry = await new GeometryService().request(spec, this.quality)
    // a later wear (a lead switch straight after the start's) wins, whichever geometry arrives first
    if (!geometry || this.avatar !== a || seq !== this.wearSeq) return
    a.setSpec(spec, geometry)
    this.measure(geometry)
    this.look = null
    this.base = cloneSpec(a.spec)
    this.claimRenderingGroup()
    this.applyHead()
    // the bike was built to the old body's legs and reach: rebuilt now (on it, or parked under the holder), or once a
    // getting-off/on in progress is over
    if (this.sw) this.bikeStale = true
    else this.refitBike()
    this.claimed = -1
  }
  private pendingWear: unknown = null
  private wearSeq = 0
  private bikeStale = false
  private refitBike(): void {
    this.bikeStale = false
    if (!this.bike) return
    const enabled = this.bike.root.isEnabled()
    const parent = this.bike.root.parent
    this.bike.dispose()
    this.bike = undefined
    this.makeBike()
    const nb = this.bike as Bike | undefined   // (makeBike sets it: the narrowing above does not know)
    if (nb) { nb.root.parent = parent; nb.root.setEnabled(enabled) }
  }
  private quality: ReturnType<typeof suggestQuality> = 'medium'
  /** the eyes' middle at rest, from the head joint (where a first-person camera sits, `eyeAt`), and the ankle height */
  private measure(geometry: { eyes: { positions: ArrayLike<number> }; rig: { joints: { head: number[] }; ankleH: number } }): void {
    const p = geometry.eyes.positions
    let x = 0, y = 0, z = 0
    const n = p.length / 3
    for (let i = 0; i < p.length; i += 3) { x += p[i]; y += p[i + 1]; z += p[i + 2] }
    const h = geometry.rig.joints.head
    this.eyeFromHead = new Vector3(x / n - h[0], y / n - h[1], z / n - h[2])
    this.ankleH = geometry.rig.ankleH
  }

  /** Out of sight, for a recycled body with nobody to be. */
  /**
   * A collision (owner, 2026-09-29): "maybe the bike and avatar tip over… we don't want the player to think they've
   * been seriously injured — it's a fun game, not GTA." A slapstick topple onto one side, a beat on the ground, and
   * back up. `side` is +1 or −1, which way to fall (away from the car). No ragdoll, nothing dramatic.
   */
  tumble(side: 1 | -1): void {
    if (this.tumbleT >= 0) return
    this.tumbleT = 0
    this.tumbleSide = side
  }
  /** still going over, lying there, or getting up: the game holds the ride until this is false */
  get tumbling(): boolean { return this.tumbleT >= 0 }
  private tumbleT = -1
  private tumbleSide: 1 | -1 = 1
  private static readonly FALL = 0.35
  private static readonly DOWN = 0.9
  private static readonly RISE = 0.6
  /** the roll this frame while tumbling, radians; null when not */
  private tumbleRoll(dt: number): number | null {
    if (this.tumbleT < 0) return null
    this.tumbleT += dt
    const t = this.tumbleT
    const over = 1.35 * this.tumbleSide
    const { FALL, DOWN, RISE } = Rider
    let k: number
    if (t < FALL) k = (t / FALL) ** 2                                     // gravity: slow, then all at once
    else if (t < FALL + DOWN) k = 1 - 0.04 * Math.sin((t - FALL) * 18) * Math.exp(-(t - FALL) * 6)  // a little bounce
    else if (t < FALL + DOWN + RISE) { const u = (t - FALL - DOWN) / RISE; k = 1 - u * u * (3 - 2 * u) }
    else { this.tumbleT = -1; return null }
    return over * k
  }

  // ---- getting off and on (owner: GTB dismount, bike swaps) ----
  /** seconds to get off, and to swing back on */
  static DISMOUNT_T = 1.5
  static MOUNT_T = 1.5
  /** how far out to the bike's left the rider stands when off, m */
  static STEP_OUT = 0.55
  /** the bike and body tip towards the left foot as it comes down, rad (positive is left) */
  static TIP = 0.16
  /** a parked bike this near the rider is the one mounted, m */
  static MOUNT_REACH = 4
  /** pace of the walk to the bike, m/s, up to MOUNT_WALK_DIST away; further it is a jog (the kit's run gait) */
  static MOUNT_WALK = 1.4
  static MOUNT_JOG = 3
  static MOUNT_WALK_DIST = 4
  /** the walk over takes no longer than this, s (faster if the bike is further than the jog covers) */
  static MOUNT_WALK_MAX_T = 4
  /** how fast the body turns to face along the bike, rad/s */
  static TURN_RATE = 5
  /** after a dismount, seconds (time constant) for the side-step offset to ease away once walking */
  static OFFSET_EASE = 0.35
  /** swing progress at which the animation passes between sitting (cycle) and standing (idle) */
  static MODE_P = 0.3
  /** the left foot's landing, in the bike's frame (m): out to the left */
  static FOOT_PLANT_X = -0.4
  /** the right foot's path back over the saddle: waypoints as [out right, above the saddle, behind the saddle] m; W3 is [x, above the ground, z] */
  static LEG_W1 = [0.2, 0.12, -0.3]
  static LEG_W2 = [-0.02, 0.1, -0.5]
  static LEG_W3 = [-0.45, 0.2, -0.15]
  /** when the right leg is up and over, as progress ranges of the swing */
  static LEG_P0 = 0.3
  static LEG_P1 = 0.95
  /** the elbow's lean out and down while a hand is on the bars (x out, y, z) */
  static ELBOW_POLE = [0.7, -1, -0.2]

  get locomotion(): RiderLoco { return this.loco }
  get switching(): boolean { return this.sw !== null }
  parkedBike(): Spot | null { return this.parked ? { ...this.parked } : null }

  /**
   * Hand over the parked bike (after a 'park' dismount): the rider forgets it and the caller owns the node, which
   * stands upright where it was left, in no one's parent. Null when nothing is parked.
   */
  releaseParked(): { node: TransformNode; spot: Spot } | null {
    if (!this.parked || !this.bike || this.sw) return null
    const spot = this.parked
    const node = this.bike.root
    node.parent = null
    node.position.set(spot.x, 0.05 + this.lastGY, spot.z)
    node.rotationQuaternion = Quaternion.RotationYawPitchRoll(spot.heading, 0, 0)
    node.setEnabled(true)
    this.bike = undefined
    this.parked = null
    this.claimed = -1
    return { node, spot: { ...spot } }
  }

  /**
   * The whole swap, from riding at a standstill: get off with this bike left standing where it is, walk to the
   * bike at `bikeAt`, get on it (coloured `look`). The old bike goes to the caller as `left`; the rider builds a
   * fresh kit bike of its own for the one it mounts.
   */
  async swapBike(bikeAt: Spot, look: BikeLook): Promise<{ at: Spot; left: { node: TransformNode; spot: Spot } }> {
    await this.switchTo('foot', { bike: 'park' })
    const left = this.releaseParked()
    const at = (await this.switchTo('bike', { bikeAt, look })) ?? { ...bikeAt }
    return { at, left: left ?? { node: new TransformNode('noBike', this.scene), spot: { ...at } } }
  }

  /**
   * Get off ('foot') or on ('bike') with the animation. Called at a standstill. Resolves when done with where the
   * ride continues: for a mount the bike's spot, for a dismount null. `locomotion` flips at once.
   */
  switchTo(to: RiderLoco, opts: { bike?: 'park' | 'hide'; bikeAt?: Spot; look?: BikeLook } = {}): Promise<Spot | null> {
    const here: Spot = { x: this.lastAt.x, z: this.lastAt.z, heading: this.lastHd }
    if (this.sw || to === this.loco) return Promise.resolve(to === 'bike' ? here : null)
    if (opts.look) { this.bikeLook = opts.look }
    const a = this.avatar
    if (to === 'foot') {
      this.loco = 'foot'
      this.gait = 'walk'
      const park = opts.bike !== 'hide'
      if (!a || !this.bike) { this.bike?.root.setEnabled(park); this.parked = park ? here : null; return Promise.resolve(null) }
      this.parkBikeAt(here)
      return new Promise((done) => {
        this.sw = {
          kind: 'off', phase: 'move', t: 0, p: 0, bike: here, hide: !park, roll0: this.lastRoll, crank: 0,
          wx: here.x, wz: here.z, wh: here.heading, motion: { mode: 'cycle', speed: 0 }, done,
        }
        this.syncBike()
      })
    }
    // ---- to the bike
    this.loco = 'bike'
    let spot = opts.bikeAt
    if (!spot) {
      const par = this.parked
      if (par && this.bike && Math.hypot(par.x - this.pos.x, par.z - this.pos.z) <= Rider.MOUNT_REACH) spot = par
      else {
        // none to hand: it appears standing just to the player's right
        const c = Math.cos(this.hd), sn = Math.sin(this.hd)
        spot = { x: this.pos.x + c * Rider.STEP_OUT, z: this.pos.z - sn * Rider.STEP_OUT, heading: this.hd }
      }
    }
    if (!a) { this.parked = null; return Promise.resolve(spot) }
    // the bike to mount: the one parked here, else a fresh one
    if (this.bike && this.parked && opts.bikeAt && Math.hypot(this.parked.x - spot.x, this.parked.z - spot.z) > 0.3) {
      this.bike.root.setEnabled(false)   // the rider's own parked bike is left behind where it was (hidden: no owner)
      this.bike.root.dispose()
      this.bike = undefined
    }
    if (!this.bike) this.makeBike()
    else if (!this.parked) this.bike.root.parent = this.bikeHolder
    if (opts.look && this.bikeLook) this.setBikeColour(this.bikeLook.frame, this.bikeLook.accent)
    this.parkBikeAt(spot, false)
    this.parked = spot
    const s: SwitchState = {
      kind: 'on', phase: 'walk', t: 0, p: 1, bike: spot, hide: false, roll0: 0, crank: this.lastCrank,
      wx: this.pos.x, wz: this.pos.z, wh: this.hd, motion: { mode: 'idle', speed: 0 }, done: () => {},
    }
    return new Promise((done) => { s.done = done; this.sw = s; this.syncBike() })
  }
  private lastCrank = 0

  /** the bike stood in the world at `at` (upright), carried by the holder node */
  private parkBikeAt(at: Spot, keepRoll = true): void {
    const b = this.bike
    if (!b) return
    this.bikeHolder.position.set(at.x, 0.05 + this.lastGY, at.z)
    this.bikeHolder.rotationQuaternion = Quaternion.RotationYawPitchRoll(at.heading, 0, keepRoll ? this.lastRoll : 0)
    b.root.parent = this.bikeHolder
    b.root.position.set(0, 0, 0)
    b.root.rotationQuaternion = null
    b.root.rotation.set(0, 0, 0)
    b.root.setEnabled(true)
  }

  /** the body's side-step out from the bike at swing progress p, m (to the left, so negative x) */
  private stepX(p: number): number { return -Rider.STEP_OUT * ramp(p, 0.25, 0.9) }

  /** advance a mount or dismount by dt; where the root goes this frame, and how the body is rolled */
  private stepSwitch(dt: number, sw: SwitchState, crank: number): { x: number; z: number; h: number; bodyRoll: number | null } {
    sw.t += dt
    this.lastCrank = crank
    sw.crank = crank
    const B = sw.bike
    const left = { x: -Math.cos(B.heading), z: Math.sin(B.heading) }
    const turnTo = (h: number, target: number, rate: number): number => {
      let d = target - h
      d = Math.atan2(Math.sin(d), Math.cos(d))
      return h + Math.max(-rate * dt, Math.min(rate * dt, d))
    }
    if (sw.kind === 'off') {
      sw.p = Math.min(1, sw.t / Rider.DISMOUNT_T)
    } else if (sw.phase === 'walk') {
      const tx = B.x + left.x * Rider.STEP_OUT, tz = B.z + left.z * Rider.STEP_OUT
      const dx = tx - sw.wx, dz = tz - sw.wz, d = Math.hypot(dx, dz)
      if (d < 0.06) { sw.phase = 'turn'; sw.motion = { mode: 'idle', speed: 0 } }
      else {
        sw.wh = turnTo(sw.wh, Math.atan2(dx, dz), Rider.TURN_RATE)
        sw.walkV ??= Math.max(d <= Rider.MOUNT_WALK_DIST ? Rider.MOUNT_WALK : Rider.MOUNT_JOG, d / Rider.MOUNT_WALK_MAX_T)
        const step = Math.min(d, sw.walkV * dt)
        sw.wx += (dx / d) * step; sw.wz += (dz / d) * step
        sw.motion = { mode: 'walk', speed: sw.walkV, effort: 0.3 }
      }
    } else if (sw.phase === 'turn') {
      sw.wh = turnTo(sw.wh, B.heading, Rider.TURN_RATE)
      if (Math.abs(Math.atan2(Math.sin(B.heading - sw.wh), Math.cos(B.heading - sw.wh))) < 0.05) {
        sw.phase = 'move'; sw.t = 0
        sw.wx = B.x + left.x * Rider.STEP_OUT; sw.wz = B.z + left.z * Rider.STEP_OUT; sw.wh = B.heading
      }
    } else {
      sw.p = Math.max(0, 1 - sw.t / Rider.MOUNT_T)
    }
    if (sw.phase !== 'move') {
      this.body.position.set(0, 0, 0)
      return { x: sw.wx, z: sw.wz, h: sw.wh, bodyRoll: 0 }
    }
    const p = sw.p
    sw.motion = p >= Rider.MODE_P ? { mode: 'idle', speed: 0 } : { mode: 'cycle', speed: 0, crank, cadence: 0, effort: 0.15 }
    // the tip towards the left foot, then the bike coming upright on its own, the body upright on its feet
    const tip = sw.roll0 + (Rider.TIP - sw.roll0) * ramp(p, 0, 0.2)
    const bikeRoll = tip * (1 - ramp(p, 0.3, 0.8))
    const bodyRoll = tip * (1 - ramp(p, 0.25, 0.6))
    this.bikeHolder.position.set(B.x, 0.05 + this.lastGY, B.z)
    this.bikeHolder.rotationQuaternion = Quaternion.RotationYawPitchRoll(B.heading, 0, bikeRoll)
    this.body.position.set(this.stepX(p), 0, 0)
    // done?
    const finished = sw.kind === 'off' ? sw.p >= 1 : sw.p <= 0
    if (finished) this.finishSwitch(sw)
    return { x: B.x, z: B.z, h: B.heading, bodyRoll }
  }

  private finishSwitch(sw: SwitchState): void {
    this.sw = null
    const B = sw.bike
    this.bikeHolder.rotationQuaternion = Quaternion.RotationYawPitchRoll(B.heading, 0, 0)
    if (sw.kind === 'off') {
      this.spotOff.x = B.x - Math.cos(B.heading) * Rider.STEP_OUT - this.lastAt.x
      this.spotOff.z = B.z + Math.sin(B.heading) * Rider.STEP_OUT - this.lastAt.z
      if (sw.hide) { this.bike?.root.setEnabled(false); this.parked = null } else this.parked = { ...B }
      if (this.bikeStale) this.refitBike()   // a wear() while getting off
      this.syncBike()
      sw.done(null)
    } else {
      if (this.bike) { this.bike.root.parent = this.body; this.bike.root.position.set(0, 0, 0) }
      this.parked = null
      this.spotOff.x = 0; this.spotOff.z = 0
      this.override = { x: B.x, z: B.z, h: B.heading, t: 0 }
      if (this.bikeStale) this.refitBike()   // a wear() while getting on
      this.syncBike()
      sw.done({ ...B })
    }
  }

  /** after `avatar.update` in the swing: legs and hands bent to the ground and the bars */
  private poseSwitch(sw: SwitchState): void {
    const a = this.avatar, fit = this.avatar?.animator.fit
    if (!a || !fit || sw.phase !== 'move') return
    const p = sw.p
    this.root.computeWorldMatrix(true)
    this.body.computeWorldMatrix(true)
    const M = this.root.getWorldMatrix().clone()   // the bike's frame, level
    const H = this.bikeHolder.computeWorldMatrix(true).clone()   // and tipped
    const P = (m: Matrix, v: number[]) => Vector3.TransformCoordinates(new Vector3(v[0], v[1], v[2]), m)
    const N = (m: Matrix, x: number, y: number, z: number) => Vector3.TransformNormal(new Vector3(x, y, z), m)
    const n = (k: string) => a.nodes.get(k)!
    const yawQ = Quaternion.RotationYawPitchRoll(sw.bike.heading, 0, 0)
    const gy = this.root.position.y
    // left foot: down on the ground out to the left, and held there
    {
      const w = ramp(p, 0.05, 0.2) * (1 - ramp(p, 0.8, 1))
      if (w > 0.001) {
        const ft = n('foot.L')
        const A = jointAt(ft)
        const T = Vector3.Lerp(A, P(M, [Rider.FOOT_PLANT_X, this.ankleH, fit.bb.z - 0.05]), w)
        ik2(n('thigh.L'), n('shin.L'), ft, T, N(M, -0.15, 0, 1))
        levelFoot(ft, yawQ, w * (1 - ramp(T.y - gy, 0.06, 0.3)))
      }
    }
    // right leg: up, back over the saddle and the rear wheel, down beside the left
    if (p > Rider.LEG_P0 && p < Rider.LEG_P1) {
      const s = ramp(p, Rider.LEG_P0, Rider.LEG_P1)
      const ft = n('foot.R')
      const A = jointAt(ft)
      const sad = fit.saddle
      const w1 = Rider.LEG_W1, w2 = Rider.LEG_W2, w3 = Rider.LEG_W3
      const pts = [A, P(H, [w1[0], sad.y + w1[1], sad.z + w1[2]]), P(H, [w2[0], sad.y + w2[1], sad.z + w2[2]]),
        P(M, [w3[0], this.ankleH + w3[1], w3[2]]), A]
      const T = spline(pts, s)
      ik2(n('thigh.R'), n('shin.R'), ft, T, N(M, 0.2, 0, 1))
      levelFoot(ft, yawQ, 1 - ramp(T.y - gy, 0.06, 0.3))
    }
    // hands on the bars while beside the bike
    const wA = 1 - ramp(p, 0.85, 1)
    if (p > Rider.MODE_P - 0.05 && wA > 0.001) {
      for (const side of ['L', 'R']) {
        const sg = side === 'L' ? -1 : 1
        const hd = n(`hand.${side}`)
        const A = jointAt(hd)
        const T = Vector3.Lerp(A, P(H, [sg * Math.abs(fit.wrist.x), fit.wrist.y, fit.wrist.z]), wA)
        ik2(n(`upperArm.${side}`), n(`forearm.${side}`), hd, T,
          N(M, sg * Rider.ELBOW_POLE[0], Rider.ELBOW_POLE[1], Rider.ELBOW_POLE[2]))
      }
    }
    refreshDown(n('hand.R'))
  }

  hide(): void { this.root.setEnabled(false) }
  show(): void { this.root.setEnabled(true) }

  /**
   * STANDING, off the bike: aboard a cable car (owner, 2026-10-16: "they should be visible, standing inside the cable
   * car"). The bike is put away and the rider stands, idling, wherever `update` puts them; off again, back on the bike.
   */
  setStanding(on: boolean): void {
    if (this.standing === on) return
    this.standing = on
    this.syncBike()
    // the body's mesh count changes with the bike's, so the rendering group is claimed again
    this.claimed = -1
  }
  private standing = false
  /** the bike is drawn when ridden, or left standing, and not aboard a cable car */
  private syncBike(): void {
    const shown = this.loco === 'bike' || this.sw !== null || this.parked !== null
    this.bike?.root.setEnabled(shown && !this.standing)
    this.claimed = -1
  }

  private bikeLook: { frame: string; accent?: string } | null = null
  /**
   * Recolour the bike (GTB: a stolen bike looks different). The kit's frame and accent are one material each
   * (`<name>.frame`, `<name>.accent`); before the bike is built the colours are kept and applied when it is.
   */
  setBikeColour(frame: string, accent?: string): void {
    this.bikeLook = { frame, accent }
    if (!this.bike) return
    for (const m of this.bike.getMeshes()) {
      const mat = m.material as { name?: string; diffuseColor?: Color3 } | null
      if (!mat?.diffuseColor || !mat.name) continue
      if (mat.name.endsWith('.frame')) mat.diffuseColor = Color3.FromHexString(frame)
      else if (accent && mat.name.endsWith('.accent')) mat.diffuseColor = Color3.FromHexString(accent)
    }
  }

  /** Every mesh the rider is made of, for a shadow generator to cast from. */
  meshes(): AbstractMesh[] {
    const out: AbstractMesh[] = this.avatar ? this.avatar.getMeshes() : []
    return this.bike ? out.concat(this.bike.getMeshes()) : out
  }

  /**
   * `at` is already the rider's own side of the road — `Navigator.ridePoint()` puts them there — so nothing
   * here offsets anything. `lean` is how hard they are cornering (negative to the right), `steer` the bars' angle
   * (positive to the right) — both from the game's steering model (game.ts `bikePose`).
   */
  update(dt: number, at: { x: number; z: number }, heading: number, speed: number, crank: number,
         lean: number, working: boolean, groundY = 0, steer = 0): void {
    this.lastAt.x = at.x; this.lastAt.z = at.z; this.lastHd = heading; this.lastGY = groundY
    let px = at.x, pz = at.z, ph = heading
    const sw = this.sw
    let swRoll: number | null = null
    if (sw && this.avatar) {
      const r = this.stepSwitch(dt, sw, crank)
      px = r.x; pz = r.z; ph = r.h; swRoll = r.bodyRoll
    } else if (this.loco === 'foot' || this.override) {
      const ov = this.override
      if (ov) {
        // the rider is where the mount ended; `at` is the game catching up with that spot
        ov.t += dt
        if (Math.hypot(at.x - ov.x, at.z - ov.z) < 0.2 || ov.t > 0.6) this.override = null
        else { px = ov.x; pz = ov.z; ph = ov.h }
      }
      if (!this.override && this.loco === 'foot') {
        // after a dismount the body stands beside where the bike was; that offset melts away once they walk
        if (speed > 0.25) { const k = Math.exp(-dt / Rider.OFFSET_EASE); this.spotOff.x *= k; this.spotOff.z *= k }
        px += this.spotOff.x; pz += this.spotOff.z
      }
      this.body.position.set(0, 0, 0)
    } else this.body.position.set(0, 0, 0)
    this.pos.x = px; this.pos.z = pz; this.hd = ph
    this.root.position.set(px, 0.05 + groundY, pz)
    this.root.rotationQuaternion = Quaternion.RotationYawPitchRoll(ph, 0, 0)
    // a tip-over, after a collision, is the cornering lean carried all the way: the bike and the rider roll onto
    // their side about the tyres' contact with the road, stay down a moment, and get up
    const roll = this.tumbleRoll(dt)
    this.lastRoll = swRoll ?? (this.standing ? 0 : roll ?? (this.loco === 'foot' ? 0 : Math.max(-0.35, Math.min(0.35, lean))))
    this.body.rotationQuaternion = Quaternion.RotationAxis(Vector3.Forward(), this.lastRoll)

    // Enforced every frame, not once at build. The kit re-asserts it as materials are created — clothes and
    // hair arrive over several seconds — so setting it once left the city washed out again a moment later.
    // Two property writes a frame is nothing; a city that is a third too bright is not.
    // The skin's subsurface pre-pass would otherwise turn it back on before every camera pass (its composition
    // step), and each flip re-dirties every material in the scene: 360 ms a frame with AO off (2026-10-14).
    const ip = this.scene.imageProcessingConfiguration
    if (this.scene.prePassRenderer) this.scene.prePassRenderer.disableGammaTransform = true
    if (ip.applyByPostProcess || ip.toneMappingEnabled) {
      ip.applyByPostProcess = false
      ip.toneMappingEnabled = false
    }

    const avatar = this.avatar
    if (!avatar) return
    this.travelled += speed * dt
    // the kit swaps meshes in as clothes and hair finish loading, so the claim has to be renewed until the
    // count stops changing
    if (this.meshes().length !== this.claimed) {
      this.claimed = this.meshes().length
      this.claimRenderingGroup()
    }
    this.drawLast()

    if (this.standing) {
      avatar.setMotion({ mode: 'idle', speed: 0 })
    } else if (sw) {
      avatar.setMotion(sw.motion)
    } else if (this.loco === 'bike') {
      // `crank` rather than a cadence: the animator follows the angle the ride model integrated, so the legs
      // stop when the rider stops pedalling while the bike keeps rolling. That is the visual half of coasting.
      const cadence = working ? Math.max(40, Math.min(110, speed * 9)) : 0
      avatar.setMotion({ mode: 'cycle', speed, crank, cadence, effort: working ? 0.45 : 0.15 })
      // the kit's own wheels and cranks, driven by the same angle the legs follow
      // (the distance since the last frame: it was handed the running total, so the wheels spun ever faster)
      this.bike?.update(avatar.animator.crank, speed * dt)
      this.bike?.steer(steer)
    } else {
      // 'walk' becomes a run of its own accord above about 2.6 m/s, which is what someone on a pavement
      // should do and what someone on a treadmill should not
      const mode = speed < 0.25 ? 'idle' : this.gait
      avatar.setMotion({ mode, speed, effort: this.gait === 'walk' ? 0.3 : 0.5 })
    }
    // `avatar.update`, not `animator.update`: the former drives the whole body — skinning, breathing and
    // the gait. Calling the animator alone left the rider posed and perfectly still.
    avatar.update(dt)
    if (sw && !this.standing) this.poseSwitch(sw)
    this.applyViewmodel()
  }
}
