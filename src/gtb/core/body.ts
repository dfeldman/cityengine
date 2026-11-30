/**
 * GTB's body (docs/GTB.md): what JM's legs do to the story.
 *  - ÉPUISÉ (the "WASTED" parody): couch mode's energy bar runs dry a second time within BONK_WINDOW_S of a bonk → splash, wake up at the nearest
 *    hospital, fined for the croissant drip, the running mission fails, energy refilled. No energy bar → never.
 *    In the tutorial (hooks.soft()) only the splash, the fine and the refill.
 *  - STUNT BONUS: the game has no jumps, so a steep drop at speed (stairs, ramps, kerb steps — world extras'
 *    airborne()) is "air"; € by airtime and drop, ×2 the first time in a place ("UNIQUE STUNT").
 *  - the speed-limit joke, once a session.
 * Everything engine-side comes in as hooks; everything world-side is feature-detected (GtbWorldExtras, world.ts).
 */
import type { GtbState, GtbUi, GtbWorld, LatLon, XZ } from '../api.ts'
import type { GtbWorldExtras } from '../world.ts'
import { EXHAUSTED_LINES } from '../content/flavour.ts'

/** where JM wakes up (real Paris hospitals near the centre) */
export const HOSPITALS: (LatLon & { name: string })[] = [
  { name: 'Hôtel-Dieu', lat: 48.8550, lon: 2.3486 },
  { name: 'la Pitié-Salpêtrière', lat: 48.8380, lon: 2.3630 },
  { name: 'Saint-Louis', lat: 48.8735, lon: 2.3685 },
  { name: 'Necker', lat: 48.8465, lon: 2.3155 },
]

// tunables
const EXHAUST_FINE = 60
/** energy at or below this counts as empty */
const EMPTY_AT = 0.001
/** seconds after waking before the bar can trigger again */
const EXHAUST_COOLDOWN_S = 10
/** energy fractions that warn before ÉPUISÉ (each once, re-armed when the bar is back above LOW_REARM) */
const LOW_WARN = [0.3, 0.15, 0.06], LOW_REARM = 0.45
/**
 * Running dry once is a BONK, not ÉPUISÉ (owner, 2026-11-29: "way too easy to hit épuisé, especially by accident"):
 * the ride caps the power (sim/energy.ts) and a toast says so. Only running dry AGAIN within this many seconds of a
 * bonk is ÉPUISÉ. A new empty counts once the bar is back above BONK_REARM.
 */
const BONK_WINDOW_S = 120, BONK_REARM = 0.25
const STUNT_MIN_AIR_S = 0.25
/** airtime or drop past these is INSANE, below MILDLY IMPRESSIVE */
const STUNT_INSANE_AIR_S = 1.0, STUNT_INSANE_DROP_M = 3
const STUNT_BASE = 10, STUNT_PER_S = 60, STUNT_PER_M = 15
const STUNT_COOLDOWN_S = 6
/** UNIQUE STUNT: once per cell this size (metres), remembered in state.flags */
const STUNT_CELL_M = 120
const SPEED_JOKE_MPS = 13, SPEED_JOKE_S = 5
const SPEED_JOKE = 'Speed limit in Paris is 30 km/h. You are a hero AND a criminal.'

export interface BodyHooks {
  state: GtbState
  ui: Pick<GtbUi, 'toast'>
  splash(kind: 'exhausted' | 'custom', title: string, sub?: string): Promise<void>
  /** money change (engine addMoney) */
  money(d: number): void
  /** fail the running mission, if any */
  abort(reason: string): void
  /** true: ÉPUISÉ is only the splash, the fine and a refill (the tutorial missions): no fail, no hospital */
  soft?(): boolean
  clearHeat(): void
  save(): void
  rand?: () => number
}

export interface Body {
  tick(dt: number): void
  /** ÉPUISÉ now (debug) */
  exhaust(): void
}

const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

