/**
 * BUSKERS (owner, 2026-11-28: "Add buskers. Guitar, accordion, trumpet. In the future we'll add real audio"): musicians
 * on the pavements — the wide ones, the pedestrian streets, beside a metro entrance — each with an open case or a hat
 * at their feet and now and then a listener or two. The squares are the street entertainers' (street-entertainers.ts).
 *
 * The same machinery as the entertainers and the café diners: one low-quality avatar-kit body baked per instrument,
 * thin-instanced with each busker's colours, the playing pose derived from the idle clip by rewriting the arm bones'
 * world rotations. The instrument is built AFTER the bake at the baked body's own hands and head (measured from its
 * bones at frame 0), so the guitar's neck is in the fretting hand and the trumpet at the lips whatever the body's size.
 *  - guitar     right hand strumming at the sound hole, left on the neck out to the side; open guitar case in front
 *  - accordion  both hands on the ends, the arms working in and out; the bellows stretch with them (CPU, same clock)
 *  - trumpet    both hands up at the valves, bell forward and a little down, a slow bob; a small case in front
 * `buskers.where()` hands the sound system (later) each playing busker's position and instrument.
 */
import { quietBuild, sharedGeometry } from './avatar-geometry.ts'
import { Avatar, cloneSpec, loadClips, normalizeSpec, randomSpec, type AvatarSpec, type ClipSet, type Clip } from 'avatarkit'
import { BakedVertexAnimationManager } from '@babylonjs/core/BakedVertexAnimation/bakedVertexAnimationManager'
import { VertexAnimationBaker } from '@babylonjs/core/BakedVertexAnimation/vertexAnimationBaker'
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { AbstractMesh } from '@babylonjs/core/Meshes/abstractMesh'
import { Ray } from '@babylonjs/core/Culling/ray'
import '@babylonjs/core/Culling/ray'
import type { Scene } from '@babylonjs/core/scene'
import { BASE_SKIN, cityClothes, instancedParts, peopleLights, type Part } from './crowd-baked.ts'
import { MeshBuilder } from './buildings.ts'
import { BODY, FIXED, box, type Rgb } from './models.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import type { TileLayer } from './city.ts'
import { onSurface, unpackPoints } from '../city/package.ts'
import type { Terrain } from '../city/terrain.ts'
import { initAssets } from '../assets.ts'

export type Instrument = 'guitar' | 'accordion' | 'trumpet'
const INSTRUMENTS: Instrument[] = ['guitar', 'accordion', 'trumpet']

// ---- tunables ----
/** the pavement must be this wide (m) for a busker; a pedestrian street this wide overall */
const MIN_WALK = 3.2, MIN_PEDESTRIAN = 6
/** the streets a busker plays on (OSM highway) */
const STREETS = new Set(['primary', 'secondary', 'tertiary', 'residential', 'unclassified', 'living_street', 'pedestrian'])
/** a busker per this many metres of qualifying pavement, on average, and at least this far apart */
const PER_M = 260, SPACING = 45
/** the odds a metro entrance has a busker beside it, and how far from its centre they stand (m) */
const METRO_ODDS = 0.35, METRO_AT = 6
/** where across the pavement they stand: 0 the kerb, 1 the building line */
const ACROSS = 0.62
/** instruments by region (Paris: the accordion; SF: the guitar) */
const WEIGHTS: Record<string, Record<Instrument, number>> = {
  paris: { guitar: 3, accordion: 3, trumpet: 1.5 },
  'san-francisco': { guitar: 4, accordion: 0.8, trumpet: 2 },
}
/** listeners per busker (0..LISTEN_MAX), how far in front and to the side (m) */
const LISTEN_MAX = 2, LISTEN_FWD = [1.3, 2.0] as const, LISTEN_SIDE = [1.2, 2.2] as const
/** buskers further than this from the eye are not drawn; re-picked when the eye has moved REPICK m */
const RANGE = 110, REPICK = 15
const FRAMES = 16, CAP = 64
/** strums / bellows strokes / bobs per idle loop (whole numbers, so the bake closes) */
const STRUM_N = 4, BELLOWS_N = 2, BOB_N = 1
/** the bellows' stretch either way, as a fraction of their width, in step with the arms */
const BELLOWS_K = 0.14
/** something standing more than this over the ground (m) where the busker would be: a kiosk, a bench, a terrace */
const CLEAR_H = 0.35
/** the case or hat on the ground, this far in front (m) */
const CASE_AT = 0.85
/** the trumpet's mouthpiece from the head bone (up, forward; m) */
const LIPS = [-0.05, 0.11] as const
/** a spot this close to a carriageway's edge (m) counts as in the road */
const ROAD_MARGIN = 0.4

const SKINS: Rgb[] = [[0.96, 0.8, 0.69], [0.92, 0.72, 0.58], [0.82, 0.6, 0.45], [0.66, 0.45, 0.32], [0.48, 0.32, 0.22], [0.36, 0.23, 0.16]]
const HAIRS: Rgb[] = [[0.1, 0.08, 0.07], [0.24, 0.16, 0.1], [0.45, 0.32, 0.2], [0.75, 0.6, 0.38], [0.55, 0.25, 0.12], [0.6, 0.6, 0.6]]
const TOPS: Rgb[] = [[0.12, 0.14, 0.22], [0.1, 0.1, 0.11], [0.62, 0.48, 0.32], [0.45, 0.45, 0.47], [0.92, 0.91, 0.88], [0.55, 0.14, 0.14],
  [0.2, 0.32, 0.5], [0.3, 0.36, 0.26], [0.78, 0.6, 0.5], [0.85, 0.82, 0.7]]
