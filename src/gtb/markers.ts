/**
 * GTB markers: every mesh GTB puts in the world, from primitives. Model space: +z forward, y up, 1 unit = 1 m.
 * Heading (game convention: forward = (sin h, cos h) in x,z) equals Babylon rotation.y for a +z-forward model.
 */
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { Vector3, Quaternion } from '@babylonjs/core/Maths/math.vector'
import { StandardMaterial } from '@babylonjs/core/Materials/standardMaterial'
import { DynamicTexture } from '@babylonjs/core/Materials/Textures/dynamicTexture'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import { TransformNode } from '@babylonjs/core/Meshes/transformNode'
import { CreateCylinder } from '@babylonjs/core/Meshes/Builders/cylinderBuilder'
import { CreateSphere } from '@babylonjs/core/Meshes/Builders/sphereBuilder'
import { CreateTorus } from '@babylonjs/core/Meshes/Builders/torusBuilder'
import { CreateCapsule } from '@babylonjs/core/Meshes/Builders/capsuleBuilder'
import { CreateBox } from '@babylonjs/core/Meshes/Builders/boxBuilder'
import { CreatePlane } from '@babylonjs/core/Meshes/Builders/planeBuilder'
import { MeshBuilder } from '../render/buildings.ts'
import { marketStall } from '../render/market-stalls.ts'
import { cartoonMaterial } from '../render/cartoon-material.ts'
import type { Scene } from '@babylonjs/core/scene'
import type { GtbWorld, Markers, MarkerHandle, SpeakerLook, XZ } from './api.ts'
import { LOOKS, charId, createGtbAvatars, type BodyTicket } from './avatars.ts'

// ---- tunables
const BEACON_R = 2.5, BEACON_H = 6, BEACON_ALPHA = 0.35, BEACON_BEAM_H = 140, BEACON_BEAM_D = 1.6, BEACON_BEAM_ALPHA = 0.38, BEACON_COLOUR = '#ffd400'
const CROISSANT_Y = 1.0, CROISSANT_SPIN = 2.2, CROISSANT_SCALE = 2, CROISSANT_BOB = 0.12
const NPC_LABEL_Y = 2.3, NPC_ARROW_Y = 3.0, LEAN = 0.12
/** the name label (m), and how near the rider it hides (it covered the cutscene two-shot) */
const NPC_LABEL_W = 1.6, NPC_LABEL_H = 0.4, NPC_LABEL_HIDE_M = 6
const SKIN = '#e8b890', SCOOT_GREEN = '#a6ff00', COP_BLUE = '#14224f', FLASH_HZ = 3

/** pass as rider()'s colour or `who` to ride as Zoé */
export const ZOE_RIDER = 'zoe'
const ZOE_JACKET = '#e0a526', ZOE_HAIR = '#1c1210', ZOE_SKIN = '#b8805a', FIXIE = '#111114'

interface Live { root: TransformNode; update?: (t: number) => void; dispose?: () => void; visible: boolean }

/** the primitive figure stays until the kit body arrives, then hides */
const swapIn = (ticket: BodyTicket | null, placeholder: TransformNode): void => {
  void ticket?.ready.then((ok) => { if (ok && !placeholder.isDisposed()) placeholder.setEnabled(false) })
}

