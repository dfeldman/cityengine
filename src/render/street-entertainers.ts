/**
 * STREET ENTERTAINERS (owner, 2026-11-28: "mimes, living statues, artists with easels, jugglers, maybe a tightrope walker"
 * … "ooh a unicycle rider or two" … "make them look great and put them in logical places"; musicians are render/buskers.ts):
 * acts with a few onlookers round them and a hat on the ground.
 *
 * The café diners' machinery (render/cafe-diners.ts): one low-quality avatar-kit body baked per act, thin-instanced with
 * each performer's colours. The clip library has no performing, so the acts' poses are DERIVED here from its idle and
 * walk the way avatarkit's anim/lounge.ts derives lying down: limb bones' world rotations rewritten per frame.
 *  - mime        hands flat on the invisible wall, sliding along it; white face and hands, black and white, a beret
 *  - juggler     forearms pumping in turn; three balls on a CPU cascade between the body's measured hands
 *  - painter     brush arm dabbing at an easel, palette arm out, a beret; finished canvases for sale on a stand beside
 *  - statue      the torch idle, frozen, one metallic colour all over (a torch in the raised hand), on a draped plinth
 *  - slackline   the walk with the arms out for balance, back and forth along a knee-high line between two posts
 *  - unicycle    upright, arms out, legs on a pedal circle by two-bone IK, on a wheel with fork, post and saddle,
 *                riding a slow circle
 * Where: first the real pitches (render/entertainer-spots.ts: Place du Tertre's painters, the Beaubourg piazza, Pier 39's
 * statues, Dolores Park's slacklines…), each act snapped to clear ground near its point; then, sparsely, the city's other
 * big paved squares (hashed on the spot, not the tile piece, so a square split across tiles stays the same).
 */
import { quietBuild, sharedGeometry } from './avatar-geometry.ts'
import { Avatar, cloneSpec, loadClips, normalizeSpec, randomSpec, type AvatarSpec, type ClipSet, type Clip } from 'avatarkit'
import { BakedVertexAnimationManager } from '@babylonjs/core/BakedVertexAnimation/bakedVertexAnimationManager'
import { VertexAnimationBaker } from '@babylonjs/core/BakedVertexAnimation/vertexAnimationBaker'
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { AbstractMesh } from '@babylonjs/core/Meshes/abstractMesh'
import { Ray } from '@babylonjs/core/Culling/ray'
import type { Scene } from '@babylonjs/core/scene'
import { BASE_SKIN, cityClothes, instancedParts, peopleLights, type Part } from './crowd-baked.ts'
import { MeshBuilder } from './buildings.ts'
import { BODY, FIXED, box, strut, wheel, type Rgb } from './models.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import type { TileLayer } from './city.ts'
import { HOTSPOTS } from './entertainer-spots.ts'
import { unpackPoints } from '../city/package.ts'
import { Projection } from '../city/geo.ts'
import { inside } from '../city/park-planting.ts'
import type { Terrain } from '../city/terrain.ts'
import { initAssets } from '../assets.ts'

export type Act = 'mime' | 'juggler' | 'painter' | 'statue' | 'slackline' | 'unicycle'
const ACTS: Act[] = ['mime', 'juggler', 'painter', 'statue', 'slackline', 'unicycle']
type Kind = Act | 'crowd'

// ---- tunables: placement ----
/** generic squares: a paved piece smaller than this (m²) gets no act; the odds a bigger one has one; one more per EXTRA_PER_M2 */
const MIN_AREA = 1500
const ACT_ODDS = 0.15
const EXTRA_PER_M2 = 8000
const MAX_PER_PIECE = 2
/** an act's spot keeps this far inside its piece's outline (m), and this far from other acts (at a hotspot: HOT_SPACING) */
const INSET = 4
const SPACING = 18
const HOT_SPACING = 10
/** the lattice a hotspot searches (m) */
const HOT_STEP = 1.5
/** an act's onlookers keep at least this far from a carriageway's kerb (m) */
const ROAD_CLEAR = 2.5
/** the acts' weights on generic squares, by region */
const WEIGHTS: Record<string, Record<Act, number>> = {
  paris: { mime: 3, juggler: 2, painter: 1, statue: 3, slackline: 0, unicycle: 1 },
  'san-francisco': { mime: 1, juggler: 3, painter: 0.5, statue: 3, slackline: 0, unicycle: 1.5 },
}
/** onlookers per act (min, max), their distance from it (m) and the arc they stand in (radians either side of its front) */
const CROWD: Record<Act, [number, number]> = { mime: [2, 5], juggler: [3, 7], painter: [0, 2], statue: [1, 4], slackline: [1, 4], unicycle: [3, 7] }
const CROWD_R0 = 3.2, CROWD_R1 = 4.6, CROWD_ARC = 1.1
/** something standing more than this over the paving (m) at an act's probe points means the spot is taken */
const CLEAR_H = 0.35
/** the ground near an act is the terrain where it is within this of the act's own floor (m), else that floor (floorAt) */
const FLOOR_TOL = 1.2
/**
 * An onlooker stands where the top surface under it (the same downward ray as the act's clear()) is at most STAND_RISE over the
 * act's floor and at most STAND_DROP under it (m); no surface met: only where the terrain is within FLOOR_TOL of the floor.
 * Water, a river gap beside a bridge deck, a wall or a parked van: that onlooker is dropped, the act stays.
 */
const STAND_RISE = CLEAR_H, STAND_DROP = 0.6
/** acts further than this from the eye are not drawn; re-picked when the eye has moved REPICK m */
const RANGE = 140
const REPICK = 15
/**
 * (2026-12-08, docs/PERF-PLAN.md phase 2: a spot check was 9 scene picks over all ~8 500 meshes, ~240 ms each near the Louvre,
 *  and the 8 s expiry re-ran them all the time.) A spot's verdict now holds until something near it changes: a mesh appears
 *  (once it has vertices and is switched on) or goes over it, or its tile or a neighbour builds or releases. At most
 *  CLEARS_PER_FRAME spots are checked a frame, and none is started once CLEAR_BUDGET_MS have gone this frame.
 */
const CLEARS_PER_FRAME = 4
const CLEAR_BUDGET_MS = 2
/** a tile's build or release re-checks the spots within this of its rect (m: a neighbour's width, city/tiles.ts TILE) */
const TILE_PAD = 200
/** a new mesh waiting for vertices and to be switched on (a tile's meshes stay hidden until its build ends) is given up after this many frames */
const NEW_MESH_WAIT = 1800
/** the backstop for changes no event reports (a mesh switched on later, something moving through at check time): the in-range
 *  spot with the oldest verdict is re-checked every REVERIFY_MS */
const REVERIFY_MS = 20000
/** a mesh of more triangles than this is rayed through a world x/z grid of its triangles (the Louvre's 103k, pathsoft),
 *  built once, GRID_SLICE triangles at a time within the frame's budget; a triangle over more than GRID_WIDE cells is tested on every ray */
const GRID_MIN_TRIS = 1500
const GRID_SLICE = 8192
const GRID_WIDE = 64

// ---- tunables: look ----
/** frames baked per act (the busier the motion in its loop, the more) */
const FRAMES: Record<Kind, number> = { crowd: 16, mime: 24, juggler: 64, painter: 48, statue: 2, slackline: 16, unicycle: 48 }
const CAP = 96
/** the plinth under a statue (half-sizes, m); the easel's distance in front of the painter; the canvases' stand to the side */
const PLINTH = [0.34, 0.27, 0.34] as const
const EASEL_AT = 0.7
const GALLERY_AT = 1.5
/** the slackline: its length, the line's height, the walker's pace (m/s) and the walk's baked pace */
const SLACK_LEN = 6, SLACK_H = 0.45, SLACK_PACE = 0.45, WALK_PACE = 1.3
/** the unicycle: wheel radius (a 20-inch), crank turns per baked loop, the circle's radius, the lean into it (radians) */
const UNI_WHEEL = 0.25, UNI_TURNS = 2, UNI_R = 3.2, UNI_LEAN = 0.09
/** …the pedal circle in leg lengths: hip to hub, crank */
const UNI_HUB = 0.78, UNI_CRANK = 0.17
/** the juggler: ball cycles per second, the arc's height over the hands (m) */
const JUGGLE_RATE = 0.85, JUGGLE_H = 0.6
/** a beret: over the head bone (m), radius */
const BERET_UP = 0.2, BERET_R = 0.12

const SKINS: Rgb[] = [[0.96, 0.8, 0.69], [0.92, 0.72, 0.58], [0.82, 0.6, 0.45], [0.66, 0.45, 0.32], [0.48, 0.32, 0.22], [0.36, 0.23, 0.16]]
const HAIRS: Rgb[] = [[0.1, 0.08, 0.07], [0.24, 0.16, 0.1], [0.45, 0.32, 0.2], [0.75, 0.6, 0.38], [0.55, 0.25, 0.12], [0.6, 0.6, 0.6]]
const TOPS: Rgb[] = [[0.12, 0.14, 0.22], [0.1, 0.1, 0.11], [0.62, 0.48, 0.32], [0.45, 0.45, 0.47], [0.92, 0.91, 0.88], [0.55, 0.14, 0.14],
  [0.2, 0.32, 0.5], [0.3, 0.36, 0.26], [0.78, 0.6, 0.5]]
