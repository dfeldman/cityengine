/**
 * The street's cars and buses, drawn by carkit (~/dandyhorse/libs/carkit, its INTEGRATION.md): procedural vehicles
 * of many shapes and liveries, thin-instanced by shape, posed on the hill under all four tyres, with brake lamps,
 * indicators and headlamps. They replace the two stand-in models of render/models.ts (`car`, `bus`), which stood
 * level on every slope — nose dug in going up, tail floating.
 *
 * One carkit `Car` per traffic `Vehicle.id`, its shape picked once from the id so a vehicle never changes; the
 * traffic sim keeps deciding everything, this only draws it. `?without=carkit` puts the old models back.
 *
 * Trains, streetcars and cable cars are not carkit's: render/life.ts and rolling-stock.ts still draw those.
 */
import { keepGeometry } from './keep-geometry.ts'
import type { Mesh } from '@babylonjs/core/Meshes/mesh'
import { Matrix, Quaternion, Vector3 } from '@babylonjs/core/Maths/math.vector'
import type { Scene } from '@babylonjs/core/scene'
import { Fleet, randomSpec, slopePose, steerForCurvature, type Archetype, type Car, type CarSpec, type Livery } from 'carkit'
import { DAYLIGHT, NIGHT } from './facade-material.ts'
import type { Vehicle } from '../sim/traffic.ts'
import { TwoWheelers } from './two-wheelers.ts'

/**
 * The city's mix of shapes, by weight (after carkit's demo): mostly sedans, hatchbacks and SUVs, a few vans and
 * trucks, the odd taxi and police car. Buses come from the traffic sim as buses.
 */
/**
 * A region's own traffic (render/region-kits.ts `cars`; Paris: render/paris/cars.ts): what the street's cars are and in
 * what shares, how a livery is painted there (a Paris taxi is any dark or pale saloon with its roof sign, not yellow),
 * and its buses. Absent: San Francisco's, below.
 */
export interface CarKit {
  mix: [Archetype, number, Livery][]
  /** repaint a spec dressed in `livery` the region's way, `h` the car's own hash */
  dress?: (spec: CarSpec, livery: Livery, h: number) => CarSpec
  bus?: (seed: number) => CarSpec
}

const MIX: [Archetype, number, Livery][] = [
  ['sedan', 22, 'none'], ['hatchback', 18, 'none'], ['suv', 18, 'none'], ['coupe', 4, 'none'], ['convertible', 3, 'none'], ['smart', 1, 'none'], ['minivan', 7, 'none'],
  ['pickup', 6, 'none'], ['van', 7, 'none'], ['boxtruck', 2, 'none'], ['truckus', 2, 'none'], ['truckus', 1, 'delivery'],
  ['stepvan', 2, 'delivery'], ['sedan', 6, 'taxi'], ['minivan', 2, 'taxi'],
  ['sedan', 1, 'police'], ['suv', 1, 'police'], ['boxambulance', 1, 'ambulance'], ['firetruck', 1, 'fire'],
  ['postvan', 2, 'mail'], ['boxtruck', 2, 'delivery'],
]

/**
 * A trade truck's lettering and its two colours, cab and box (the lettering is painted in the cab's colour). The text
 * is picked from the seed and one bit of the hash, so a region's trades cost at most two shapes per seed.
 */