const BOTTOMS: Rgb[] = [[0.16, 0.2, 0.32], [0.1, 0.1, 0.12], [0.5, 0.45, 0.38], [0.28, 0.28, 0.3], [0.2, 0.26, 0.42]]
/** the guitar's top, the accordion's ends (recoloured per busker) */
const WOODS: Rgb[] = [[0.78, 0.55, 0.28], [0.55, 0.32, 0.16], [0.88, 0.7, 0.42], [0.3, 0.17, 0.1], [0.1, 0.1, 0.1]]
const ACCORDIONS: Rgb[] = [[0.7, 0.08, 0.1], [0.08, 0.08, 0.09], [0.92, 0.9, 0.86], [0.1, 0.25, 0.55], [0.15, 0.4, 0.25]]
const BRASS: Rgb = [0.86, 0.68, 0.25], DARK: Rgb = [0.1, 0.09, 0.09], VELVET: Rgb = [0.28, 0.04, 0.06], STEEL: Rgb = [0.75, 0.76, 0.78]

const TAU = Math.PI * 2
const hash = (a: number, b: number, k: number): number => { const v = Math.sin(a * 127.1 + b * 311.7 + k * 74.7) * 43758.5453; return v - Math.floor(v) }
const pick = <T>(list: readonly T[], h: number): T => list[Math.floor(h * list.length) % list.length]

/** One busker: where, facing which way, playing what. */
const keyOf = (b: { x: number; z: number }): string => `${Math.round(b.x)},${Math.round(b.z)}`

export interface Busk { x: number; y: number; z: number; yaw: number; what: Instrument; h: number }

// ---- the playing poses ----
type V3 = [number, number, number]
type ArmDirs = Partial<Record<'upperArm.R' | 'forearm.R' | 'upperArm.L' | 'forearm.L', V3>>

/** A clip from `src` with the arms set by `arms(t)`: directions in the character's frame (+z forward, x OUTWARD for that side, y up). */
function deriveArms(set: ClipSet, srcName: string, name: string, arms: (t: number) => ArmDirs): void {
  const src = set.clips[srcName]
  if (!src || set.clips[name]) return
  const n = set.bones.length
  const slot = new Map(set.bones.map((b, i) => [b as string, i]))
  const outR = Math.sign(set.restDirs['upperArm.R' as never]?.[0] ?? -1) || -1
  const rot = src.rot.slice()
  const q = new Quaternion()
  for (let f = 0; f < src.frames; f++) {
    const dirs = arms(f / src.frames)
    for (const [bone, d] of Object.entries(dirs) as [keyof ArmDirs, V3][]) {
      const side = bone.endsWith('.R') ? outR : -outR
      const want = new Vector3(d[0] * side, d[1], d[2]).normalize()
      const bones = bone.startsWith('forearm') ? [bone, `hand${bone.slice(7)}`] : [bone]
      for (const b of bones) {
        const k = slot.get(b)
        const rest = set.restDirs[b as never] as V3 | undefined
        if (k === undefined || !rest) continue
        Quaternion.FromUnitVectorsToRef(Vector3.FromArray(rest).normalize(), want, q)
        const a = 4 * (f * n + k)
        rot[a] = q.x; rot[a + 1] = q.y; rot[a + 2] = q.z; rot[a + 3] = q.w
      }
    }
  }
  set.clips[name] = { frames: src.frames, loop: true, rot, hips: src.hips.slice() } as Clip
}

/** The arm poses, tunable here: [upper arm, forearm] per side at phase t (0..1 over the idle loop). */
const POSES: Record<Instrument, (t: number) => ArmDirs> = {
  // the strumming hand swept down and up across the sound hole; the fretting hand out on the neck
  guitar: (t) => {
    const s = Math.sin(TAU * STRUM_N * t) * 0.22
    return { 'upperArm.R': [0.15, -0.9, 0.3], 'forearm.R': [-0.8, -0.2 + s, 0.55], 'upperArm.L': [0.3, -0.75, 0.6], 'forearm.L': [0.55, 0.12, 0.85] }
  },
  // both forearms forward and the hands working out and in together
  accordion: (t) => {
    const o = Math.sin(TAU * BELLOWS_N * t) * 0.25
    return { 'upperArm.R': [0.3, -0.85, 0.35], 'forearm.R': [0.05 + o, 0.15, 1], 'upperArm.L': [0.3, -0.85, 0.35], 'forearm.L': [0.05 + o, 0.15, 1] }
  },
  // both hands up at the mouth, a slow bob
  trumpet: (t) => {
    const b = Math.sin(TAU * BOB_N * t) * 0.05
    return { 'upperArm.R': [0.3, -0.85, 0.4], 'forearm.R': [-0.35, 0.8 + b, 0.5], 'upperArm.L': [0.3, -0.85, 0.4], 'forearm.L': [-0.35, 0.75 + b, 0.5] }
  },
}
const CLIP: Record<Instrument | 'crowd', string> = { crowd: 'Idle_Loop', guitar: 'Busk_Guitar', accordion: 'Busk_Accordion', trumpet: 'Busk_Trumpet' }

/** Where the baked body's hands and head are at frame 0 (body frame, lift not added). */
interface Grip { handR: Vector3; handL: Vector3; head: Vector3; foreR: Vector3; foreL: Vector3 }

interface Variant {
  meshes: { mesh: Mesh; part: Part }[]; manager: BakedVertexAnimationManager; fps: number; lift: number
  matrices: Float32Array; settings: Float32Array; colours: Record<Part, Float32Array>; used: number
  grip?: Grip
}

/** A thin-instanced prop in the cartoon material. */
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
  push(m: Matrix, c: Rgb): void {
    if ((this.used + 1) * 16 > this.matrices.length) return
    m.copyToArray(this.matrices, this.used * 16)
    this.colours.set([c[0], c[1], c[2], 1], this.used * 4)
    this.used++
  }
  end(): void {
    this.mesh.setEnabled(this.used > 0)
    this.mesh.thinInstanceCount = this.used
    if (!this.used) return
    this.mesh.thinInstancePartialBufferUpdate('matrix', this.used, 0)
    this.mesh.thinInstancePartialBufferUpdate('instColor', this.used, 0)
  }
}