const BOTTOMS: Rgb[] = [[0.16, 0.2, 0.32], [0.1, 0.1, 0.12], [0.5, 0.45, 0.38], [0.28, 0.28, 0.3], [0.2, 0.26, 0.42]]
const BRIGHT: Rgb[] = [[0.85, 0.15, 0.15], [0.95, 0.75, 0.1], [0.15, 0.45, 0.85], [0.2, 0.65, 0.3], [0.9, 0.45, 0.1], [0.6, 0.2, 0.7]]
// gold, silver, bronze, verdigris, marble white
const METALS: Rgb[] = [[0.82, 0.66, 0.27], [0.76, 0.78, 0.8], [0.47, 0.34, 0.2], [0.36, 0.56, 0.49], [0.92, 0.91, 0.88]]
const SMOCKS: Rgb[] = [[0.85, 0.82, 0.74], [0.25, 0.32, 0.5], [0.5, 0.42, 0.32], [0.12, 0.12, 0.13]]
const BERETS: Rgb[] = [[0.08, 0.08, 0.09], [0.55, 0.1, 0.12], [0.14, 0.18, 0.32]]
const CANVAS: Rgb[] = [[0.55, 0.7, 0.85], [0.85, 0.7, 0.45], [0.4, 0.6, 0.4], [0.8, 0.5, 0.45], [0.95, 0.92, 0.85]]
const BALLS: Rgb[] = [[0.95, 0.2, 0.15], [0.95, 0.85, 0.15], [0.15, 0.5, 0.95], [0.95, 0.95, 0.95]]

const TAU = Math.PI * 2
const hash = (a: number, b: number, k: number): number => { const v = Math.sin(a * 127.1 + b * 311.7 + k * 74.7) * 43758.5453; return v - Math.floor(v) }
const pick = <T>(list: readonly T[], h: number): T => list[Math.floor(h * list.length) % list.length]

/** One act: where, the way it faces, and what it is. */
export interface Spot { x: number; y: number; z: number; yaw: number; act: Act; at?: string; tops?: string; /** the height it was placed at (standY) */ y0?: number
  /** bit i set: onlooker i has no footing (stand test at clear()) */ drop?: number; /** how far its ground was probed (m), acts and onlookers */ reach?: number }

/** how many onlookers an act draws */
function crowdCount(s: Spot): number {
  const [c0, c1] = CROWD[s.act]
  return c0 + Math.floor(hash(s.x, s.z, 20) * (c1 - c0 + 1))
}
/** where onlooker i stands (px, pz) and what it looks at (tx, tz): an arc in front; a ring round the unicycle; both sides of the line; behind a painter's shoulder */
function crowdAt(s: Spot, i: number, n: number): { px: number; pz: number; tx: number; tz: number } {
  const h = (k: number): number => hash(s.x, s.z, k)
  const fx = Math.sin(s.yaw), fz = Math.cos(s.yaw)
  const world = (lx: number, lz: number): [number, number] => {
    const c = Math.cos(s.yaw), sn = Math.sin(s.yaw)
    return [s.x + lx * c + lz * sn, s.z - lx * sn + lz * c]
  }
  let px: number, pz: number, tx = s.x, tz = s.z
  if (s.act === 'unicycle') {
    const a = s.yaw + (i / n) * TAU + h(40 + i) * 0.6, rr = UNI_R + 1.4 + h(30 + i) * 0.8
    px = s.x + Math.sin(a) * rr; pz = s.z + Math.cos(a) * rr
  } else if (s.act === 'slackline') {
    const along = (h(60 + i) - 0.5) * SLACK_LEN * 0.8, side = i % 2 ? 1 : -1, off = 2 + h(30 + i)
    tx = s.x + fx * along; tz = s.z + fz * along
    px = tx + fz * side * off; pz = tz - fx * side * off
  } else if (s.act === 'painter') {
    // looking over the painter's shoulder at the canvas
    const side = i % 2 ? 1 : -1
    ;[px, pz] = world(side * (0.9 + h(30 + i) * 0.5), -1.2 - h(50 + i) * 0.6)
    ;[tx, tz] = world(0, EASEL_AT)
  } else {
    const da = (h(50 + i) * 2 - 1) * CROWD_ARC, rr = CROWD_R0 + h(30 + i) * (CROWD_R1 - CROWD_R0)
    px = s.x + Math.sin(s.yaw + da) * rr; pz = s.z + Math.cos(s.yaw + da) * rr
  }
  return { px, pz, tx, tz }
}
/** can an onlooker stand where the top surface is `top` (NaN: none met) over terrain `ground`, on an act floored at `floor`? */
const standsOn = (floor: number, top: number, ground: number): boolean =>
  Number.isNaN(top) ? Math.abs(ground - floor) < FLOOR_TOL : top < floor + STAND_RISE && top > floor - STAND_DROP

// ---- the derived clips ----
type V3 = [number, number, number]
type Limb = 'upperArm' | 'forearm' | 'thigh' | 'shin' | 'foot'
type Dirs = Partial<Record<`${Limb}.${'R' | 'L'}`, V3>>
const CHILD: Partial<Record<Limb, string>> = { forearm: 'hand', foot: 'toes' }

/**
 * A clip from `src` with limbs set by `dirs(t)`: each direction given in the character's frame (+z forward, x OUTWARD
 * for that side, y up) becomes the bone's world rotation from its rest direction; a hand follows its forearm, toes their
 * foot. t runs 0..1 over the clip, so whole cycles of anything in it close seamlessly.
 */
function deriveLimbs(set: ClipSet, srcName: string, name: string, dirs: (t: number) => Dirs): void {
  const src = set.clips[srcName]
  if (!src || set.clips[name]) return
  const n = set.bones.length
  const slot = new Map(set.bones.map((b, i) => [b as string, i]))
  const rest = set.restDirs as unknown as Record<string, V3>
  const outR = Math.sign(rest['upperArm.R']?.[0] ?? 1) || 1
  const rot = src.rot.slice()
  const q = new Quaternion()
  for (let f = 0; f < src.frames; f++) {
    for (const [bone, d] of Object.entries(dirs(f / src.frames)) as [string, V3][]) {
      const [limb, sideKey] = bone.split('.') as [Limb, 'R' | 'L']
      const side = sideKey === 'R' ? outR : -outR
      const want = new Vector3(d[0] * side, d[1], d[2]).normalize()
      for (const b of CHILD[limb] ? [bone, `${CHILD[limb]}.${sideKey}`] : [bone]) {
        const k = slot.get(b)
        if (k === undefined || !rest[b]) continue
        Quaternion.FromUnitVectorsToRef(Vector3.FromArray(rest[b]).normalize(), want, q)
        const a = 4 * (f * n + k)
        rot[a] = q.x; rot[a + 1] = q.y; rot[a + 2] = q.z; rot[a + 3] = q.w
      }
    }
  }
  set.clips[name] = { frames: src.frames, loop: true, rot, hips: src.hips.slice() } satisfies Clip
}

/** Two-bone IK in the sagittal plane, equal thigh and shin, legs one unit long: the thigh and shin directions (y up, z forward) to a foot at (fy, fz) from the hip, knee forward. */
function legTo(fy: number, fz: number): { thigh: V3; shin: V3 } {
  const d = Math.min(0.999, Math.hypot(fy, fz))
  const t = Math.atan2(fy, fz) + Math.acos(d)
  const ky = 0.5 * Math.sin(t), kz = 0.5 * Math.cos(t)
  return { thigh: [0.06, Math.sin(t), Math.cos(t)], shin: [0.02, fy - ky, fz - kz] }
}

function addActClips(set: ClipSet): void {
  // the mime: both hands flat on the wall at face height, the pair sliding along it and back, the palms pressing
  deriveLimbs(set, 'Idle_Loop', 'Act_Mime', (t) => {
    const s = Math.sin(TAU * 2 * t) * 0.3, p = Math.max(0, Math.sin(TAU * 4 * t)) * 0.08
    return { 'upperArm.R': [0.32 + s, 0.0, 1], 'forearm.R': [0.12 + s, 0.85, 0.5 + p], 'upperArm.L': [0.32 - s, 0.0, 1], 'forearm.L': [0.12 - s, 0.85, 0.5 + p] }
  })
  // the juggler: elbows in at the waist, forearms forward, pumping in turn (8 throws a hand in the 2.5 s idle)
  deriveLimbs(set, 'Idle_Loop', 'Act_Juggle', (t) => {
    const a = Math.sin(TAU * 8 * t) * 0.32
    return { 'upperArm.R': [0.18, -0.92, 0.25], 'forearm.R': [0.28, 0.2 + a, 1], 'upperArm.L': [0.18, -0.92, 0.25], 'forearm.L': [0.28, 0.2 - a, 1] }
  })
  // the painter: the brush arm reaching to the canvas and dabbing, the palette arm out low
  deriveLimbs(set, 'Idle_Loop', 'Act_Paint', (t) => {
    const d = Math.sin(TAU * 6 * t) * 0.12, e = Math.sin(TAU * 2 * t) * 0.18
    return { 'upperArm.R': [0.2, -0.4 + e * 0.5, 0.85], 'forearm.R': [-0.15 + e, 0.35 + d, 1], 'upperArm.L': [0.35, -0.85, 0.3], 'forearm.L': [0.5, -0.05, 1] }
  })
  // the slackliner: the walk with the arms out level, wavering
  deriveLimbs(set, 'Walk_Loop', 'Act_Balance', (t) => {
    const w = Math.sin(TAU * t) * 0.18
    return { 'upperArm.R': [1, -0.1 + w, 0.05], 'forearm.R': [1, 0.05 + w, 0.1], 'upperArm.L': [1, -0.1 - w, 0.05], 'forearm.L': [1, 0.05 - w, 0.1] }
  })
  // the unicyclist: upright on the idle, arms out wavering for balance, the feet round the pedal circle under the hips
  deriveLimbs(set, 'Idle_Loop', 'Act_Unicycle', (t) => {
    const out: Dirs = {}
    for (const [side, ph] of [['R', 0], ['L', Math.PI]] as const) {
      const a = TAU * UNI_TURNS * t + ph
      const leg = legTo(-UNI_HUB + UNI_CRANK * Math.sin(a), UNI_CRANK * Math.cos(a))
      out[`thigh.${side}`] = leg.thigh
      out[`shin.${side}`] = leg.shin
      out[`foot.${side}`] = [0.05, -0.25, 1]
    }
    const w = Math.sin(TAU * t) * 0.22, v = Math.sin(TAU * 3 * t) * 0.08
    out['upperArm.R'] = [1, -0.2 + w, 0.15]; out['forearm.R'] = [1, -0.05 + w + v, 0.25]
    out['upperArm.L'] = [1, -0.2 - w, 0.15]; out['forearm.L'] = [1, -0.05 - w - v, 0.25]
    return out
  })
}

