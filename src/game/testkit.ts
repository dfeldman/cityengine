/**
 * THE TEST KIT: hooks for the headless tools (tools/gtb-ride-bot.mjs, tools/mode-smoke.mjs), never touched in play.
 * game.ts keeps one; it is on window as `__testkit` when the active game asks for it (GameEntry.testkit) or with
 * `?testkit=1`. GTB's `__gtbWorld.cruise(mps)` and `testMode({ ghostTraffic })` are aliases for it.
 *
 *  - CRUISE: hold the rider at a world speed — a PI controller on the watts, capped at the rider's top speed; the
 *    energy bar is neither spent nor capping it. null hands the pedals back.
 *  - GHOST TRAFFIC: cars neither hold, block nor hit the rider.
 */

/** cruise's PI gains: watts per world m/s of error, and per m/s·s; the integral's clamp and the most watts (W) */
const CRUISE_KP = 70, CRUISE_KI = 35, CRUISE_IMAX = 600, CRUISE_MAXW = 700
/** a cruise target this low is a stop: no watts at all, so the ride's own brakes squeeze on */
const CRUISE_STOP = 0.05

export class TestKit {
  /** the cruise's target, world m/s; null: off (the rider's own watts) */
  cruiseAt: number | null = null
  /** ghost traffic: on, the cars ignore the rider and the rider them */
  ghost = false
  private integral = 0

  /** set (or with null, end) the cruise */
  cruise(mps: number | null): void {
    this.cruiseAt = mps === null || !Number.isFinite(mps) ? null : Math.max(0, mps)
    if (this.cruiseAt === null) this.integral = 0
  }

  /** test switches: ghostTraffic */
  testMode(o: { ghostTraffic?: boolean }): void {
    if (o.ghostTraffic !== undefined) this.ghost = !!o.ghostTraffic
  }

  /** the cruise's watts this step (dt 0 while held), from the speed now and the rider's top speed */
  watts(dt: number, speed: number, top: number): number {
    const err = Math.min(this.cruiseAt ?? 0, top) - speed
    this.integral = Math.max(0, Math.min(CRUISE_IMAX, this.integral + CRUISE_KI * err * dt))
    if ((this.cruiseAt ?? 0) <= CRUISE_STOP) { this.integral = 0; return 0 }
    return Math.max(0, Math.min(CRUISE_MAXW, CRUISE_KP * err + this.integral))
  }
}