export const TRADE_COLOURS: [[number, number, number], [number, number, number]][] = [
  [[0.1, 0.1, 0.11], [0.95, 0.85, 0.6]], [[0.75, 0.08, 0.06], [0.2, 0.45, 0.8]], [[0.1, 0.25, 0.55], [0.96, 0.96, 0.94]],
  [[0.9, 0.45, 0.05], [0.12, 0.3, 0.18]], [[0.95, 0.95, 0.94], [0.7, 0.1, 0.12]], [[0.1, 0.4, 0.25], [0.97, 0.9, 0.55]],
]
export function tradeDress(trades: readonly string[]): (spec: CarSpec, h: number) => CarSpec {
  return (spec, h) => {
    const [cab, box] = TRADE_COLOURS[(h >>> 14) % TRADE_COLOURS.length]
    return { ...spec, text: trades[(spec.seed + ((h >>> 10) & 1) * SEEDS) % trades.length], paint: [...cab], paint2: [...box] }
  }
}
const SF_TRADE = tradeDress(['BREAD', 'FISH', 'MILK', 'PIZZA', 'FLOWERS', 'PRODUCE', 'MOVING', 'ICE CREAM'])
/** San Francisco's dress: trade trucks lettered in English (the other liveries are carkit's own) */
const SF_DRESS = (spec: CarSpec, livery: Livery, h: number): CarSpec => (livery === 'delivery' ? SF_TRADE(spec, h) : spec)
/** shapes only ever parked: an open convertible would show its empty seats on the move */
const PARKED_ONLY = new Set<Archetype>(['convertible'])
/** shapes never in a car park or a kerb bay */
const NOT_PARKED = new Set<Archetype>(['boxtruck', 'truckus', 'trucheu', 'stepvan', 'firetruck', 'boxambulance', 'bus', 'schoolbus'])

/** what parked cars are painted: mostly white, grey, silver and black, as a real car park is, and the odd colour */
const PARKED_PAINT: [number, number, number][] = [
  [0.92, 0.92, 0.9], [0.92, 0.92, 0.9], [0.6, 0.61, 0.62], [0.72, 0.73, 0.75], [0.12, 0.12, 0.13], [0.12, 0.12, 0.13],
  [0.35, 0.36, 0.38], [0.55, 0.1, 0.1], [0.15, 0.22, 0.42], [0.7, 0.7, 0.66], [0.3, 0.33, 0.3],
]
/** metres a wheel may stand above or below the car's centreline: the most a car on a street rolls */
const ROLL = 0.08
/** how far a car on a street's profile may be lifted toward a higher surface drawn there, and how much of that may differ front to back */
const LIFT = 0.35
const PITCH_LIFT = 0.12
/** seeds per archetype: each is a different shape, i.e. a draw call; four keeps the street at ~45 */
const SEEDS = 4

/** a well-mixed hash of the id, so neighbouring ids are not neighbouring shapes */
const hash = (n: number): number => {
  let h = (n ^ 0x9e3779b9) >>> 0
  h = Math.imul(h ^ (h >>> 16), 0x85ebca6b) >>> 0
  h = Math.imul(h ^ (h >>> 13), 0xc2b2ae35) >>> 0
  return (h ^ (h >>> 16)) >>> 0
}

// ---- far cars (2026-12-08, docs/PERF-PLAN.md phase 3) ----
/*
 * Every carkit shape with a car in it is a draw call per pass (its meshes are always active), and with four seeds per
 * archetype, the liveries, the buses and the parked cars that was ~40–80 draws. Beyond FAR_M from the camera a car is
 * hidden in carkit (`Car.visible`, so its shape and wheels drop out once no near car shares it) and drawn instead as
 * render/life.ts's one-mesh stand-in, a saloon or a box scaled to the car and painted its colour: two draws for every
 * far car in the city. From a bike at 70 m the difference is a few pixels.
 */
/** metres from the camera beyond which a car is a stand-in; Infinity puts carkit everywhere, as before. `?carfar=N` overrides */
const FAR_M = 70
/** …after dark: the stand-ins have no lamps, and headlamps are what is seen of a car at night */
const FAR_M_NIGHT = 140
/** metres either side of FAR_M before a car changes over, so one on the line does not flicker */
const FAR_HYST = 8
/** a far car's full ground pose (carkit `place`: ~10 ground samples, closures) every this many frames, staggered by id; between, it slides along its last pitch */
const FAR_POSE_EVERY = 4
/** taller than this (m) and the stand-in is the box (life.ts's bus model), not the saloon */
const BOX_HEIGHT = 1.95
/** the stand-ins' own size, width, height, length (render/models.ts `car` and `bus`), to scale each to its car */
const STAND_CAR: [number, number, number] = [1.72, 1.24, 4.2]
const STAND_BOX: [number, number, number] = [2.56, 3.12, 11.2]
/** beyond this from the camera no blob shadow is laid under a moving car (or a parked one: life.ts) */
export const BLOB_M = 150