export function createBody(world: GtbWorld, h: BodyHooks): Body {
  const x = world as GtbWorld & Partial<GtbWorldExtras>
  const rand = h.rand ?? Math.random
  const pick = <T>(a: readonly T[]): T | undefined => a.length ? a[Math.floor(rand() * a.length)] : undefined
  const { state } = h

  // ---------------------------------------------------------------- ÉPUISÉ
  let wokeAt = -Infinity
  function exhaust(): void {
    wokeAt = world.time()
    state.stats.timesExhausted++
    const fine = Math.min(state.money, EXHAUST_FINE)
    h.money(-fine)
    void h.splash('exhausted', 'ÉPUISÉ', pick(EXHAUSTED_LINES))
    if (h.soft?.()) {
      x.refillEnergy?.()
      h.ui.toast(`🥐 A passer-by revives you with a croissant. −€${fine}. Ease off (↓) next time.`, 6000)
      h.save()
      return
    }
    h.abort('ÉPUISÉ.')
    h.clearHeat()
    const me = world.pos()
    let best: { name: string; p: XZ; d: number } | null = null
    for (const hp of HOSPITALS) {
      const p = world.toLocal(hp)
      const d = dist(p, me)
      if (!best || d < best.d) best = { name: hp.name, p, d }
    }
    world.halt()
    if (best) world.teleport(best.p)
    x.refillEnergy?.()
    h.ui.toast(`🏥 You wake up at ${best ? `l'hôpital ${best.name}` : 'a pharmacy'}. −€${fine} for the croissant drip.`, 6000)
    h.save()
  }

  // ---------------------------------------------------------------- stunts
  let air = 0, airFromY = 0, stuntT = -Infinity
  function land(): void {
    const drop = Math.max(0, airFromY - (x.riderY?.() ?? airFromY))
    const t = air
    air = 0
    if (t < STUNT_MIN_AIR_S || world.time() - stuntT < STUNT_COOLDOWN_S) return
    stuntT = world.time()
    const me = world.pos()
    const cell = `stunt@${Math.floor(me.x / STUNT_CELL_M)},${Math.floor(me.z / STUNT_CELL_M)}`
    const unique = !state.flags[cell]
    state.flags[cell] = true
    const insane = t >= STUNT_INSANE_AIR_S || drop >= STUNT_INSANE_DROP_M
    const pay = Math.round((STUNT_BASE + STUNT_PER_S * t + STUNT_PER_M * drop) * (unique ? 2 : 1))
    h.money(pay)
    const title = `${unique ? 'UNIQUE ' : ''}${insane ? 'INSANE' : 'MILDLY IMPRESSIVE'} STUNT BONUS`
    const sub = `${t.toFixed(1)} s air · ${drop.toFixed(1)} m drop${unique ? ' · ×2' : ''}  +€${pay}`
    if (insane) void h.splash('custom', title, sub)
    else h.ui.toast(`🤸 ${title}  ${sub}`, 4000)
  }

  // ---------------------------------------------------------------- speed joke
  let fast = 0, joked = false, warned = 0, bonkAt = -Infinity, dry = false

  function tick(dt: number): void {
    if (dt <= 0) return
    const e = x.energy?.() ?? null
    if (e !== null && e > BONK_REARM) dry = false
    if (e !== null && e <= EMPTY_AT && !dry && world.time() - wokeAt > EXHAUST_COOLDOWN_S) {
      dry = true
      if (world.time() - bonkAt <= BONK_WINDOW_S) { bonkAt = -Infinity; exhaust(); return }
      bonkAt = world.time()
      h.ui.toast('🥖 BONK! Legs gone. Soft-pedal (↓) till the bar comes back — run dry again soon and it\'s ÉPUISÉ.', 7000)
    }
    if (e !== null) {
      if (e > LOW_REARM) warned = 0
      else if (warned < LOW_WARN.length && e <= LOW_WARN[warned]) {
        warned++
        h.ui.toast(warned === 1 ? '⚡ Energy low — ease off (↓) or grab a croissant.' : warned === 2 ? '⚡⚡ Energy nearly gone! Ease off (↓↓).' : '⚡⚡⚡ Running on fumes — you\'re about to bonk!', 6000)
      }
    }

    if (x.airborne) {
      if (x.airborne()) {
        if (air === 0) airFromY = x.riderY?.() ?? 0
        air += dt
      } else if (air > 0) land()
    }

    if (!joked) {
      fast = world.speed() > SPEED_JOKE_MPS ? fast + dt : 0
      if (fast >= SPEED_JOKE_S) { joked = true; h.ui.toast(`🚨 ${SPEED_JOKE}`, 6000) }
    }
  }

  return { tick, exhaust }
}
