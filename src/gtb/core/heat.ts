/**
 * HEAT: the wanted escalation set-pieces, parodied. 3★+ roadblocks (cones + a CONTRÔLE VÉLO sawhorse) ahead of the
 * rider; 4★+ the Brigade drone (slows heat fade); 5★ a tandem of officers (a MarkerHandle wanted.ts steers) and a
 * call from Inspecteur Lenteur. Own primitive meshes, all disposed on clear(). No routing, no per-frame allocation
 * beyond a few vectors. Without a scene (tests) the meshes are skipped but the logic runs.
 */
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { DynamicTexture } from '@babylonjs/core/Materials/Textures/dynamicTexture'
import { TransformNode } from '@babylonjs/core/Meshes/transformNode'
import { CreateCylinder } from '@babylonjs/core/Meshes/Builders/cylinderBuilder'
import { CreateSphere } from '@babylonjs/core/Meshes/Builders/sphereBuilder'
import { CreateTorus } from '@babylonjs/core/Meshes/Builders/torusBuilder'
import { CreateCapsule } from '@babylonjs/core/Meshes/Builders/capsuleBuilder'
import { CreateBox } from '@babylonjs/core/Meshes/Builders/boxBuilder'
import { CreatePlane } from '@babylonjs/core/Meshes/Builders/planeBuilder'
import type { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { GtbUi, GtbWorld, MarkerHandle, XZ } from '../api.ts'

export const HEAT = {
  rbStars: 3, rbFirst: 8, rbEvery: 40, rbMin: 120, rbMax: 200, rbHit: 3, rbMaxLive: 2, rbDropBehind: 90,
  rbCones: 7, rbConeGap: 1.2, rbSnapMax: 45,
  droneStars: 4, droneY: 12, droneLag: 1.6, droneNear: 60, droneFadeMul: 0.5, droneLineMin: 18, droneLineMax: 34, droneSpin: 40,
  tandemStars: 5, tandemSpeedMul: 1.35,
  lostToast: '😮‍💨 You lost the Brigade. They will write a strongly worded letter.',
}

const ROADBLOCK_LINES = ['CONTRÔLE DE SONNETTE! Show us your bell!', 'Contrôle vélo! Papers, bell, and a smile, please!', 'Barrage! Please present your bell for inspection!']
const DRONE_LINES = [
  'Brigade Drone: We see you from above, monsieur. Your helmet has a bald spot.',
  'Brigade Drone: This is the sky. The sky is also against cycling.',
  'Brigade Drone: Bzzzz. That means stop. In drone.',
  'Brigade Drone: Smile! You are being fined from a great height!',
]
const BRIGADE = { name: 'Brigade Anti-Cycliste', colour: '#2f5fd0', emoji: '🚓' }
const LENTEUR_LINES = [
  'Lenteur: Outrage! Scandal! A tandem of cops is on your tail, so ride and do not fail!',
  'Lenteur: Croissant Brigade, I hear them squeal! Pedal faster, dear, like a wheel!',
]

export interface Heat {
  /** call each tick with the star count (even 0) and the distance to the nearest cop */
  tick(dt: number, stars: number): void
  clear(): void
  /** true while the drone hovers within droneNear m of the rider */
  droneNear(): boolean
  /** a tandem of two officers (a handle wanted.ts moves) */
  tandem(p: XZ): MarkerHandle
  roadblocks(): XZ[]
  /** fired when the rider rides through a roadblock (wanted.ts adds a star; the engine slows the bike) */
  onRoadblockHit: (() => void) | null
}

export function createHeat(world: GtbWorld, ui: GtbUi): Heat {
  const scene = world.scene
  const mats = new Map<string, StandardMaterial>()
  const nodes = new Set<TransformNode>()
  const spinners: { m: Mesh; rate: number }[] = []
  const blinkers: { m: Mesh; mat: StandardMaterial; hz: number; a: string; b: string }[] = []
  let clock = 0

  const solid = (hex: string): StandardMaterial => {
    let m = mats.get(hex)
    if (!m) {
      m = new StandardMaterial('gtb-heat-' + hex, scene)
      m.diffuseColor = Color3.FromHexString(hex)
      m.specularColor = new Color3(0.1, 0.1, 0.1)
      mats.set(hex, m)
    }
    return m
  }
  const glowMat = (key: string, hex: string): StandardMaterial => {
    let m = mats.get(key)
    if (!m) { m = new StandardMaterial('gtb-heat-' + key, scene); m.disableLighting = true; m.emissiveColor = Color3.FromHexString(hex); mats.set(key, m) }
    return m
  }
  // in the city's rendering group (3): left in group 0 the street painted over them (markers.ts has the same note)
  const mk = <T extends Mesh>(m: T, mat: StandardMaterial, parent: TransformNode): T => { m.material = mat; m.parent = parent; m.isPickable = false; m.renderingGroupId = 3; return m }
  const node = (name: string, parent?: TransformNode): TransformNode => {
    const n = new TransformNode(name, scene)
    if (parent) n.parent = parent
    else nodes.add(n)
    return n
  }
  const kill = (n: TransformNode): void => { nodes.delete(n); n.dispose(false, false) }

  // ---------------------------------------------------------------- roadblocks
  interface Block { at: XZ; root: TransformNode | null }
  const blocks: Block[] = []
  let rbT = HEAT.rbFirst

  function buildRoadblock(at: XZ, h: number): TransformNode | null {
    if (!scene) return null
    const root = node('gtb-roadblock')
    root.position.set(at.x, world.groundY(at), at.z)
    root.rotation.y = h   // local +x runs across the street
    const orange = solid('#ff6a00'), white = solid('#f4f4f4')
    const half = (HEAT.rbCones - 1) / 2
    for (let i = 0; i < HEAT.rbCones; i++) {
      const x = (i - half) * HEAT.rbConeGap
      const cone = mk(CreateCylinder('cone', { height: 0.7, diameterTop: 0.06, diameterBottom: 0.38, tessellation: 10 }, scene), orange, root)
      cone.position.set(x, 0.35, 0)
      const band = mk(CreateCylinder('band', { height: 0.1, diameterTop: 0.2, diameterBottom: 0.24, tessellation: 10 }, scene), white, root)
      band.position.set(x, 0.38, 0)
    }
    // sawhorse sign: two legs + a lettered board
    for (const s of [-0.55, 0.55]) {
      const leg = mk(CreateBox('leg', { width: 0.08, height: 1.0, depth: 0.08 }, scene), white, root)
      leg.position.set(s, 0.5, 0.3); leg.rotation.x = -0.25
    }
    const tex = new DynamicTexture('gtb-rb-tex', { width: 256, height: 128 }, scene, true)
    const c = tex.getContext() as CanvasRenderingContext2D
    c.fillStyle = '#ffffff'; c.fillRect(0, 0, 256, 128)
    c.fillStyle = '#d4202a'; c.fillRect(0, 0, 256, 14); c.fillRect(0, 114, 256, 14)
    c.fillStyle = '#14224f'; c.font = 'bold 40px sans-serif'; c.textAlign = 'center'
    c.fillText('CONTRÔLE', 128, 58); c.fillText('VÉLO', 128, 100)
    tex.update()
    const sm = new StandardMaterial('gtb-rb-sign', scene)
    sm.diffuseTexture = tex; sm.emissiveTexture = tex; sm.specularColor = Color3.Black(); sm.backFaceCulling = false
    mats.set('rb-sign-' + root.uniqueId, sm)
    const sign = mk(CreatePlane('sign', { width: 1.5, height: 0.75 }, scene), sm, root)
    sign.position.set(0, 1.05, 0.32); sign.rotation.x = -0.1
    const back = mk(CreatePlane('signb', { width: 1.5, height: 0.75 }, scene), sm, root)
    back.position.set(0, 1.05, 0.28); back.rotation.y = Math.PI
    return root
  }

  function say(text: string, who = BRIGADE): void {
    if (ui.busy() || (ui as GtbUi & { subtitle?(): boolean }).subtitle?.()) return
    void ui.line({ who: { name: who.name, colour: who.colour, emoji: who.emoji }, text, mode: 'ride' })
  }

  /** tries a few distances ahead (the snap fails off-street); true when a block was placed */
  function spawnRoadblock(me: XZ): boolean {
    const h = world.heading()
    for (let i = 0; i < 6; i++) {
      const d = HEAT.rbMin + (i === 0 ? Math.random() : i / 5) * (HEAT.rbMax - HEAT.rbMin)
      const want = { x: me.x + Math.sin(h) * d, z: me.z + Math.cos(h) * d }
      const s = world.snap(want)
      if (!s || Math.hypot(s.x - want.x, s.z - want.z) > HEAT.rbSnapMax) continue
      const ahead = ((s.x - me.x) * Math.sin(h) + (s.z - me.z) * Math.cos(h))
      if (ahead < HEAT.rbMin * 0.6) continue
      blocks.push({ at: { x: s.x, z: s.z }, root: buildRoadblock(s, h + Math.PI / 2) })
      return true
    }
    return false
  }
  const dropBlock = (b: Block): void => { if (b.root) kill(b.root); blocks.splice(blocks.indexOf(b), 1) }

  // ---------------------------------------------------------------- the drone
  let drone: TransformNode | null = null
  let dronePos: XZ & { y: number } = { x: 0, z: 0, y: 0 }
  let droneInit = false
  let droneClose = false

  function buildDrone(): TransformNode | null {
    if (!scene) return null
    const root = node('gtb-drone')
    const dark = solid('#23262d'), grey = solid('#5b616c')
    mk(CreateBox('body', { width: 0.7, height: 0.22, depth: 0.7 }, scene), dark, root)
    for (const [sx, sz] of [[1, 1], [-1, 1], [1, -1], [-1, -1]]) {
      const arm = mk(CreateBox('arm', { width: 0.07, height: 0.06, depth: 1.1 }, scene), grey, root)
      arm.rotation.y = Math.atan2(sx, sz) + Math.PI
      arm.position.set(sx * 0.4, 0, sz * 0.4)
      const motor = mk(CreateCylinder('motor', { height: 0.14, diameter: 0.14, tessellation: 8 }, scene), dark, root)
      motor.position.set(sx * 0.8, 0.02, sz * 0.8)
      const rotor = mk(CreateCylinder('rotor', { height: 0.015, diameter: 0.9, tessellation: 12 }, scene), glowMat('rotor', '#9aa3b2'), root)
      rotor.position.set(sx * 0.8, 0.12, sz * 0.8)
      ;(rotor.material as StandardMaterial).alpha = 0.45
      spinners.push({ m: rotor, rate: HEAT.droneSpin })
    }
    const light = mk(CreateSphere('light', { diameter: 0.2, segments: 6 }, scene), glowMat('blue', '#2a6bff'), root)
    light.position.set(0, 0.16, 0.3)
    blinkers.push({ m: light, mat: glowMat('blue', '#2a6bff'), hz: 2, a: '#2a6bff', b: '#04102e' })
    // dangling megaphone
    const cord = mk(CreateCylinder('cord', { height: 0.5, diameter: 0.02, tessellation: 4 }, scene), dark, root)
    cord.position.set(0, -0.36, 0.15)
    const mega = mk(CreateCylinder('mega', { height: 0.35, diameterTop: 0.34, diameterBottom: 0.07, tessellation: 10 }, scene), solid('#e8e8e8'), root)
    mega.position.set(0, -0.7, 0.3); mega.rotation.x = Math.PI / 2 - 0.3
    return root
  }

  function tickDrone(dt: number, me: XZ): void {
    if (!drone && scene) { drone = buildDrone(); dronePos = { x: me.x - Math.sin(world.heading()) * 20, z: me.z - Math.cos(world.heading()) * 20, y: world.groundY(me) + HEAT.droneY } }
    else if (!scene && !droneInit) { dronePos = { x: me.x, z: me.z, y: 0 }; droneInit = true }
    const k = 1 - Math.exp(-dt * HEAT.droneLag)
    dronePos.x += (me.x - dronePos.x) * k
    dronePos.z += (me.z - dronePos.z) * k
    const ty = world.groundY(me) + HEAT.droneY + Math.sin(clock * 1.7) * 0.4
    dronePos.y += (ty - dronePos.y) * k
    droneClose = Math.hypot(dronePos.x - me.x, dronePos.z - me.z) < HEAT.droneNear
    if (drone) {
      drone.position.set(dronePos.x, dronePos.y, dronePos.z)
      drone.rotation.y = Math.atan2(me.x - dronePos.x, me.z - dronePos.z)
      drone.rotation.x = 0.12
    }
  }
  let droneSpeak = HEAT.droneLineMin
  let tandemCalled = false
  let maxStars = 0

  // ---------------------------------------------------------------- the tandem
  const tandems = new Set<TransformNode>()
  function tandem(p: XZ): MarkerHandle {
    let root: TransformNode | null = null
    if (scene) {
      root = node('gtb-tandem')
      tandems.add(root)
      const tyre = solid('#16181c'), rim = solid('#c8ccd4'), frame = solid('#1a3a9c')
      for (const z of [-1.0, 1.0]) {
        const t = mk(CreateTorus('w', { diameter: 0.7, thickness: 0.06, tessellation: 18 }, scene), tyre, root)
        t.rotation.z = Math.PI / 2; t.position.set(0, 0.35, z)
        const hub = mk(CreateCylinder('hub', { height: 0.03, diameter: 0.55, tessellation: 12 }, scene), rim, root)
        hub.rotation.z = Math.PI / 2; hub.position.set(0, 0.35, z)
      }
      const bar = mk(CreateBox('bar', { width: 0.06, height: 0.07, depth: 2.0 }, scene), frame, root)
      bar.position.set(0, 0.62, 0)
      for (const z of [0.55, -0.45]) {
        const seat = mk(CreateBox('seat', { width: 0.18, height: 0.04, depth: 0.28 }, scene), tyre, root)
        seat.position.set(0, 0.95, z - 0.1)
        const post = mk(CreateCylinder('post', { height: 0.35, diameter: 0.04, tessellation: 6 }, scene), frame, root)
        post.position.set(0, 0.78, z - 0.1)
        // officer: capsule torso + head + blue cap
        const body = mk(CreateCapsule('cop', { height: 0.9, radius: 0.2, tessellation: 10, capSubdivisions: 3 }, scene), solid('#14224f'), root)
        body.position.set(0, 1.45, z); body.rotation.x = 0.35
        mk(CreateSphere('hd', { diameter: 0.26, segments: 8 }, scene), solid('#e8b890'), root).position.set(0, 2.0, z + 0.18)
        const cap = mk(CreateCylinder('cap', { height: 0.1, diameter: 0.3, tessellation: 10 }, scene), solid('#14224f'), root)
        cap.position.set(0, 2.15, z + 0.18)
      }
      const hb = mk(CreateBox('hb', { width: 0.5, height: 0.04, depth: 0.04 }, scene), tyre, root)
      hb.position.set(0, 1.1, 0.95)
      // siren: two lights on a bar
      for (const [x, a, b] of [[-0.15, '#2a6bff', '#04102e'], [0.15, '#ff2a2a', '#2e0404']] as [number, string, string][]) {
        const mat = new StandardMaterial('gtb-tandem-siren', scene)
        mat.disableLighting = true; mat.emissiveColor = Color3.FromHexString(a)
        const l = mk(CreateSphere('siren', { diameter: 0.2, segments: 6 }, scene), mat, root)
        l.position.set(x, 2.45, 0)
        blinkers.push({ m: l, mat, hz: 3, a: x < 0 ? a : b, b: x < 0 ? b : a })
        mats.set('siren' + root.uniqueId + x, mat)
      }
      root.position.set(p.x, world.groundY(p), p.z)
    }
    return {
      move(q, heading) {
        if (!root) return
        root.position.set(q.x, world.groundY(q), q.z)
        if (heading !== undefined) root.rotation.y = heading
      },
      setVisible(v) { root?.setEnabled(v) },
      remove() {
        if (!root) return
        tandems.delete(root)
        for (let i = blinkers.length - 1; i >= 0; i--) if (blinkers[i].m.parent === root) blinkers.splice(i, 1)
        kill(root); root = null
      },
    }
  }

  // ---------------------------------------------------------------- main
  function clear(): void {
    for (const b of blocks.slice()) dropBlock(b)
    if (drone) { kill(drone); drone = null }
    for (const t of Array.from(tandems)) kill(t)
    tandems.clear()
    spinners.length = 0; blinkers.length = 0
    for (const m of mats.values()) m.dispose(true)
    mats.clear()
    rbT = HEAT.rbFirst; droneInit = false; droneClose = false; droneSpeak = HEAT.droneLineMin
    tandemCalled = false
  }

  const heat: Heat = {
    onRoadblockHit: null,
    droneNear: () => droneClose,
    tandem,
    roadblocks: () => blocks.map(b => ({ ...b.at })),
    clear,
    tick(dt, stars) {
      if (stars <= 0) { if (blocks.length || drone || droneInit || tandems.size || mats.size) clear(); maxStars = 0; return }
      clock += dt
      maxStars = Math.max(maxStars, stars)
      const me = world.pos()
      const h = world.heading()
      // spin / blink
      for (const s of spinners) s.m.rotation.y += s.rate * dt
      for (const b of blinkers) b.mat.emissiveColor = Color3.FromHexString(Math.floor(clock * b.hz * 2) % 2 ? b.a : b.b)
      // roadblocks
      if (stars >= HEAT.rbStars) {
        rbT -= dt
        if (rbT <= 0) { rbT = HEAT.rbEvery; if (blocks.length < HEAT.rbMaxLive && !spawnRoadblock(me)) rbT = 3 }
      }
      const fx = Math.sin(h), fz = Math.cos(h)
      for (const b of blocks.slice()) {
        const dx = b.at.x - me.x, dz = b.at.z - me.z
        const dd = Math.hypot(dx, dz)
        if (dd <= HEAT.rbHit) {
          dropBlock(b)
          say(ROADBLOCK_LINES[Math.floor(Math.random() * ROADBLOCK_LINES.length)])
          heat.onRoadblockHit?.()
        } else if (dd > HEAT.rbDropBehind && dx * fx + dz * fz < 0) dropBlock(b)
      }
      if (stars < HEAT.rbStars && blocks.length) for (const b of blocks.slice()) dropBlock(b)
      // drone
      if (stars >= HEAT.droneStars) {
        tickDrone(dt, me)
        droneSpeak -= dt
        if (droneSpeak <= 0) {
          droneSpeak = HEAT.droneLineMin + Math.random() * (HEAT.droneLineMax - HEAT.droneLineMin)
          if (droneClose) say(DRONE_LINES[Math.floor(Math.random() * DRONE_LINES.length)])
        }
      } else if (drone) { for (const arr of [blinkers, spinners]) for (let i = arr.length - 1; i >= 0; i--) if (arr[i].m.parent === drone) arr.splice(i, 1); kill(drone); drone = null; droneClose = false; droneInit = false }
      else droneClose = false
      // Lenteur's rhyming outrage, once per 5★
      if (stars >= HEAT.tandemStars && !tandemCalled) {
        tandemCalled = true
        say(LENTEUR_LINES[Math.floor(Math.random() * LENTEUR_LINES.length)], { name: 'Inspecteur Lenteur', colour: '#8a5a2b', emoji: '🧐' })
      }
    },
  }
  return heat
}
