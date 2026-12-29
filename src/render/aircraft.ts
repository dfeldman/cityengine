/**
 * Aircraft and the birds of the open sky: airliners going over, now and then a helicopter, a light plane, a flock or
 * a lone bird, rarely a launch of hot-air balloons; in San Francisco the float planes' tour loop out of Richardson Bay,
 * LTA's Pathfinder airship off in the distance and big soaring birds circling over Marin (aircraft-models.ts shapes).
 *
 * Owner, 2026-12-11: "a helicopter is a rare sight, even in a major city" — nothing loiters. Every craft but the jets
 * and float planes is an EVENT on its own clock (the *_GAP constants): it comes in, crosses and goes, and is removed.
 * Near a heliport (Paris: Issy-les-Moulineaux) helicopters come BOOST times as often, most to or from the pad.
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
import { airliner, airship, floatPlane, flyingBird, flyingWing, helicopter, hotAirBalloon, LIGHT_PLANE_Y, lightPlane, propeller, rotor } from './aircraft-models.ts'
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

// ---- helicopters: rare, and each one a single pass; none loiters ----
/** s between helicopters (divided by ?aircraft, and run BOOST times faster near a heliport) */
const HELI_GAP: [number, number] = [2400, 4800]
const HELI_FIRST: [number, number] = [300, 2400]
const HELI_MAX = 2
const HELI_ALT: [number, number] = [120, 300]
const HELI_SPEED: [number, number] = [40, 60]
/** a transit's track passes this far from the rider (m); it starts and ends SIGHT from them, inside the far plane */
const HELI_LATERAL: [number, number] = [250, 1000]
const HELI_SIGHT = 1350
/** this share of passes are instead the low pass across the rider's view (FLYBY below) */
const HELI_CLOSE = 0.3
/** heliports: within NEAR of a pad the clock runs BOOST times faster and SHARE of the flights take off or land there */
const HELIPORT_NEAR = 2500
const HELIPORT_BOOST = 4
const HELIPORT_SHARE = 0.7
const HELIPORT_CLIMB = 0.3          // m up per m from the pad
const HELIPORT_SLOW = 350           // within this of the pad it slows toward a hover
const HELI_FLYBY_MISS: [number, number] = [60, 160]  // closest approach to the rider, m
const HELI_FLYBY_AHEAD = 0.95      // the closest point: this share of MISS ahead of the camera ...
const HELI_FLYBY_SIDE = 0.3        // ... and this share off to one side, so the pass crosses the view
const HELI_FLYBY_ALT: [number, number] = [40, 110]   // m above the ground ...
const HELI_FLYBY_ELEV = 0.36       // ... but no higher than this × MISS (≈20° up; the camera sees 29° above level)
/** this share of passes come head-on down the view and over the rider (street canyons hide a crossing pass) */
const HELI_FLYBY_HEADON = 0.4
const HELI_FLYBY_LEG = 900         // it starts and ends this far from the closest point, m
const HELI_FLYBY_SPEED = 45        // m/s
/** the passing helicopter is drawn this much over life size (a 9 m helicopter is small even at 100 m) */
const HELI_FLYBY_SCALE = 1.3
/** a low pass climbs to clear the tallest roof near its track by this (m) */
const HELI_ROOF_CLEAR = 20
/** rotor noise: heard within this of the camera (m), at most this loud (the sfx cues are ~0.1) */
const ROTOR_HEAR = 800
const ROTOR_VOL = 0.16
/** off: the game is played over the rider's own music, no lone ambient sound (2026-11-30); flip when sound becomes an option */
const ROTOR_SOUND = false

