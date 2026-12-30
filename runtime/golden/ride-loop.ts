/**
 * MIRROR of the rider's per-frame loop in src/game.ts (3690-3750 the GPS, 3722-3730 the corner radius, 3796-3830 ride.step/advance/
 * backUp/sidestep/wall undo, 3844-3990 the drawn point, U-turn swing and jump ease, 1598 bikePose, 4204-4333 the chase camera) with every
 * Babylon / DOM / traffic / transit / landmark dependency taken out or turned into an input. The golden (ride.ts) drives this class with
 * the REAL Navigator, Ride and planRoute; runtime/geo/ride/frame.hpp ports this file line by line. If game.ts changes, change this first.
 *
 * Inputs that are the game's own world and not the rider's: `hold` (menus, tumble…), `leader` (traffic.heldBy), `wall` (traffic.solidAt),
 * `usualRoom` (city.clearBehind), `through` (trees.canopyAlong), `vaultH` (passage/tunnel/roof headroom), terrain `heightAt`.
 * Not mirrored: first-person camera, transit, model levels, park raw ground, field of view, the minimap.
 */
import { Navigator, type Position } from '../../src/sim/navigate.ts'
import { Ride, cornerRadius, type RideState } from '../../src/sim/ride.ts'
import { nearestOnGraph, planRoute, isTunnel, tourEdgeCost, type Route } from '../../src/sim/route.ts'
import { resolve, exits } from '../../src/city/graph.ts'
import type { RideGraph } from '../../src/city/ridegraph.ts'

type P = { x: number; z: number }
export interface FrameIn {
  dt: number
  /** performance.now() in ms, sim-time driven */
  now: number
  power: number | null
  hold: boolean
  leader: { speed: number; gap: number } | null
  /** a step along the street that ended inside a car: [wall, still blocked after keeping the sideways move] */
  wall: [boolean, boolean]
  usualRoom: number
  through: number
  vaultH: number | null
  /** the surface under the wheels, by map edge id */
  surfaceOf: (mapEdgeId: number) => string | undefined
  heightAt: ((x: number, z: number) => number) | null
}

export const wrap = (a: number): number => Math.atan2(Math.sin(a), Math.cos(a))

export class RiderFrame {
  readonly nav: Navigator
  readonly ride = new Ride()
  destination: P | null = null
  route: Route | null = null
  routedAt = 0
  ownChoiceAt: number | null = null
  tour: { left: P[]; of: number } | null = null
  tourMode = false
  replans = 0
  arrivals = 0
  lastState: RideState | null = null
  lastDrawn: { x: number; z: number; heading: number } | null = null
  uTurn: { x: number; z: number; heading: number; t: number; sign: number } | null = null
  uTurns = 0
  walls = 0
  readonly easeV = { x: 0, z: 0 }
  // bikePose
  pAt: P | null = null
  pHeading = 0
  pYaw = 0
  pLean = 0
  pSteer = 0
  // camera
  camHeading: number
  camHeight = 3.6
  camBack = 7.5
  camSide = 0
  camCentre = 0
  canopyScore = 0
  tucked = false
  camTuck = 0
  aimY: number
  simSeconds = 0

  constructor(readonly rides: RideGraph, nav: Navigator) {
    this.nav = nav
    nav.routeAt = (n) => this.route?.leave.get(n)
    this.camHeading = nav.heading()
    this.aimY = nav.elevationAhead(12)
  }

  // game.ts:2370 replan
  replan(): void {
    if (!this.destination) { this.route = null; return }
    this.route = this.tourMode
      ? planRoute(this.rides, this.nav.position, this.destination, nearestOnGraph(this.rides, this.destination, isTunnel), tourEdgeCost)
      : planRoute(this.rides, this.nav.position, this.destination)
    this.replans++
  }
  clearRoute(): void { this.destination = null; this.tour = null; this.replan() }
  nextWaypoint(): boolean {
    if (!this.tour || this.tour.left.length === 0) return false
    this.destination = this.tour.left.shift()!
    this.replan()
    return true
  }

