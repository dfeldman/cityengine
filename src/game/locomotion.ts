/**
 * LOCOMOTION: on the bike, or on foot (standing, walking, running — the gait follows the speed). An engine feature,
 * not a game's: every game on this city can let the player get off (owner, 2026-11-29: "we need to be able to switch
 * between biking, walking, and running mode … this will be in multiple games so should be in the engine").
 *
 * One graph for both: on foot the player keeps to the cycling ride graph (owner, same day: the running graph is "basically
 * the same, but with double the routes because of sidewalks on both sides of roads").
 *
 * A switch is asked for (Q, or a game through ModeHost.setLocomotion), the ride brakes to a standstill, the rider's body
 * plays the dismount or mount (render/rider.ts `switchTo`) while the ride is held, and then the controls and the ride
 * model follow the new kind: the bike takes watts, the feet a belt speed (sim/ride.ts's treadmill branch, which is the
 * one already turning a speed into motion). The hardware never changes: with a platform's real trainer or treadmill
 * (`canSwitch` false) the player stays what the device is.
 */
export type Loco = 'bike' | 'foot'
export interface LocoSpot { x: number; z: number; heading: number }
export interface LocoOptions {
  /** dismount: leave the bike standing where it is ('park', the default) or put it away ('hide') */
  bike?: 'park' | 'hide'
  /** mount: the bike to get on (a game's parked bike); default the player's own parked bike if near, else one at hand */
  bikeAt?: LocoSpot
  /** mount: the colours of the bike got on */
  look?: { frame: string; accent?: string }
}
/** a bike let go of, still standing where it was (render/standing-bikes.ts adopts it) */
export interface LeftBike { node: unknown; spot: LocoSpot }

export const LOCO_TUNE = {
  /** the ride brakes to below this (world m/s) before the body moves */
  stopBelow: 0.35,
  /** how hard it brakes meanwhile, world m/s² */
  brake: 6,
  /** a switch that has not come to a stop in this long is given up, s */
  giveUp: 8,
}

/** the body the switch is animated on (render/rider.ts) */
export interface LocoBody {
  readonly switching: boolean
  switchTo(to: Loco, opts?: LocoOptions): Promise<LocoSpot | null>
  parkedBike(): LocoSpot | null
  /** off this bike, over to the one at bikeAt, on: the old one handed over, standing */
  swapBike(bikeAt: LocoSpot, look: { frame: string; accent?: string }): Promise<{ at: LocoSpot; left: LeftBike }>
  /** hand over the bike a 'park' dismount left standing */
  releaseParked(): LeftBike | null
}

export interface LocoDeps {
  body: LocoBody | null
  /** false on a platform's real device: the kind is the hardware's */
  canSwitch: boolean
  /** world speed now, m/s */
  speed(): number
  /** brake: no faster than this world speed */
  cap(world: number): void
  halt(): void
  /** carry on the ride from here (a mount ends on the bike's spot) */
  placeAt(p: LocoSpot): void
  /** the active game's say: a reason to refuse, or null */
  veto?(to: Loco): string | null
  /** the controls follow the kind (the couch belt back to a standstill on foot) */
  changed?(to: Loco, from: Loco): void
  note?(text: string): void
  /** a bike the player let go of: the engine's to keep standing (returns the game's handle for it) */
  adopt?(left: LeftBike): unknown
}

export class Locomotion {
  private kind_: Loco
  private want: { to: Loco; opts: LocoOptions; swap: boolean; t: number; done: (ok: unknown) => void } | null = null
  private busy = false

  constructor(start: Loco, private readonly d: LocoDeps) { this.kind_ = start }

  /** what the player is now: the controls and the ride model read this */
  get kind(): Loco { return this.kind_ }
  /** braking toward a switch, or the body getting off / on */
  get switching(): boolean { return this.busy || !!this.want }
  /** the ride is held still: the body is getting off or on */
  get holding(): boolean { return this.busy || !!this.d.body?.switching }
  /** braking toward a switch: the power is cut */
  get braking(): boolean { return !!this.want && !this.busy }

  parkedBike(): LocoSpot | null { return this.d.body?.parkedBike() ?? null }

  /** ask to switch; resolves true once switched, false when refused or given up */
  request(to: Loco, opts: LocoOptions = {}): Promise<boolean> {
    if (to === this.kind_ && !this.want) return Promise.resolve(true)
    if (this.switching) return Promise.resolve(false)
    if (!this.d.canSwitch) { this.d.note?.(to === 'foot' ? 'This device is a bike: no getting off' : 'This device is a treadmill: on foot only'); return Promise.resolve(false) }
    const no = this.d.veto?.(to)
    if (no) { this.d.note?.(no); return Promise.resolve(false) }
    return new Promise((done) => { this.want = { to, opts, swap: false, t: 0, done: (ok) => done(!!ok) } })
  }

  /**
   * SWAP BIKES (owner, 2026-11-29: "show our player getting off their bike and onto the new bike, leaving the old one as
   * unoccupied"): brake, get off, walk over to the bike at `bikeAt`, get on it. On foot it is a mount onto that bike, and a
   * bike parked earlier is handed over where it stands. Resolves with `adopt`'s handle for the bike left behind (null
   * when none was), or false when refused.
   */
  swap(bikeAt: LocoSpot, look: { frame: string; accent?: string }): Promise<unknown> {
    if (this.switching) return Promise.resolve(false)
    if (!this.d.canSwitch) return Promise.resolve(false)
    const no = this.d.veto?.('bike')
    if (no) { this.d.note?.(no); return Promise.resolve(false) }
    return new Promise((done) => { this.want = { to: 'bike', opts: { bikeAt, look }, swap: true, t: 0, done } })
  }

  toggle(): Promise<boolean> { return this.request(this.kind_ === 'bike' ? 'foot' : 'bike') }

  /** every frame, before the ride is stepped */
  frame(dt: number): void {
    const w = this.want
    if (!w || this.busy) return
    w.t += dt
    const v = this.d.speed()
    if (v > LOCO_TUNE.stopBelow) {
      if (w.t > LOCO_TUNE.giveUp) { this.want = null; w.done(false); return }
      this.d.cap(Math.max(0, v - LOCO_TUNE.brake * dt))
      return
    }
    this.d.halt()
    this.busy = true
    const from = this.kind_
    this.kind_ = w.to
    this.d.changed?.(w.to, from)
    const body = this.d.body
    const finish = (spot: LocoSpot | null, result: unknown = true): void => {
      if (spot) this.d.placeAt(spot)
      this.busy = false
      this.want = null
      w.done(result)
    }
    const fail = (e: unknown): void => { console.warn('locomotion:', e); finish(null, false) }
    if (!body) { finish(null); return }
    if (w.swap && from === 'bike') {
      body.swapBike(w.opts.bikeAt!, w.opts.look ?? { frame: '#c8482f' })
        .then((r) => finish(r.at, this.d.adopt?.(r.left) ?? null), fail)
      return
    }
    // on foot onto another bike: the one parked earlier stays where it stands, handed over
    // (and so is it when a game mounts the player on another bike: never thrown away)
    const left = w.swap || (w.to === 'bike' && w.opts.bikeAt) ? body.releaseParked() : null
    const kept = left ? this.d.adopt?.(left) ?? null : null
    body.switchTo(w.to, w.opts).then((spot) => finish(spot, w.swap ? kept : true), fail)
  }
}