// ---- flocks and lone birds: geese in V-formations, loose strings of ducks or pelicans, a gull or two, crossing over ----
const FLOCK_GAP: [number, number] = [45, 110]
const FLOCK_FIRST: [number, number] = [15, 40]
const FLOCK_MISS: [number, number] = [15, 110]
const FLOCK_ALT: [number, number] = [35, 110]     // m above the ground ...
const FLOCK_ELEV = 0.5                             // ... crossing passes no higher than this × MISS
const FLOCK_HEADON = 0.3
const FLOCK_LEG = 650
const FLOCK_ROOF_CLEAR = 12
const FLOCK_MAX = 3                                // flocks in the air at once
const FLOCK_BIRDS = 16                             // birds per flock at most
const FLOCK_SCALE = 1.25                           // a little over life size, like the airliners
const WING_FLAP = 0.65                             // rad either side of level
interface FlockKind { name: string; n: [number, number]; colour: Rgb[]; scale: number; speed: number; flap: number; vee: boolean }
const MALLARDS: FlockKind = { name: 'mallard', n: [3, 7], colour: [[0.45, 0.36, 0.27], [0.5, 0.42, 0.32], [0.3, 0.35, 0.3]], scale: 0.65, speed: 20, flap: 5, vee: false }
const CROWS: FlockKind = { name: 'crow', n: [1, 2], colour: [[0.07, 0.07, 0.08]], scale: 0.55, speed: 12, flap: 3.5, vee: false }
/** kinds are picked evenly from these lists: repeat one to make it commoner */
const FLOCKS: Record<string, FlockKind[]> = {
  'san-francisco': [
    { name: 'canada-goose', n: [7, 15], colour: [[0.42, 0.34, 0.26], [0.46, 0.38, 0.29]], scale: 1.1, speed: 17, flap: 2.8, vee: true },
    MALLARDS, CROWS,
    { name: 'gull', n: [1, 3], colour: [[0.78, 0.8, 0.83], [0.7, 0.72, 0.76]], scale: 0.75, speed: 11, flap: 2.6, vee: false },
    { name: 'gull', n: [1, 2], colour: [[0.78, 0.8, 0.83], [0.7, 0.72, 0.76]], scale: 0.75, speed: 11, flap: 2.6, vee: false },
    { name: 'pelican', n: [3, 8], colour: [[0.42, 0.4, 0.38], [0.48, 0.45, 0.42]], scale: 1.6, speed: 13, flap: 1.4, vee: false },
  ],
  'paris': [
    { name: 'greylag', n: [6, 14], colour: [[0.5, 0.47, 0.42], [0.56, 0.51, 0.45]], scale: 1.1, speed: 16, flap: 2.8, vee: true },
    MALLARDS, CROWS,
    { name: 'gull', n: [1, 3], colour: [[0.8, 0.81, 0.83]], scale: 0.6, speed: 11, flap: 3, vee: false },
    { name: 'pigeon', n: [1, 5], colour: [[0.45, 0.48, 0.55], [0.52, 0.54, 0.6]], scale: 0.5, speed: 17, flap: 6, vee: false },
    { name: 'pigeon', n: [1, 3], colour: [[0.45, 0.48, 0.55], [0.52, 0.54, 0.6]], scale: 0.5, speed: 17, flap: 6, vee: false },
    // swifts (martinets): screaming bands racing round the roofs on summer evenings
    { name: 'swift', n: [4, 12], colour: [[0.12, 0.11, 0.11], [0.16, 0.14, 0.13]], scale: 0.45, speed: 24, flap: 7, vee: false },
    { name: 'heron', n: [1, 1], colour: [[0.55, 0.57, 0.6]], scale: 1.4, speed: 11, flap: 1.6, vee: false },
  ],
}

// ---- soaring birds: big black birds circling a thermal (SF: over Marin only, the owner's condors) ----
const SOAR_GAP: [number, number] = [120, 300]
const SOAR_FIRST: [number, number] = [10, 40]
const SOAR_MAX = 2                                 // thermals at once
const SOAR_BIRDS: [number, number] = [1, 4]
const SOAR_ALT: [number, number] = [50, 200]       // m above the ground at the thermal
const SOAR_R: [number, number] = [30, 75]          // circle radius, m
const SOAR_DIST: [number, number] = [120, 550]     // the thermal from the rider, in the view's forward half
const SOAR_LIFE: [number, number] = [100, 260]     // s circling, then the thermal drifts off ...
const SOAR_LEAVE = 14                              // ... at this m/s, removed after
const SOAR_LEAVE_T = 70                            // this many s more
const SOAR_SCALE = 2.1                             // × FLOCK_SCALE × the goose model ≈ a condor's 2.9 m span
const SOAR_COLOUR: Rgb[] = [[0.07, 0.07, 0.08], [0.1, 0.09, 0.09]]

const ROTOR_SPIN = 28        // rad/s
const ROTOR_Y = 2.95

// ---- float planes ----
const SEA_CRUISE = 48        // m/s in the air
const SEA_TAXI = 9           // on the water
/** above this height over the water a float plane is at cruise speed; below, slowing to taxi */
const SEA_FLARE = 45
const PROP_SPIN = 60
const PROP_Z = 4.25, PROP_Y = 2.3