const CLIP: Record<Kind, string> = {
  crowd: 'Idle_Loop', mime: 'Act_Mime', juggler: 'Act_Juggle', painter: 'Act_Paint', statue: 'Idle_Torch_Loop', slackline: 'Act_Balance', unicycle: 'Act_Unicycle',
}

interface Variant {
  meshes: { mesh: Mesh; part: Part }[]; manager: BakedVertexAnimationManager; frames: number; fps: number; lift: number
  matrices: Float32Array; settings: Float32Array; colours: Record<Part, Float32Array>; used: number
  /** bone points at frame 0, in the body's own frame (feet on the ground, after `lift`) */
  head: Vector3; handR: Vector3; handL: Vector3; hub: Vector3; hips: Vector3
}

/** Babylon's Ray epsilon (Ray.intersectsTriangle's barycentric slack) */
const RAY_EPS = 0.001
/** the act's reach round its centre (m): its probe circle */
const reachOf = (act: Act): number => act === 'unicycle' ? UNI_R + 0.6 : act === 'slackline' ? SLACK_LEN / 2 + 1 : 1.4
/** meshes of the acts' own */
const ours = (m: AbstractMesh): boolean => m.name.startsWith('ent.') || m.name.startsWith('entertainer.')
/** meshes whose coming and going re-checks nothing (still rayed): the route overlays (render/pathmap.ts), redrawn round the
 *  rider as they ride, ribbons a few cm over the ground (2026-12-08, docs/PERF-PLAN.md phase 2) */
const QUIET = /^(pathsoft|gpsroute|pathmap)$/

/**
 * A big mesh's triangles in world space, binned on an x/z grid, for the clear-ground check's vertical rays: the same hits as
 * Ray.intersectsTriangle against the mesh (two-sided, the same barycentric slack, a triangle edge-on to the ray a miss), without
 * walking all of its triangles per ray. Built in slices (`step`) so no frame pays for the whole mesh.
 */
class TriGrid {
  readonly geom: unknown
  readonly ni: number
  flag: number
  /** the world matrix it was built for */
  readonly world: number[]
  ready = false
  private readonly mesh: Mesh
  private readonly idx: ArrayLike<number>
  private src: ArrayLike<number>
  private readonly tris: number[] = []
  private pos!: Float32Array
  private x0 = 0; private z0 = 0; private cs = 1; private nx = 1; private nz = 1
  private start!: Int32Array
  private fill!: Int32Array
  private items!: Int32Array
  private readonly wide: number[] = []
  private phase = 0
  private cursor = 0
  private minX = Infinity; private minZ = Infinity; private maxX = -Infinity; private maxZ = -Infinity

  constructor(mesh: Mesh, src: ArrayLike<number>, idx: ArrayLike<number>) {
    this.mesh = mesh
    this.geom = mesh.geometry
    this.ni = idx.length
    const wm = mesh.getWorldMatrix()
    this.flag = wm.updateFlag
    this.world = Array.from(wm.m)
    this.src = src
    this.idx = idx
    for (const sm of mesh.subMeshes) for (let i = sm.indexStart; i + 2 < sm.indexStart + sm.indexCount; i += 3) this.tris.push(i)
  }

  /** a triangle's cells (i0, j0, i1, j1), padded by the triangle test's slack */
  private cells(t: number, out: number[]): void {
    const p = this.pos, a = this.idx[t] * 3, b = this.idx[t + 1] * 3, c = this.idx[t + 2] * 3
    let x0 = Math.min(p[a], p[b], p[c]), x1 = Math.max(p[a], p[b], p[c])
    let z0 = Math.min(p[a + 2], p[b + 2], p[c + 2]), z1 = Math.max(p[a + 2], p[b + 2], p[c + 2])
    const pad = 2 * RAY_EPS * Math.max(x1 - x0, z1 - z0) + 1e-3
    x0 -= pad; x1 += pad; z0 -= pad; z1 += pad
    const cl = (v: number, n: number): number => Math.min(n - 1, Math.max(0, Math.floor(v)))
    out[0] = cl((x0 - this.x0) / this.cs, this.nx); out[1] = cl((z0 - this.z0) / this.cs, this.nz)
    out[2] = cl((x1 - this.x0) / this.cs, this.nx); out[3] = cl((z1 - this.z0) / this.cs, this.nz)
  }

  /** still the mesh it was built from: the same geometry, indices and world matrix */
  fits(): boolean {
    const m = this.mesh
    if (m.geometry !== this.geom || m.getTotalIndices() !== this.ni) return false
    const wm = m.getWorldMatrix()
    if (wm.updateFlag === this.flag) return true
    for (let k = 0; k < 16; k++) if (wm.m[k] !== this.world[k]) return false
    this.flag = wm.updateFlag
    return true
  }

  /** build on until `deadline` (at least one slice); true once ready */
  step(deadline: number): boolean {
    const r = [0, 0, 0, 0]
    do {
      if (this.phase === 0) {
        // the vertices to world space (Vector3.TransformCoordinates)
        const m = this.world, s = this.src, nv = Math.floor(s.length / 3)
        this.pos ??= new Float32Array(nv * 3)
        const end = Math.min(nv, this.cursor + GRID_SLICE)
        for (let v = this.cursor; v < end; v++) {
          const x = s[v * 3], y = s[v * 3 + 1], z = s[v * 3 + 2]
          const w = x * m[3] + y * m[7] + z * m[11] + m[15] || 1
          const wx = (x * m[0] + y * m[4] + z * m[8] + m[12]) / w, wz = (x * m[2] + y * m[6] + z * m[10] + m[14]) / w
          this.pos[v * 3] = wx; this.pos[v * 3 + 1] = (x * m[1] + y * m[5] + z * m[9] + m[13]) / w; this.pos[v * 3 + 2] = wz
          if (wx < this.minX) this.minX = wx; if (wx > this.maxX) this.maxX = wx
          if (wz < this.minZ) this.minZ = wz; if (wz > this.maxZ) this.maxZ = wz
        }
        this.cursor = end
        if (end >= nv) {
          // about two triangles a cell, at most 512 a side
          const w = Math.max(this.maxX - this.minX, 0.01), d = Math.max(this.maxZ - this.minZ, 0.01)
          this.cs = Math.max(0.25, Math.sqrt((w * d) / Math.max(1, this.tris.length / 2)), w / 512, d / 512)
          this.x0 = this.minX; this.z0 = this.minZ
          this.nx = Math.max(1, Math.ceil(w / this.cs)); this.nz = Math.max(1, Math.ceil(d / this.cs))
          this.start = new Int32Array(this.nx * this.nz + 1)
          this.phase = 1; this.cursor = 0; this.src = []
        }
      } else if (this.phase === 1) {
        // count each cell's triangles
        const end = Math.min(this.tris.length, this.cursor + GRID_SLICE)
        for (let k = this.cursor; k < end; k++) {
          this.cells(this.tris[k], r)
          if ((r[2] - r[0] + 1) * (r[3] - r[1] + 1) > GRID_WIDE) continue
          for (let j = r[1]; j <= r[3]; j++) for (let i = r[0]; i <= r[2]; i++) this.start[j * this.nx + i + 1]++
        }
        this.cursor = end
        if (end >= this.tris.length) {
          for (let c = 1; c < this.start.length; c++) this.start[c] += this.start[c - 1]
          this.items = new Int32Array(this.start[this.start.length - 1])
          this.fill = this.start.slice(0, -1)
          this.phase = 2; this.cursor = 0
        }
      } else {
        const end = Math.min(this.tris.length, this.cursor + GRID_SLICE)
        for (let k = this.cursor; k < end; k++) {
          const t = this.tris[k]
          this.cells(t, r)
          if ((r[2] - r[0] + 1) * (r[3] - r[1] + 1) > GRID_WIDE) { this.wide.push(t); continue }
          for (let j = r[1]; j <= r[3]; j++) for (let i = r[0]; i <= r[2]; i++) this.items[this.fill[j * this.nx + i]++] = t
        }
        this.cursor = end
        if (end >= this.tris.length) { this.ready = true; this.fill = new Int32Array(0); return true }
      }
    } while (performance.now() < deadline)
    return false
  }

  /** the highest hit of a downward ray at (x, z) between yBot and yTop, or -Infinity */
  top(x: number, z: number, yTop: number, yBot: number): number {
    let best = -Infinity
    const p = this.pos, I = this.idx
    const test = (t: number): void => {
      const a = I[t] * 3, b = I[t + 1] * 3, c = I[t + 2] * 3
      const ax = p[a], az = p[a + 2]
      const e1x = p[b] - ax, e1z = p[b + 2] - az, e2x = p[c] - ax, e2z = p[c + 2] - az
      const det = e1x * e2z - e2x * e1z
      if (det === 0) return
      const tx = x - ax, tz = z - az
      const bv = (tx * e2z - e2x * tz) / det
      if (bv < -RAY_EPS || bv > 1 + RAY_EPS) return
      const bw = (e1x * tz - tx * e1z) / det
      if (bw < -RAY_EPS || bv + bw > 1 + RAY_EPS) return
      const y = p[a + 1] + bv * (p[b + 1] - p[a + 1]) + bw * (p[c + 1] - p[a + 1])
      if (y <= yTop && y >= yBot && y > best) best = y
    }
    // (clamped like the binning: a point just off the grid meets its edge cells' triangles)
    const i = Math.min(this.nx - 1, Math.max(0, Math.floor((x - this.x0) / this.cs)))
    const j = Math.min(this.nz - 1, Math.max(0, Math.floor((z - this.z0) / this.cs)))
    const cell = j * this.nx + i
    for (let k = this.start[cell]; k < this.start[cell + 1]; k++) test(this.items[k])
    for (const t of this.wide) test(t)
    return best
  }
}

/** A thin-instanced prop in the cartoon material (two-wheelers' Pool). */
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

