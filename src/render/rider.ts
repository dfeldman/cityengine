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
import { Material, Matrix, Mesh, Node, Plane, Quaternion, StandardMaterial, TransformNode, Vector3, VertexBuffer } from '@babylonjs/core/Legacy/legacy'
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
} from 'avatarkit'
import { initAssets } from '../assets.ts'

/**
 * Standalone the kit's assets sit next to the page (`public/mh` and `public/env` are symlinks into the kit);
 * on Dandyhorse the platform serves them at `/avatars/`, and this is the one place that changes.
 *
 * The base has to be an ABSOLUTE url. The kit builds bodies in a worker, and a relative `./mh/` there
 * resolves against the worker's own script rather than the page, which quietly fetches index.html and fails
 * with a JSON parse error.
 */
// (where the kit's assets come from, bucket or public/, is set up by initAssets: src/assets.ts)

/**
 * What the player costs to draw (2026-12-08 docs/PERF-PLAN.md phase 5). The camera is behind the rider nearly always,
 * and the game is CPU-bound on draws and active meshes, so the rider is cut where nobody looks.
 */
export const RIDER_PERF = {
  /** the kit's ~32 bike meshes merged into one per moving part (frame, steering, each wheel, crank; the pedals stay) */
  mergeBike: true,
  /**
   * …and each part drawn with ONE vertex-coloured material instead of one draw per material (16 draws a pass → 7).
   * Off: per-part specular is lost (the saddle and tyres would shine like the frame).
   */
  bikeOneMaterial: false,
  bikeSpecular: 0.45,
  bikeSpecularPower: 48,
  /** the face parts (avatar mesh names `player.<part>…`) left out while the camera cannot see the face */
  hideFace: true,
  faceParts: ['eyes', 'cornea', 'eyebrows', 'eyelashes', 'teeth', 'tongue'],
  /** the face is drawn when the camera's direction from the head, against the rider's forward, is above this (−1 is
   *  straight behind, 0 beside): the chase camera sits near −0.9, a cable car's side camera near −0.75 */
  faceShowDot: -0.35,
  /** the head's height above the ground for that test, m */
  faceY: 1.5,
  /** keep blinking while the face is hidden (each blink re-dirties the body's morph targets) */
  blinkUnseen: false,
  /**
   * The kit's expression morph targets: null follows the caller (tier.ts `expressions`, on for desktop). Off saves memory
   * and build time but also drops the hand morphs, so the hands no longer close round the grips (seen in first person).
   */
  expressions: null as boolean | null,
}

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

export class Rider {
  private readonly scene: Scene
  private readonly root: TransformNode
  private readonly body: TransformNode
  private avatar?: Avatar
  private bike?: Bike
  private readonly riding: boolean
  private travelled = 0
  private claimed = 0
  private gait: 'walk' | 'run' = 'run'