// ---- light planes: a small single prop crossing high now and then ----
const PROP_GAP: [number, number] = [420, 900]
const PROP_FIRST: [number, number] = [60, 400]
const PROP_MAX = 2
const PROP_SPEED: [number, number] = [50, 65]
const PROP_LATERAL: [number, number] = [150, 1800]
const PROP_HALF = 4000
const PROP_SCALE = 1.6
const LIGHT_PROP_Z = 4.25 * 0.78

// ---- hot-air balloons: rare, but a launch is a sight — one to three go up together, drift, come down ----
const BALLOON_GAP: [number, number] = [3000, 6000]
const BALLOON_FIRST: [number, number] = [120, 2400]
const BALLOON_MAX = 4
const BALLOON_GROUP: [number, number] = [1, 3.6]
const BALLOON_LAUNCH: [number, number] = [450, 1100]   // m from the rider, within ±LAUNCH_ARC of the view
const BALLOON_LAUNCH_ARC = 1.0                         // rad
const BALLOON_ALT: [number, number] = [180, 480]       // m over the launch site
const BALLOON_CLIMB = 1.6                              // m/s, up; down at 0.7 of it
const BALLOON_FLIGHT: [number, number] = [420, 900]   // s before it starts down
const BALLOON_GONE = 4000                              // further than this from the rider, removed
const WIND: [number, number] = [1.6, -0.9]     // m/s, x and z (a westerly off the ocean, a little south)

// ---- an airship off in the distance (SF: LTA Research's Pathfinder 1 out of Moffett Field) ----
const AIRSHIP_GAP: [number, number] = [240, 900]       // s with none up, between passes
const AIRSHIP_FIRST: [number, number] = [5, 240]
const AIRSHIP_LATERAL: [number, number] = [2500, 6000]
const AIRSHIP_HALF = 7000
const AIRSHIP_ALT: [number, number] = [300, 550]
const AIRSHIP_SPEED: [number, number] = [12, 18]

interface Region {
  /** headings (degrees from north, clockwise) flights are on, weighted by repetition */
  jetHeadings: number[]
  jetAlt: [number, number]
  jetLiveries: Rgb[]
  heliLiveries: Rgb[]
  /** [lat, lon, metres over the water] — a loop; 0 is on the water */
  seaRoute?: [number, number, number][]
  seaPlanes?: number
  seaLiveries?: Rgb[]
  balloonLiveries: Rgb[]
  /** light planes' height (m) and how often they come (× the PROP_GAP rate) */
  propAlt: [number, number]
  propRate: number
  propLiveries: Rgb[]
  /** [lat, lon] of heliport pads */
  heliports?: [number, number][]
  airship?: boolean
  /** [lat, lon, radius m]: where the soaring birds circle */
  soarZones?: [number, number, number][]
}