const WOOD: Rgb = [0.42, 0.28, 0.16], DARK: Rgb = [0.12, 0.11, 0.1], STEEL: Rgb = [0.6, 0.61, 0.63], FLAME: Rgb = [1, 0.72, 0.25]
type PropName = 'plinth' | 'easel' | 'gallery' | 'hat' | 'ball' | 'slack' | 'wheel' | 'beret' | 'torch'
function propMeshes(): Record<PropName, MeshBuilder> {
  // a plinth draped in cloth to the ground (recoloured), a darker top board
  const plinth = new MeshBuilder()
  box(plinth, 0, PLINTH[1], 0, PLINTH[0], PLINTH[1], PLINTH[2], [1, 1, 1], BODY)
  box(plinth, 0, 0.03, 0, PLINTH[0] + 0.04, 0.03, PLINTH[2] + 0.04, [1, 1, 1], BODY)
  // the easel in its own frame, the painter at -z: three legs, a ledge, the canvas recoloured per painter, a paintbox at its foot
  const easel = new MeshBuilder()
  strut(easel, [-0.28, 0, 0.1], [0, 1.65, 0], 0.03, 0.03, WOOD)
  strut(easel, [0.28, 0, 0.1], [0, 1.65, 0], 0.03, 0.03, WOOD)
  strut(easel, [0, 0, 0.5], [0, 1.5, 0.03], 0.03, 0.03, WOOD)
  box(easel, 0, 0.8, -0.03, 0.32, 0.02, 0.05, WOOD, FIXED)
  box(easel, 0, 1.14, -0.04, 0.3, 0.33, 0.015, [1, 1, 1], BODY)
  box(easel, 0, 1.14, -0.025, 0.31, 0.34, 0.008, [0.95, 0.94, 0.9], FIXED)
  box(easel, 0.35, 0.08, -0.25, 0.18, 0.08, 0.12, WOOD, FIXED)
  // canvases for sale: three on a folding stand facing +z, framed, each its own colours
  const gallery = new MeshBuilder()
  strut(gallery, [-0.55, 0, -0.3], [-0.55, 1.4, 0], 0.03, 0.03, WOOD)
  strut(gallery, [0.55, 0, -0.3], [0.55, 1.4, 0], 0.03, 0.03, WOOD)
  box(gallery, 0, 0.55, 0.0, 0.58, 0.02, 0.06, WOOD, FIXED)
  const art: [number, number, number, number, Rgb, Rgb][] = [
    [-0.28, 0.85, 0.24, 0.3, [0.25, 0.45, 0.7], [0.95, 0.85, 0.5]], [0.27, 0.82, 0.27, 0.27, [0.85, 0.55, 0.3], [0.3, 0.5, 0.3]],
    [0, 1.3, 0.34, 0.2, [0.55, 0.75, 0.85], [0.9, 0.9, 0.85]],
  ]
  for (const [x, y, hx, hy, c1, c2] of art) {
    box(gallery, x, y, 0.02, hx + 0.025, hy + 0.025, 0.012, [0.55, 0.42, 0.2], FIXED)
    box(gallery, x, y + hy * 0.35, 0.035, hx, hy * 0.65, 0.006, c1, FIXED)
    box(gallery, x, y - hy * 0.65, 0.035, hx, hy * 0.35, 0.006, c2, FIXED)
    box(gallery, x + hx * 0.3, y + hy * 0.4, 0.04, hx * 0.18, hy * 0.18, 0.004, [0.97, 0.9, 0.55], FIXED)
  }
  // a hat upturned on the ground with a few coins in it
  const hat = new MeshBuilder()
  wheel(hat, 0, 0, 0, 0.13, 0.05, DARK, 12)
  wheel(hat, 0.051, 0, 0, 0.1, 0.002, [0.3, 0.09, 0.1], 10)
  box(hat, 0.055, 0.02, 0.03, 0.004, 0.012, 0.012, [0.9, 0.78, 0.35], FIXED)
  box(hat, 0.055, -0.03, -0.01, 0.004, 0.012, 0.012, [0.8, 0.8, 0.82], FIXED)
  wheel(hat, -0.04, 0, 0, 0.2, 0.012, DARK, 14)
  const ball = new MeshBuilder(); box(ball, 0, 0, 0, 0.05, 0.05, 0.05, [1, 1, 1], BODY); box(ball, 0, 0, 0, 0.065, 0.035, 0.035, [1, 1, 1], BODY); box(ball, 0, 0, 0, 0.035, 0.065, 0.035, [1, 1, 1], BODY); box(ball, 0, 0, 0, 0.035, 0.035, 0.065, [1, 1, 1], BODY)
  const slack = new MeshBuilder()
  for (const s of [-1, 1]) {
    strut(slack, [0, 0, s * SLACK_LEN / 2], [0, SLACK_H + 0.2, s * SLACK_LEN / 2], 0.08, 0.08, DARK)
    strut(slack, [0, SLACK_H + 0.15, s * SLACK_LEN / 2], [0, 0, s * (SLACK_LEN / 2 + 1)], 0.02, 0.02, STEEL)
  }
  strut(slack, [0, SLACK_H, -SLACK_LEN / 2], [0, SLACK_H, SLACK_LEN / 2], 0.05, 0.015, [0.95, 0.5, 0.1])
  // the wheel, unit radius about x: tyre, rim and spokes (scaled to UNI_WHEEL)
  const w = new MeshBuilder()
  wheel(w, 0, 0, 0, 1, 0.1, DARK, 20)
  wheel(w, 0, 0, 0, 0.86, 0.11, STEEL, 20)
  for (let i = 0; i < 6; i++) { const a = (i / 6) * Math.PI; box(w, 0, 0, 0, 0.02, Math.cos(a) * 0.85 + 0.02, Math.sin(a) * 0.85 + 0.02, STEEL, FIXED) }
  wheel(w, 0, 0, 0, 0.16, 0.16, STEEL, 10)
  // a beret, axis along x (laid flat by its instance), recoloured
  const beret = new MeshBuilder(); wheel(beret, 0, 0, 0, BERET_R, 0.03, [1, 1, 1], 12); box(beret, 0.035, 0, 0, 0.01, 0.015, 0.015, [1, 1, 1], BODY)
  // a torch held up: a handle from the hand, a cup and a flame
  const torch = new MeshBuilder()
  strut(torch, [0, -0.12, 0], [0, 0.22, 0], 0.035, 0.035, [1, 1, 1], BODY)
  box(torch, 0, 0.27, 0, 0.06, 0.05, 0.06, [1, 1, 1], BODY)
  box(torch, 0, 0.38, 0, 0.04, 0.07, 0.04, FLAME, FIXED)
  return { plinth, easel, gallery, hat, ball, slack, wheel: w, beret, torch }
}

/** The unicycle's fork, seat post and saddle for one body: hub at the origin, the saddle under its hips. */
function frameMesh(saddleY: number, saddleZ: number): MeshBuilder {
  const o = new MeshBuilder()
  const crown = UNI_WHEEL + 0.06
  for (const s of [-1, 1]) strut(o, [s * 0.07, 0, 0], [s * 0.06, crown, 0], 0.025, 0.025, [1, 1, 1], BODY)
  box(o, 0, crown, 0, 0.08, 0.02, 0.025, [1, 1, 1], BODY)
  strut(o, [0, crown, 0], [0, saddleY - 0.04, saddleZ], 0.03, 0.03, STEEL)
  box(o, 0, saddleY - 0.02, saddleZ, 0.06, 0.025, 0.13, DARK, FIXED)
  // cranks and pedals (still: nobody counts a crank's angle at street distance)
  for (const s of [-1, 1]) { strut(o, [s * 0.09, 0, 0], [s * 0.09, -0.15 * s, 0], 0.02, 0.02, STEEL); box(o, s * 0.13, -0.15 * s, 0, 0.04, 0.012, 0.05, DARK, FIXED) }
  return o
}

// ---- placement ----
type Road = { pts: number[]; half: number; heights?: number[] }
type Ring = { x: number; z: number }[]
/** the distance from (x, z) to a road's carriageway edge (negative inside it) */
function roadGap(roads: Road[], x: number, z: number): number {
  let best = Infinity
  for (const r of roads) {
    const p = r.pts
    for (let i = 0; i + 3 < p.length; i += 2) {
      const ax = p[i], az = p[i + 1], ex = p[i + 2] - ax, ez = p[i + 3] - az, L = ex * ex + ez * ez || 1
      const t = Math.max(0, Math.min(1, ((x - ax) * ex + (z - az) * ez) / L))
      best = Math.min(best, Math.hypot(x - ax - ex * t, z - az - ez * t) - r.half)
    }
  }
  return best
}
function ringGap(ring: Ring, x: number, z: number): number {
  let d = Infinity
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length], ex = b.x - a.x, ez = b.z - a.z, L = ex * ex + ez * ez || 1
    const t = Math.max(0, Math.min(1, ((x - a.x) * ex + (z - a.z) * ez) / L))
    d = Math.min(d, Math.hypot(x - a.x - ex * t, z - a.z - ez * t))
  }
  return d
}
/** the room an act needs round its spot (m) */
const roomOf = (act: Act): number => act === 'unicycle' ? UNI_R + 1.5 : act === 'slackline' ? SLACK_LEN / 2 + 1.2 : 2.5

/** What a tile knows about its ground, for placing acts. */
/** an area with its holes (the islands in the Seine are holes in its water) */
type Poly = { ring: Ring; holes: Ring[] }
const inPoly = (p: Poly, x: number, z: number): boolean => inside(p.ring, x, z) && !p.holes.some((h) => inside(h, x, z))
interface Ground {
  roads: Road[]; foot: Road[]; paved: Poly[]; green: Poly[]; water: Poly[]; other: Poly[]; blds: Ring[]
  /** foot ways on bridges, with their deck heights: an act on one stands on the deck, not the riverbed under it */
  decks: Road[]
}
/** Where an act at (x, z) stands: a bridge foot way's deck height inside its width, else the terrain (owner, 2026-12-04,
 *  48.852808, 2.352610: a unicyclist and its crowd on the Seine's bed under the Pont Saint-Louis, 11 m below the deck). */
