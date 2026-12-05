/**
 * Aircraft: airliners going over, helicopters loitering, float planes on their tour loop out of Richardson Bay, and
 * a few hot-air balloons drifting downwind (render/aircraft-models.ts for the shapes).
 *
 * Two ways of drawing, by how high and far a craft is:
 *   - HIGH CRAFT (airliners, balloons) are in the sky's rendering group 0 and placed CAMERA-RELATIVE, the skyline's
 *     trick (render/landmarks.ts): anything past FAR_DRAW_R is pulled in along its true direction and scaled by the
 *     same factor, so its bearing and angular size are right while it stays inside the camera's far plane (1400 m).
 *     Every building draws in a later group, so they pass correctly behind the skyline.
 *   - LOW CRAFT (helicopters, float planes) are in the buildings' group 3 at their real positions: a helicopter at
 *     150 m in group 0 would be painted behind every building, the fault render/paris/balloons.ts describes.
 *
 * The old pair of planes in render/sky.ts sat at 1150 m anywhere in a 9 km box — further than the far plane, so
 * never drawn. Sky's `planes` default is 0 now; this replaces them.
 *
 * Everything is tunable from the constants and REGIONS below. `?aircraft=N` multiplies the traffic (for shots);
 * `?without=aircraft` turns it off. `window.__aircraft.samples()` lists where each craft is.
 */
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import { Mesh } from '@babylonjs/core/Meshes/mesh'
import type { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import type { Scene } from '@babylonjs/core/scene'
import { Projection } from '../city/geo.ts'
import { MeshBuilder } from './buildings.ts'
import { cartoonMaterial } from './cartoon-material.ts'
import { airliner, floatPlane, flyingBird, flyingWing, helicopter, hotAirBalloon, propeller, rotor } from './aircraft-models.ts'
import { rotorSound } from '../ui/sfx.ts'

type Rgb = [number, number, number]

// ---- drawing ----
/** high craft further than this from the camera are drawn here instead, scaled down to match (inside SKY_RADIUS 520) */
const FAR_DRAW_R = 470
/** fog on the far material: almost none, like the sky's own furniture — the distance fog is for streets */
const FAR_FOG = 0.00012
/** fog on the helicopters and float planes: the city's fog (SF 0.0026) hid 65% of a helicopter at 400 m */
const NEAR_FOG = 0.0005

// ---- airliners ----
/** seconds between airliners (random in this range), divided by ?aircraft */
const JET_GAP: [number, number] = [35, 80]
const JET_MAX = 3
/** how far either side of the rider a flight's track passes (m) */
const JET_LATERAL = 2600
/** half the length of a pass (m): a flight appears this far back along its track and goes this far on */
const JET_HALF = 9000
const JET_SPEED: [number, number] = [75, 105]
const JET_SCALE = 1.3   // a little over life size: at real altitudes a 38 m airliner is a speck from the street

// ---- helicopters ----
const HELI_ALT: [number, number] = [110, 260]
const HELI_SPEED: [number, number] = [32, 52]
/** they choose their next point within this of the rider (m), and are moved back to it when they stray past LEASH */
const HELI_RANGE = 1300
const HELI_LEASH = 2200
const HELI_HOVER: [number, number] = [4, 18]
/** now and then one helicopter makes a low pass across the rider's view instead of loitering far off */
const HELI_FLYBY_GAP: [number, number] = [60, 120]   // s between passes (the first comes sooner, see FIRST)
const HELI_FLYBY_FIRST: [number, number] = [15, 35]
const HELI_FLYBY_MISS: [number, number] = [50, 140]  // closest approach to the rider, m
const HELI_FLYBY_AHEAD = 0.95      // the closest point: this share of MISS ahead of the camera ...
const HELI_FLYBY_SIDE = 0.3        // ... and this share off to one side, so the pass crosses the view
const HELI_FLYBY_ALT: [number, number] = [30, 90]    // m above the ground ...
const HELI_FLYBY_ELEV = 0.36       // ... but no higher than this × MISS (≈20° up; the camera sees 29° above level)
/** this share of passes come head-on down the view and over the rider (street canyons hide a crossing pass) */
const HELI_FLYBY_HEADON = 0.5
const HELI_FLYBY_LEG = 900         // it starts and ends this far from the closest point, m
const HELI_FLYBY_SPEED = 45        // m/s
/** the passing helicopter is drawn this much over life size (a 9 m helicopter is small even at 100 m) */
const HELI_FLYBY_SCALE = 1.5
/** a low pass climbs to clear the tallest roof near its track by this (m) */
const HELI_ROOF_CLEAR = 20
/** rotor noise: heard within this of the camera (m), at most this loud (the sfx cues are ~0.1) */
const ROTOR_HEAR = 800
const ROTOR_VOL = 0.16
/** off: the game is played over the rider's own music, no lone ambient sound (2026-11-30); flip when sound becomes an option */
const ROTOR_SOUND = false

// ---- flocks of geese and ducks: V-formations and loose strings crossing over now and then ----
const FLOCK_GAP: [number, number] = [70, 150]
const FLOCK_FIRST: [number, number] = [20, 45]
const FLOCK_MISS: [number, number] = [15, 110]
const FLOCK_ALT: [number, number] = [35, 110]     // m above the ground ...
const FLOCK_ELEV = 0.5                             // ... crossing passes no higher than this × MISS
const FLOCK_HEADON = 0.3
const FLOCK_LEG = 650
const FLOCK_ROOF_CLEAR = 12
const FLOCK_MAX = 2                                // flocks in the air at once
const FLOCK_BIRDS = 16                             // birds per flock at most
const FLOCK_SCALE = 1.25                           // a little over life size, like the airliners
const WING_FLAP = 0.65                             // rad either side of level
interface FlockKind { name: string; n: [number, number]; colour: Rgb[]; scale: number; speed: number; flap: number; vee: boolean }
const MALLARDS: FlockKind = { name: 'mallard', n: [3, 7], colour: [[0.45, 0.36, 0.27], [0.5, 0.42, 0.32], [0.3, 0.35, 0.3]], scale: 0.65, speed: 20, flap: 5, vee: false }
const FLOCKS: Record<string, FlockKind[]> = {
  'san-francisco': [
    { name: 'canada-goose', n: [7, 15], colour: [[0.42, 0.34, 0.26], [0.46, 0.38, 0.29]], scale: 1.1, speed: 17, flap: 2.8, vee: true },
    MALLARDS,
  ],
  'paris': [
    { name: 'greylag', n: [6, 14], colour: [[0.5, 0.47, 0.42], [0.56, 0.51, 0.45]], scale: 1.1, speed: 16, flap: 2.8, vee: true },
    MALLARDS,
  ],
}
const ROTOR_SPIN = 28        // rad/s
const ROTOR_Y = 2.95

// ---- float planes ----
const SEA_CRUISE = 48        // m/s in the air
const SEA_TAXI = 9           // on the water
/** above this height over the water a float plane is at cruise speed; below, slowing to taxi */
const SEA_FLARE = 45
const PROP_SPIN = 60
const PROP_Z = 4.25, PROP_Y = 2.3

// ---- hot-air balloons ----
const BALLOON_ALT: [number, number] = [240, 560]
/** they drift downwind, wrapped round the rider in a box this big (m) */
const BALLOON_SPAN = 3200
const WIND: [number, number] = [1.6, -0.9]     // m/s, x and z (a westerly off the ocean, a little south)

interface Region {
  /** headings (degrees from north, clockwise) flights are on, weighted by repetition */
  jetHeadings: number[]
  jetAlt: [number, number]
  jetLiveries: Rgb[]
  helis: number
  heliLiveries: Rgb[]
  /** [lat, lon, metres over the water] — a loop; 0 is on the water */
  seaRoute?: [number, number, number][]
  seaPlanes?: number
  seaLiveries?: Rgb[]
  balloons: number
  balloonLiveries?: Rgb[]
}

const REGIONS: Record<string, Region> = {
  'san-francisco': {
    // SFO arrivals down the bay (SE), departures out over the Pacific (NW / W), Oakland traffic east–west
    jetHeadings: [150, 150, 330, 290, 100, 270],
    jetAlt: [500, 1400],
    jetLiveries: [[0.08, 0.2, 0.48], [0.05, 0.12, 0.26], [0.85, 0.32, 0.08], [0.6, 0.08, 0.12], [0.1, 0.45, 0.55]],
    helis: 2,
    heliLiveries: [[0.72, 0.1, 0.1], [0.1, 0.2, 0.5], [0.15, 0.15, 0.17], [0.9, 0.55, 0.05]],
    // a tour out of Richardson Bay: Sausalito, the Golden Gate, along the waterfront, Alcatraz, back
    seaRoute: [
      [37.8785, -122.5030, 0], [37.8722, -122.4935, 0], [37.8668, -122.4840, 70], [37.8560, -122.4700, 260],
      [37.8230, -122.4790, 300], [37.8090, -122.4600, 280], [37.8095, -122.4130, 260], [37.8000, -122.3850, 300],
      [37.8210, -122.3950, 300], [37.8300, -122.4230, 280], [37.8480, -122.4520, 260], [37.8610, -122.4800, 180],
      [37.8700, -122.4920, 50], [37.8760, -122.5000, 0], [37.8800, -122.5060, 0],
    ],
    seaPlanes: 2,
    seaLiveries: [[0.78, 0.1, 0.08], [0.95, 0.75, 0.1], [0.1, 0.3, 0.6]],
    balloons: 3,
    balloonLiveries: [[0.85, 0.12, 0.12], [0.12, 0.32, 0.75], [0.15, 0.6, 0.25], [0.5, 0.15, 0.6], [0.95, 0.45, 0.05]],
  },
  'paris': {
    // CDG and Orly traffic, mostly east–west; Paris itself is overflown high (the 2000 m floor)
    jetHeadings: [85, 85, 265, 265, 200, 20],
    jetAlt: [1500, 2600],
    jetLiveries: [[0.06, 0.1, 0.34], [1.0, 0.42, 0.04], [0.06, 0.1, 0.34], [0.55, 0.06, 0.14], [0.1, 0.35, 0.6]],
    helis: 2,
    // Gendarmerie blue, Sécurité civile red, SAMU yellow, a dark private one
    heliLiveries: [[0.1, 0.16, 0.42], [0.82, 0.12, 0.08], [0.95, 0.78, 0.08], [0.15, 0.15, 0.17]],
    balloons: 0,
  },
}

/** one instanced mesh and its per-frame buffers */
class Pool {
  readonly mesh: Mesh
  private mat: Float32Array
  private col: Float32Array
  private n = 0
  constructor(scene: Scene, name: string, build: (mb: MeshBuilder) => void, material: ShaderMaterial, group: number, readonly max: number) {
    const mb = new MeshBuilder()
    build(mb)
    this.mesh = new Mesh(name, scene)
    mb.toVertexData().applyToMesh(this.mesh)
    this.mesh.material = material
    this.mesh.isPickable = false
    this.mesh.alwaysSelectAsActiveMesh = true
    this.mesh.renderingGroupId = group
    this.mesh.thinInstanceCount = 0
    this.mesh.setEnabled(false)     // an empty instanced mesh must not be drawn (BUGS #169, render/sky.ts `show`)
    this.mat = new Float32Array(max * 16)
    this.col = new Float32Array(max * 4)
  }
  push(m: Matrix, c: Rgb): void {
    if (this.n >= this.max) return
    m.copyToArray(this.mat, this.n * 16)
    this.col.set([c[0], c[1], c[2], 1], this.n * 4)
    this.n++
  }
  flush(): void {
    if (this.n === 0) { this.mesh.setEnabled(false); return }
    this.mesh.thinInstanceSetBuffer('matrix', this.mat.subarray(0, this.n * 16), 16, false)
    this.mesh.thinInstanceSetBuffer('instColor', this.col.subarray(0, this.n * 4), 4, false)
    this.mesh.setEnabled(true)
    this.n = 0
  }
}

interface Jet { x: number; z: number; y: number; h: number; speed: number; left: number; c: Rgb }
interface Heli { x: number; z: number; y: number; h: number; tx: number; tz: number; ty: number; speed: number; hover: number; bank: number; c: Rgb; spin: number; flyby?: boolean }
interface Sea { s: number; c: Rgb; spin: number }
interface Ball { x: number; z: number; y: number; bob: number; turn: number; c: Rgb }
interface Flock { x: number; z: number; y: number; h: number; left: number; kind: FlockKind; birds: { dx: number; dz: number; dy: number; ph: number; c: Rgb }[] }

export class Aircraft {
  private readonly r: () => number
  private readonly reg: Region
  private readonly busy: number
  private jets: Jet[] = []
  private jetClock: number
  private flybyClock = 0
  private flockClock = 0
  private flocks: Flock[] = []
  private soundClock = 0
  private readonly helis: Heli[] = []
  private readonly sea: Sea[] = []
  private readonly route: { x: number; z: number; a: number; s: number }[] = []
  private routeLen = 0
  private readonly balls: Ball[] = []
  private readonly pools: Record<'jet' | 'heli' | 'rotor' | 'sea' | 'prop' | 'ball' | 'bird' | 'wingR' | 'wingL', Pool | null>
  private readonly kinds: FlockKind[]
  private t = 0
  private readonly m = new Matrix()
  private readonly m2 = new Matrix()

  constructor(private readonly scene: Scene, region: string, origin: { lat: number; lon: number },
              private readonly surfaceAt: (x: number, z: number) => number, busy = 1,
              private readonly roofAt?: (x: number, z: number, r: number) => number) {
    this.reg = REGIONS[region] ?? REGIONS['san-francisco']
    this.busy = Math.max(0.1, busy)
    this.r = mulberry(20261127)
    const near = cartoonMaterial(scene, 'cartoonAircraftNear')
    near.setFloat('fogDensity', NEAR_FOG)
    near.metadata = { ownFog: true }
    const far = cartoonMaterial(scene, 'cartoonAircraftFar')
    far.setFloat('fogDensity', FAR_FOG)
    far.metadata = { ownFog: true }
    const reg = this.reg
    const nJ = Math.ceil(JET_MAX * this.busy)
    const nH = Math.round(reg.helis * this.busy), nS = Math.round((reg.seaPlanes ?? 0) * Math.min(this.busy, 3))
    const nB = Math.round(reg.balloons * this.busy)
    this.pools = {
      jet: new Pool(scene, 'aircraft:jet', airliner, far, 0, nJ),
      heli: nH ? new Pool(scene, 'aircraft:heli', helicopter, near, 3, nH) : null,
      rotor: nH ? new Pool(scene, 'aircraft:rotor', (mb) => rotor(mb), near, 3, nH) : null,
      sea: nS && reg.seaRoute ? new Pool(scene, 'aircraft:sea', floatPlane, near, 3, nS) : null,
      prop: nS && reg.seaRoute ? new Pool(scene, 'aircraft:prop', propeller, near, 3, nS) : null,
      ball: nB ? new Pool(scene, 'aircraft:balloon', (mb) => hotAirBalloon(mb), far, 0, nB) : null,
      bird: new Pool(scene, 'aircraft:bird', flyingBird, near, 3, FLOCK_MAX * FLOCK_BIRDS),
      wingR: new Pool(scene, 'aircraft:wingR', (mb) => flyingWing(mb, 1), near, 3, FLOCK_MAX * FLOCK_BIRDS),
      wingL: new Pool(scene, 'aircraft:wingL', (mb) => flyingWing(mb, -1), near, 3, FLOCK_MAX * FLOCK_BIRDS),
    }
    this.jetClock = 2 + this.r() * 6
    this.flybyClock = this.range(HELI_FLYBY_FIRST)
    this.flockClock = this.range(FLOCK_FIRST)
    this.kinds = FLOCKS[region] ?? FLOCKS['san-francisco']

    for (let i = 0; i < nH; i++) {
      const a = this.r() * Math.PI * 2, d = this.r() * HELI_RANGE
      const h: Heli = { x: Math.cos(a) * d, z: Math.sin(a) * d, y: this.range(HELI_ALT), h: this.r() * 6.3, tx: 0, tz: 0, ty: 0,
        speed: this.range(HELI_SPEED), hover: 0, bank: 0, c: this.pick(reg.heliLiveries), spin: this.r() * 6 }
      this.retarget(h, { x: 0, z: 0 })
      this.helis.push(h)
    }
    if (reg.seaRoute && nS) {
      const proj = new Projection(origin)
      let s = 0
      reg.seaRoute.forEach(([lat, lon, a], i) => {
        const q = proj.toLocal({ lat, lon })
        if (i) { const p = this.route[i - 1]; s += Math.hypot(q.x - p.x, q.z - p.z) }
        this.route.push({ x: q.x, z: q.z, a, s })
      })
      const f = this.route[0], l = this.route[this.route.length - 1]
      this.routeLen = s + Math.hypot(f.x - l.x, f.z - l.z)
      for (let i = 0; i < nS; i++) this.sea.push({ s: (i / nS) * this.routeLen, c: this.pick(reg.seaLiveries ?? [[0.8, 0.1, 0.1]]), spin: 0 })
    }
    for (let i = 0; i < nB; i++) {
      this.balls.push({ x: (this.r() - 0.5) * BALLOON_SPAN, z: (this.r() - 0.5) * BALLOON_SPAN, y: this.range(BALLOON_ALT),
        bob: this.r() * 6, turn: this.r() * 6, c: this.pick(reg.balloonLiveries ?? [[0.8, 0.1, 0.1]]) })
    }
    ;(window as unknown as { __aircraft?: Aircraft }).__aircraft = this
  }

  private range([a, b]: [number, number]): number { return a + this.r() * (b - a) }
  private pick<T>(xs: T[]): T { return xs[Math.floor(this.r() * xs.length) % xs.length] }

  /** a flight on one of the region's headings, its track passing the rider; `along` 0 starts it at the far end */
  private spawnJet(at: { x: number; z: number }, along = 0): void {
    const h = this.pick(this.reg.jetHeadings) * Math.PI / 180
    const dx = Math.sin(h), dz = Math.cos(h)
    const off = (this.r() * 2 - 1) * JET_LATERAL
    const back = JET_HALF * (1 - 2 * along)
    this.jets.push({ x: at.x - dx * back + dz * off, z: at.z - dz * back - dx * off, y: this.range(this.reg.jetAlt), h,
      speed: this.range(JET_SPEED), left: 2 * JET_HALF * (1 - along), c: this.pick(this.reg.jetLiveries) })
  }

  private retarget(h: Heli, at: { x: number; z: number }): void {
    const a = this.r() * Math.PI * 2, d = 200 + this.r() * HELI_RANGE
    h.tx = at.x + Math.cos(a) * d; h.tz = at.z + Math.sin(a) * d; h.ty = this.range(HELI_ALT)
  }

  /**
   * A straight pass near the rider, in the camera's view: its closest point (`px`, `pz`) `miss` metres off, ahead and a
   * little to one side, and its direction (`dx`, `dz`). Head-on passes come down the view's centre line, toward the
   * rider (down a street is where the sky is open); the rest cross the view.
   */
  private planPass(at: { x: number; z: number }, miss: number, headOnShare: number): { px: number; pz: number; dx: number; dz: number; headOn: boolean } {
    const cam = this.scene.activeCamera
    const f = cam ? cam.getDirection(Vector3.Forward()) : new Vector3(0, 0, 1)
    let fx = f.x, fz = f.z
    const fl = Math.hypot(fx, fz) || 1; fx /= fl; fz /= fl
    const side = this.r() < 0.5 ? -1 : 1
    const skew = (this.r() - 0.5) * 0.8
    let dx: number, dz: number
    const headOn = this.r() < headOnShare
    const sd = side * miss * (headOn ? HELI_FLYBY_SIDE * 0.25 : HELI_FLYBY_SIDE)
    const px = at.x + fx * miss * HELI_FLYBY_AHEAD + fz * sd
    const pz = at.z + fz * miss * HELI_FLYBY_AHEAD - fx * sd
    if (headOn) { dx = -fx * Math.cos(skew * 0.05) + fz * Math.sin(skew * 0.05); dz = -fz * Math.cos(skew * 0.05) - fx * Math.sin(skew * 0.05) }
    else {
      dx = fz * Math.cos(skew) + fx * Math.sin(skew); dz = -fx * Math.cos(skew) + fz * Math.sin(skew)
      if (this.r() < 0.5) { dx = -dx; dz = -dz }
    }
    return { px, pz, dx, dz, headOn }
  }

  /** the highest roof top (world y) within reach of a track through (px, pz) along (dx, dz); -Infinity if none known */
  private roofFloor(px: number, pz: number, dx: number, dz: number, leg: number): number {
    if (!this.roofAt) return -Infinity
    let top = -Infinity
    for (let k = -4; k <= 4; k++) top = Math.max(top, this.roofAt(px + dx * k * leg / 4, pz + dz * k * leg / 4, 50))
    return top
  }

  /** set one helicopter on a straight low pass that crosses the camera's view `miss` metres from the rider */
  private startFlyby(h: Heli, at: { x: number; z: number }): void {
    const miss = this.range(HELI_FLYBY_MISS)
    const { px, pz, dx, dz, headOn } = this.planPass(at, miss, HELI_FLYBY_HEADON)
    h.x = px - dx * HELI_FLYBY_LEG; h.z = pz - dz * HELI_FLYBY_LEG
    h.tx = px + dx * HELI_FLYBY_LEG; h.tz = pz + dz * HELI_FLYBY_LEG
    h.h = Math.atan2(dx, dz)
    const alt = headOn ? this.range(HELI_FLYBY_ALT) : Math.max(HELI_FLYBY_ALT[0], Math.min(this.range(HELI_FLYBY_ALT), miss * HELI_FLYBY_ELEV))
    h.ty = h.y = Math.max(this.surfaceAt(px, pz) + alt, this.roofFloor(px, pz, dx, dz, 400) + HELI_ROOF_CLEAR)
    h.hover = 0; h.bank = 0; h.flyby = true
  }

  /** a flock of geese or ducks on a pass near the rider */
  private startFlock(at: { x: number; z: number }): void {
    const kind = this.pick(this.kinds)
    const miss = this.range(FLOCK_MISS)
    const { px, pz, dx, dz, headOn } = this.planPass(at, miss, FLOCK_HEADON)
    const alt = headOn ? this.range(FLOCK_ALT) : Math.max(FLOCK_ALT[0], Math.min(this.range(FLOCK_ALT), miss * FLOCK_ELEV))
    const y = Math.max(this.surfaceAt(px, pz) + alt, this.roofFloor(px, pz, dx, dz, 300) + FLOCK_ROOF_CLEAR)
    const n = Math.min(FLOCK_BIRDS, Math.round(this.range(kind.n)))
    const sz = kind.scale * FLOCK_SCALE
    const birds: Flock['birds'] = []
    for (let i = 0; i < n; i++) {
      const rank = Math.ceil(i / 2), side = i % 2 ? 1 : -1
      const j = (): number => (this.r() - 0.5) * 0.5 * sz
      birds.push(kind.vee
        ? { dx: side * rank * 1.5 * sz + j(), dz: -rank * 1.3 * sz + j(), dy: j() * 0.6, ph: this.r() * 6.3, c: this.pick(kind.colour) }
        : { dx: (this.r() - 0.5) * 4 * sz, dz: -i * 1.4 * sz + j(), dy: j(), ph: this.r() * 6.3, c: this.pick(kind.colour) })
    }
    this.flocks.push({ x: px - dx * FLOCK_LEG, z: pz - dz * FLOCK_LEG, y, h: Math.atan2(dx, dz), left: 2 * FLOCK_LEG, kind, birds })
  }

  /** place a high craft camera-relatively (see the header): world position → the matrix's translation and scale */
  private farCompose(x: number, y: number, z: number, s: number, q: Quaternion, cam: Vector3): void {
    const vx = x - cam.x, vy = y - cam.y, vz = z - cam.z
    const d = Math.hypot(vx, vy, vz)
    const k = d > FAR_DRAW_R ? FAR_DRAW_R / d : 1
    Matrix.ComposeToRef(new Vector3(s * k, s * k, s * k), q, new Vector3(cam.x + vx * k, cam.y + vy * k, cam.z + vz * k), this.m)
  }

  /** a position along the float planes' loop: x, z, height over the water, heading */
  private along(s: number): { x: number; z: number; a: number; h: number; climb: number } {
    const R = this.route, L = this.routeLen
    s = ((s % L) + L) % L
    let i = 0
    while (i < R.length - 1 && R[i + 1].s <= s) i++
    const p = R[i], q = R[(i + 1) % R.length]
    const seg = (i + 1 < R.length ? q.s : L) - p.s
    const u = seg > 0 ? (s - p.s) / seg : 0
    return { x: p.x + (q.x - p.x) * u, z: p.z + (q.z - p.z) * u, a: p.a + (q.a - p.a) * u,
      h: Math.atan2(q.x - p.x, q.z - p.z), climb: seg > 0 ? (q.a - p.a) / seg : 0 }
  }

  /** the float planes' water: off the baked area the terrain is below sea level (the bay floor), so never under 0 */
  private waterAt(x: number, z: number): number { return Math.max(0, this.surfaceAt(x, z)) }

  /** where each craft is (for shots and probes) */
  samples(): { kind: string; x: number; y: number; z: number }[] {
    const out: { kind: string; x: number; y: number; z: number }[] = []
    for (const j of this.jets) out.push({ kind: 'jet', x: j.x, y: j.y, z: j.z })
    for (const h of this.helis) out.push({ kind: 'heli', x: h.x, y: h.y, z: h.z })
    for (const s of this.sea) { const p = this.along(s.s); out.push({ kind: 'sea', x: p.x, y: p.a + this.waterAt(p.x, p.z), z: p.z }) }
    for (const b of this.balls) out.push({ kind: 'balloon', x: b.x, y: b.y, z: b.z })
    for (const f of this.flocks) out.push({ kind: f.kind.name, x: f.x, y: f.y, z: f.z })
    return out
  }

  /** `at` is the rider: the traffic is laid out round them */
  update(dt: number, at: { x: number; z: number }): void {
    dt = Math.min(dt, 0.25)
    this.t += dt
    const cam = this.scene.activeCamera?.globalPosition ?? new Vector3(at.x, 2, at.z)
    const P = this.pools

    // airliners: straight passes, a new one every JET_GAP seconds (two already on their way at the start)
    if (this.t === dt) for (let i = 0; i < Math.min(2, P.jet!.max); i++) this.spawnJet(at, 0.2 + this.r() * 0.6)
    this.jetClock -= dt
    if (this.jetClock <= 0) {
      this.jetClock = this.range(JET_GAP) / this.busy
      if (this.jets.length < P.jet!.max) this.spawnJet(at)
    }
    this.jets = this.jets.filter((j) => j.left > 0)
    for (const j of this.jets) {
      const d = j.speed * dt
      j.x += Math.sin(j.h) * d; j.z += Math.cos(j.h) * d; j.left -= d
      this.farCompose(j.x, j.y, j.z, JET_SCALE, Quaternion.RotationYawPitchRoll(j.h, 0, 0), cam)
      P.jet!.push(this.m, j.c)
    }
    P.jet!.flush()

    // helicopters: fly to a point near the rider, hover a while, choose another
    if (P.heli && P.rotor) {
      this.flybyClock -= dt
      if (this.flybyClock <= 0 && this.helis.length) {
        this.flybyClock = this.range(HELI_FLYBY_GAP) / this.busy
        if (!this.helis.some((h) => h.flyby)) this.startFlyby(this.helis[0], at)
      }
      for (const h of this.helis) {
        if (!h.flyby && Math.hypot(h.x - at.x, h.z - at.z) > HELI_LEASH) {
          const a = this.r() * Math.PI * 2
          h.x = at.x + Math.cos(a) * HELI_RANGE; h.z = at.z + Math.sin(a) * HELI_RANGE
          this.retarget(h, at)
        }
        const dx = h.tx - h.x, dz = h.tz - h.z, dist = Math.hypot(dx, dz)
        let pitch = 0, want = 0
        if (h.hover > 0) {
          h.hover -= dt
          if (h.hover <= 0) this.retarget(h, at)
        } else if (dist < 30) {
          if (h.flyby) { h.flyby = false; this.retarget(h, at) } else h.hover = this.range(HELI_HOVER)
        } else {
          const goal = Math.atan2(dx, dz)
          let turn = goal - h.h
          while (turn > Math.PI) turn -= Math.PI * 2
          while (turn < -Math.PI) turn += Math.PI * 2
          const rate = Math.max(-0.6, Math.min(0.6, turn * 1.2))
          h.h += rate * dt
          want = -rate * 0.5
          const v = (h.flyby ? HELI_FLYBY_SPEED : h.speed) * (h.flyby ? 1 : Math.min(1, dist / 120)) * Math.max(0.2, Math.cos(turn))
          h.x += Math.sin(h.h) * v * dt; h.z += Math.cos(h.h) * v * dt
          pitch = 0.12 * v / h.speed
        }
        h.bank += (want - h.bank) * Math.min(1, dt * 2)
        h.y += (h.ty - h.y) * Math.min(1, dt * 0.3)
        const ground = this.surfaceAt(h.x, h.z)
        const y = Math.max(h.y, ground + (h.flyby ? HELI_FLYBY_ALT[0] - 5 : 60)) + Math.sin(this.t * 0.9 + h.spin) * 0.4
        const k = h.flyby ? HELI_FLYBY_SCALE : 1
        Matrix.ComposeToRef(new Vector3(k, k, k), Quaternion.RotationYawPitchRoll(h.h, pitch, h.bank), new Vector3(h.x, y, h.z), this.m)
        P.heli.push(this.m, h.c)
        h.spin += ROTOR_SPIN * dt
        Matrix.RotationYToRef(h.spin, this.m2)
        this.m2.setTranslationFromFloats(0, ROTOR_Y, 0)
        this.m2.multiplyToRef(this.m, this.m2)
        P.rotor.push(this.m2, h.c)
      }
      P.heli.flush(); P.rotor.flush()

      // the nearest one's rotor, louder as it comes, panned to its side
      if (ROTOR_SOUND) this.soundClock -= dt
      if (ROTOR_SOUND && this.soundClock <= 0) {
        this.soundClock = 0.1
        let best = Infinity, pan = 0
        const f = this.scene.activeCamera?.getDirection(Vector3.Forward())
        for (const h of this.helis) {
          const vx = h.x - cam.x, vz = h.z - cam.z, d = Math.hypot(vx, h.y - cam.y, vz)
          if (d < best) { best = d; pan = f ? (vx * f.z - vz * f.x) / (Math.hypot(vx, vz) || 1) : 0 }
        }
        const g = best < ROTOR_HEAR ? ROTOR_VOL * (1 - best / ROTOR_HEAR) ** 2 : 0
        rotorSound(g, pan)
      }
    }

    // flocks: a pass every FLOCK_GAP seconds, wings flapping
    this.flockClock -= dt
    if (this.flockClock <= 0) {
      this.flockClock = this.range(FLOCK_GAP) / this.busy
      if (this.flocks.length < FLOCK_MAX) this.startFlock(at)
    }
    this.flocks = this.flocks.filter((f) => f.left > 0)
    if (P.bird && P.wingR && P.wingL) {
      for (const f of this.flocks) {
        const d = f.kind.speed * dt
        f.x += Math.sin(f.h) * d; f.z += Math.cos(f.h) * d; f.left -= d
        const ch = Math.cos(f.h), sh = Math.sin(f.h), sz = f.kind.scale * FLOCK_SCALE
        const q = Quaternion.RotationYawPitchRoll(f.h, 0, 0)
        for (const b of f.birds) {
          const flap = Math.sin(this.t * f.kind.flap * Math.PI * 2 + b.ph)
          const x = f.x + b.dx * ch + b.dz * sh, z = f.z - b.dx * sh + b.dz * ch
          Matrix.ComposeToRef(new Vector3(sz, sz, sz), q, new Vector3(x, f.y + b.dy - flap * 0.04 * sz, z), this.m)
          P.bird.push(this.m, b.c)
          for (const [pool, s] of [[P.wingR, 1], [P.wingL, -1]] as const) {
            Matrix.RotationZToRef(s * WING_FLAP * flap, this.m2)
            this.m2.setTranslationFromFloats(s * 0.08, 0.03, 0)
            this.m2.multiplyToRef(this.m, this.m2)
            pool.push(this.m2, b.c)
          }
        }
      }
      P.bird.flush(); P.wingR.flush(); P.wingL.flush()
    }

    // float planes: round their loop, slowing to a taxi on the water
    if (P.sea && P.prop) {
      for (const s of this.sea) {
        const p = this.along(s.s)
        const v = SEA_TAXI + (SEA_CRUISE - SEA_TAXI) * Math.min(1, p.a / SEA_FLARE)
        s.s += v * dt
        const y = this.waterAt(p.x, p.z) + p.a
        const pitch = -Math.atan(p.climb) - (p.a > 0 && p.a < SEA_FLARE ? 0.06 : 0)
        Matrix.ComposeToRef(Vector3.One(), Quaternion.RotationYawPitchRoll(p.h, pitch, 0), new Vector3(p.x, y, p.z), this.m)
        P.sea.push(this.m, s.c)
        s.spin += PROP_SPIN * dt
        Matrix.RotationZToRef(s.spin, this.m2)
        this.m2.setTranslationFromFloats(0, PROP_Y, PROP_Z)
        this.m2.multiplyToRef(this.m, this.m2)
        P.prop.push(this.m2, s.c)
      }
      P.sea.flush(); P.prop.flush()
    }

    // hot-air balloons: downwind, wrapped round the rider, turning slowly as they go
    if (P.ball) {
      for (const b of this.balls) {
        b.x += WIND[0] * dt; b.z += WIND[1] * dt; b.turn += dt * 0.05
        const x = at.x + wrap(b.x - at.x, BALLOON_SPAN), z = at.z + wrap(b.z - at.z, BALLOON_SPAN)
        this.farCompose(x, b.y + Math.sin(this.t * 0.12 + b.bob) * 6, z, 1, Quaternion.RotationYawPitchRoll(b.turn, 0, 0), cam)
        P.ball.push(this.m, b.c)
      }
      P.ball.flush()
    }
  }
}

const wrap = (v: number, span: number): number => {
  let x = v
  while (x > span / 2) x -= span
  while (x < -span / 2) x += span
  return x
}

function mulberry(seed: number): () => number {
  let a = seed >>> 0
  return () => {
    a = (a + 0x6d2b79f5) >>> 0
    let t = a
    t = Math.imul(t ^ (t >>> 15), t | 1)
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61)
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296
  }
}