/** life.ts draws a far car: `m` its stand-in's matrix, `box` the bus box (else the saloon), `paint` its colour; false when its pool is full */
export type FarDraw = (m: Matrix, box: boolean, paint: readonly number[]) => boolean

interface Parked { car: Car; far: boolean; box: boolean; m: Matrix | null }

interface Track {
  car: Car; x: number; z: number; heading: number; y?: number; grade: number; seen: number
  /** drawn as a stand-in (`FAR_M`), and the frame its ground pose was last worked out (−1: never) */
  far: boolean; placed: number
  /** where it is DRAWN while turning round (see `update`): eased toward the sim's pose, null when they agree */
  shown?: { x: number; z: number; heading: number } | null
}

/**
 * TURNING ROUND (BUGS.md #250: the soak's last jumps were cars turning round at a dead end — 180° in one step while
 * standing, and across to the other lane). The sim may do that in an instant; the street must not. A standing or
 * crawling car whose pose jumps is drawn swinging round to it, at these rates.
 */
const TURN_RATE = Math.PI          // rad/s: half a turn in a second
const SLIDE_RATE = 4               // m/s across

export class StreetFleet {
  readonly fleet: Fleet
  private readonly tracks = new Map<number, Track>()
  private frame = 0
  /** the probes' view (tools/probe-cars.ts): this frame's worst pitch beyond the car's own street slope, and where */
  readonly worst = { excess: 0, x: 0, z: 0, slope: 0, pitch: 0, n: 0 }
  private lookNight = -1

  private readonly kit: CarKit
  /** the kick scooters, vespas and motorcycles among the traffic (`Vehicle.ride`): drawn there, not by carkit */
  readonly two: TwoWheelers
  private readonly rides: Vehicle[] = []
  private readonly scene: Scene
  /** `?carfar=N`: FAR_M (and FAR_M_NIGHT) for this run */
  private readonly farOverride: number | null
  /** the probes' view of what the cars draw this frame (globalThis.__fleetDraws): shapes with a car in view, near and far cars */
  readonly draws = { shapes: 0, near: 0, far: 0, parkedNear: 0, parkedFar: 0 }
  private readonly shapesSeen = new Set<string>()
  // scratch (no allocation per car per frame)
  private readonly sm = new Matrix()
  private readonly sq = new Quaternion()
  private readonly ss = new Vector3()
  private readonly sp = new Vector3()
  private readonly sat = { x: 0, z: 0 }

  constructor(scene: Scene, kit?: CarKit) {
    this.scene = scene
    const q = typeof location !== 'undefined' ? new URLSearchParams(location.search).get('carfar') : null
    this.farOverride = q !== null && Number.isFinite(Number(q)) ? Number(q) : null
    ;(globalThis as unknown as { __fleetDraws?: unknown }).__fleetDraws = this.draws
    this.two = new TwoWheelers(scene)
    this.kit = kit ?? { mix: MIX }
    // the buildings' group (the groups after 0 clear depth, and the streets bury anything left in 0); no shadows
    // of carkit's own: Life lays its sun-stretched blob under every vehicle, sized from the car
    // the lettering (POLICE, a baker's name, the taxi sign) in the street signs' face (render/signs.ts plaques)
    // (each car shape carkit builds keeps no CPU copy of its vertices where no lost context is restored: thin instances,
    //  always drawn, never read back — ~10 MB over a city's mix, docs/MAP-MEMORY.md; collected here, dropped after `add`)
    if (!keepGeometry()) scene.onNewMeshAddedObservable.add((m) => { if (m.name.startsWith('carkit.')) this.fresh.push(m as Mesh) })
    this.fleet = new Fleet(scene, { shadows: false, renderingGroupId: 3,
      font: (px) => `700 ${px}px ui-sans-serif, Helvetica, Arial, sans-serif` })
    this.dropCopies()
    this.look()
  }

  /** carkit meshes made since the last `dropCopies` */
  private readonly fresh: Mesh[] = []
  private dropCopies(): void { for (const m of this.fresh) m.geometry?.clearCachedData(); this.fresh.length = 0 }
  private add(spec: CarSpec): Car { const car = this.fleet.add(spec); this.dropCopies(); return car }