function standY(g: Ground, terrain: Terrain, x: number, z: number): number {
  for (const r of g.decks) {
    const p = r.pts, h = r.heights!
    for (let i = 0; i + 3 < p.length; i += 2) {
      const ax = p[i], az = p[i + 1], ex = p[i + 2] - ax, ez = p[i + 3] - az, L = ex * ex + ez * ez || 1
      const t = Math.max(0, Math.min(1, ((x - ax) * ex + (z - az) * ez) / L))
      if (Math.hypot(ax + ex * t - x, az + ez * t - z) <= r.half) return h[i / 2] + (h[i / 2 + 1] - h[i / 2]) * t
    }
  }
  return terrain.heightAt(x, z)
}
function groundOf(near: Parameters<TileLayer['build']>[0]): Ground {
  const g: Ground = { roads: [], foot: [], paved: [], green: [], water: [], other: [], blds: [], decks: [] }
  for (const e of near.around.edges) {
    if (e.tunnel) continue
    const r: Road = { pts: e.points, half: e.width / 2 + (e.foot ? e.walk : 0) }
    ;(e.foot ? g.foot : g.roads).push(r)
    if (e.foot && e.bridge && e.heights && e.heights.length * 2 === e.points.length) g.decks.push({ ...r, heights: e.heights })
  }
  for (const a of near.around.areas) {
    const r: Poly = { ring: unpackPoints(a.ring), holes: (a.holes ?? []).map(unpackPoints) }
    if (a.kind === 'paved' && !a.parking) g.paved.push(r)
    else if (a.kind === 'park' || a.kind === 'grass') g.green.push(r)
    else if (a.kind === 'water') g.water.push(r)
    else g.other.push(r)
  }
  for (const b of near.around.buildings) if ((b.minHeight ?? 0) < 2) g.blds.push(unpackPoints(b.ring))
  return g
}
/** Can `act` stand at (x, z)? Paving or a foot way for most, grass for a slackline; clear of carriageways, water and buildings, with room round it. */
/** why candidates failed (for `__entertainers().why`) */
export const WHY: Record<string, number> = {}
const no = (k: string): false => { WHY[k] = (WHY[k] ?? 0) + 1; return false }
function fits(g: Ground, act: Act, x: number, z: number, loose = false): boolean {
  const room = roomOf(act)
  if (roadGap(g.roads, x, z) < ROAD_CLEAR + Math.max(room, act === 'painter' ? 2 : CROWD_R1 - 1)) return no('road')
  const onFoot = roadGap(g.foot, x, z) < 0
  // (a foot bridge's deck is over the water)
  if (!onFoot && g.water.some((w) => inPoly(w, x, z))) return no('water')
  const onGreen = g.green.some((r) => inPoly(r, x, z))
  const onPaved = g.paved.some((r) => inPoly(r, x, z)) || onFoot
  // (a garden's walks are paving inside its park: not a pitch, except for a painter)
  if (onGreen && act !== 'slackline' && act !== 'painter') return no('garden')
  if (act === 'slackline' ? !onGreen : !onPaved && !(onGreen && act === 'painter') && !(loose && !onGreen && !g.other.some((r) => inPoly(r, x, z)))) return no(act === 'slackline' ? 'notgreen' : 'notpaved')
  for (const b of g.blds) if (inside(b, x, z) || ringGap(b, x, z) < room + 0.5) return no('building')
  return true
}
/** The yaw facing the most open side: of eight directions, the one whose point 6 m out is furthest from buildings and roads. */
function openYaw(g: Ground, x: number, z: number, seed: number): number {
  let best = seed * TAU, score = -Infinity
  for (let i = 0; i < 8; i++) {
    const a = seed * TAU + (i / 8) * TAU, px = x + Math.sin(a) * 6, pz = z + Math.cos(a) * 6
    let s = Math.min(12, roadGap(g.roads, px, pz))
    for (const b of g.blds) { if (inside(b, px, pz)) { s = -10; break } s = Math.min(s, ringGap(b, px, pz)) }
    if (s > score + 0.5) { score = s; best = a }
  }
  return best
}

/** A paved piece's generic act spots (hashed on the spots themselves). */
function squareSpots(ring: Ring, g: Ground, region: string, terrain: Terrain, taken: Spot[]): Spot[] {
  let area = 0, cx = 0, cz = 0
  for (let i = 0; i < ring.length; i++) {
    const a = ring[i], b = ring[(i + 1) % ring.length], c = a.x * b.z - b.x * a.z
    area += c; cx += (a.x + b.x) * c; cz += (a.z + b.z) * c
  }
  area /= 2
  if (Math.abs(area) < MIN_AREA) return []
  cx /= 6 * area; cz /= 6 * area
  area = Math.abs(area)
  if (g.green.some((p) => inPoly(p, cx, cz))) return []
  const want = Math.min(MAX_PER_PIECE, (hash(Math.round(cx), Math.round(cz), 11) < ACT_ODDS ? 1 : 0) + Math.floor((area - MIN_AREA) / EXTRA_PER_M2))
  if (!want) return []
  let x0 = Infinity, z0 = Infinity, x1 = -Infinity, z1 = -Infinity
  for (const p of ring) { x0 = Math.min(x0, p.x); z0 = Math.min(z0, p.z); x1 = Math.max(x1, p.x); z1 = Math.max(z1, p.z) }
  const weights = WEIGHTS[region] ?? WEIGHTS.paris
  const total = ACTS.reduce((s, a) => s + weights[a], 0)
  const out: Spot[] = []
  const cands: { x: number; z: number; h: number }[] = []
  for (let x = Math.ceil(x0 / 2) * 2; x <= x1; x += 2) for (let z = Math.ceil(z0 / 2) * 2; z <= z1; z += 2) cands.push({ x, z, h: hash(x, z, 13) })
  cands.sort((a, b) => a.h - b.h)
  for (const c of cands) {
    if (out.length >= want) break
    if (!inside(ring, c.x, c.z) || ringGap(ring, c.x, c.z) < INSET) continue
    if ([...out, ...taken].some((o) => Math.hypot(o.x - c.x, o.z - c.z) < SPACING)) continue
    let r = hash(c.x, c.z, 17) * total, act: Act = 'statue'
    for (const a of ACTS) { r -= weights[a]; if (r <= 0) { act = a; break } }
    if (!fits(g, act, c.x, c.z)) { if (act === 'statue' || !fits(g, 'statue', c.x, c.z)) continue; act = 'statue' }
    out.push({ x: c.x, y: standY(g, terrain, c.x, c.z), z: c.z, yaw: openYaw(g, c.x, c.z, hash(c.x, c.z, 19)), act })
  }
  return out
}

/** A hotspot's acts: each the nearest lattice point to the spot's centre that fits it and keeps its distance from the others. */
function hotspotSpots(name: string, cx: number, cz: number, acts: Act[], r: number, g: Ground, terrain: Terrain): Spot[] {
  const cands: { x: number; z: number; d: number }[] = []
  for (let dx = -r; dx <= r; dx += HOT_STEP) for (let dz = -r; dz <= r; dz += HOT_STEP) {
    const d = Math.hypot(dx, dz)
    if (d <= r) cands.push({ x: Math.round((cx + dx) * 2) / 2, z: Math.round((cz + dz) * 2) / 2, d: d + hash(cx + dx, cz + dz, 23) * 3 })
  }
  cands.sort((a, b) => a.d - b.d)
  const out: Spot[] = []
  for (const act of acts) {
    // painters set up close together (Place du Tertre), the rest each with their own crowd
    const gap = act === 'painter' ? 4.5 : HOT_SPACING
    const ok = (c: { x: number; z: number }, loose: boolean): boolean => out.every((o) => Math.hypot(o.x - c.x, o.z - c.z) >= (o.act === 'painter' && act === 'painter' ? gap : Math.max(gap, roomOf(o.act) + roomOf(act))))
      && fits(g, act, c.x, c.z, loose)
    // mapped paving or a foot way first; any open ground only when there is none (lawns OSM never mapped look like open ground)
    const c = cands.find((c) => ok(c, false)) ?? cands.find((c) => ok(c, true))
    if (!c) continue
    out.push({ x: c.x, y: standY(g, terrain, c.x, c.z), z: c.z, yaw: openYaw(g, c.x, c.z, hash(c.x, c.z, 29)), act, at: name })
  }
  return out
}

export class StreetEntertainers {
  private readonly scene: Scene
  private readonly terrain: Terrain
  private readonly region: string
  private readonly hot: { name: string; x: number; z: number; acts: Act[]; r: number; way?: string }[]
  private readonly variants = new Map<Kind, Variant>()
  private readonly byTile = new Map<string, Spot[]>()
  private props: Record<PropName, Pool> | null = null
  private frame: Pool | null = null
  private near: Spot[] = []
  /** spots found blocked by something standing there (the last verdict, kept while a re-check waits) */
  private readonly blocked = new WeakMap<Spot, boolean>()
  /** when each spot was last rayed (performance.now()); deleted when something near it changes */
  private readonly checkedAt = new WeakMap<Spot, number>()
  /** each built tile's rect (its release re-checks round it) */
  private readonly rects = new Map<string, { x0: number; z0: number; x1: number; z1: number }>()
  /** meshes added, waiting for vertices and to be switched on (the frame each came) */
  private readonly added: { m: AbstractMesh; frame: number }[] = []
  /** world x/z boxes (x0, z0, x1, z1) where something changed since the last frame */
  private readonly changed: number[] = []
  /** big meshes' triangle grids (false: not one to grid — rayed by Babylon) */
  private readonly grids = new WeakMap<AbstractMesh, TriGrid | false>()
  /** …and the index count a mesh had when found not one to grid */
  private readonly gridNi = new WeakMap<AbstractMesh, number>()
  private readonly ray = new Ray(new Vector3(), new Vector3(0, -1, 0), 60)
  private readonly local = Ray.Zero()
  private readonly inv = new Matrix()
  private frameNo = 0
  private reverifyAt = 0
  /** for `__entertainers().checks`: spot checks done, their ms, the worst frame's ms, the grids' build ms, and how many were built */
  private readonly checks = { n: 0, ms: 0, worstFrame: 0, gridMs: 0, grids: 0, pending: 0 }
  private at: { x: number; z: number } | null = null
  private dirty = false
  private time = 0
  private started: Promise<void> | null = null

