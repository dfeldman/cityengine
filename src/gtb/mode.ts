/**
 * GRAND THEFT BICYCLE as a game mode (src/game/mode.ts, docs/GAME-MODES.md). The registry (src/game/games.ts) loads
 * this file by dynamic import, and this file loads the rest of src/gtb only in `start()`, once the city is in: nothing
 * of GTB is fetched without ?gtb=1 (or ?game=gtb).
 *
 * The engine adapter is still src/gtb/world.ts (`createWorld` → GtbWorld); here its deps are answered from the
 * ModeHost, and GTB's runtime is wired to the mode's hooks: tick, keys, hold, the GPS, the cutscene camera.
 */
import type { GameMode, GameSetup, ModeHost, XZ } from '../game/mode.ts'
import type { GtbRuntime } from './index.ts'
import type { CinemaCamera } from './core/cinema.ts'

/** GTB's own modals: while one is up, Escape is GTB's (closes it) and the pause menu stays shut */
const MODAL_SELECTOR = '#gtb-ui .gtb-modal, #gtb-ui .gtb-phone-bg'

export function createGtbMode(host: ModeHost, setup: GameSetup): GameMode {
  let runtime: GtbRuntime | null = null
  let cine: CinemaCamera | null = null
  let hold = false
  /** the GTB-owned GPS target, and its label on the GPS pill */
  let waypoint: XZ | null = null
  let label = ''
  const onWaypoint = (): boolean => waypoint !== null && host.waypointDistance() !== null
  return {
    id: 'gtb',
    async start() {
      const [{ createWorld }, { startGtb }, { createCinemaCamera }, { createMood }, { castSpec }] = await Promise.all([import('./world.ts'), import('./index.ts'), import('./core/cinema.ts'), import('./mood.ts'), import('./avatars.ts')])
      const mood = createMood(host.scene, setup.time ?? 'day', setup.weather ?? 'clear') // missions' hour (content/score.ts MISSION_MOOD)
      const c = cine = createCinemaCamera({
        groundY: (p) => host.groundY(p),
        room: (x, z, dx, dz, want) => host.clearBehind(x, z, dx, dz, want),
      })
      const world = createWorld({
        scene: host.scene, rides: host.rides,
        skipEdge: (e) => host.skipEdge(e),
        pos: () => host.pos(),
        heading: () => host.heading(),
        speed: () => host.speed(),
        // GTB's own clock: runs whenever the game isn't paused, even while the rider is held still (dialogue, 'stand still' steps)
        time: () => host.time(),
        travelled: () => host.travelled(),
        toLocal: (ll) => host.toLocal(ll),
        toLatLon: (p) => host.toLatLon(p),
        landmarks: () => host.landmarks(),
        groundY: (p) => host.groundY(p),
        setWaypoint: (p, l) => {
          waypoint = p ? { x: p.x, z: p.z } : null
          label = l ?? ''
          host.setWaypoint(waypoint)
        },
        waypointDistance: () => (waypoint ? host.waypointDistance() : null),
        setSpeedFactor: (f) => host.setSpeedFactor(f),
        halt: () => host.halt(),
        hold: (on) => { hold = on },
        teleport: (p) => host.teleport(p),
        setBikeColour: (frame, accent) => host.setBikeColour(frame, accent),
        standingBike: (s, l) => host.standingBike(s, l),
        swapBike: (s, l) => host.swapBike(s, l),
        locomotion: () => host.locomotion(),
        dressRider: (look) => host.dressRider(look),
        wearRider: (who) => host.wearRider?.(castSpec(who)),
        walkers: () => host.walkers(),
        cars: () => host.cars(),
        setBlips: (b) => host.setBlips(b),
        banner: (t, sub, ms) => host.banner(t, sub, ms),
        note: (t) => host.note(t),
        action: (t, tap) => host.action(t, tap),
        paused: () => host.paused(),
        energy: () => host.energy(),
        refillEnergy: () => host.refillEnergy(),
        addEnergy: (f) => host.addEnergy?.(f),
        riderY: () => host.riderY(),
        heldAhead: () => host.heldAhead?.() ?? false,
        cinema: (m, t) => c.set(m, t),
        // TEST ONLY: aliases for the engine's test kit (src/game/testkit.ts), kept for tools/gtb-ride-bot.mjs
        cruise: (mps) => host.testkit.cruise(mps),
        testMode: (o) => host.testkit.testMode(o),
        setTimeOfDay: (t, fadeS) => mood.set(t, fadeS),
      })
      ;(window as unknown as Record<string, unknown>).__gtbWorld = world
      runtime = await startGtb(world)
      ;(window as unknown as Record<string, unknown>).__gtbRuntime = runtime
    },
    tick(dt) { runtime?.tick(dt) },
    key(e) {
      if (!runtime) return false
      if (e.target instanceof HTMLElement && e.target.closest('input, textarea, select')) return false
      return runtime.key(e)
    },
    held: () => hold,
    modal: () => !!document.querySelector(MODAL_SELECTOR),
    waypoint: () => (waypoint ? { at: waypoint, sticky: true } : null),
    gpsLine: (line) => (label && onWaypoint() ? `${label} · ${line}` : undefined),
    camera: (dt, eye, look, at, heading) => cine?.tick(dt, eye, look, at, heading) ?? null,
  }
}