  /** Street Runner's sky, as carkit reads it (called when the hour changes; cheap, so also on every frame's check) */
  private look(): void {
    if (this.lookNight === NIGHT) return
    this.lookNight = NIGHT
    this.fleet.setLook({
      // carkit wants the direction TO the sun; Street Runner's `sun` is the light's direction, from it
      sun: DAYLIGHT.sun.scale(-1).normalize(),
      sunColour: DAYLIGHT.sunColour, skyColour: DAYLIGHT.skyColour, groundColour: DAYLIGHT.groundColour,
      fogColour: DAYLIGHT.fogColour,
      // carkit's fog is exp2 (exp(-(d·k)²)), Street Runner's exp (exp(-d·k)): the same half-way distance
      fogDensity: DAYLIGHT.fogDensity / Math.sqrt(Math.LN2),
      night: NIGHT,
    })
  }

  private spawn(v: Vehicle): Car {
    const h = hash(v.id)
    const seed = 1 + (h % SEEDS)
    if (v.kind === 'bus') {
      // Muni's livery, silver-grey with its two red bands (carkit `transit`), not the sim's random colour; or the region's
      return this.add(this.kit.bus ? this.kit.bus(seed) : randomSpec('bus', seed, 'transit'))
    }
    // the sim says which cars are taxis (it lets them onto car-free Market Street): those are drawn as taxis, and no
    // other car is
    // (no convertibles on the move: nobody sits in a carkit car, and an open one shows its empty seats)
    const mix = this.kit.mix.filter((m) => (m[2] === 'taxi') === !!v.taxi && !PARKED_ONLY.has(m[0]))
    const total = mix.reduce((t, m) => t + m[1], 0)
    let x = (h >>> 8) % total
    let pick = mix[0]
    for (const m of mix) { x -= m[1]; if (x < 0) { pick = m; break } }
    const spec = randomSpec(pick[0], seed, pick[2])
    const dress = this.kit.dress ?? SF_DRESS
    const car = this.add(pick[2] !== 'none' ? dress(spec, pick[2], h) : spec)
    // a plain car keeps the colour the traffic sim gave it; a livery is its own
    if (pick[2] === 'none') car.paint = [...v.colour]
    if (/police|ambulance|fire/.test(pick[2])) car.lights.beacon = (h >>> 20) % 3 === 0
    // half the taxis are for hire: the roof sign lit by day (in Paris its green lamp)
    if (pick[2] === 'taxi') car.lights.sign = (h >>> 16) % 2 === 0
    return car
  }