  // game.ts:1598
  bikePose(dt: number, p: P, path: number, speed: number): { heading: number; lean: number; steer: number } {
    const step = this.pAt ? Math.hypot(p.x - this.pAt.x, p.z - this.pAt.z) : Infinity
    if (!this.pAt || dt <= 0 || step > speed * dt * 3 + 2) {
      this.pAt = { ...p }; this.pHeading = path; this.pYaw = 0; this.pLean = 0; this.pSteer = 0
      return { heading: path, lean: 0, steer: 0 }
    }
    let target = path
    if (speed > 0.5 && step > 0.004) target = path + Math.max(-0.3, Math.min(0.3, wrap(Math.atan2(p.x - this.pAt.x, p.z - this.pAt.z) - path)))
    this.pAt = { ...p }
    const before = this.pHeading
    this.pHeading = wrap(this.pHeading + wrap(target - this.pHeading) * Math.min(1, dt * 6))
    const yaw = wrap(this.pHeading - before) / dt
    this.pYaw += (yaw - this.pYaw) * Math.min(1, dt * 5)
    const lean = -Math.max(-0.35, Math.min(0.35, Math.atan((speed * this.pYaw) / 9.81)))
    this.pLean += (lean - this.pLean) * Math.min(1, dt * 5)
    const steer = speed > 0.3 ? Math.max(-0.5, Math.min(0.5, 2.5 * Math.atan((1.0 * this.pYaw) / Math.max(speed, 1.5)))) : this.pSteer * 0.9
    this.pSteer += (steer - this.pSteer) * Math.min(1, dt * 6)
    return { heading: this.pHeading, lean: this.pLean, steer: this.pSteer }
  }