const v3 = (v: Vector3): V3 => [v.x, v.y, v.z]
const along = (a: Vector3, b: Vector3, t: number): Vector3 => a.add(b.subtract(a).scale(t))

type UV = [number, number]

/**
 * A flat shape with thickness: `ring` (u, v) in the plane through `o` spanned by U and V, from `d0` to `d1` along N
 * (all three unit and square to each other). The face toward +N in `face`, the sides and the back in `side`.
 */
function slab(out: MeshBuilder, ring: UV[], o: Vector3, U: Vector3, V: Vector3, N: Vector3, d0: number, d1: number,
              face: Rgb, faceTag: number, side: Rgb, sideTag = FIXED): void {
  const at = (p: UV, d: number): V3 => v3(o.add(U.scale(p[0])).add(V.scale(p[1])).add(N.scale(d)))
  let cu = 0, cv = 0
  for (const p of ring) { cu += p[0] / ring.length; cv += p[1] / ring.length }
  const c: UV = [cu, cv]
  for (let i = 0; i < ring.length; i++) {
    const p = ring[i], q = ring[(i + 1) % ring.length]
    out.quad([at(c, d1), at(p, d1), at(q, d1), at(q, d1)], v3(N), [[0, 0], [1, 0], [1, 1], [0, 1]], face, faceTag)
    out.quad([at(c, d0), at(p, d0), at(q, d0), at(q, d0)], v3(N.scale(-1)), [[0, 0], [1, 0], [1, 1], [0, 1]], side, sideTag)
    // the side's normal: square to the edge, away from the middle
    let nu = q[1] - p[1], nv = -(q[0] - p[0])
    if (nu * ((p[0] + q[0]) / 2 - cu) + nv * ((p[1] + q[1]) / 2 - cv) < 0) { nu = -nu; nv = -nv }
    const n = U.scale(nu).add(V.scale(nv)).normalize()
    out.quad([at(p, d0), at(q, d0), at(q, d1), at(p, d1)], v3(n), [[0, 0], [1, 0], [1, 1], [0, 1]], side, sideTag)
  }
}

/** A round tube from a to b, radius r0 to r1 (a cone when they differ), open at the ends. */
function tube(out: MeshBuilder, a: Vector3, b: Vector3, r0: number, r1: number, colour: Rgb, n = 8): void {
  const t = b.subtract(a).normalize()
  const s = (Math.abs(t.y) > 0.9 ? new Vector3(1, 0, 0) : new Vector3(0, 1, 0)).cross(t).normalize()
  const u = t.cross(s)
  const dir = (k: number): Vector3 => s.scale(Math.cos((k / n) * TAU)).add(u.scale(Math.sin((k / n) * TAU)))
  for (let k = 0; k < n; k++) {
    const d0 = dir(k), d1 = dir(k + 1), mid = dir(k + 0.5)
    out.quad([v3(a.add(d0.scale(r0))), v3(a.add(d1.scale(r0))), v3(b.add(d1.scale(r1))), v3(b.add(d0.scale(r1)))], v3(mid), [[0, 0], [1, 0], [1, 1], [0, 1]], colour, FIXED)
  }
}

const circle = (cu: number, cv: number, r: number, n = 12): UV[] => Array.from({ length: n }, (_, i) => [cu + Math.cos((i / n) * TAU) * r, cv + Math.sin((i / n) * TAU) * r] as UV)
const rect = (u0: number, u1: number, v0: number, v1: number): UV[] => [[u0, v0], [u1, v0], [u1, v1], [u0, v1]]

/** the guitar body's outline (u across, v from the tail up to the neck joint): two bouts and a waist */
const GUITAR = { len: 0.5, lower: [0.185, 0.185], upper: [0.14, 0.37], waist: 0.115, hole: 0.34, holeR: 0.043, bridge: 0.15, depth: 0.095 }
function guitarOutline(scale = 1, n = 14): UV[] {
  const { len, lower, upper, waist } = GUITAR
  const half = (v: number): number => {
    const a = lower[0] ** 2 - (v - lower[1]) ** 2, b = upper[0] ** 2 - (v - upper[1]) ** 2
    const w = Math.max(a > 0 ? Math.sqrt(a) : 0, b > 0 ? Math.sqrt(b) : 0)
    return v > lower[1] && v < upper[1] ? Math.max(w, waist) : w
  }
  const vs = Array.from({ length: n + 1 }, (_, i) => (len * (1 - Math.cos((Math.PI * i) / n))) / 2)
  const right = vs.map((v) => [half(v) * scale, v * scale] as UV)
  const left = vs.slice(1, -1).reverse().map((v) => [-half(v) * scale, v * scale] as UV)
  return [...right, ...left]
}