  /**
   * Draw this frame's vehicles. `groundAt` is the drawn ground (streets levelled); `shadow` lays a blob under each
   * one, `long` by `wide`, for something `tall`.
   */
  update(dt: number, vehicles: readonly Vehicle[], groundAt: (x: number, z: number) => number,
         shadow: (at: { x: number; z: number }, heading: number, long: number, wide: number, tall: number) => void,
         far?: FarDraw): void {
    this.look()
    this.frame++
    this.worst.excess = 0
    this.worst.n = 0
    ;(globalThis as unknown as { __fleetWorst?: unknown }).__fleetWorst = this.worst
    const headlights = NIGHT > 0.3
    // far cars as stand-ins only when there is someone to draw them and a camera to measure from
    const cam = far ? this.scene.activeCamera?.globalPosition : undefined
    const farM = cam ? (this.farOverride ?? (headlights ? FAR_M_NIGHT : FAR_M)) : Infinity
    const D = this.draws
    D.near = 0; D.far = 0; D.parkedNear = 0; D.parkedFar = 0
    this.shapesSeen.clear()
    this.rides.length = 0
    for (const v of vehicles) {
      if (v.ride) { this.rides.push(v); continue }
      let t = this.tracks.get(v.id)
      if (!t) {
        const d0 = cam ? Math.hypot(v.at.x - cam.x, v.at.z - cam.z) : 0
        t = { car: this.spawn(v), x: v.at.x, z: v.at.z, heading: v.heading, y: v.y, grade: 0, seen: 0, far: d0 > farM, placed: -1 }
        this.tracks.set(v.id, t)
      }
      t.seen = this.frame
      const car = t.car
      // a jump while (nearly) standing: draw it swinging round from where it was, not snapping
      {
        let dh = v.heading - (t.shown?.heading ?? t.heading)
        while (dh > Math.PI) dh -= Math.PI * 2
        while (dh < -Math.PI) dh += Math.PI * 2
        const fx = t.shown ? t.shown.x : t.x, fz = t.shown ? t.shown.z : t.z
        const jump = Math.hypot(v.at.x - fx, v.at.z - fz)
        if (!t.shown && v.speed < 1.5 && (Math.abs(dh) > 0.6 || jump > 1.5)) t.shown = { x: t.x, z: t.z, heading: t.heading }
        if (t.shown) {
          const step = Math.max(-TURN_RATE * dt, Math.min(TURN_RATE * dt, dh))
          t.shown.heading += step
          const k = jump > 1e-6 ? Math.min(1, (SLIDE_RATE * dt) / jump) : 1
          t.shown.x += (v.at.x - t.shown.x) * k
          t.shown.z += (v.at.z - t.shown.z) * k
          if (Math.abs(dh - step) < 0.02 && jump * (1 - k) < 0.05) t.shown = null
        }
      }
      const pose = t.shown ?? v.at
      const poseHeading = t.shown ? t.shown.heading : v.heading
      // the footprint drawn, for the traffic sim's boxes (collisions, being held behind it): sim/traffic.ts `size`
      v.size ??= { len: car.spec.length, wid: car.spec.width }
      const ds = Math.hypot(v.at.x - t.x, v.at.z - t.z)
      // near or far (`FAR_M`), with hysteresis
      const dc = cam ? Math.hypot(pose.x - cam.x, pose.z - cam.z) : 0
      t.far = t.far ? dc > farM - FAR_HYST : dc > farM + FAR_HYST
      car.visible = !t.far
      // a far car's ground pose only now and then: between, it slides along its last pitch
      if (t.far && t.placed >= 0 && (this.frame + v.id) % FAR_POSE_EVERY !== 0) {
        if (v.y !== undefined) car.y = v.y
        else car.y -= Math.tan(car.pitch) * ((pose.x - car.x) * Math.sin(car.yaw) + (pose.z - car.z) * Math.cos(car.yaw))
        car.x = pose.x; car.z = pose.z; car.yaw = poseHeading
      } else {
      // (the smoother eases over the frames since this car's last pose: one near, FAR_POSE_EVERY far)
      const dtp = t.placed >= 0 ? dt * Math.min(30, this.frame - t.placed) : dt
      t.placed = this.frame
      if (v.y !== undefined) {
        /*
         * On a raised edge (a bridge deck, a ramp) the ground under the car is not what it drives on: `place`
         * would sample the terrain metres below the deck. The deck's own grade instead, from the heights the
         * sim gives it frame to frame, smoothed.
         */
        if (t.y !== undefined && ds > 0.05) t.grade += (Math.max(-0.2, Math.min(0.2, (v.y - t.y) / ds)) - t.grade) * Math.min(1, dtp * 4)
        car.setPose(slopePose(pose.x, v.y, pose.z, poseHeading, t.grade))
        car.drops.fill(0)
      } else {
        // (on the ground, but never off the street's own level: city/terrain.ts `nearLevel`)
        /*
         * …and hardly ROLLED (owner, 2026-10-02: on steep hills "cars appear to go partially underground … we should
         * probably just limit roll; cars never actually roll very much since they have four wheels that all have to
         * be on the street"). A wheel near the kerb sampled the terrain beside the graded street and tipped the car
         * into the hill. Each wheel reads the ground on the car's own centreline, abreast of it, and keeps at most
         * `ROLL` of the real difference across.
         */
        const fx = Math.sin(poseHeading), fz = Math.cos(poseHeading)
        const cx = pose.x, cz = pose.z
        /*
         * …and on the STREET'S OWN PROFILE (owner, 2026-10-02: on Crossover Drive's ramp "the cars all go partially
         * underground … this time it's pitch"). The road is drawn at its profile; the terrain under a wheel can be a
         * metre and more below it on a ramp or an embankment (`nearLevel` let 1.5 m through). Each wheel stands on the
         * profile where it is along the car — the street's slope is the pitch — and the ground adds no more than
         * `ROLL` of camber. A street with no profile keeps the ground, read on the centreline.
         */
        /*
         * …and never PITCHED by what is beside its own street (owner, 2026-10-17: "the cars on inclines look tilted up way
         * too much now… on steep changing inclines they can look like they're tipping over backward"). `groundAt` is the
         * higher of the ground and the highest carriageway drawn there (#283: no car under a junction's surface), so at a
         * junction the front wheels read the crossing street's flat plateau while the rear ones stood on the steep approach.
         * On a street with a profile, the car stands on the PROFILE, lifted as a whole by at most LIFT toward a higher
         * surface; the lift front and back differ by at most PITCH_LIFT, so the street's own slope is the car's pitch, give
         * or take a degree or two.
         */
        const half = car.spec.length / 2
        const liftAt = (along: number): number => {
          if (v.level === undefined) return 0
          const prof = v.level + (v.slope ?? 0) * along
          const c = groundAt(cx + fx * along, cz + fz * along)
          return c > prof && c - prof < 1.5 ? Math.min(LIFT, c - prof) : 0
        }
        const lb = liftAt(-half), lf = liftAt(half)
        const lm = Math.max(lb, lf, liftAt(0))
        const ground = (x: number, z: number): number => {
          const along = (x - cx) * fx + (z - cz) * fz
          const centre = groundAt(cx + fx * along, cz + fz * along)
          const profile = v.level !== undefined ? v.level + (v.slope ?? 0) * along : undefined
          // on the street's profile, lifted as a whole (front and back within PITCH_LIFT of each other); a street with no
          // profile keeps the ground on its centreline
          const t = Math.max(0, Math.min(1, along / (2 * half) + 0.5))
          const lift = Math.max(lm - PITCH_LIFT / 2, Math.min(lm, lb + (lf - lb) * t))
          const mid = profile === undefined ? centre : profile + lift
          const here = groundAt(x, z)
          // (a ground metres off the street — a tunnel's cut, the hill beside an embankment — says nothing about it)
          if (Math.abs(here - mid) > 1.5) return mid
          return mid + Math.max(-ROLL, Math.min(ROLL, here - mid))
        }
        car.place(pose.x, pose.z, poseHeading, ground, dtp)
        if (v.slope !== undefined && !t.far) {
          const excess = Math.abs(Math.abs(car.pitch) - Math.abs(Math.atan(v.slope)))   // (magnitudes: `slope` runs along the edge, not always the heading)
          this.worst.n++
          if (excess > this.worst.excess) {
            const w = this.worst
            w.excess = excess; w.x = pose.x; w.z = pose.z; w.slope = v.slope; w.pitch = -car.pitch
          }
        }
        t.grade = 0
      }
      }
      // the front wheels follow the path's curvature (only seen, so the frame-to-frame estimate will do)
      if (!t.far && ds > 0.05) {
        let dh = v.heading - t.heading
        while (dh > Math.PI) dh -= Math.PI * 2
        while (dh < -Math.PI) dh += Math.PI * 2
        car.steer += (steerForCurvature(car.layout, dh / ds) - car.steer) * Math.min(1, dt * 6)
      }
      if (!t.far) car.drive(v.speed * dt)
      car.lights.brake = v.waiting
      car.lights.headlights = headlights
      // indicating through the junction, and while held at its line for the turn it will take
      const turn = v.inBox?.turn ?? (v.next && (v.waiting || v.speed < 4) ? v.next.turn : undefined)
      car.lights.indicator = turn === 'left' ? 'left' : turn === 'right' ? 'right' : 'off'
      t.x = v.at.x
      t.z = v.at.z
      t.heading = v.heading
      t.y = v.y
      // (a full stand-in pool: carkit draws it after all, rather than nobody)
      if (t.far && far!(this.standIn(car, this.sm), car.spec.height > BOX_HEIGHT, car.paint)) D.far++
      else { car.visible = true; this.shapesSeen.add(car.shape); D.near++ }
      if (dc < BLOB_M) {
        this.sat.x = pose.x; this.sat.z = pose.z
        shadow(this.sat, poseHeading, car.spec.length, car.spec.width, car.spec.height)
      }
    }
    // the parked cars, near or far (placed once: a far one's stand-in matrix is kept)
    for (const p of this.parked.values()) {
      const dc = cam ? Math.hypot(p.car.x - cam.x, p.car.z - cam.z) : 0
      p.far = p.far ? dc > farM - FAR_HYST : dc > farM + FAR_HYST
      p.car.visible = !p.far
      if (p.far && far!(p.m ??= this.standIn(p.car, new Matrix()), p.box, p.car.paint)) D.parkedFar++
      else { p.car.visible = true; this.shapesSeen.add(p.car.shape); D.parkedNear++ }
    }
    D.shapes = this.shapesSeen.size
    // gone from the traffic (despawned, or hidden in a tunnel): gone from the street
    for (const [id, t] of this.tracks) {
      if (t.seen === this.frame) continue
      this.fleet.remove(t.car)
      this.tracks.delete(id)
    }
    this.fleet.update(dt)
    this.two.update(dt, this.rides, groundAt, shadow)
  }