  /** one frame; returns what the golden dumps */
  step(f: FrameIn): Record<string, unknown> {
    const { nav, rides, ride } = this
    const { dt, now } = f
    const junction = nav.next()
    // the GPS: keep the route current, and ask for its exit at the junction ahead (game.ts:3703)
    if (this.destination && now - this.routedAt > 1000) {
      this.routedAt = now
      this.replan()
      if (this.route && this.route.length < 20) {
        if (this.tour && this.nextWaypoint()) { this.arrivals++ } else { this.arrivals++; this.clearRoute() }
      }
    }
    if (this.route && junction && !junction.passThrough && this.ownChoiceAt !== junction.nodeId) {
      const want = this.route.leave.get(junction.nodeId)
      const exit = want === undefined ? undefined
        : junction.exits.find((x) => x.edgeId === want) ?? exits(rides, junction.nodeId, nav.edge.id).find((x) => x.edgeId === want)
      if (exit && nav.requestedEdge !== exit.edgeId) { if (!nav.isCommitted) nav.request(exit.turn); nav.requestEdge(exit.edgeId) }
    }
    const edge = nav.edge
    let radius = Infinity
    if (junction) {
      const chosen = resolve(junction.exits, nav.requested)
      radius = junction.deadEnd ? 2.2 : chosen ? cornerRadius(chosen.angle) : Infinity
    }
    const ground = nav.elevation()
    const surface = f.surfaceOf(nav.mapEdgeId()) ?? edge.surface
    const hold = f.hold
    const measured = { speed: null, power: f.power }
    const state: RideState = hold && this.lastState ? { ...this.lastState, speed: 0, power: this.lastState.power, grade: this.lastState.grade }
      : ride.step(dt, measured as never, 'bike', surface, ground.grade, radius, junction?.ahead ?? Infinity, f.leader, edge.foot)
    this.lastState = state
    const before = !hold ? nav.snapshot() : null
    let crossed: number[] = []
    if (!hold) { crossed = nav.advance(state.speed * dt, state.speed); this.simSeconds += dt }
    if (!hold && state.reverse) nav.backUp(state.reverse * dt)
    if (!hold && state.speed < 0.3) nav.sidestep(dt)
    let walled = false
    if (before && crossed.length === 0) {
      const wall = f.wall[0]
      if (wall) {
        const moved = nav.snapshot()
        nav.restore({ ...before, offset: moved.offset, offsetTarget: moved.offsetTarget, shown: moved.shown })
        if (f.wall[1]) nav.restore(before)
        ride.halt()
        this.lastState = { ...state, speed: 0, reverse: 0 }
        walled = true
        this.walls++
      }
    }
    const sm = nav.smoothed()
    const centre = nav.at()
    let at: P = sm.point
    let heading = sm.heading
    const H = f.heightAt
    let groundY = sm.lean === 0 || !H ? ground.y : ground.y + H(at.x, at.z) - H(centre.x, centre.z)
    if (H) {
      const g = H(at.x, at.z)
      if (g > groundY && g - groundY < 1.5) groundY = g
    }
    // the turn round, shown (game.ts:3925)
    const ld = this.lastDrawn
    if (!this.uTurn && ld && Math.abs(wrap(heading - ld.heading)) > 2.4 && Math.hypot(at.x - ld.x, at.z - ld.z) < 8) {
      const side = (at.x - ld.x) * Math.cos(ld.heading) - (at.z - ld.z) * Math.sin(ld.heading)
      this.uTurn = { x: ld.x, z: ld.z, heading: ld.heading, t: 0, sign: side >= 0 ? 1 : -1 }
      this.uTurns++
    }
    const uTurn = this.uTurn
    if (uTurn) {
      uTurn.t += dt / 1.6
      const k = Math.min(1, uTurn.t), e = k * k * (3 - 2 * k)
      const cx = (uTurn.x + at.x) / 2, cz = (uTurn.z + at.z) / 2
      const rx = uTurn.x - cx, rz = uTurn.z - cz
      const a = -uTurn.sign * Math.PI * e, ca = Math.cos(a), sa = Math.sin(a)
      if (k < 1) {
        at = { x: cx + rx * ca - rz * sa, z: cz + rx * sa + rz * ca }
        heading = wrap(uTurn.heading + uTurn.sign * Math.PI * e)
      } else this.uTurn = null
    }
    // a jump across the street eased out (game.ts:3952)
    const ease = this.easeV
    if (!this.uTurn && ld) {
      const sp = this.lastState?.speed ?? 0
      const ex = ld.x + Math.sin(ld.heading) * sp * dt, ez = ld.z + Math.cos(ld.heading) * sp * dt
      const jx = at.x + ease.x - ex, jz = at.z + ease.z - ez, j = Math.hypot(jx, jz)
      if (j > 0.5 && j < 8) { ease.x -= jx; ease.z -= jz }
    }
    if (this.uTurn) { ease.x = 0; ease.z = 0 }
    const decay = Math.exp(-dt * 2.5)
    ease.x *= decay; ease.z *= decay
    if (Math.hypot(ease.x, ease.z) > 0.01) at = { x: at.x + ease.x, z: at.z + ease.z }
    this.lastDrawn = { x: at.x, z: at.z, heading }

    // the chase camera (game.ts:4204), ground camera only
    let d = heading - this.camHeading
    while (d > Math.PI) d -= 2 * Math.PI
    while (d < -Math.PI) d += 2 * Math.PI
    this.camHeading += d * Math.min(1, dt * 4.5)
    const fx = Math.sin(this.camHeading)
    const fz = Math.cos(this.camHeading)
    const high = false, riding = false, onCable = false, frozen = false
    this.camSide += ((onCable && !high ? 4.2 : 0) - this.camSide) * Math.min(1, dt * 3)
    const centring = -0.85 * nav.sideOffset
    this.camCentre += ((riding || high ? 0 : !nav.fast ? centring : this.tucked ? Math.max(-1.2, Math.min(1.2, centring)) : 0) - this.camCentre)
      * Math.min(1, dt * 1.5)
    const groundCam = !high && !riding && !onCable && !frozen
    const usualRoom = f.usualRoom
    let through = 0
    if (groundCam) {
      through = f.through
      this.canopyScore += (Math.min(1, through * 4) - this.canopyScore) * Math.min(1, dt / 2.5)
      this.tucked = this.tucked ? this.canopyScore > 0.05 || through > 0 : this.canopyScore > 0.35
    } else { this.canopyScore = 0; this.tucked = false }
    this.camTuck = Math.max(0, Math.min(1, this.camTuck + (this.tucked ? 0.6 : -0.33) * dt))
    const tuck = this.camTuck * this.camTuck * (3 - 2 * this.camTuck)
    const want = high ? 46 : onCable ? 6.5 : riding ? 22 : 7.5 + (4.6 - 7.5) * tuck
    const room = high || riding ? want : Math.min(usualRoom, want)
    this.camBack += (room - this.camBack) * Math.min(1, dt * (room < this.camBack ? 12 : 3))
    const onProfile = nav.edge.heights !== undefined
    const terrainAhead = H ? H(at.x + fx * 12, at.z + fz * 12) : 0
    this.aimY += ((onProfile ? nav.elevationAhead(12) : terrainAhead) - this.aimY) * Math.min(1, dt * 6)
    const aheadY = this.aimY
    const vaultH = f.vaultH
    const lift = high ? 34 : onCable ? 2.6 : riding ? 6.5
      : Math.min(3.5 + (2.1 - 3.5) * tuck, vaultH === null ? 3.5 : Math.max(1.9, Math.min(3.5, vaultH - 1.0)))
    this.camHeight += (lift + groundY - this.camHeight) * Math.min(1, dt * (vaultH === null ? 4 : 8))
    const pose = this.bikePose(dt, at, heading, state.speed)
    const eye = { x: at.x - fx * this.camBack + fz * (this.camSide + this.camCentre), y: this.camHeight, z: at.z - fz * this.camBack - fx * (this.camSide + this.camCentre) }
    const ahead = high ? 26 : 9 - 2 * tuck
    const target = { x: at.x + fx * ahead, y: (high ? 6 : 1.9 - 0.4 * tuck) + aheadY, z: at.z + fz * ahead }
    return {
      crossed, walled, speed: state.speed, grade: state.grade, braking: state.braking, coasting: state.coasting, working: state.working,
      crank: state.crank, reverse: state.reverse ?? null, limit: ride.limit,
      at, heading, lean: sm.lean, groundY, pose, eye, target, camHeading: this.camHeading, camBack: this.camBack, camHeight: this.camHeight, tuck,
      radius: Number.isFinite(radius) ? radius : null, uTurning: !!this.uTurn,
    }
  }
}
export type { Position }