/** The guitar at the body's own hands: the sound hole under the strumming hand, the neck out to the fretting hand. */
function guitarMesh(g: Grip): MeshBuilder {
  const o = new MeshBuilder()
  const hole = new Vector3(g.handR.x * 0.55 + g.handL.x * 0.05, g.handR.y - 0.02, Math.max(0.14, g.handR.z - 0.06))
  const fret = g.handL.add(g.handL.subtract(g.foreL).normalize().scale(0.04))
  const V = fret.subtract(hole).normalize()
  // the top faces forward, tipped to lie square to the neck
  const fwd = new Vector3(0, 0, 1)
  const N = fwd.subtract(V.scale(Vector3.Dot(V, fwd))).normalize()
  const U = Vector3.Cross(N, V).normalize()
  const O = hole.subtract(V.scale(GUITAR.hole)).subtract(N.scale(GUITAR.depth / 2))
  const D = GUITAR.depth, SIDES: Rgb = [0.32, 0.18, 0.09], FRET: Rgb = [0.13, 0.08, 0.05], PALE: Rgb = [0.88, 0.84, 0.72]
  slab(o, guitarOutline(), O, U, V, N, 0, D, [1, 1, 1], BODY, SIDES)                          // the body, its top recoloured
  slab(o, circle(0, GUITAR.hole, GUITAR.holeR + 0.012), O, U, V, N, D, D + 0.002, PALE, FIXED, PALE)  // the rosette
  slab(o, circle(0, GUITAR.hole, GUITAR.holeR), O, U, V, N, D, D + 0.004, DARK, FIXED, DARK)     // the sound hole
  slab(o, rect(-0.075, 0.075, GUITAR.bridge - 0.015, GUITAR.bridge + 0.015), O, U, V, N, D, D + 0.008, FRET, FIXED, FRET)
  // the neck, a little narrower at the nut, its fingerboard dark
  const nut = GUITAR.hole + fret.subtract(hole).length() + 0.1
  slab(o, [[-0.03, GUITAR.len - 0.02], [0.03, GUITAR.len - 0.02], [0.024, nut], [-0.024, nut]], O, U, V, N, D - 0.04, D + 0.004, FRET, FIXED, SIDES)
  // the headstock, tipped back from the nut
  const tip = 0.25, V2 = V.scale(Math.cos(tip)).subtract(N.scale(Math.sin(tip))), N2 = N.scale(Math.cos(tip)).add(V.scale(Math.sin(tip)))
  const O2 = O.add(V.scale(nut)).add(N.scale(D - 0.018))
  slab(o, [[-0.03, 0], [0.03, 0], [0.04, 0.16], [-0.04, 0.16]], O2, U, V2, N2, 0, 0.02, FRET, FIXED, FRET)
  for (const k of [0.04, 0.085, 0.13]) for (const sd of [-1, 1]) {                                  // the tuning pegs
    const p = O2.add(V2.scale(k)).add(N2.scale(0.01))
    tube(o, p.add(U.scale(sd * 0.035)), p.add(U.scale(sd * 0.06)), 0.006, 0.006, STEEL, 5)
  }
  // the strings, one pale strip from the bridge to the nut
  slab(o, rect(-0.016, 0.016, GUITAR.bridge, nut), O, U, V, N, D + 0.009, D + 0.011, PALE, FIXED, PALE)
  return o
}

/** The accordion between the hands: two end boards and the pleated bellows, built 1 m wide about x = 0 (scaled per frame). */
function accordionMesh(g: Grip): { mesh: MeshBuilder; centre: Vector3; width: number } {
  const o = new MeshBuilder()
  const centre = along(g.handL, g.handR, 0.5)
  centre.z = Math.max(0.24, centre.z - 0.02)
  const width = Math.max(0.2, Math.abs(g.handL.x - g.handR.x) - 0.08)
  const hy = 0.2, hz = 0.12
  // in a unit-width frame: x in -0.5..0.5, so a per-frame x scale stretches the bellows
  box(o, -0.45, 0, 0, 0.05, hy, hz, [1, 1, 1], BODY)
  box(o, 0.45, 0, 0, 0.05, hy, hz, [1, 1, 1], BODY)
  // the pleats: folds in and out, the ridges pale and the valleys dark
  for (let i = 0; i < 12; i++) box(o, -0.4 + (0.8 / 12) * (i + 0.5), 0, 0, 0.8 / 24, hy * (i % 2 ? 0.9 : 0.97), hz * (i % 2 ? 0.86 : 0.95), i % 2 ? DARK : [0.92, 0.9, 0.86], FIXED)
  // the keyboard on the treble end (the right hand's): white keys with black between; the bass buttons on the other
  const kx = g.handR.x > g.handL.x ? 1 : -1
  box(o, kx * 0.51, 0.01, 0.03, 0.012, hy * 0.9, hz * 0.55, [0.95, 0.94, 0.9], FIXED)
  for (let k = 0; k < 6; k++) box(o, kx * 0.522, -0.13 + k * 0.05, 0.05, 0.004, 0.012, hz * 0.3, DARK, FIXED)
  for (let k = 0; k < 4; k++) for (let j = 0; j < 3; j++) box(o, -kx * 0.505, -0.08 + k * 0.05, -0.05 + j * 0.05, 0.008, 0.012, 0.012, STEEL, FIXED)
  return { mesh: o, centre, width }
}

/** The trumpet at the lips: the lead pipe and the bell pipe side by side, three valves under the hands, the bell flaring. */
function trumpetMesh(g: Grip): MeshBuilder {
  const o = new MeshBuilder()
  const lips = new Vector3(g.head.x, g.head.y + LIPS[0], g.head.z + LIPS[1])
  const hands = along(g.handL, g.handR, 0.5)
  const d = new Vector3(0, -0.18, 1).normalize(), up = new Vector3(0, d.z, -d.y)
  const P = (k: number, h = 0): Vector3 => lips.add(d.scale(k)).add(up.scale(h))
  // the valves where the hands are
  const kv = Math.min(0.26, Math.max(0.12, (hands.z - lips.z) / d.z))
  const T = (pts: Vector3[], r: number): void => { for (let i = 0; i + 1 < pts.length; i++) tube(o, pts[i], pts[i + 1], r, r, BRASS, 7) }
  tube(o, P(0), P(0.035), 0.012, 0.006, STEEL, 7)                                         // the mouthpiece
  T([P(0.035), P(kv + 0.14), P(kv + 0.17, -0.02), P(kv + 0.17, -0.055), P(kv + 0.14, -0.075), P(kv - 0.05, -0.075), P(kv - 0.075, -0.05), P(kv - 0.05, -0.035)], 0.007)
  T([P(kv - 0.05, -0.035), P(kv + 0.2, -0.035)], 0.008)                                  // the bell pipe
  tube(o, P(kv + 0.2, -0.035), P(kv + 0.25, -0.035), 0.008, 0.018, BRASS, 9)
  tube(o, P(kv + 0.25, -0.035), P(kv + 0.29, -0.035), 0.018, 0.038, BRASS, 10)
  tube(o, P(kv + 0.29, -0.035), P(kv + 0.31, -0.035), 0.038, 0.062, BRASS, 12)
  slab(o, circle(0, 0, 0.06, 12), P(kv + 0.305, -0.035), new Vector3(1, 0, 0), up, d, -0.002, 0, [0.45, 0.33, 0.1], FIXED, [0.45, 0.33, 0.1])  // the bell's throat
  for (const j of [-0.03, 0, 0.03]) {                                                    // the valves and their buttons
    tube(o, P(kv + j, -0.09), P(kv + j, 0.012), 0.011, 0.011, BRASS, 7)
    tube(o, P(kv + j, 0.012), P(kv + j, 0.035), 0.006, 0.006, STEEL, 5)
    slab(o, circle(0, 0, 0.009, 8), P(kv + j, 0.035), new Vector3(1, 0, 0), d, up, 0, 0.004, [0.92, 0.9, 0.85], FIXED, STEEL)
  }
  return o
}