  constructor(scene: Scene, terrain: Terrain, region: string, origin?: { lat: number; lon: number }) {
    this.scene = scene
    this.terrain = terrain
    this.region = region
    const proj = origin ? new Projection(origin) : null
    this.hot = proj ? (HOTSPOTS[region] ?? []).map((h) => ({ ...proj.toLocal({ lat: h.lat, lon: h.lon }), name: h.name, acts: h.acts, r: h.r ?? 30, way: h.way })) : []
    // a mesh appearing is looked at once it has vertices and is switched on (its bounds valid then); one going re-checks where it was
    scene.onNewMeshAddedObservable.add((m) => { if (!ours(m) && !QUIET.test(m.name)) this.added.push({ m, frame: this.frameNo }) })
    scene.onMeshRemovedObservable.add((m) => {
      if (ours(m) || QUIET.test(m.name) || m.hasThinInstances) return
      try {
        const b = m.getBoundingInfo().boundingBox
        this.changed.push(b.minimumWorld.x, b.minimumWorld.z, b.maximumWorld.x, b.maximumWorld.z)
      } catch { /* no bounds: nothing to re-check */ }
    })
  }

  /** Bake the bodies (after the crowd and the diners: one body at a time). */
  start(): Promise<void> {
    this.started ??= this.build()
    return this.started
  }

  private async build(): Promise<void> {
    const set = await loadClips()
    addActClips(set)
    const m = propMeshes()
    const pool = (name: PropName, cap: number): Pool => new Pool(this.scene, `ent.${name}`, m[name], cap)
    this.props = {
      plinth: pool('plinth', 64), easel: pool('easel', 64), gallery: pool('gallery', 64), hat: pool('hat', 128), ball: pool('ball', 192),
      slack: pool('slack', 32), wheel: pool('wheel', 32), beret: pool('beret', 96), torch: pool('torch', 64),
    }
    const kinds: Kind[] = ['crowd', 'statue', 'mime', 'painter', 'juggler', 'unicycle', 'slackline']
    for (let i = 0; i < kinds.length; i++) {
      try {
        const seed = 0x3c6ef372 ^ Math.imul(i + 7, 0x9e3779b9)
        const v = await this.variant(cityClothes(randomSpec(seed), seed, 11 + i), kinds[i], set)
        if (!v) continue
        this.variants.set(kinds[i], v)
        if (kinds[i] === 'unicycle') this.frame = new Pool(this.scene, 'ent.uniframe', frameMesh(v.hips.y - 0.1 - v.hub.y, v.hips.z - v.hub.z), 32)
        this.dirty = true
      } catch (e) {
        console.warn('street entertainer variant', kinds[i], e instanceof Error ? e.message : String(e))
      }
    }
  }