export function createMarkers(world: GtbWorld): Markers {
  const scene: Scene = world.scene
  const avatars = createGtbAvatars(scene)
  const live = new Set<Live>()
  let clock = 0
  const mats = new Map<string, StandardMaterial>()
  const pulsing: { m: StandardMaterial; a: number }[] = []

  const solid = (hex: string): StandardMaterial => {
    const k = 's' + hex
    let m = mats.get(k)
    if (!m) {
      m = new StandardMaterial('gtb-' + k, scene)
      m.diffuseColor = Color3.FromHexString(hex)
      m.specularColor = new Color3(0.1, 0.1, 0.1)
      mats.set(k, m)
    }
    return m
  }
  const glow = (hex: string, alpha = 1, pulse = false): StandardMaterial => {
    const k = 'g' + hex + alpha + pulse
    let m = mats.get(k)
    if (!m) {
      m = new StandardMaterial('gtb-' + k, scene)
      m.disableLighting = true
      m.emissiveColor = Color3.FromHexString(hex)
      m.alpha = alpha
      m.backFaceCulling = false
      mats.set(k, m)
      if (pulse) pulsing.push({ m, a: alpha })
    }
    return m
  }
  /** the city's rendering group (buildings, ground's top layer, the rider) */
  const MARKER_GROUP = 3
  const flashMat = new StandardMaterial('gtb-flash', scene)
  flashMat.disableLighting = true
  flashMat.emissiveColor = new Color3(0.1, 0.35, 1)

  const fin = <T extends Mesh>(m: T, mat: StandardMaterial, parent: TransformNode, group = 0): T => {
    m.material = mat
    m.parent = parent
    m.isPickable = false
    if (group) m.renderingGroupId = group
    return m
  }
  const node = (name: string, parent?: TransformNode): TransformNode => {
    const n = new TransformNode(name, scene)
    if (parent) n.parent = parent
    return n
  }
  /** cylinder between two model-space points */
  const tube = (a: Vector3, b: Vector3, d: number, mat: StandardMaterial, parent: TransformNode): Mesh => {
    const dir = b.subtract(a), len = dir.length()
    const m = CreateCylinder('t', { height: len, diameter: d, tessellation: 8 }, scene)
    m.position = a.add(b).scale(0.5)
    const up = Vector3.Up(), n = dir.normalize()
    const axis = Vector3.Cross(up, n)
    if (axis.lengthSquared() > 1e-8) m.rotationQuaternion = Quaternion.RotationAxis(axis.normalize(), Math.acos(Math.min(1, Math.max(-1, Vector3.Dot(up, n)))))
    else if (n.y < 0) m.rotationQuaternion = Quaternion.RotationAxis(Vector3.Right(), Math.PI)
    return fin(m, mat, parent)
  }
  const V = (x: number, y: number, z: number) => new Vector3(x, y, z)
  /** wheel: torus tyre + hub disc, axle along x */
  const wheel = (parent: TransformNode, y: number, z: number, dia: number, tyre: StandardMaterial, rim: StandardMaterial) => {
    const t = CreateTorus('w', { diameter: dia, thickness: dia * 0.09, tessellation: 20 }, scene)
    t.rotation.z = Math.PI / 2; t.position.set(0, y, z)
    fin(t, tyre, parent)
    const h = CreateCylinder('h', { height: 0.04, diameter: dia * 0.8, tessellation: 16 }, scene)
    h.rotation.z = Math.PI / 2; h.position.set(0, y, z)
    fin(h, rim, parent)
  }
  /** standing (or seated) person */
  const figure = (parent: TransformNode, body: StandardMaterial, opts: { seated?: boolean; z?: number; y?: number } = {}): TransformNode => {
    const f = node('fig', parent)
    f.position.set(0, opts.y ?? 0, opts.z ?? 0)
    const skin = solid(SKIN)
    if (opts.seated) {
      const b = fin(CreateCapsule('b', { height: 0.8, radius: 0.2, tessellation: 10, capSubdivisions: 3 }, scene), body, f)
      b.position.set(0, 1.2, 0.05); b.rotation.x = 0.55
      fin(CreateSphere('hd', { diameter: 0.26, segments: 8 }, scene), skin, f).position.set(0, 1.62, 0.28)
      // thighs
      for (const s of [-1, 1]) tube(V(s * 0.12, 0.95, -0.05), V(s * 0.12, 0.55, 0.25), 0.15, solid('#25282e'), f)
    } else {
      const b = fin(CreateCapsule('b', { height: 1.2, radius: 0.24, tessellation: 10, capSubdivisions: 3 }, scene), body, f)
      b.position.y = 0.75
      fin(CreateSphere('hd', { diameter: 0.28, segments: 8 }, scene), skin, f).position.y = 1.58
    }
    return f
  }

  const makeHandle = (spec: Omit<Live, 'visible'>, base = 0): MarkerHandle => {
    const l: Live = { visible: true, ...spec }
    // with the city, in its rendering group (render/rider.ts claimRenderingGroup): Babylon clears depth between groups
    // and the ground is drawn in groups 0–3, so a marker left in group 0 was painted over by the street — the Brigade,
    // beacons and NPC figures were all but invisible (owner, 2026-11-29: "make important npcs … visible")
    for (const m of spec.root.getChildMeshes(false)) if (m.renderingGroupId === 0) m.renderingGroupId = MARKER_GROUP
    live.add(l)
    return {
      move(p: XZ, heading?: number) {
        l.root.position.set(p.x, world.groundY(p) + base, p.z)
        if (heading !== undefined) l.root.rotation.y = heading
      },
      setVisible(v: boolean) { l.visible = v; l.root.setEnabled(v) },
      remove() {
        if (!live.delete(l)) return
        l.dispose?.()
        l.root.dispose(false, false)
      },
    }
  }

  // ---------------------------------------------------------------------------------------------- beacon
  const beacon = (p: XZ, colour: string = BEACON_COLOUR): MarkerHandle => {
    const root = node('beacon')
    const col = glow(colour, BEACON_ALPHA, true)
    const cyl = CreateCylinder('col', { height: BEACON_H, diameter: BEACON_R * 2, tessellation: 40, cap: Mesh.NO_CAP }, scene)
    cyl.position.y = BEACON_H / 2
    fin(cyl, col, root, 3)
    const beam = CreateCylinder('beam', { height: BEACON_BEAM_H, diameter: BEACON_BEAM_D, tessellation: 12, cap: Mesh.NO_CAP }, scene)
    beam.position.y = BEACON_BEAM_H / 2
    fin(beam, glow(colour, BEACON_BEAM_ALPHA, true), root, 3)
    const ring = CreateTorus('ring', { diameter: BEACON_R * 2, thickness: 0.2, tessellation: 48 }, scene)
    ring.position.y = 0.08
    fin(ring, glow(colour, 0.7), root, 3)
    const disc = CreateCylinder('disc', { height: 0.02, diameter: BEACON_R * 2, tessellation: 40 }, scene)
    disc.position.y = 0.05
    fin(disc, glow(colour, 0.18), root, 3)
    const h = makeHandle({ root })
    h.move(p)
    return h
  }


  // ---------------------------------------------------------------------------------------------- characters
  const scrap = node('gtb-scrap')
  type Add = (m: Mesh, mat: StandardMaterial) => Mesh
  /** build parts unparented-to-root, then merge per material into one mesh each (cheap) and parent under root */
  const assemble = (root: TransformNode, name: string, build: (add: Add, col: TransformNode) => void): void => {
    const col = node(name + '-col')
    const parts: [Mesh, StandardMaterial][] = []
    build((m, mat) => { m.material = mat; m.setParent(col); m.isPickable = false; parts.push([m, mat]); return m }, col)
    col.computeWorldMatrix(true)
    const groups = new Map<StandardMaterial, Mesh[]>()
    for (const [m, mat] of parts) { m.computeWorldMatrix(true); (groups.get(mat) ?? groups.set(mat, []).get(mat)!).push(m) }
    for (const [mat, ms] of groups) {
      for (const m of ms) m.setParent(null)
      const merged = Mesh.MergeMeshes(ms, true, true, undefined, false, false)
      if (merged) { merged.material = mat; merged.parent = root; merged.isPickable = false }
    }
    col.dispose()
  }
  const sph = (add: Add, mat: StandardMaterial, d: number, x: number, y: number, z: number, sx = 1, sy = 1, sz = 1, seg = 8): Mesh => {
    const m = CreateSphere('s', { diameter: d, segments: seg }, scene)
    m.position.set(x, y, z); m.scaling.set(sx, sy, sz)
    return add(m, mat)
  }
  const box = (add: Add, mat: StandardMaterial, w: number, h: number, d: number, x: number, y: number, z: number): Mesh => {
    const m = CreateBox('b', { width: w, height: h, depth: d }, scene)
    m.position.set(x, y, z)
    return add(m, mat)
  }
  const cyl = (add: Add, mat: StandardMaterial, h: number, dt: number, db: number, x: number, y: number, z: number): Mesh => {
    const m = CreateCylinder('c', { height: h, diameterTop: dt, diameterBottom: db, tessellation: 14 }, scene)
    m.position.set(x, y, z)
    return add(m, mat)
  }
  const caps = (add: Add, mat: StandardMaterial, h: number, r: number, x: number, y: number, z: number, rx = 0): Mesh => {
    const m = CreateCapsule('k', { height: h, radius: r, tessellation: 10, capSubdivisions: 3 }, scene)
    m.position.set(x, y, z); m.rotation.x = rx
    return add(m, mat)
  }
  /** two legs from the hip down to the ground (or a seat) */
  const legs = (add: Add, mat: StandardMaterial, hipY: number, w: number, d: number): void => {
    for (const s of [-1, 1]) add(tube(V(s * w, hipY, 0), V(s * w, 0.05, 0), d, mat, scrap), mat)
  }
  /** Zoé's head: skin, dark curls bursting out of a mustard helmet; c = head centre */
  const zoeHead = (add: Add, x: number, y: number, z: number): void => {
    sph(add, solid(ZOE_SKIN), 0.27, x, y, z)
    const hair = solid(ZOE_HAIR)
    for (let i = 0; i < 9; i++) {
      const a = (i / 9) * Math.PI * 2
      sph(add, hair, 0.17, x + Math.sin(a) * 0.15, y + 0.02 + (i % 2) * 0.05, z - 0.02 + Math.cos(a) * 0.14 - 0.03, 1, 1, 1, 5)
    }
    sph(add, hair, 0.2, x, y - 0.1, z - 0.2, 1, 1, 1, 5) // pony-puff
    const hm = CreateSphere('hm', { diameter: 0.34, segments: 8, slice: 0.5 }, scene)
    hm.position.set(x, y + 0.04, z + 0.01)
    add(hm, solid('#f0c040'))
    cyl(add, solid(FIXIE), 0.02, 0.34, 0.34, x, y + 0.04, z + 0.01)
  }
  const zoeStanding = (add: Add): void => {
    const jacket = solid(ZOE_JACKET)
    caps(add, jacket, 1.1, 0.19, 0, 0.8, 0)
    legs(add, solid('#1d1f26'), 0.5, 0.09, 0.15)
    zoeHead(add, 0, 1.55, 0)
    // arm resting on the bars of the fixie
    add(tube(V(0.17, 1.2, 0), V(0.5, 0.98, 0.3), 0.09, jacket, scrap), jacket)
  }

  const zoeFixie = (col: TransformNode, add: Add, x: number, lean: number): void => {
    const sub = node('fixie', col)
    sub.position.x = x; sub.rotation.z = lean
    bikeBody(sub, FIXIE, ZOE_JACKET)
    for (const m of sub.getChildMeshes(false)) add(m as Mesh, m.material as StandardMaterial)
  }

  type CharFn = (add: Add, col: TransformNode) => void
  const CHARS: { re: RegExp; build: CharFn }[] = [
    { re: /\bzoe\b/, build: (add, col) => { zoeStanding(add); zoeFixie(col, add, 0.75, 0.1) } },
    { re: /gerard/, build: (add) => {
      caps(add, solid('#c9803a'), 1.2, 0.36, 0, 0.78, 0); legs(add, solid('#3a3f55'), 0.4, 0.14, 0.2)
      box(add, solid('#f2efe6'), 0.5, 0.7, 0.06, 0, 0.78, 0.34)
      sph(add, solid(SKIN), 0.32, 0, 1.6, 0)
      sph(add, solid('#16161a'), 0.46, 0.04, 1.77, 0, 1, 0.25, 1)
      cyl(add, solid('#16161a'), 0.06, 0.04, 0.04, 0.04, 1.93, 0)
      sph(add, solid('#2a1a14'), 0.18, 0, 1.52, 0.14, 1.5, 0.35, 0.6, 6) } },
    { re: /brigitte/, build: (add) => {
      cyl(add, solid('#6b2d5c'), 1.1, 0.34, 0.6, 0, 0.7, 0); caps(add, solid('#6b2d5c'), 0.7, 0.17, 0, 1.2, 0)
      sph(add, solid(SKIN), 0.27, 0, 1.78, 0)
      const hair = solid('#c9b99a'); sph(add, hair, 0.3, 0, 1.82, -0.03, 1, 0.8, 1); sph(add, hair, 0.2, 0, 1.82, -0.18)
      const pearl = solid('#fbfbf6')
      for (let i = 0; i < 8; i++) { const a = (i / 8) * Math.PI * 2; sph(add, pearl, 0.07, Math.sin(a) * 0.15, 1.5 - Math.abs(Math.sin(a / 2)) * 0.01, Math.cos(a) * 0.15, 1, 1, 1, 5) } } },
    { re: /lenteur/, build: (add) => {
      caps(add, solid(COP_BLUE), 1.2, 0.26, 0, 0.78, 0); legs(add, solid('#0d1636'), 0.4, 0.11, 0.16)
      sph(add, solid(SKIN), 0.28, 0, 1.6, 0)
      cyl(add, solid(COP_BLUE), 0.14, 0.3, 0.26, 0, 1.8, 0); cyl(add, solid('#f2f2f2'), 0.04, 0.27, 0.27, 0, 1.73, 0)
      box(add, solid('#1b1b1f'), 0.24, 0.02, 0.12, 0, 1.72, 0.16); box(add, solid('#f2f2f2'), 0.5, 0.05, 0.28, 0, 0.98, 0)
      box(add, solid('#d8b030'), 0.08, 0.08, 0.02, 0.1, 1.2, 0.25) } },
    { re: /\bpax\b/, build: (add) => {
      const lime = solid(SCOOT_GREEN), dark = solid('#1b1b1f'), blk = solid('#0c0c0e')
      box(add, lime, 0.2, 0.06, 0.75, 0, 0.17, -0.05)
      for (const z of [-0.45, 0.45]) { const w = CreateCylinder('w', { height: 0.06, diameter: 0.3, tessellation: 14 }, scene); w.rotation.z = Math.PI / 2; w.position.set(0, 0.15, z); add(w, dark) }
      add(tube(V(0, 0.2, 0.42), V(0, 1.1, 0.34), 0.05, lime, scrap), lime)
      add(tube(V(-0.28, 1.1, 0.34), V(0.28, 1.1, 0.34), 0.035, dark, scrap), dark)
      caps(add, blk, 1.15, 0.22, 0, 0.95, -0.15); sph(add, solid(SKIN), 0.27, 0, 1.78, -0.15)
      sph(add, solid('#2a2018'), 0.29, 0, 1.82, -0.17, 1, 0.7, 1)
      for (const s of [-1, 1]) add(tube(V(s * 0.2, 1.3, -0.15), V(s * 0.27, 1.12, 0.34), 0.08, blk, scrap), blk)
      for (const s of [-1, 1]) add(tube(V(s * 0.1, 0.75, -0.17), V(s * 0.1, 0.22, -0.18), 0.13, blk, scrap), blk) } },
    { re: /\bmime\b/, build: (add) => {
      const wh = solid('#f4f4f4'), bk = solid('#111114')
      caps(add, wh, 1.2, 0.24, 0, 0.78, 0); legs(add, bk, 0.4, 0.11, 0.16)
      for (let i = 0; i < 6; i++) { const t = CreateTorus('r', { diameter: 0.5, thickness: 0.06, tessellation: 14 }, scene); t.position.y = 0.4 + i * 0.17; add(t, bk) }
      sph(add, wh, 0.3, 0, 1.6, 0)
      sph(add, bk, 0.42, 0.04, 1.77, 0, 1, 0.25, 1); sph(add, bk, 0.04, 0.04, 1.89, 0, 1, 1, 1, 4)
      for (const s of [-1, 1]) sph(add, bk, 0.04, s * 0.06, 1.62, 0.13, 1, 1, 1, 4) } },
    { re: /josette/, build: (add) => {
      const car = solid('#8a5a8c')
      caps(add, car, 0.95, 0.22, 0, 0.62, 0.05, 0.3); legs(add, solid('#4a4048'), 0.35, 0.09, 0.13)
      sph(add, solid('#d9a888'), 0.26, 0, 1.22, 0.25)
      const gr = solid('#d6d6d6'); sph(add, gr, 0.28, 0, 1.25, 0.22, 1, 0.8, 1); sph(add, gr, 0.15, 0, 1.38, 0.18, 1, 1, 1, 6)
      add(tube(V(0.3, 0.05, 0.3), V(0.28, 0.85, 0.3), 0.04, solid('#5a3a22'), scrap), solid('#5a3a22'))
      add(tube(V(0.17, 0.95, 0.1), V(0.28, 0.85, 0.3), 0.07, car, scrap), car) } },
    { re: /kevin/, build: (add) => {
      caps(add, solid('#4fa3d8'), 1.2, 0.27, 0, 0.78, 0); legs(add, solid('#c8b878'), 0.45, 0.11, 0.17)
      sph(add, solid('#d9553f'), 0.3, 0, 1.6, 0)
      cyl(add, solid('#c0202a'), 0.1, 0.3, 0.3, 0, 1.76, 0); box(add, solid('#c0202a'), 0.26, 0.02, 0.16, 0, 1.72, 0.2)
      box(add, solid('#1b1b1f'), 0.26, 0.17, 0.12, 0, 1.05, 0.3); cyl(add, solid('#555a66'), 0.1, 0.1, 0.1, 0, 1.05, 0.4).rotation.x = Math.PI / 2 } },
    { re: /\bdoc/, build: (add) => {
      const wh = solid('#f6f6f2')
      cyl(add, wh, 1.15, 0.4, 0.6, 0, 0.75, 0); legs(add, solid('#3a3a42'), 0.35, 0.1, 0.15)
      sph(add, solid(SKIN), 0.28, 0, 1.62, 0); sph(add, solid('#555'), 0.3, 0, 1.68, -0.03, 1, 0.7, 1)
      const g = solid('#1f9d55'); box(add, g, 0.06, 0.2, 0.02, 0.1, 1.15, 0.28); box(add, g, 0.2, 0.06, 0.02, 0.1, 1.15, 0.28)
      const gl = CreateTorus('gl', { diameter: 0.1, thickness: 0.015, tessellation: 10 }, scene); gl.rotation.x = Math.PI / 2; gl.position.set(0, 1.62, 0.14); add(gl, solid('#222')) } },
  ]
  const normName = (n: string): string => n.normalize('NFD').replace(/[̀-ͯ]/g, '').toLowerCase()

  // ---------------------------------------------------------------------------------------------- npc
  const npc = (p: XZ, look: SpeakerLook): MarkerHandle => {
    const root = node('npc')
    const nn = normName(look.name)
    const ch = CHARS.find(c => c.re.test(nn))
    const ph = node('npc-ph', root)
    if (ch) assemble(ph, 'npc', ch.build)
    else figure(ph, solid(look.colour))
    const cid = charId(look.name)
    const ticket = cid ? avatars.acquire(cid, 'stand', root) : null
    swapIn(ticket, ph)
    const tex = new DynamicTexture('npc-label', { width: 512, height: 128 }, scene, true)
    const g = tex.getContext() as CanvasRenderingContext2D
    g.clearRect(0, 0, 512, 128)
    g.fillStyle = 'rgba(10,10,20,0.62)'
    g.beginPath(); g.roundRect(4, 14, 504, 100, 40); g.fill()
    g.lineWidth = 5; g.strokeStyle = look.colour; g.stroke()
    g.font = '64px sans-serif'; g.textBaseline = 'middle'; g.textAlign = 'left'
    g.fillStyle = '#fff'
    g.fillText(look.emoji, 26, 66)
    g.font = 'bold 50px sans-serif'
    g.fillText(look.name, 120, 68, 370)
    tex.hasAlpha = true
    tex.update()
    const lm = new StandardMaterial('npc-label-m', scene)
    lm.diffuseTexture = tex; lm.useAlphaFromDiffuseTexture = true
    lm.emissiveColor = new Color3(1, 1, 1); lm.disableLighting = true; lm.backFaceCulling = false
    const plane = CreatePlane('label', { width: NPC_LABEL_W, height: NPC_LABEL_H }, scene)
    plane.billboardMode = Mesh.BILLBOARDMODE_ALL
    plane.position.y = NPC_LABEL_Y
    fin(plane, lm, root)
    // bobbing chevron: a downward cone in their colour
    const arrow = CreateCylinder('arrow', { height: 0.5, diameterTop: 0.55, diameterBottom: 0, tessellation: 4 }, scene)
    arrow.rotation.y = Math.PI / 4
    fin(arrow, glow(look.colour), root)
    const h = makeHandle({
      root,
      update: (t) => {
        arrow.position.y = NPC_ARROW_Y + Math.sin(t * 3) * 0.12; arrow.rotation.y = t * 1.5
        const me = world.pos()
        plane.isVisible = Math.hypot(me.x - root.position.x, me.z - root.position.z) > NPC_LABEL_HIDE_M
      },
      dispose: () => { ticket?.release(); tex.dispose(); lm.dispose(); },
    })
    // facing the rider (a caller's move(p, heading) still wins)
    const me = world.pos()
    h.move(p, Math.hypot(me.x - p.x, me.z - p.z) > 0.01 ? Math.atan2(me.x - p.x, me.z - p.z) : undefined)
    return h
  }

  // ---------------------------------------------------------------------------------------------- bikes
  const bikeBody = (parent: TransformNode, frame: string, accent: string) => {
    const fm = solid(frame), am = solid(accent), dark = solid('#1b1b1f')
    wheel(parent, 0.35, -0.55, 0.7, dark, am)
    wheel(parent, 0.35, 0.55, 0.7, dark, am)
    const bb = V(0, 0.3, 0), seat = V(0, 0.85, -0.2), headT = V(0, 0.92, 0.42), headB = V(0, 0.58, 0.48)
    const rh = V(0, 0.35, -0.55), fh = V(0, 0.35, 0.55)
    tube(bb, seat, 0.04, fm, parent); tube(seat, headT, 0.04, fm, parent); tube(bb, headB, 0.05, fm, parent)
    tube(rh, bb, 0.03, fm, parent); tube(rh, seat, 0.03, fm, parent); tube(headT, fh, 0.035, am, parent)
    tube(V(0, 0.84, -0.2), V(0, 0.95, -0.22), 0.03, am, parent)
    const sad = CreateSphere('sad', { diameter: 1, segments: 6 }, scene)
    sad.scaling.set(0.14, 0.05, 0.28); sad.position.set(0, 0.97, -0.24)
    fin(sad, dark, parent)
    tube(V(-0.26, 1.0, 0.42), V(0.26, 1.0, 0.42), 0.03, dark, parent)
    tube(headT, V(0, 1.0, 0.42), 0.035, am, parent)
  }

  const bike = (p: XZ, frame: string, accent: string, heading = 0): MarkerHandle => {
    const root = node('bike')
    const lean = node('lean', root)
    lean.rotation.z = LEAN
    bikeBody(lean, frame, accent)
    // kickstand
    tube(V(0.02, 0.3, -0.05), V(0.2, 0, -0.1), 0.025, solid('#333'), root)
    const h = makeHandle({ root })
    h.move(p, heading)
    return h
  }

  const rider = (p: XZ, colour: string, who?: string): MarkerHandle => {
    const root = node('rider')
    let ticket: BodyTicket | null = null
    if (who === ZOE_RIDER || colour === '#zoe' || colour === ZOE_RIDER) {
      const ph = node('zoe-ph', root)
      ticket = avatars.acquire('zoe', 'ride', root)
      swapIn(ticket, ph)
      assemble(ph, 'zoe', (add, col) => {
        const sub = node('zb', col)
        bikeBody(sub, FIXIE, ZOE_JACKET)
        for (const m of sub.getChildMeshes(false)) add(m as Mesh, m.material as StandardMaterial)
        const jacket = solid(ZOE_JACKET)
        caps(add, jacket, 0.8, 0.17, 0, 1.2, -0.05, 0.55)
        zoeHead(add, 0, 1.64, 0.2)
        for (const s of [-1, 1]) {
          add(tube(V(s * 0.12, 0.95, -0.15), V(s * 0.12, 0.55, 0.15), 0.14, solid('#1d1f26'), scrap), solid('#1d1f26'))
          add(tube(V(s * 0.16, 1.35, 0.05), V(s * 0.22, 1.0, 0.42), 0.08, jacket, scrap), jacket)
        }
      })
    } else if (who && who in LOOKS) {
      // a story character on a bike (JM riding along in ZOÉ's chapters, the cast): their kit body, a figure till then
      const ph = node('cast-ph', root)
      bikeBody(ph, colour, '#f4f4f4')
      figure(ph, solid(colour), { seated: true, z: -0.1 })
      ticket = avatars.acquire(who, 'ride', root)
      swapIn(ticket, ph)
    } else {
      bikeBody(root, colour, '#f4f4f4')
      figure(root, solid(colour), { seated: true, z: -0.1 })
    }
    const h = makeHandle({ root, dispose: () => ticket?.release() })
    h.move(p, 0)
    return h
  }

  // ---------------------------------------------------------------------------------------------- croissant
  const croissant = (p: XZ): MarkerHandle => {
    const root = node('croissant')
    const spinner = node('spin', root)
    const tilt = node('tilt', spinner)
    tilt.rotation.x = 0.9
    tilt.scaling.setAll(CROISSANT_SCALE)
    const gold = glow('#ffb81c')
    const crust = glow('#ff9a00')
    const R = 0.2, N = 7
    for (let i = 0; i < N; i++) {
      const a = ((i / (N - 1)) * 2 - 1) * 1.15
      const w = 1 - Math.abs(a / 1.15) * 0.6 // fat middle, tapered tips
      const s = CreateSphere('c', { diameter: 1, segments: 8 }, scene)
      s.scaling.set(0.2 * w, 0.2 * w, 0.22)
      s.position.set(R * Math.sin(a), 0, R * Math.cos(a) - R)
      s.rotation.y = Math.PI / 2 + a
      fin(s, i % 2 ? gold : crust, tilt)
    }
    const ring = CreateTorus('ring', { diameter: 1.4, thickness: 0.05, tessellation: 32 }, scene)
    ring.position.y = 0.06
    fin(ring, glow('#ffd34a', 0.5), root)
    const h = makeHandle({
      root,
      update: (t) => {
        spinner.rotation.y = t * CROISSANT_SPIN
        spinner.position.y = CROISSANT_Y + Math.sin(t * 2.2) * CROISSANT_BOB
      },
    })
    h.move(p)
    return h
  }

  // ---------------------------------------------------------------------------------------------- segway / scooter
  const police = (p: XZ): MarkerHandle => {
    const root = node('police')
    const dark = solid('#1b1b1f'), body = solid(COP_BLUE)
    const deck = fin(CreateBox('deck', { width: 0.5, height: 0.08, depth: 0.4 }, scene), solid('#3a3d46'), root)
    deck.position.y = 0.28
    for (const s of [-1, 1]) {
      const w = CreateCylinder('w', { height: 0.1, diameter: 0.5, tessellation: 18 }, scene)
      w.rotation.z = Math.PI / 2; w.position.set(s * 0.32, 0.25, 0)
      fin(w, dark, root)
    }
    tube(V(0, 0.3, 0.2), V(0, 1.15, 0.22), 0.05, solid('#c9ccd4'), root)
    tube(V(-0.22, 1.15, 0.22), V(0.22, 1.15, 0.22), 0.04, dark, root)
    const cop = figure(root, body, { y: 0.32, z: -0.05 })
    // képi: white band + flat top
    const cap = fin(CreateCylinder('kepi', { height: 0.1, diameterTop: 0.3, diameterBottom: 0.26, tessellation: 14 }, scene), solid('#f2f2f2'), cop)
    cap.position.y = 1.76
    const visor = fin(CreateBox('visor', { width: 0.24, height: 0.02, depth: 0.1 }, scene), dark, cop)
    visor.position.set(0, 1.72, 0.15)
    // belt/tie so he reads as an officer
    const belt = fin(CreateCylinder('belt', { height: 0.06, diameter: 0.5, tessellation: 12 }, scene), solid('#f2f2f2'), cop)
    belt.position.y = 0.95
    // flashing light on a short mast
    tube(V(0, 1.8, -0.05), V(0, 2.1, -0.05), 0.03, dark, root)
    const lamp = fin(CreateSphere('lamp', { diameter: 0.22, segments: 8 }, scene), flashMat, root)
    lamp.position.set(0, 2.18, -0.05)
    // stopped by a bell (core/wanted.ts startle): a wobble on the Segway, side to side
    let stun = false
    const h: MarkerHandle = { ...makeHandle({ root, update: (t) => { root.rotation.z = stun ? 0.22 * Math.sin(t * 9) : 0 } }), stunned: (on) => { stun = on } }
    h.move(p, 0)
    return h
  }

  const scooter = (p: XZ): MarkerHandle => {
    const root = node('scooter')
    const green = solid(SCOOT_GREEN), dark = solid('#1b1b1f')
    const deck = fin(CreateBox('deck', { width: 0.2, height: 0.06, depth: 0.75 }, scene), green, root)
    deck.position.set(0, 0.17, -0.05)
    for (const z of [-0.45, 0.45]) {
      const w = CreateCylinder('w', { height: 0.06, diameter: 0.3, tessellation: 14 }, scene)
      w.rotation.z = Math.PI / 2; w.position.set(0, 0.15, z)
      fin(w, dark, root)
    }
    tube(V(0, 0.2, 0.42), V(0, 1.1, 0.34), 0.05, green, root)
    tube(V(-0.28, 1.1, 0.34), V(0.28, 1.1, 0.34), 0.035, dark, root)
    figure(root, solid('#0c0c0e'), { y: 0.2, z: -0.18 })
    const h = makeHandle({ root })
    h.move(p, 0)
    return h
  }

  // ---------------------------------------------------------------------------------------------- street stall
  /** a market stall (render/market-stalls.ts) for a street-food vendor: `seller` stands behind it, its table faces `face` */
  const stall = (seller: XZ, face: XZ, seed = 1, trade?: 'produce' | 'flowers' | 'cheese' | 'bread' | 'fish'): MarkerHandle => {
    const root = node('stall')
    const b = new MeshBuilder()
    marketStall(seed, 'paris', trade)(b)
    const m = new Mesh('stall-m', scene)
    b.toVertexData().applyToMesh(m)
    m.material = cartoonMaterial(scene, 'gtb-stall', false)
    m.parent = root; m.isPickable = false
    // the stall's front (its table) is local +x, the seller at local x −0.45: after a turn θ about y local +x is (cos θ, −sin θ)
    const dx = face.x - seller.x, dz = face.z - seller.z, L = Math.hypot(dx, dz) || 1
    const th = Math.atan2(-dz / L, dx / L)
    const at = { x: seller.x + 0.45 * Math.cos(th), z: seller.z - 0.45 * Math.sin(th) }
    const h = makeHandle({ root })
    h.move(at, th)
    return h
  }

  return {
    beacon, npc, bike, croissant, police, rider, scooter, stall,
    tick(dt: number) {
      clock += dt
      avatars.tick(dt)
      for (const l of live) if (l.visible) l.update?.(clock)
      const pl = 0.82 + 0.18 * Math.sin(clock * 2)
      for (const q of pulsing) q.m.alpha = q.a * pl
      const on = Math.sin(clock * Math.PI * 2 * FLASH_HZ) > 0
      flashMat.emissiveColor.set(on ? 0.1 : 0.02, on ? 0.35 : 0.04, on ? 1 : 0.12)
    },
  }
}

/** one of each, in a row 6 m apart in front of the rider */
export function markerDemo(markers: Markers, world: GtbWorld): MarkerHandle[] {
  const o = world.pos(), h = world.heading()
  const fx = Math.sin(h), fz = Math.cos(h), rx = Math.cos(h), rz = -Math.sin(h)
  const at = (i: number): XZ => ({ x: o.x + fx * 10 + rx * (i - 3) * 6, z: o.z + fz * 10 + rz * (i - 3) * 6 })
  return [
    markers.beacon(at(0)),
    markers.npc(at(1), { name: 'Tonton Gérard', colour: '#e0572f', emoji: '🥖' }),
    markers.bike(at(2), '#d62828', '#f7b801', Math.PI / 2),
    markers.croissant(at(3)),
    markers.police(at(4)),
    markers.rider(at(5), '#2a9d8f'),
    markers.scooter(at(6)),
  ]
}