function groundMeshes(): Record<'gcase' | 'tcase' | 'hat', MeshBuilder> {
  const X = new Vector3(1, 0, 0), Y = new Vector3(0, 1, 0), Z = new Vector3(0, 0, 1)
  // an open guitar case lying across in front (its length on x), in the guitar's own outline; the lid up behind it
  const gcase = new MeshBuilder()
  const S = 1.12, L = GUITAR.len * S, Hw = GUITAR.lower[0] * S
  const shell = guitarOutline(S).map(([u, v]) => [u, v] as UV)
  slab(gcase, shell, new Vector3(-L / 2, 0, 0), Z, X, Y, 0, 0.09, DARK, FIXED, DARK)
  slab(gcase, guitarOutline(S * 0.93).map(([u, v]) => [u, v + L * 0.035] as UV), new Vector3(-L / 2, 0, 0), Z, X, Y, 0.09, 0.092, VELVET, FIXED, VELVET)
  slab(gcase, shell.map(([u, v]) => [u + Hw, v] as UV), new Vector3(-L / 2, 0.09, -Hw - 0.02), Y, X, Z, -0.03, 0, VELVET, FIXED, DARK)
  box(gcase, -0.15, 0.094, 0.05, 0.012, 0.002, 0.012, BRASS, FIXED)  // a coin or two
  box(gcase, 0.1, 0.094, -0.03, 0.012, 0.002, 0.012, STEEL, FIXED)
  box(gcase, 0.02, 0.094, 0.06, 0.04, 0.002, 0.02, [0.55, 0.7, 0.5], FIXED)  // a note
  // the trumpet's: a rounded case, lining up
  const tcase = new MeshBuilder()
  const pill: UV[] = [...circle(0, -0.2, 0.13, 10).filter(([, v]) => v <= -0.2), ...circle(0, 0.2, 0.11, 10).filter(([, v]) => v >= 0.2)]
  pill.sort((a, b) => Math.atan2(a[1], a[0]) - Math.atan2(b[1], b[0]))
  slab(tcase, pill, new Vector3(0, 0, 0), Z, X, Y, 0, 0.1, DARK, FIXED, DARK)
  slab(tcase, pill.map(([u, v]) => [u * 0.85, v * 0.9] as UV), new Vector3(0, 0, 0), Z, X, Y, 0.1, 0.102, VELVET, FIXED, VELVET)
  // the accordionist's hat: a round crown on a round brim
  const hat = new MeshBuilder()
  slab(hat, circle(0, 0, 0.2, 14), new Vector3(), X, Z, Y, 0, 0.008, DARK, FIXED, DARK)
  tube(hat, new Vector3(0, 0.008, 0), new Vector3(0, 0.1, 0), 0.13, 0.12, DARK, 12)
  slab(hat, circle(0, 0, 0.12, 12), new Vector3(), X, Z, Y, 0.1, 0.102, [0.2, 0.08, 0.08], FIXED, DARK)
  return { gcase, tcase, hat }
}

export class Buskers {
  private readonly scene: Scene
  private readonly terrain: Terrain
  private readonly region: string
  private readonly variants = new Map<Instrument | 'crowd', Variant>()
  private readonly byTile = new Map<string, Busk[]>()
  private ground: Record<'gcase' | 'tcase' | 'hat', Pool> | null = null
  private readonly held = new Map<Instrument, Pool>()
  private accordion: { centre: Vector3; width: number } | null = null
  private near: Busk[] = []
  /** spots found blocked, by position (a spot can come from two tiles' edge lists) */
  private readonly blocked = new Map<string, boolean>()
  private at: { x: number; z: number } | null = null
  private dirty = false
  private time = 0
  private started: Promise<void> | null = null

  constructor(scene: Scene, terrain: Terrain, region: string | undefined) {
    this.scene = scene
    this.terrain = terrain
    this.region = region ?? 'paris'
  }

  start(): Promise<void> {
    this.started ??= this.build()
    return this.started
  }

  private async build(): Promise<void> {
    const set = await loadClips()
    for (const k of INSTRUMENTS) deriveArms(set, 'Idle_Loop', CLIP[k], POSES[k])
    const g = groundMeshes()
    this.ground = { gcase: new Pool(this.scene, 'busk.gcase', g.gcase, CAP), tcase: new Pool(this.scene, 'busk.tcase', g.tcase, CAP), hat: new Pool(this.scene, 'busk.hat2', g.hat, CAP) }
    const kinds: (Instrument | 'crowd')[] = ['guitar', 'accordion', 'trumpet', 'crowd']
    for (let i = 0; i < kinds.length; i++) {
      const kind = kinds[i]
      try {
        const seed = 0x51ed270b ^ Math.imul(i + 3, 0x9e3779b9)
        const v = await this.variant(cityClothes(randomSpec(seed), seed, 23 + i), kind, set)
        if (!v) continue
        if (kind !== 'crowd' && v.grip) {
          const data = kind === 'guitar' ? guitarMesh(v.grip) : kind === 'trumpet' ? trumpetMesh(v.grip) : (() => { const a = accordionMesh(v.grip!); this.accordion = a; return a.mesh })()
          this.held.set(kind, new Pool(this.scene, `busk.${kind}`, data, CAP))
        }
        this.variants.set(kind, v)
        this.dirty = true
      } catch (e) {
        console.warn('busker variant', kind, e instanceof Error ? e.message : String(e))
      }
    }
  }