  private constructor(scene: Scene, mode: 'bike' | 'foot') {
    this.scene = scene
    this.riding = mode === 'bike'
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
    await initAssets()
    const geometry = await new GeometryService().request(spec, quality)
    if (!geometry) return
    // the eyes' middle at rest, from the head joint: where a first-person camera sits (`eyeAt`)
    {
      const p = geometry.eyes.positions
      let x = 0, y = 0, z = 0
      const n = p.length / 3
      for (let i = 0; i < p.length; i += 3) { x += p[i]; y += p[i + 1]; z += p[i + 2] }
      const h = geometry.rig.joints.head
      this.eyeFromHead = new Vector3(x / n - h[0], y / n - h[1], z / n - h[2])
    }
    const avatar = new Avatar(this.scene, spec, {
      geometry, quality, name: 'player', expressions: RIDER_PERF.expressions ?? opts.expressions ?? true,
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
    if (this.riding) {
      // the kit builds the bike around this rider's own measurements, so the feet reach the pedals
      this.bike = new Bike(this.scene, avatar.animator.fit, {
        name: 'riderBike', color: opts.bikeColour ?? '#c8482f', accent: '#f6f3ea',
      })
      // (merged while the bike is still unparented at the origin, every part at rest)
      if (RIDER_PERF.mergeBike) {
        try { mergeBike(this.bike) } catch (e) { console.warn('rider: bike merge', e) }
      }
      this.bike.root.parent = this.body
    }
    avatar.setMotion(this.riding ? { mode: 'cycle', cadence: 0, speed: 0 } : { mode: 'idle', speed: 0 })
    avatar.animator.snap()
    // held back until the skin and clothes are on, so it never appears half-painted
    avatar.root.setEnabled(false)
    await avatar.whenReady()
    avatar.root.setEnabled(true)
    this.avatar = avatar
    this.claimRenderingGroup()
    this.applyHead()
    if (this.look) this.dress(this.look)
  }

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

  private look: { skin: string; hair: string; top: string; bottom: string } | null = null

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
  static FPV_ELBOW_OUT = 2
  /** the arm's reach shoulder to wrist as a share of its length, 0–1: the shoulder backs off to make it so */
  static FPV_REACH = 0.94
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
    const on = this.firstPerson && !this.standing
    if (this.bike) this.bike.root.position.z = on ? Rider.FPV_SHIFT : 0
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
    const f = Vector3.TransformNormal(Vector3.Forward(), bw).normalize()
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
      let S = ua.getAbsolutePosition().clone()
      const la = Vector3.Distance(S, fa.getAbsolutePosition())
      const lb = Vector3.Distance(fa.getAbsolutePosition(), hd.getAbsolutePosition())
      // the shoulder backed off (along the body's back) until the arm reaches FPV_REACH of its length: too near the
      // grip and the elbow folds into a dog's hind leg, the forearm foreshortened to a stub
      {
        const v = G.subtract(gripOff).subtract(S)
        const L = Rider.FPV_REACH * (la + lb)
        const vf = Vector3.Dot(v, f)
        const t = -vf + Math.sqrt(Math.max(0, vf * vf - v.lengthSquared() + L * L))
        if (t > 0) {
          sh.position.addInPlace(Vector3.TransformNormal(f.scale(-t), Matrix.Invert(chest.getWorldMatrix())))
          refreshDown(hd)
          S = ua.getAbsolutePosition().clone()
        }
      }
      const E0 = fa.getAbsolutePosition().clone()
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
  /**
   * The face parts out of every pass while the camera cannot see them: from behind (the chase camera) and in first person
   * (the head is collapsed there anyway). Decided from where the camera is, so the frozen orbit, held shots, the high view
   * and the cable car's side camera all get the face back without telling the rider (2026-12-08 PERF-PLAN phase 5).
   */
  private faceMeshes: AbstractMesh[] = []
  private faceShown: boolean | null = null
  private applyFace(at: { x: number; z: number }, heading: number, groundY: number): void {
    let show = !RIDER_PERF.hideFace
    const cam = this.scene.activeCamera
    if (!show && !this.firstPerson) {
      if (!cam) show = true
      else {
        const p = cam.globalPosition
        const dx = p.x - at.x, dy = p.y - groundY - RIDER_PERF.faceY, dz = p.z - at.z
        const len = Math.hypot(dx, dy, dz) || 1
        show = (dx * Math.sin(heading) + dz * Math.cos(heading)) / len > RIDER_PERF.faceShowDot
      }
    }
    if (show === this.faceShown) return
    this.faceShown = show
    for (const m of this.faceMeshes) m.setEnabled(show)
    if (this.avatar) this.avatar.blinking = show || RIDER_PERF.blinkUnseen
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
  dress(look: { skin: string; hair: string; top: string; bottom: string }): void {
    this.look = look
    const a = this.avatar
    if (!a) return
    const spec = cloneSpec(a.spec)
    spec.skin.color = look.skin
    spec.hair.color = look.hair
    if (spec.clothes[0]) spec.clothes[0].color = look.top
    if (spec.clothes[1]) spec.clothes[1].color = look.bottom
    a.setLook(spec)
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

  hide(): void { this.root.setEnabled(false) }
  show(): void { this.root.setEnabled(true) }

  /**
   * STANDING, off the bike: aboard a cable car (owner, 2026-10-16: "they should be visible, standing inside the cable
   * car"). The bike is put away and the rider stands, idling, wherever `update` puts them; off again, back on the bike.
   */
  setStanding(on: boolean): void {
    if (this.standing === on) return
    this.standing = on
    this.bike?.root.setEnabled(!on)
    // the body's mesh count changes with the bike's, so the rendering group is claimed again
    this.claimed = -1
  }
  private standing = false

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
    this.root.position.set(at.x, 0.05 + groundY, at.z)
    this.root.rotationQuaternion = Quaternion.RotationYawPitchRoll(heading, 0, 0)
    // a tip-over, after a collision, is the cornering lean carried all the way: the bike and the rider roll onto
    // their side about the tyres' contact with the road, stay down a moment, and get up
    const roll = this.tumbleRoll(dt)
    this.lastRoll = this.standing ? 0 : roll ?? Math.max(-0.35, Math.min(0.35, lean))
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
      const parts = new Set(RIDER_PERF.faceParts)
      this.faceMeshes = avatar.getMeshes().filter((m) => parts.has(m.name.split('.')[1]))
      this.faceShown = null
    }
    this.applyFace(at, heading, groundY)
    this.drawLast()

    if (this.standing) {
      avatar.setMotion({ mode: 'idle', speed: 0 })
    } else if (this.riding) {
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
    this.applyViewmodel()
  }
}

/**
 * The kit's bike as one mesh per part that moves on its own (2026-12-08 docs/PERF-PLAN.md phase 5): meshes are grouped
 * by the node they hang from — the bike's root (frame, saddle, seatpost, ring, chain), `steer` (fork, stem, bar, grips),
 * each wheel node (tyre, rim, hub, spokes), `crank` (axle, cranks); a pedal is alone on its counter-rotating node — and each
 * group becomes one mesh under the same node, with one submesh per material (sorted, so `MergeMeshes` coalesces them).
 * 32 meshes and 32 draws a pass become 7 meshes and 16 draws (7 and 7 with `bikeOneMaterial`). Call it before the
 * bike's root is parented, while it is at the origin and nothing has turned yet.
 */
function mergeBike(bike: Bike): void {
  const root = bike.root
  const groups = new Map<TransformNode, Mesh[]>()
  for (const m of bike.getMeshes()) {
    const p = m.parent
    if (!(p instanceof TransformNode) || m.getChildren().length || !m.material) continue
    let g = groups.get(p)
    if (!g) groups.set(p, (g = []))
    g.push(m)
  }
  let one: StandardMaterial | null = null
  if (RIDER_PERF.bikeOneMaterial) {
    one = new StandardMaterial(`${root.name}.merged`, root.getScene())
    one.specularColor.setAll(RIDER_PERF.bikeSpecular)
    one.specularPower = RIDER_PERF.bikeSpecularPower
  }
  for (const [node, meshes] of groups) {
    if (meshes.length < 2) continue
    refreshDown(node)
    for (const m of meshes) m.computeWorldMatrix(true)
    let multi = false
    if (one) {
      for (const m of meshes) {
        const c = (m.material as StandardMaterial).diffuseColor
        const n = m.getTotalVertices()
        const col = new Float32Array(n * 4)
        for (let i = 0; i < n; i++) col.set([c.r, c.g, c.b, 1], i * 4)
        m.setVerticesData(VertexBuffer.ColorKind, col, false)
      }
    } else {
      meshes.sort((a, b) => a.material!.uniqueId - b.material!.uniqueId)
      multi = new Set(meshes.map((m) => m.material)).size > 1
    }
    const mat = meshes[0].material
    const merged = Mesh.MergeMeshes(meshes, true, true, undefined, false, multi)
    if (!merged) { console.warn(`rider: bike merge refused for ${node.name}`); continue }
    // MergeMeshes bakes each part's world matrix (the bike's own frame here): back into the node's, under the node
    merged.bakeTransformIntoVertices(Matrix.Invert(node.getWorldMatrix()))
    merged.parent = node
    merged.refreshBoundingInfo()
    merged.name = `${root.name}.merged.${node === root ? 'frame' : node.name.replace(`${root.name}.`, '')}`
    if (one) merged.material = one
    else if (!multi) merged.material = mat
  }
}

/** a node's world matrix and its ancestors', freshly, top-down (Babylon's own recompute trusts a cached parent) */
function refreshDown(n: TransformNode): void {
  const chain: TransformNode[] = []
  for (let p: Node | null = n; p; p = p.parent) if (p instanceof TransformNode) chain.push(p)
  for (let i = chain.length - 1; i >= 0; i--) chain[i].computeWorldMatrix(true)
}

/** a node given this world matrix, by its local rotation only (its joint stays where it is) */
function setWorld(n: TransformNode, w: Matrix): void {
  const parent = n.parent as TransformNode | null
  const local = parent ? w.multiply(Matrix.Invert(parent.getWorldMatrix())) : w
  const q = new Quaternion()
  local.decompose(undefined, q, undefined)
  if (n.rotationQuaternion) n.rotationQuaternion.copyFrom(q)
  else n.rotationQuaternion = q
}

/** turn a bone about its joint `pivot` so the point `from` (on it or its children) goes to `to` */
function aimBone(n: TransformNode, pivot: Vector3, from: Vector3, to: Vector3): void {
  const q = new Quaternion()
  Quaternion.FromUnitVectorsToRef(from.subtract(pivot).normalize(), to.subtract(pivot).normalize(), q)
  const r = Matrix.Translation(-pivot.x, -pivot.y, -pivot.z).multiply(Matrix.FromQuaternionToRef(q, new Matrix()))
    .multiply(Matrix.Translation(pivot.x, pivot.y, pivot.z))
  setWorld(n, n.getWorldMatrix().multiply(r))
}