  private async variant(seedSpec: AvatarSpec, kind: Kind, set: ClipSet): Promise<Variant | null> {
    const spec = cloneSpec(normalizeSpec(seedSpec))
    spec.skin.color = '#dc9c70'
    spec.hair.color = '#ffffff'
    for (const c of spec.clothes) c.color = '#ffffff'
    if (spec.clothes.length >= 3) spec.clothes[spec.clothes.length - 1].id = 'shoes06'
    await initAssets()
    const geometry = await sharedGeometry().request(spec, 'low')
    if (!geometry) return null
    const avatar = quietBuild(this.scene, () => new Avatar(this.scene, spec, { geometry, quality: 'low', name: `entertainer.${kind}` }))
    avatar.root.setEnabled(false)
    await avatar.whenReady()
    avatar.animator.useClips(set)
    const clip = CLIP[kind]
    avatar.animator.play(clip)
    for (let i = 0; i < 40; i++) avatar.update(1 / 60)
    const frames = FRAMES[kind]
    const loop = kind === 'statue' ? 1 : Math.min(6, Math.max(1, (set.clips[clip]?.frames ?? 60) / set.fps))
    const meshes = avatar.getMeshes()
    const body = meshes.find((mm) => mm.name.endsWith('.body')) ?? meshes[0]
    const skeleton = body.skeleton
    if (!skeleton) return null
    const floatsPerFrame = (skeleton.bones.length + 1) * 16
    const data = new Float32Array(floatsPerFrame * (frames + 1))
    const nodes = avatar.root.getChildTransformNodes(false)
    const bone = (n: string): Vector3 => {
      const b = skeleton.bones.find((x) => x.name === n || x.name.endsWith(`:${n}`) || x.name.endsWith(n))
      return b ? b.getAbsolutePosition(body).clone() : Vector3.Zero()
    }
    let low = Infinity
    let pts: Record<'head' | 'handR' | 'handL' | 'footR' | 'footL' | 'hips', Vector3> | null = null
    for (let f = 0; f <= frames; f++) {
      if (f > 0) avatar.update(kind === 'statue' ? 0 : loop / frames)
      avatar.root.computeWorldMatrix(true)
      for (const n of nodes) n.computeWorldMatrix(true)
      for (const mm of meshes) mm.computeWorldMatrix(true)
      skeleton.prepare(true)
      data.set(skeleton.getTransformMatrices(body), f * floatsPerFrame)
      if (f === 0) {
        skeleton.computeAbsoluteMatrices(true)
        pts = { head: bone('head'), handR: bone('hand.R'), handL: bone('hand.L'), footR: bone('foot.R'), footL: bone('foot.L'), hips: bone('hips') }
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
    const cap = kind === 'crowd' ? CAP * 3 : CAP
    const colours = {} as Record<Part, Float32Array>
    for (const p of ['skin', 'top', 'bottom', 'hair', 'plain', 'frame'] as Part[]) colours[p] = new Float32Array(cap * 4).fill(1)
    const up = (v: Vector3): Vector3 => v.add(new Vector3(0, lift, 0))
    const P = pts!
    // the pedals are under the balls of the feet, a little below the ankles; the hub is midway between them
    const hub = up(P.footR.add(P.footL).scale(0.5)).add(new Vector3(0, -0.06, 0.06))
    hub.x = 0
    const v: Variant = {
      meshes: parts, manager, frames, fps: frames / loop, lift, matrices: new Float32Array(cap * 16), settings: new Float32Array(cap * 4), colours, used: 0,
      head: up(P.head), handR: up(P.handR), handL: up(P.handL), hub, hips: up(P.hips),
    }
    for (const { mesh, part } of parts) {
      mesh.thinInstanceSetBuffer('matrix', v.matrices, 16, false)
      if (mesh.bakedVertexAnimationManager) mesh.thinInstanceSetBuffer('bakedVertexAnimationSettingsInstanced', v.settings, 4, false)
      mesh.thinInstanceSetBuffer('color', colours[part], 4, false)
      mesh.thinInstanceCount = 0
      mesh.setEnabled(false)
    }
    return v
  }

  /** The tile layer: each tile's hotspots and big paved squares give their acts (no meshes of its own). */
  layer(): TileLayer {
    return {
      name: 'entertainers',
      range: 2,
      build: (near, rect) => {
        const g = groundOf(near)
        const spots: Spot[] = []
        for (const h of this.hot) {
          if (h.x < rect.x0 || h.x >= rect.x1 || h.z < rect.z0 || h.z >= rect.z1) continue
          // centred on its named way when that is mapped here (a remembered lat/lon can be a garden off)
          let cx = h.x, cz = h.z
          const ways = h.way ? near.around.edges.filter((e) => e.name === h.way) : []
          if (ways.length) {
            let sx = 0, sz = 0, n = 0
            for (const e of ways) for (let i = 0; i + 1 < e.points.length; i += 2) { sx += e.points[i]; sz += e.points[i + 1]; n++ }
            if (n && Math.hypot(sx / n - h.x, sz / n - h.z) < 300) { cx = sx / n; cz = sz / n }
          }
          spots.push(...hotspotSpots(h.name, cx, cz, h.acts, h.r, g, this.terrain))
        }
        for (const a of near.tile.areas) {
          if (a.kind !== 'paved' || a.parking) continue
          spots.push(...squareSpots(unpackPoints(a.ring), g, this.region, this.terrain, spots))
        }
        if (spots.length) { this.byTile.set(near.key, spots); this.dirty = true }
        else if (this.byTile.delete(near.key)) this.dirty = true
        // its neighbours' spots are re-checked (what overhangs from this tile)
        this.rects.set(near.key, { x0: rect.x0, z0: rect.z0, x1: rect.x1, z1: rect.z1 })
        this.changed.push(rect.x0 - TILE_PAD, rect.z0 - TILE_PAD, rect.x1 + TILE_PAD, rect.z1 + TILE_PAD)
        return []
      },
      release: (key) => {
        if (this.byTile.delete(key)) this.dirty = true
        const r = this.rects.get(key)
        if (r) { this.rects.delete(key); this.changed.push(r.x0 - TILE_PAD, r.z0 - TILE_PAD, r.x1 + TILE_PAD, r.z1 + TILE_PAD) }
      },
    }
  }

  /** For `window.__entertainers`: placed acts by kind, drawn, the nearest, the hotspots' own. */
  stats(): { placed: Record<string, number>; variants: string[]; drawn: number; nearest: Spot[]; shown: Spot[]; hot: Spot[]; why: Record<string, number>; hotAt: unknown[]; checks: StreetEntertainers['checks'] } {
    const placed: Record<string, number> = {}
    for (const s of this.byTile.values()) for (const p of s) placed[p.act] = (placed[p.act] ?? 0) + 1
    const at = this.at ?? { x: 0, z: 0 }
    const all = [...this.byTile.values()].flat().sort((a, b) => Math.hypot(a.x - at.x, a.z - at.z) - Math.hypot(b.x - at.x, b.z - at.z))
    return { placed, variants: [...this.variants.keys()], drawn: this.near.length, nearest: all.slice(0, 16), shown: this.near.slice(0, 24), hot: all.filter((s) => s.at), why: WHY, hotAt: this.hot.map((h) => [h.name, Math.round(h.x), Math.round(h.z)]), checks: this.checks }
  }

  /**
   * Nothing standing on the act's ground: downward rays at its centre and round its reach, against the scene's own meshes.
   * (2026-12-08, docs/PERF-PLAN.md phase 2: the same hits as nine scene.pickWithRay, cheaper — the meshes whose world box
   *  meets the act's disc are found once, each ray tests only those, and a big mesh goes through its TriGrid.)
   * null: a big mesh's grid is still building within the frame's budget; ask again next frame.
   */
  private clear(s: Spot, deadline: number): boolean | null {
    const reach = reachOf(s.act)
    const pts: [number, number][] = [[0, 0]]
    for (let i = 0; i < 8; i++) pts.push([Math.sin((i / 8) * TAU) * reach, Math.cos((i / 8) * TAU) * reach])
    // the onlookers' own spots, probed like the act's (after the nine; they only decide who is drawn, never the act's verdict)
    const nc = crowdCount(s)
    let far = reach
    for (let i = 0; i < nc; i++) { const c = crowdAt(s, i, nc); pts.push([c.px - s.x, c.pz - s.z]); far = Math.max(far, Math.hypot(c.px - s.x, c.pz - s.z)) }
    s.reach = far
    const grounds = pts.map(([dx, dz]) => this.terrain.heightAt(s.x + dx, s.z + dz))
    const gLo = Math.min(...grounds), gHi = Math.max(...grounds)
    const pred = (m: AbstractMesh): boolean => m.isEnabled() && m.isVisible && !ours(m) && !(m as Mesh).hasThinInstances && m.getTotalVertices() > 0
    // the candidates: a world box over the act's disc that reaches above the lowest probe's cut (ground - 3: a lower top
    // counts as nothing met) and starts below the highest ray's origin (ground + 30); the box test first, it is the cheap one
    const x0 = s.x - far, x1 = s.x + far, z0 = s.z - far, z1 = s.z + far
    const cands: AbstractMesh[] = []
    for (const m of this.scene.meshes) {
      const b = m.getBoundingInfo().boundingBox, lo = b.minimumWorld, hi = b.maximumWorld
      if (hi.x < x0 || lo.x > x1 || hi.z < z0 || lo.z > z1 || hi.y <= gLo - 3 || lo.y > gHi + 30) continue
      if (pred(m)) cands.push(m)
    }
    const grids = cands.map((m) => this.gridOf(m))
    for (const g of grids) {
      if (!g || g.ready) continue
      const t = performance.now()
      const done = g.step(deadline)
      this.checks.gridMs += performance.now() - t
      if (!done) { this.checks.pending++; return null }
      this.checks.grids++
    }
    const { ray, local, inv } = this
    // what stands at each probe: the top of whatever the ray meets (no mesh met: unknown — under a bridge deck or a model's
    // plate the terrain is not what is drawn there)
    const tops = pts.map(([dx, dz], k) => {
      const x = s.x + dx, z = s.z + dz, ground = grounds[k], oy = ground + 30
      ray.origin.set(x, oy, z)
      // the nearest hit (pickWithRay's choice): the topmost, as the ray points down
      let best = Infinity, y = NaN
      for (let c = 0; c < cands.length; c++) {
        const m = cands[c], b = m.getBoundingInfo().boundingBox, lo = b.minimumWorld, hi = b.maximumWorld
        if (x < lo.x - 1e-4 || x > hi.x + 1e-4 || z < lo.z - 1e-4 || z > hi.z + 1e-4 || hi.y <= ground - 3 || lo.y > oy) continue
        // as pickWithRay does it: the ray into the mesh's own space
        const w = m.computeWorldMatrix()
        w.invertToRef(inv)
        Ray.TransformToRef(ray, inv, local)
        const g = grids[c]
        if (g) {
          // (the bounds test intersects() makes first: a ray just off a mesh's edge misses even within a triangle's slack)
          const bi = m.getBoundingInfo()
          if (!local.intersectsSphere(bi.boundingSphere, 0) || !local.intersectsBox(bi.boundingBox, 0)) continue
          const t = g.top(x, z, oy, oy - ray.length)
          if (t > -Infinity && oy - t < best) { best = oy - t; y = t }
        } else {
          const hit = m.intersects(local, false, undefined, false, w)
          if (hit.hit && hit.distance < best) { best = hit.distance; y = hit.pickedPoint ? hit.pickedPoint.y : NaN }
        }
      }
      return y > ground - 3 ? y : NaN
    })
    // the act stands on what is at its centre (a monument's own parvis, a bridge deck); nothing round it may stick up
    // over that (a step down is fine)
    // (no mesh met: the height it was placed at, a bridge way's deck or the terrain — standY)
    s.y0 ??= s.y
    const floor = Number.isNaN(tops[0]) ? s.y0 : tops[0]
    const ok = tops.slice(0, 9).every((y) => Number.isNaN(y) || y < floor + CLEAR_H) && floor - s.y0 < 12
    if (ok) {
      s.y = floor
      let drop = 0
      for (let i = 0; i < nc; i++) if (!standsOn(floor, tops[9 + i], grounds[9 + i])) drop |= 1 << i
      s.drop = drop
    }
    s.tops = tops.slice(0, 9).map((t) => Number.isNaN(t) ? '-' : Math.round((t - floor) * 10) / 10).join(' ') + ` floor ${floor.toFixed(1)} drop ${(s.drop ?? 0).toString(2)} terrain ${this.terrain.heightAt(s.x, s.z).toFixed(1)}`
    this.blocked.set(s, !ok)
    return ok
  }

  /** A big mesh's triangle grid, (re)made when its geometry or place changed; null: rayed by Babylon (small, skinned, morphed, not triangles, no CPU copy). */
  private gridOf(m: AbstractMesh): TriGrid | null {
    const had = this.grids.get(m)
    if (had && had.fits()) return had
    if (had === false && this.gridNi.get(m) === m.getTotalIndices()) return null
    let g: TriGrid | false = false
    if (m instanceof Mesh && m.getTotalIndices() / 3 > GRID_MIN_TRIS && !m.skeleton && !m.morphTargetManager
      && m.subMeshes?.length && m.subMeshes.every((sm) => sm.getMaterial()?.fillMode === 0)) {
      const pos = m.getVerticesData('position'), idx = m.getIndices()
      if (pos && idx && idx.length) g = new TriGrid(m, pos, idx)
    }
    this.grids.set(m, g)
    this.gridNi.set(m, m.getTotalIndices())
    return g || null
  }

  /** Something near a held verdict changed: meshes added (once drawable) or gone, tiles built or released. */
  private noteChanges(): void {
    for (let i = this.added.length - 1; i >= 0; i--) {
      const { m, frame } = this.added[i]
      let done = m.isDisposed() || m.hasThinInstances || this.frameNo - frame > NEW_MESH_WAIT
      if (!done && this.frameNo > frame && m.getTotalVertices() > 0 && m.isVisible && m.isEnabled()) {
        m.computeWorldMatrix()
        const b = m.getBoundingInfo().boundingBox
        this.changed.push(b.minimumWorld.x, b.minimumWorld.z, b.maximumWorld.x, b.maximumWorld.z)
        done = true
      }
      if (done) { this.added[i] = this.added[this.added.length - 1]; this.added.pop() }
    }
    const c = this.changed
    if (!c.length) return
    for (const spots of this.byTile.values()) for (const s of spots) {
      if (!this.checkedAt.has(s)) continue
      const r = s.reach ?? reachOf(s.act)
      for (let k = 0; k < c.length; k += 4) {
        if (s.x + r >= c[k] && s.x - r <= c[k + 2] && s.z + r >= c[k + 1] && s.z - r <= c[k + 3]) { this.checkedAt.delete(s); this.dirty = true; break }
      }
    }
    c.length = 0
  }

  /** The ground near an act: the terrain where it is close to the act's own floor (a slope), else that floor (a bridge deck, a model's plate). */
  private floorAt(s: Spot, x: number, z: number): number {
    const g = this.terrain.heightAt(x, z)
    return Math.abs(g - s.y) < FLOOR_TOL ? g : s.y
  }

  /** does onlooker i have footing? (clear() probed it: Spot.drop) */
  private stands(s: Spot, i: number, _px: number, _pz: number): boolean {
    return !(((s.drop ?? 0) >> i) & 1)
  }

  private body(kind: Kind, m: Matrix, offset: number, speed: number, look: { skin: Rgb; top: Rgb; bottom: Rgb; hair: Rgb }): void {
    const v = this.variants.get(kind)
    if (!v || (v.used + 1) * 16 > v.matrices.length) return
    const i = v.used++
    m.copyToArray(v.matrices, i * 16)
    v.settings.set([0, v.frames, offset * v.frames, v.fps * speed], i * 4)
    v.colours.skin.set([look.skin[0] / BASE_SKIN[0], look.skin[1] / BASE_SKIN[1], look.skin[2] / BASE_SKIN[2], 1], i * 4)
    v.colours.top.set([...look.top, 1], i * 4)
    v.colours.bottom.set([...look.bottom, 1], i * 4)
    v.colours.hair.set([...look.hair, 1], i * 4)
  }

  /** Once a frame: the clock, the acts near the eye re-picked when it has moved, and every instance placed. */
  update(dt: number, eye: { x: number; z: number }): void {
    this.time += dt
    for (const v of this.variants.values()) v.manager.time = this.time
    this.frameNo++
    this.noteChanges()
    if (!this.variants.size || !this.props) return
    if (!this.at || Math.hypot(eye.x - this.at.x, eye.z - this.at.z) > REPICK) { this.at = { x: eye.x, z: eye.z }; this.dirty = true }
    const now = performance.now()
    // the backstop: the in-range spot with the oldest verdict is re-checked now and then
    if (now >= this.reverifyAt) {
      this.reverifyAt = now + REVERIFY_MS
      let old: Spot | null = null, oldAt = Infinity
      for (const spots of this.byTile.values()) for (const s of spots) {
        const when = this.checkedAt.get(s)
        if (when !== undefined && when < oldAt && Math.hypot(s.x - this.at.x, s.z - this.at.z) < RANGE) { old = s; oldAt = when }
      }
      if (old) { this.checkedAt.delete(old); this.dirty = true }
    }
    if (this.dirty) {
      this.dirty = false
      this.near = []
      // (2026-12-08, docs/PERF-PLAN.md phase 2: a verdict holds until noteChanges drops it; at most CLEARS_PER_FRAME spots are
      //  rayed a frame and none started after CLEAR_BUDGET_MS; the rest wait, with their last verdict if they have one)
      const deadline = now + CLEAR_BUDGET_MS
      let left = CLEARS_PER_FRAME, spent = 0
      for (const spots of this.byTile.values()) for (const s of spots) {
        if (Math.hypot(s.x - this.at.x, s.z - this.at.z) >= RANGE) continue
        const was = this.blocked.get(s)
        let ok: boolean
        if (was !== undefined && this.checkedAt.has(s)) ok = !was
        else {
          let v: boolean | null = null
          const t0 = performance.now()
          if (left > 0 && t0 < deadline) {
            v = this.clear(s, deadline)
            const t1 = performance.now()
            spent += t1 - t0
            if (v !== null) { left--; this.checks.n++; this.checkedAt.set(s, t1) }
          }
          if (v !== null) ok = v
          else { this.dirty = true; if (was === undefined) continue; ok = !was }
        }
        if (ok) this.near.push(s)
      }
      this.checks.ms += spent
      this.checks.worstFrame = Math.max(this.checks.worstFrame, spent)
    }
    for (const v of this.variants.values()) v.used = 0
    const P = this.props
    for (const p of Object.values(P)) p.begin()
    this.frame?.begin()
    const t = this.time
    const one = new Vector3(1, 1, 1)
    const m = new Matrix(), r = new Matrix(), tmp = new Matrix(), hub = new Matrix()
    const q = new Quaternion(), pos = new Vector3()
    const place = (x: number, y: number, z: number, yaw: number, out: Matrix, pitch = 0, roll = 0): Matrix => {
      Quaternion.RotationYawPitchRollToRef(yaw, pitch, roll, q)
      pos.set(x, y, z)
      return Matrix.ComposeToRef(one, q, pos, out)
    }
    // a point in an act's own frame (x right, z forward) to the world
    const world = (s: Spot, lx: number, ly: number, lz: number, base: number): [number, number, number] => {
      const c = Math.cos(s.yaw), sn = Math.sin(s.yaw)
      return [s.x + lx * c + lz * sn, base + ly, s.z - lx * sn + lz * c]
    }
    for (const s of this.near) {
      const h = (k: number): number => hash(s.x, s.z, k)
      const v = this.variants.get(s.act)
      if (!v) continue
      const fx = Math.sin(s.yaw), fz = Math.cos(s.yaw)
      const lift = v.lift
      let look = { skin: pick(SKINS, h(3)), top: pick(BRIGHT, h(4)), bottom: pick(BOTTOMS, h(5)), hair: pick(HAIRS, h(6)) }
      let hatAt: [number, number] | null = [0, 1.15]
      const beret = (c: Rgb, base: number): void => {
        const [bx, by, bz] = world(s, v.head.x, v.head.y + BERET_UP, v.head.z, base)
        P.beret.push(place(bx, by, bz, s.yaw, m, 0.25, Math.PI / 2), c)
      }
      if (s.act === 'mime') {
        const striped = h(4) < 0.5
        look = { skin: [0.97, 0.96, 0.95], top: striped ? [0.93, 0.93, 0.9] : [0.07, 0.07, 0.08], bottom: [0.06, 0.06, 0.07], hair: [0.06, 0.06, 0.06] }
        this.body('mime', place(s.x, s.y + lift, s.z, s.yaw, m), h(7), 1, look)
        beret([0.06, 0.06, 0.07], s.y)
      } else if (s.act === 'statue') {
        const c = pick(METALS, h(4))
        look = { skin: c, top: c, bottom: c, hair: c }
        P.plinth.push(place(s.x, s.y, s.z, s.yaw, m), c.map((k) => k * 0.8) as Rgb)
        const base = s.y + PLINTH[1] * 2
        this.body('statue', place(s.x, base + lift, s.z, s.yaw, m), 0, 1, look)
        // the torch in whichever hand the pose holds up
        const hand = v.handR.y > v.handL.y ? v.handR : v.handL
        const [tx, ty, tz] = world(s, hand.x, hand.y, hand.z, base)
        P.torch.push(place(tx, ty, tz, s.yaw, m), c)
        hatAt = [0, 1.25]
      } else if (s.act === 'painter') {
        look.top = pick(SMOCKS, h(4))
        this.body('painter', place(s.x, s.y + lift, s.z, s.yaw, m), h(7), 1, look)
        beret(pick(BERETS, h(13)), s.y)
        P.easel.push(place(s.x + fx * EASEL_AT, s.y, s.z + fz * EASEL_AT, s.yaw, m), pick(CANVAS, h(8)))
        // the work for sale beside them, turned to the passers-by
        const side = h(14) < 0.5 ? 1 : -1
        const [gx, , gz] = world(s, side * GALLERY_AT, 0, 0.3, s.y)
        P.gallery.push(place(gx, this.floorAt(s, gx, gz), gz, s.yaw - side * 0.45, m), DARK)
        hatAt = null
      } else if (s.act === 'juggler') {
        this.body('juggler', place(s.x, s.y + lift, s.z, s.yaw, m), h(7), 1, look)
        // a three-ball cascade between the hands, the throws a third of a cycle apart, each ball crossing over
        const hy = (v.handR.y + v.handL.y) / 2 + 0.06, hz = (v.handR.z + v.handL.z) / 2 + 0.08
        const xr = v.handR.x, xl = v.handL.x
        for (let b = 0; b < 3; b++) {
          const ph = t * JUGGLE_RATE * 3 + b * (2 / 3) + h(9) * 3
          const k = Math.floor(ph), u = ph - k, fromR = k % 2 === 0
          const air = Math.min(1, u / 0.78)
          const lat = fromR ? xr + (xl - xr) * air : xl + (xr - xl) * air
          const [bx, by, bz] = world(s, lat * 0.9, hy + 4 * JUGGLE_H * air * (1 - air), hz, s.y)
          P.ball.push(place(bx, by, bz, t * 3 + b, m), BALLS[(b + Math.floor(h(10) * 4)) % 4])
        }
      } else if (s.act === 'slackline') {
        P.slack.push(place(s.x, s.y, s.z, s.yaw, m), DARK)
        const run = SLACK_LEN - 1.2, per = run / SLACK_PACE
        const ph = (t + h(7) * 2 * per) % (2 * per), out = ph < per
        const along = (out ? ph / per : 2 - ph / per) * run - run / 2
        const yaw = out ? s.yaw : s.yaw + Math.PI
        // a little sway on the line
        this.body('slackline', place(s.x + fx * along, s.y + SLACK_H + lift, s.z + fz * along, yaw, m, 0, Math.sin(t * 2.3 + h(8) * 6) * 0.05), h(8), SLACK_PACE / WALK_PACE, look)
        hatAt = [1.6, 0]
      } else if (s.act === 'unicycle') {
        const dir = h(9) < 0.5 ? 1 : -1
        // the wheel turns UNI_TURNS times per baked loop: its speed round the circle follows
        const speed = (TAU * UNI_WHEEL * UNI_TURNS * v.fps) / v.frames
        const a = s.yaw + dir * (t * speed) / UNI_R
        const cx = s.x + Math.sin(a) * UNI_R, cz = s.z + Math.cos(a) * UNI_R
        const heading = a + dir * Math.PI / 2
        const y = this.floorAt(s, cx, cz)
        // the hub's frame, heading round the circle and leaning in; the body hung from it by its own measured hub
        place(cx, y + UNI_WHEEL, cz, heading, hub, 0, -dir * UNI_LEAN)
        Matrix.TranslationToRef(0, -(v.hub.y - v.lift), -v.hub.z, tmp)
        tmp.multiplyToRef(hub, m)
        this.body('unicycle', m, 0, 1, look)
        this.frame?.push(hub, pick(BRIGHT, h(15)))
        const spin = ((t * v.fps) / v.frames) * TAU * UNI_TURNS
        Matrix.ScalingToRef(UNI_WHEEL, UNI_WHEEL, UNI_WHEEL, m)
        Matrix.RotationXToRef(spin, r)
        m.multiplyToRef(r, tmp)
        tmp.multiplyToRef(hub, m)
        P.wheel.push(m, DARK)
        hatAt = [UNI_R + 0.8, 0]
      }
      if (hatAt) {
        const [hx, , hz] = world(s, hatAt[0], 0, hatAt[1], s.y)
        P.hat.push(place(hx, this.floorAt(s, hx, hz) + 0.05, hz, s.yaw, m, 0, Math.PI / 2), DARK)
      }
      // the onlookers: an arc in front; a ring round the unicycle; both sides of the line; behind a painter's shoulder
      const n = crowdCount(s)
      const lift0 = this.variants.get('crowd')?.lift ?? 0
      for (let i = 0; i < n; i++) {
        const { px, pz, tx, tz } = crowdAt(s, i, n)
        if (!this.stands(s, i, px, pz)) continue
        const face = Math.atan2(tx - px, tz - pz) + (h(70 + i) - 0.5) * 0.4
        const who = { skin: pick(SKINS, h(80 + i)), top: pick(TOPS, h(90 + i)), bottom: pick(BOTTOMS, h(100 + i)), hair: pick(HAIRS, h(110 + i)) }
        this.body('crowd', place(px, this.floorAt(s, px, pz) + lift0, pz, face, m), h(120 + i), 1, who)
      }
    }
    for (const p of Object.values(P)) p.end()
    this.frame?.end()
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