  private async variant(seedSpec: AvatarSpec, kind: Instrument | 'crowd', set: ClipSet): Promise<Variant | null> {
    const spec = cloneSpec(normalizeSpec(seedSpec))
    spec.skin.color = '#dc9c70'
    spec.hair.color = '#ffffff'
    for (const c of spec.clothes) c.color = '#ffffff'
    if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
    await initAssets()
    const geometry = await sharedGeometry().request(spec, 'low')
    if (!geometry) return null
    const avatar = quietBuild(this.scene, () => new Avatar(this.scene, spec, { geometry, quality: 'low', name: `busker.${kind}` }))
    avatar.root.setEnabled(false)
    await avatar.whenReady()
    avatar.animator.useClips(set)
    const clip = CLIP[kind]
    avatar.animator.play(clip)
    for (let i = 0; i < 40; i++) avatar.update(1 / 60)
    const loop = Math.min(6, Math.max(1, (set.clips[clip]?.frames ?? 60) / set.fps))
    const meshes = avatar.getMeshes()
    const body = meshes.find((mm) => mm.name.endsWith('.body')) ?? meshes[0]
    const skeleton = body.skeleton
    if (!skeleton) return null
    const floatsPerFrame = (skeleton.bones.length + 1) * 16
    const data = new Float32Array(floatsPerFrame * (FRAMES + 1))
    const nodes = avatar.root.getChildTransformNodes(false)
    const by = (b: string) => nodes.find((n) => n.name.endsWith(`.${b}`))
    let low = Infinity
    let grip: Grip | undefined
    for (let f = 0; f <= FRAMES; f++) {
      if (f > 0) avatar.update(loop / FRAMES)
      avatar.root.computeWorldMatrix(true)
      for (const n of nodes) n.computeWorldMatrix(true)
      for (const mm of meshes) mm.computeWorldMatrix(true)
      skeleton.prepare(true)
      data.set(skeleton.getTransformMatrices(body), f * floatsPerFrame)
      if (f === 0 && kind !== 'crowd') {
        // the hands and head in the root's own frame (the instruments are built there)
        const inv = avatar.root.getWorldMatrix().clone().invert()
        const at = (b: string): Vector3 | null => { const n = by(b); return n ? Vector3.TransformCoordinates(n.getAbsolutePosition(), inv) : null }
        const [hR, hL, hd, fR, fL] = ['hand.R', 'hand.L', 'head', 'forearm.R', 'forearm.L'].map(at)
        if (hR && hL && hd && fR && fL) {
          // the grip is a little past the wrist, along the forearm
          const past = (h: Vector3, fo: Vector3): Vector3 => h.add(h.subtract(fo).normalize().scale(0.06))
          grip = { handR: past(hR, fR), handL: past(hL, fL), head: hd, foreR: fR, foreL: fL }
        } else console.warn('busker: no hand/head bones on', kind)
      }
      if (f % 4 === 0) {
        body.refreshBoundingInfo({ applySkeleton: true })
        low = Math.min(low, body.getBoundingInfo().boundingBox.minimumWorld.y - avatar.root.getAbsolutePosition().y)
      }
    }
    body.refreshBoundingInfo()
    const lift = Number.isFinite(low) ? -low : 0.155
    const manager = new BakedVertexAnimationManager(this.scene)
    manager.texture = new VertexAnimationBaker(this.scene, body).textureFromBakedVertexData(data)
    const parts = instancedParts(this.scene, meshes, spec, manager).map(({ mesh, part }) => ({ mesh, part }))
    peopleLights(this.scene)
    avatar.root.position.setAll(0)
    avatar.root.rotationQuaternion = Quaternion.Identity()
    avatar.root.setEnabled(true)
    const cap = kind === 'crowd' ? CAP * LISTEN_MAX : CAP
    const colours = {} as Record<Part, Float32Array>
    for (const p of ['skin', 'top', 'bottom', 'hair', 'plain', 'frame'] as Part[]) colours[p] = new Float32Array(cap * 4).fill(1)
    const v: Variant = { meshes: parts, manager, fps: FRAMES / loop, lift, matrices: new Float32Array(cap * 16), settings: new Float32Array(cap * 4), colours, used: 0, grip }
    for (const { mesh, part } of parts) {
      mesh.thinInstanceSetBuffer('matrix', v.matrices, 16, false)
      if (mesh.bakedVertexAnimationManager) mesh.thinInstanceSetBuffer('bakedVertexAnimationSettingsInstanced', v.settings, 4, false)
      mesh.thinInstanceSetBuffer('color', colours[part], 4, false)
      mesh.thinInstanceCount = 0
      mesh.setEnabled(false)
    }
    return v
  }

  private choose(x: number, z: number): Instrument {
    const w = WEIGHTS[this.region] ?? WEIGHTS.paris
    let r = hash(x, z, 31) * INSTRUMENTS.reduce((s, k) => s + w[k], 0)
    for (const k of INSTRUMENTS) { r -= w[k]; if (r <= 0) return k }
    return 'guitar'
  }