const REGIONS: Record<string, Region> = {
  'san-francisco': {
    // SFO arrivals down the bay (SE), departures out over the Pacific (NW / W), Oakland traffic east–west
    jetHeadings: [150, 150, 330, 290, 100, 270],
    jetAlt: [500, 1400],
    jetLiveries: [[0.08, 0.2, 0.48], [0.05, 0.12, 0.26], [0.85, 0.32, 0.08], [0.6, 0.08, 0.12], [0.1, 0.45, 0.55]],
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
    balloonLiveries: [[0.85, 0.12, 0.12], [0.12, 0.32, 0.75], [0.15, 0.6, 0.25], [0.5, 0.15, 0.6], [0.95, 0.45, 0.05]],
    propAlt: [300, 650],
    propRate: 1,
    propLiveries: [[0.72, 0.1, 0.1], [0.1, 0.25, 0.6], [0.95, 0.7, 0.1], [0.2, 0.45, 0.3]],
    airship: true,
    // the Marin Headlands, Sausalito and Mill Valley up to Mount Tamalpais
    soarZones: [[37.835, -122.495, 3500], [37.865, -122.51, 3500], [37.9, -122.56, 5000]],
  },
  'paris': {
    // CDG and Orly traffic, mostly east–west; Paris itself is overflown high (the 2000 m floor)
    jetHeadings: [85, 85, 265, 265, 200, 20],
    jetAlt: [1500, 2600],
    jetLiveries: [[0.06, 0.1, 0.34], [1.0, 0.42, 0.04], [0.06, 0.1, 0.34], [0.55, 0.06, 0.14], [0.1, 0.35, 0.6]],
    // Gendarmerie blue, Sécurité civile red, SAMU yellow, a dark private one
    heliLiveries: [[0.1, 0.16, 0.42], [0.82, 0.12, 0.08], [0.95, 0.78, 0.08], [0.15, 0.15, 0.17]],
    balloonLiveries: [[0.1, 0.22, 0.6], [0.85, 0.1, 0.12], [0.95, 0.8, 0.15], [0.2, 0.55, 0.3]],
    // light aircraft keep high over Paris (the 2000 m floor is for the city; these are crossing its edge)
    propAlt: [700, 1200],
    propRate: 0.6,
    propLiveries: [[0.1, 0.2, 0.55], [0.75, 0.1, 0.1], [0.15, 0.15, 0.17]],
    // Héliport de Paris – Issy-les-Moulineaux, by the ministry of defence at Balard (OSM way 14036409)
    heliports: [[48.83315, 2.27322]],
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
/** a straight pass from (x, z) along (dx, dz) for `left` m; `pad` takes off from or lands on a heliport */
interface Heli { x: number; z: number; y: number; dx: number; dz: number; speed: number; left: number; c: Rgb; spin: number; scale: number; pad?: Pad }
interface Pad { x: number; z: number; g: number }
interface Prop { x: number; z: number; y: number; h: number; speed: number; left: number; c: Rgb; spin: number }
interface Sea { s: number; c: Rgb; spin: number }
/** `up` m over its launch ground `base`, climbing to `alt`; `flight` s before it comes down; waits `delay` s first */
interface Ball { x: number; z: number; base: number; up: number; alt: number; flight: number; delay: number; bob: number; turn: number; c: Rgb }
interface Flock { x: number; z: number; y: number; h: number; left: number; kind: FlockKind; birds: { dx: number; dz: number; dy: number; ph: number; c: Rgb }[] }
interface Soar { x: number; z: number; y: number; life: number; lh: number; birds: { r: number; a: number; w: number; dy: number; c: Rgb }[] }

type PoolName = 'jet' | 'heli' | 'rotor' | 'sea' | 'prop' | 'light' | 'lprop' | 'ship' | 'ball' | 'bird' | 'wingR' | 'wingL'
export type SkyEvent = 'heli' | 'heli-close' | 'heliport' | 'light' | 'balloon' | 'airship' | 'flock' | 'soar'

export class Aircraft {
  private readonly r: () => number
  private readonly reg: Region
  private readonly busy: number
  private jets: Jet[] = []
  private jetClock: number
  private heliClock: number
  private propClock: number
  private ballClock: number
  private shipClock: number
  private flockClock: number
  private soarClock: number
  private flocks: Flock[] = []
  private soars: Soar[] = []
  private soundClock = 0
  private helis: Heli[] = []
  private props: Prop[] = []
  private ship: Jet | null = null
  private readonly sea: Sea[] = []
  private readonly route: { x: number; z: number; a: number; s: number }[] = []
  private routeLen = 0
  private balls: Ball[] = []
  private readonly pads: Pad[] = []
  private readonly soarZones: { x: number; z: number; r: number }[] = []
  private readonly pools: Record<PoolName, Pool | null>
  private readonly kinds: FlockKind[]
  private t = 0
  private lastAt = { x: 0, z: 0 }
  private readonly m = new Matrix()
  private readonly m2 = new Matrix()

  constructor(private readonly scene: Scene, region: string, origin: { lat: number; lon: number },
              private readonly surfaceAt: (x: number, z: number) => number, busy = 1,
              private readonly roofAt?: (x: number, z: number, r: number) => number) {
    this.reg = REGIONS[region] ?? REGIONS['san-francisco']
    this.busy = Math.max(0.1, busy)
    // a fresh sky each ride (a fixed seed put the one helicopter at the same minute of every ride); ?aircraftSeed= pins it
    const seed = Number(new URLSearchParams(location.search).get('aircraftSeed')) || Math.floor(Math.random() * 2 ** 31)
    this.r = mulberry(20261127 ^ seed)
    const near = cartoonMaterial(scene, 'cartoonAircraftNear')
    near.setFloat('fogDensity', NEAR_FOG)
    near.metadata = { ownFog: true }
    const far = cartoonMaterial(scene, 'cartoonAircraftFar')
    far.setFloat('fogDensity', FAR_FOG)
    far.metadata = { ownFog: true }
    const reg = this.reg
    const n = (k: number): number => Math.max(1, Math.ceil(k * this.busy))
    const nS = Math.round((reg.seaPlanes ?? 0) * Math.min(this.busy, 3))
    const nBird = FLOCK_MAX * FLOCK_BIRDS + (reg.soarZones ? SOAR_MAX * SOAR_BIRDS[1] : 0)
    this.pools = {
      jet: new Pool(scene, 'aircraft:jet', airliner, far, 0, n(JET_MAX)),
      heli: new Pool(scene, 'aircraft:heli', helicopter, near, 3, n(HELI_MAX)),
      rotor: new Pool(scene, 'aircraft:rotor', (mb) => rotor(mb), near, 3, n(HELI_MAX)),
      sea: nS && reg.seaRoute ? new Pool(scene, 'aircraft:sea', floatPlane, near, 3, nS) : null,
      prop: nS && reg.seaRoute ? new Pool(scene, 'aircraft:prop', propeller, near, 3, nS) : null,
      light: new Pool(scene, 'aircraft:light', lightPlane, far, 0, n(PROP_MAX)),
      lprop: new Pool(scene, 'aircraft:lprop', propeller, far, 0, n(PROP_MAX)),
      ship: reg.airship ? new Pool(scene, 'aircraft:airship', airship, far, 0, 1) : null,
      ball: new Pool(scene, 'aircraft:balloon', (mb) => hotAirBalloon(mb), far, 0, n(BALLOON_MAX)),
      bird: new Pool(scene, 'aircraft:bird', flyingBird, near, 3, nBird),
      wingR: new Pool(scene, 'aircraft:wingR', (mb) => flyingWing(mb, 1), near, 3, nBird),
      wingL: new Pool(scene, 'aircraft:wingL', (mb) => flyingWing(mb, -1), near, 3, nBird),
    }
    this.jetClock = 2 + this.r() * 6
    this.heliClock = this.range(HELI_FIRST)
    this.propClock = this.range(PROP_FIRST)
    this.ballClock = this.range(BALLOON_FIRST)
    this.shipClock = this.range(AIRSHIP_FIRST)
    this.flockClock = this.range(FLOCK_FIRST)
    this.soarClock = this.range(SOAR_FIRST)
    this.kinds = FLOCKS[region] ?? FLOCKS['san-francisco']

    const proj = new Projection(origin)
    for (const [lat, lon] of reg.heliports ?? []) {
      const q = proj.toLocal({ lat, lon })
      this.pads.push({ x: q.x, z: q.z, g: this.surfaceAt(q.x, q.z) })
    }
    for (const [lat, lon, r] of reg.soarZones ?? []) {
      const q = proj.toLocal({ lat, lon })
      this.soarZones.push({ x: q.x, z: q.z, r })
    }
    if (reg.seaRoute && nS) {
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

  /** the camera's forward direction on the ground */
  private forward(): { fx: number; fz: number } {
    const cam = this.scene.activeCamera
    const f = cam ? cam.getDirection(Vector3.Forward()) : new Vector3(0, 0, 1)
    const l = Math.hypot(f.x, f.z) || 1
    return { fx: f.x / l, fz: f.z / l }
  }

  /** a straight track at `off` m to one side of the rider on a random bearing, its ends `half` m either way */
  private crossing(at: { x: number; z: number }, off: number, half: number): { x: number; z: number; dx: number; dz: number } {
    const a = this.r() * Math.PI * 2, dx = Math.sin(a), dz = Math.cos(a)
    const side = this.r() < 0.5 ? -1 : 1
    return { x: at.x + dz * off * side - dx * half, z: at.z - dx * off * side - dz * half, dx, dz }
  }

  private nearPad(at: { x: number; z: number }): Pad | null {
    for (const p of this.pads) if (Math.hypot(p.x - at.x, p.z - at.z) < HELIPORT_NEAR) return p
    return null
  }

  private inSoarZone(at: { x: number; z: number }): boolean {
    return this.soarZones.some((z) => Math.hypot(z.x - at.x, z.z - at.z) < z.r)
  }

  /** start one event now, near the rider (the clocks call this; so can shots: `__aircraft.spawn('balloon')`) */
  spawn(kind: SkyEvent, at = this.lastAt): void {
    const reg = this.reg
    if (kind === 'heli' || kind === 'heli-close' || kind === 'heliport') {
      if (this.helis.length >= this.pools.heli!.max) return
      const base = { c: this.pick(reg.heliLiveries), spin: this.r() * 6, scale: 1 }
      const pad = kind === 'heliport' ? this.pads[0] ?? null : null
      if (pad) {
        // off the pad (or onto it) on a random bearing, the far end out of the rider's sight
        const a = this.r() * Math.PI * 2, out = this.r() < 0.5
        const L = HELI_SIGHT + Math.hypot(pad.x - at.x, pad.z - at.z)
        const ex = pad.x + Math.sin(a) * L, ez = pad.z + Math.cos(a) * L
        const [sx, sz] = out ? [pad.x, pad.z] : [ex, ez]
        this.helis.push({ ...base, x: sx, z: sz, dx: out ? Math.sin(a) : -Math.sin(a), dz: out ? Math.cos(a) : -Math.cos(a),
          y: pad.g + this.range(HELI_ALT), speed: this.range(HELI_SPEED), left: L, pad })
      } else if (kind === 'heli-close') {
        const miss = this.range(HELI_FLYBY_MISS)
        const { px, pz, dx, dz, headOn } = this.planPass(at, miss, HELI_FLYBY_HEADON)
        const alt = headOn ? this.range(HELI_FLYBY_ALT) : Math.max(HELI_FLYBY_ALT[0], Math.min(this.range(HELI_FLYBY_ALT), miss * HELI_FLYBY_ELEV))
        const y = Math.max(this.surfaceAt(px, pz) + alt, this.roofFloor(px, pz, dx, dz, 400) + HELI_ROOF_CLEAR)
        this.helis.push({ ...base, x: px - dx * HELI_FLYBY_LEG, z: pz - dz * HELI_FLYBY_LEG, dx, dz, y, speed: HELI_FLYBY_SPEED,
          left: 2 * HELI_FLYBY_LEG, scale: HELI_FLYBY_SCALE })
      } else {
        const off = this.range(HELI_LATERAL), half = Math.sqrt(HELI_SIGHT ** 2 - off ** 2)
        const k = this.crossing(at, off, half)
        this.helis.push({ ...base, ...k, y: this.surfaceAt(at.x, at.z) + this.range(HELI_ALT), speed: this.range(HELI_SPEED), left: 2 * half })
      }
    } else if (kind === 'light') {
      if (this.props.length >= this.pools.light!.max) return
      const k = this.crossing(at, this.range(PROP_LATERAL), PROP_HALF)
      this.props.push({ x: k.x, z: k.z, h: Math.atan2(k.dx, k.dz), y: this.range(reg.propAlt), speed: this.range(PROP_SPEED),
        left: 2 * PROP_HALF, c: this.pick(reg.propLiveries), spin: 0 })
    } else if (kind === 'balloon') {
      // a launch: one to three go up from a field ahead, a little apart and a minute or two between them
      const { fx, fz } = this.forward()
      const a = Math.atan2(fx, fz) + (this.r() * 2 - 1) * BALLOON_LAUNCH_ARC, d = this.range(BALLOON_LAUNCH)
      const cx = at.x + Math.sin(a) * d, cz = at.z + Math.cos(a) * d
      const n = Math.floor(this.range(BALLOON_GROUP))
      for (let i = 0; i < n && this.balls.length < this.pools.ball!.max; i++) {
        const x = cx + (this.r() - 0.5) * 160, z = cz + (this.r() - 0.5) * 160
        this.balls.push({ x, z, base: this.surfaceAt(x, z), up: 0, alt: this.range(BALLOON_ALT), flight: this.range(BALLOON_FLIGHT),
          delay: i * (40 + this.r() * 80), bob: this.r() * 6, turn: this.r() * 6, c: this.pick(reg.balloonLiveries) })
      }
    } else if (kind === 'airship') {
      if (!this.pools.ship || this.ship) return
      const k = this.crossing(at, this.range(AIRSHIP_LATERAL), AIRSHIP_HALF)
      this.ship = { x: k.x, z: k.z, h: Math.atan2(k.dx, k.dz), y: this.range(AIRSHIP_ALT), speed: this.range(AIRSHIP_SPEED),
        left: 2 * AIRSHIP_HALF, c: [0.15, 0.2, 0.32] }
    } else if (kind === 'flock') {
      if (this.flocks.length < FLOCK_MAX) this.startFlock(at)
    } else if (kind === 'soar') {
      if (this.soars.length >= SOAR_MAX) return
      const { fx, fz } = this.forward()
      const a = Math.atan2(fx, fz) + (this.r() * 2 - 1) * 1.2, d = this.range(SOAR_DIST)
      const x = at.x + Math.sin(a) * d, z = at.z + Math.cos(a) * d
      const y = Math.max(this.surfaceAt(x, z) + this.range(SOAR_ALT), (this.roofAt?.(x, z, 80) ?? -Infinity) + 30)
      const n = Math.floor(this.range(SOAR_BIRDS)), dir = this.r() < 0.5 ? -1 : 1
      const birds: Soar['birds'] = []
      for (let i = 0; i < n; i++) {
        const r = this.range(SOAR_R)
        birds.push({ r, a: this.r() * 6.3, w: dir * (9 + this.r() * 3) / r, dy: (this.r() - 0.5) * 30, c: this.pick(SOAR_COLOUR) })
      }
      this.soars.push({ x, z, y, life: this.range(SOAR_LIFE), lh: this.r() * 6.3, birds })
    }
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
    for (const p of this.props) out.push({ kind: 'light', x: p.x, y: p.y, z: p.z })
    if (this.ship) out.push({ kind: 'airship', x: this.ship.x, y: this.ship.y, z: this.ship.z })
    for (const s of this.sea) { const p = this.along(s.s); out.push({ kind: 'sea', x: p.x, y: p.a + this.waterAt(p.x, p.z), z: p.z }) }
    for (const b of this.balls) if (b.delay <= 0) out.push({ kind: 'balloon', x: b.x, y: b.base + b.up, z: b.z })
    for (const f of this.flocks) out.push({ kind: f.kind.name, x: f.x, y: f.y, z: f.z })
    for (const f of this.soars) out.push({ kind: 'soar', x: f.x, y: f.y, z: f.z })
    return out
  }

  /** `at` is the rider: the traffic is laid out round them */
  update(dt: number, at: { x: number; z: number }): void {
    dt = Math.min(dt, 0.25)
    this.t += dt
    const cam = this.scene.activeCamera?.globalPosition ?? new Vector3(at.x, 2, at.z)
    const P = this.pools
    this.lastAt = { x: at.x, z: at.z }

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

    // helicopters: one now and then, crossing; near a heliport the clock runs faster and most use the pad
    const pad = this.nearPad(at)
    this.heliClock -= dt * (pad ? HELIPORT_BOOST : 1)
    if (this.heliClock <= 0) {
      this.heliClock = this.range(HELI_GAP) / this.busy
      this.spawn(pad && this.r() < HELIPORT_SHARE ? 'heliport' : this.r() < HELI_CLOSE ? 'heli-close' : 'heli', at)
    }
    this.helis = this.helis.filter((h) => h.left > 0)
    if (P.heli && P.rotor) {
      for (const h of this.helis) {
        const dp = h.pad ? Math.hypot(h.x - h.pad.x, h.z - h.pad.z) : Infinity
        const v = h.speed * Math.min(1, 0.15 + dp / HELIPORT_SLOW)
        h.x += h.dx * v * dt; h.z += h.dz * v * dt; h.left -= v * dt
        const ground = this.surfaceAt(h.x, h.z)
        let y = Math.max(h.y, ground + 60)
        if (h.pad) y = Math.max(ground + 1, Math.min(y, h.pad.g + 1 + dp * HELIPORT_CLIMB))
        y += Math.sin(this.t * 0.9 + h.spin) * 0.4
        const pitch = 0.12 * v / h.speed, k = h.scale
        Matrix.ComposeToRef(new Vector3(k, k, k), Quaternion.RotationYawPitchRoll(Math.atan2(h.dx, h.dz), pitch, 0), new Vector3(h.x, y, h.z), this.m)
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

    // flocks and lone birds: a pass every FLOCK_GAP seconds, wings flapping
    this.flockClock -= dt
    if (this.flockClock <= 0) {
      this.flockClock = this.range(FLOCK_GAP) / this.busy
      this.spawn('flock', at)
    }
    // soaring birds over their zones: a thermal now and then, circled a while, then left for the next
    if (this.soarZones.length) {
      this.soarClock -= dt
      if (this.soarClock <= 0) {
        this.soarClock = this.range(SOAR_GAP) / this.busy
        if (this.inSoarZone(at)) this.spawn('soar', at)
      }
    }
    this.soars = this.soars.filter((f) => f.life > -SOAR_LEAVE_T)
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
      for (const f of this.soars) {
        f.life -= dt
        if (f.life < 0) { f.x += Math.sin(f.lh) * SOAR_LEAVE * dt; f.z += Math.cos(f.lh) * SOAR_LEAVE * dt }
        const sz = SOAR_SCALE * FLOCK_SCALE
        for (const b of f.birds) {
          b.a += b.w * dt
          const x = f.x + Math.sin(b.a) * b.r, z = f.z + Math.cos(b.a) * b.r
          const h = b.a + Math.sign(b.w) * Math.PI / 2
          const glide = Math.max(0, Math.sin(this.t * 0.37 + b.r)) ** 8     // now and then a few slow beats
          const flap = Math.sin(this.t * 1.6 * Math.PI * 2 + b.r) * glide
          Matrix.ComposeToRef(new Vector3(sz, sz, sz), Quaternion.RotationYawPitchRoll(h, 0, -Math.sign(b.w) * 0.35), new Vector3(x, f.y + b.dy, z), this.m)
          P.bird.push(this.m, b.c)
          for (const [pool, s] of [[P.wingR, 1], [P.wingL, -1]] as const) {
            Matrix.RotationZToRef(s * (0.12 + WING_FLAP * flap), this.m2)          // held in a shallow V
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

    // light planes: straight high passes now and then
    this.propClock -= dt * this.reg.propRate
    if (this.propClock <= 0) {
      this.propClock = this.range(PROP_GAP) / this.busy
      this.spawn('light', at)
    }
    this.props = this.props.filter((p) => p.left > 0)
    if (P.light && P.lprop) {
      for (const p of this.props) {
        const d = p.speed * dt
        p.x += Math.sin(p.h) * d; p.z += Math.cos(p.h) * d; p.left -= d
        this.farCompose(p.x, p.y, p.z, PROP_SCALE, Quaternion.RotationYawPitchRoll(p.h, 0, 0), cam)
        P.light.push(this.m, p.c)
        p.spin += PROP_SPIN * dt
        Matrix.RotationZToRef(p.spin, this.m2)
        this.m2.setTranslationFromFloats(0, LIGHT_PLANE_Y, LIGHT_PROP_Z + 0.2)
        this.m2.multiplyToRef(this.m, this.m2)
        P.lprop.push(this.m2, p.c)
      }
      P.light.flush(); P.lprop.flush()
    }

    // the airship: a slow pass far off; the next comes a while after it is gone
    if (P.ship) {
      if (!this.ship) {
        this.shipClock -= dt
        if (this.shipClock <= 0) { this.shipClock = this.range(AIRSHIP_GAP) / this.busy; this.spawn('airship', at) }
      }
      const a = this.ship
      if (a) {
        const d = a.speed * dt
        a.x += Math.sin(a.h) * d; a.z += Math.cos(a.h) * d; a.left -= d
        this.farCompose(a.x, a.y, a.z, 1, Quaternion.RotationYawPitchRoll(a.h, 0, 0), cam)
        P.ship.push(this.m, a.c)
        if (a.left <= 0) this.ship = null
      }
      P.ship.flush()
    }

    // hot-air balloons: a launch now and then; up, downwind a while, down again, gone
    this.ballClock -= dt
    if (this.ballClock <= 0) {
      this.ballClock = this.range(BALLOON_GAP) / this.busy
      this.spawn('balloon', at)
    }
    this.balls = this.balls.filter((b) => !(b.flight <= 0 && b.up <= 0) && Math.hypot(b.x - at.x, b.z - at.z) < BALLOON_GONE)
    if (P.ball) {
      for (const b of this.balls) {
        if (b.delay > 0) { b.delay -= dt; continue }
        b.flight -= dt
        if (b.flight > 0) b.up = Math.min(b.alt, b.up + BALLOON_CLIMB * dt)
        else b.up -= BALLOON_CLIMB * 0.7 * dt
        const drift = Math.min(1, b.up / 40)                                   // the wind takes it once it is up
        b.x += WIND[0] * dt * drift; b.z += WIND[1] * dt * drift; b.turn += dt * 0.05
        const y = b.base + Math.max(0, b.up) + (b.up > 30 ? Math.sin(this.t * 0.12 + b.bob) * 6 : 0)
        this.farCompose(b.x, y, b.z, 1, Quaternion.RotationYawPitchRoll(b.turn, 0, 0), cam)
        P.ball.push(this.m, b.c)
      }
      P.ball.flush()
    }
  }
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