  /** a far car's stand-in: the saloon or the box (`BOX_HEIGHT`) scaled to the car, on its pose, centred on its body */
  private standIn(car: Car, out: Matrix): Matrix {
    const [w, h, l] = car.spec.height > BOX_HEIGHT ? STAND_BOX : STAND_CAR
    this.ss.set(car.spec.width / w, car.spec.height / h, car.spec.length / l)
    Quaternion.RotationYawPitchRollToRef(car.yaw, car.pitch, car.roll, this.sq)
    // (carkit's origin is between the axles, not the body's middle)
    const mid = (car.layout.max[2] + car.layout.min[2]) / 2
    this.sp.set(car.x + Math.sin(car.yaw) * mid, car.y, car.z + Math.cos(car.yaw) * mid)
    return Matrix.ComposeToRef(this.ss, this.sq, this.sp, out)
  }

  /**
   * PARKED CARS in the car parks near the rider (city/parking.ts; owner, 2026-10-17: "the cars do not need to ever
   * move"): added from the same shapes as the traffic when a stall comes within range, placed once on the ground,
   * never driven, removed when it goes out of range. Keyed by where they stand.
   */
  private readonly parked = new Map<string, Parked>()
  park(stalls: readonly { x: number; z: number; heading: number; id: number; ux?: number; uz?: number; y?: number; grade?: number }[],
       groundAt: (x: number, z: number) => number): void {
    const want = new Set<string>()
    for (const s of stalls) {
      const k = `${Math.round(s.x * 10)},${Math.round(s.z * 10)}`
      want.add(k)
      if (this.parked.has(k)) continue
      const h = hash(s.id)
      // (cars, vans and pickups from this city's mix: no trucks in a car park)
      const mix = this.kit.mix.filter((m) => m[2] === 'none' && !NOT_PARKED.has(m[0]))
      const total = mix.reduce((t, m) => t + m[1], 0)
      let x = (h >>> 8) % total
      let pick = mix[0]
      for (const m of mix) { x -= m[1]; if (x < 0) { pick = m; break } }
      const car = this.add(randomSpec(pick[0], 1 + (h % SEEDS), 'none'))
      // (a convertible keeps its loud colour)
      if (!PARKED_ONLY.has(pick[0])) car.paint = [...PARKED_PAINT[(h >>> 4) % PARKED_PAINT.length]]
      // (a kerb bay's car on its street's profile, not the raw ground: city/parking.ts Stall.y)
      const sy = s.y, sg = s.grade ?? 0, ux = s.ux ?? 0, uz = s.uz ?? 0
      car.place(s.x, s.z, s.heading, sy !== undefined ? (x, z) => sy + sg * ((x - s.x) * ux + (z - s.z) * uz) : groundAt)
      this.parked.set(k, { car, far: false, box: car.spec.height > BOX_HEIGHT, m: null })
    }
    for (const [k, { car }] of this.parked) {
      if (want.has(k)) continue
      this.fleet.remove(car)
      this.parked.delete(k)
    }
  }

  get count(): number { return this.tracks.size }
}