  /** The tile layer: each tile's pavements and metro entrances give their buskers (no meshes of its own). */
  layer(): TileLayer {
    return {
      name: 'buskers',
      range: 2,
      build: (near) => {
        const out: Busk[] = []
        // never on a carriageway (a metro spot beside the kerb, a pavement spot across a side street's mouth)
        const roads = [...near.tile.edges, ...near.around.edges].filter((e) => e.kind !== 'pedestrian' && e.kind !== 'footway' && !e.tunnel).map((e) => ({ p: unpackPoints(e.points), half: e.width / 2 + ROAD_MARGIN }))
        const onRoad = (x: number, z: number): boolean => roads.some(({ p, half }) => {
          for (let i = 0; i + 1 < p.length; i++) {
            const a = p[i], b = p[i + 1], ex = b.x - a.x, ez = b.z - a.z, L = ex * ex + ez * ez || 1
            const t = Math.max(0, Math.min(1, ((x - a.x) * ex + (z - a.z) * ez) / L))
            if (Math.hypot(x - a.x - ex * t, z - a.z - ez * t) < half) return true
          }
          return false
        })
        const add = (x: number, z: number, yaw: number): void => {
          if (onRoad(x, z) || onRoad(x + Math.sin(yaw) * CASE_AT, z + Math.cos(yaw) * CASE_AT)) return
          out.push({ x, y: this.terrain.heightAt(x, z), z, yaw, what: this.choose(x, z), h: hash(x, z, 37) })
        }
        for (const e of near.tile.edges) {
          if (!STREETS.has(e.kind) || e.park || e.onModel || e.inSquare || e.crossing || e.bridge || e.service || !onSurface(e)) continue
          const ped = e.kind === 'pedestrian' && (e.walk ?? 0) < MIN_WALK
          if (!ped && (e.walk ?? 0) < MIN_WALK) continue
          if (ped && e.width < MIN_PEDESTRIAN) continue
          const off = ped ? e.width / 2 - 1.3 : e.width / 2 + e.walk * ACROSS
          const p = unpackPoints(e.points)
          for (let i = 0; i + 1 < p.length; i++) {
            const a = p[i], b = p[i + 1], L = Math.hypot(b.x - a.x, b.z - a.z)
            if (L < 1) continue
            const tx = (b.x - a.x) / L, tz = (b.z - a.z) / L
            // samples every 2 m on a world lattice, each kept on its own hash: a street cut by tiles gives the same ones
            for (let s = 1; s < L - 1; s += 2) {
              const cx = Math.round((a.x + tx * s) / 2), cz = Math.round((a.z + tz * s) / 2)
              if (hash(cx, cz, 29) > 2 / PER_M) continue
              const side = hash(cx, cz, 33) < 0.5 ? 1 : -1
              const nx = -tz * side, nz = tx * side
              // standing back on the pavement, facing out over the street
              add(a.x + tx * s + nx * off, a.z + tz * s + nz * off, Math.atan2(-nx, -nz))
            }
          }
        }
        for (const f of near.tile.furniture ?? []) {
          if (f.kind !== 'metro' || hash(f.x, f.z, 41) > METRO_ODDS) continue
          const a = hash(f.x, f.z, 43) * TAU
          const x = f.x + Math.sin(a) * METRO_AT, z = f.z + Math.cos(a) * METRO_AT
          add(x, z, a + (hash(f.x, f.z, 47) - 0.5) * 1.5)
        }
        if (out.length) { this.byTile.set(near.key, out); this.dirty = true }
        else if (this.byTile.delete(near.key)) this.dirty = true
        return []
      },
      release: (key) => { if (this.byTile.delete(key)) this.dirty = true },
    }
  }

  /** For the sound to come: every busker drawn now, where and what. */
  where(): readonly Busk[] { return this.near }

  /** For `window.__buskers`: placed by instrument, drawn, the nearest few. */
  stats(): { placed: Record<string, number>; variants: string[]; drawn: number; nearest: (Busk & { d: number; blocked?: boolean })[] } {
    const placed: Record<string, number> = {}
    const at = this.at ?? { x: 0, z: 0 }
    const d = (s: Busk): number => Math.hypot(s.x - at.x, s.z - at.z)
    // a street in two tiles' edge lists gives its buskers twice: count each spot once
    const seen = new Set<string>()
    const unique = [...this.byTile.values()].flat().filter((b) => {
      const k = keyOf(b)
      if (seen.has(k)) return false
      seen.add(k)
      placed[b.what] = (placed[b.what] ?? 0) + 1
      return true
    })
    const all = unique.sort((a, b) => d(a) - d(b)).slice(0, 40)
    return { placed, variants: [...this.variants.keys()], drawn: this.near.length, nearest: all.map((b) => ({ ...b, d: Math.round(d(b)), blocked: this.blocked.get(keyOf(b)) })) }
  }

  /** Nothing standing where the busker, their case and their listeners would be. */
  private clear(s: Busk): boolean {
    const fx = Math.sin(s.yaw), fz = Math.cos(s.yaw)
    const pts: [number, number][] = [[0, 0], [fx * CASE_AT, fz * CASE_AT], [fz * 0.6, -fx * 0.6], [-fz * 0.6, fx * 0.6], [-fx * 0.5, -fz * 0.5]]
    const pred = (m: AbstractMesh): boolean => m.isEnabled() && m.isVisible && !m.name.startsWith('busk') && !(m as Mesh).hasThinInstances && m.getTotalVertices() > 0
    const ray = new Ray(new Vector3(), new Vector3(0, -1, 0), 60)
    for (const [dx, dz] of pts) {
      const x = s.x + dx, z = s.z + dz, ground = this.terrain.heightAt(x, z)
      ray.origin.set(x, ground + 30, z)
      const hit = this.scene.pickWithRay(ray, pred, false)
      if (hit?.hit && hit.pickedPoint && hit.pickedPoint.y > ground + CLEAR_H) { this.blocked.set(keyOf(s), true); return false }
    }
    this.blocked.set(keyOf(s), false)
    return true
  }

  private body(kind: Instrument | 'crowd', m: Matrix, offset: number, look: { skin: Rgb; top: Rgb; bottom: Rgb; hair: Rgb }): void {
    const v = this.variants.get(kind)
    if (!v || (v.used + 1) * 16 > v.matrices.length) return
    const i = v.used++
    m.copyToArray(v.matrices, i * 16)
    v.settings.set([0, FRAMES, offset, v.fps], i * 4)
    v.colours.skin.set([look.skin[0] / BASE_SKIN[0], look.skin[1] / BASE_SKIN[1], look.skin[2] / BASE_SKIN[2], 1], i * 4)
    v.colours.top.set([...look.top, 1], i * 4)
    v.colours.bottom.set([...look.bottom, 1], i * 4)
    v.colours.hair.set([...look.hair, 1], i * 4)
  }

  /** Dev shots: draw round this point instead of the rider (null to follow the rider again). */
  pinned: { x: number; z: number } | null = null

  update(dt: number, eye: { x: number; z: number }): void {
    if (this.pinned) eye = this.pinned
    this.time += dt
    for (const v of this.variants.values()) v.manager.time = this.time
    if (!this.variants.size || !this.ground) return
    if (!this.at || Math.hypot(eye.x - this.at.x, eye.z - this.at.z) > REPICK) { this.at = { x: eye.x, z: eye.z }; this.dirty = true }
    if (this.dirty) {
      this.dirty = false
      // in hash order, so the spacing keeps the same ones whichever tiles they came from
      const all = [...this.byTile.values()].flat().filter((s) => Math.hypot(s.x - this.at!.x, s.z - this.at!.z) < RANGE).sort((a, b) => a.h - b.h)
      this.near = []
      for (const s of all) {
        if (this.near.some((o) => Math.hypot(o.x - s.x, o.z - s.z) < SPACING)) continue
        if (this.blocked.get(keyOf(s)) ?? !this.clear(s)) continue
        this.near.push(s)
      }
    }
    for (const v of this.variants.values()) v.used = 0
    const G = this.ground
    for (const p of Object.values(G)) p.begin()
    for (const p of this.held.values()) p.begin()
    const one = new Vector3(1, 1, 1), q = new Quaternion()
    const m = new Matrix(), local = new Matrix(), out = new Matrix()
    const place = (x: number, y: number, z: number, yaw: number, o: Matrix): Matrix => {
      Quaternion.RotationYawPitchRollToRef(yaw, 0, 0, q)
      return Matrix.ComposeToRef(one, q, new Vector3(x, y, z), o)
    }
    for (const s of this.near) {
      const v = this.variants.get(s.what)
      if (!v) continue
      const h = (k: number): number => hash(s.x, s.z, k)
      const fx = Math.sin(s.yaw), fz = Math.cos(s.yaw)
      const look = { skin: pick(SKINS, h(3)), top: pick(TOPS, h(4)), bottom: pick(BOTTOMS, h(5)), hair: pick(HAIRS, h(6)) }
      // every busker of an instrument plays in step with the others' bake, offset by a hash; the CPU props follow that clock
      const offset = Math.floor(h(7) * FRAMES)
      place(s.x, s.y + v.lift, s.z, s.yaw, m)
      this.body(s.what, m, offset, look)
      const held = this.held.get(s.what)
      if (held) {
        if (s.what === 'accordion' && this.accordion) {
          const { centre, width } = this.accordion
          const phase = ((offset + this.time * v.fps) / FRAMES) % 1
          const w = width * (1 + BELLOWS_K * Math.sin(TAU * BELLOWS_N * phase))
          Matrix.ScalingToRef(w, 1, 1, local)
          local.setTranslationFromFloats(centre.x, centre.y, centre.z)
          local.multiplyToRef(m, out)
          held.push(out, pick(ACCORDIONS, h(8)))
        } else held.push(m, pick(WOODS, h(8)))
      }
      const cx = s.x + fx * CASE_AT, cz = s.z + fz * CASE_AT, cy = this.terrain.heightAt(cx, cz)
      if (s.what === 'guitar') G.gcase.push(place(cx, cy, cz, s.yaw + (h(9) - 0.5) * 0.3, out), DARK)
      else if (s.what === 'trumpet') G.tcase.push(place(cx, cy, cz, s.yaw + (h(9) - 0.5) * 0.4, out), DARK)
      else G.hat.push(place(cx, cy, cz, h(9) * TAU, out), DARK)
      // a listener or two, in front and to one side, facing the music
      const n = Math.floor(h(20) * (LISTEN_MAX + 1))
      const lift0 = this.variants.get('crowd')?.lift ?? 0
      for (let i = 0; i < n; i++) {
        const side = (i % 2 ? 1 : -1) * (h(21) < 0.5 ? 1 : -1)
        const fwd = LISTEN_FWD[0] + h(22 + i) * (LISTEN_FWD[1] - LISTEN_FWD[0])
        const lat = side * (LISTEN_SIDE[0] + h(24 + i) * (LISTEN_SIDE[1] - LISTEN_SIDE[0]))
        const px = s.x + fx * fwd + fz * lat, pz = s.z + fz * fwd - fx * lat
        const face = Math.atan2(s.x - px, s.z - pz) + (h(26 + i) - 0.5) * 0.4
        const who = { skin: pick(SKINS, h(30 + i)), top: pick(TOPS, h(32 + i)), bottom: pick(BOTTOMS, h(34 + i)), hair: pick(HAIRS, h(36 + i)) }
        this.body('crowd', place(px, this.terrain.heightAt(px, pz) + lift0, pz, face, out), h(38 + i) * FRAMES, who)
      }
    }
    for (const p of Object.values(G)) p.end()
    for (const p of this.held.values()) p.end()
    for (const v of this.variants.values()) {
      for (const { mesh } of v.meshes) {
        mesh.setEnabled(v.used > 0)
        mesh.thinInstanceCount = v.used
        if (!v.used) continue
        mesh.thinInstancePartialBufferUpdate('matrix', v.used, 0)
        if (mesh.bakedVertexAnimationManager) mesh.thinInstancePartialBufferUpdate('bakedVertexAnimationSettingsInstanced', v.used, 0)
        mesh.thinInstancePartialBufferUpdate('color', v.used, 0)
      }
    }
  }
}
