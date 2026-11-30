/**
 * GTB's STYLE COMBO: skilful riding chains into a multiplier that pays cash and respect (Burnout near-misses, GTA's
 * "insane stunt bonus"). Near misses past cars, close shaves past pedestrians, slipstreaming behind traffic and holding
 * speed each add points × the current multiplier; the multiplier grows +1 per move up to ×8. The combo ends after
 * STYLE.timeoutS without a move, below minSpeed, or in 'busy' mode, and is then BANKED (cash, respect for big ones).
 * Barging past a pedestrian faster than recklessMps is RECKLESS: the combo is lost.
 * Heading convention as the game: forward = (sin h, cos h).
 */
import type { GtbUi, GtbWorld, XZ } from '../api.ts'

export const STYLE = {
  nearMiss: { minM: 1.2, maxM: 2.5, minMps: 6, points: 25 },
  shave: { minM: 1.0, maxM: 1.8, minMps: 5, recklessMps: 9, points: 12 },
  slip: { minM: 2, maxM: 8, angleRad: 0.6, minCarMps: 3, minMps: 5, chunkS: 1.5, points: 10 },
  hold: { minMps: 9, chunkS: 5, points: 8 },
  maxMultiplier: 8,
  /** combo ends after this many seconds without a move */
  timeoutS: 4,
  /** below this speed the combo ends */
  minMps: 3,
  eurosPerPoint: 0.09,  // (0.3, 0.15, 0.12: a ×7 combo in Paris traffic still paid €72; the biggest roaming income — 2026-11-30)
  /** a combo of at least this many points also pays respect: 1 + floor(points / respectPerPoints), max respectMax */
  bigPoints: 300, respectPerPoints: 300, respectMax: 5,
  /** a small toast every this many moves */
  toastEvery: 3,
  /** a banked combo is toasted from this many moves */
  toastMinMoves: 2,
  /** passing a crowd cyclist from behind: within latM aside, at least fasterMps quicker than them */
  overtake: { minMps: 4, latM: 3, fasterMps: 1, points: 15 },
  /** a pedestrian/car is forgotten (can score again) once it is this far away */
  forgetM: 9,
  /** frame-to-frame matching radius for things without ids */
  matchM: 4,
  /** per-walker cooldown after a reckless pass, seconds */
  recklessCooldownS: 3,
} as const

export const RECKLESS_LINES = [
  "A grandmother's baguette survives. Your reputation doesn't.",
  'That was a pedestrian, not a slalom gate.',
  'Reckless. Paris remembers.',
]

export interface StyleDeps {
  /** `quiet`: no money toast of its own (the STYLE toast says it) */
  reward(money: number, respect?: number, quiet?: boolean): void
  cars?(): { at: XZ; heading?: number; speed?: number }[]
}

type Kind = 'nearMiss' | 'shave' | 'slipstream' | 'speedHold' | 'overtake'
const NAMES: Record<Kind, [string, string]> = {
  nearMiss: ['near miss', 'near misses'], shave: ['close shave', 'close shaves'],
  slipstream: ['slipstream', 'slipstreams'], speedHold: ['speed hold', 'speed holds'],
  overtake: ['overtake', 'overtakes'],
}

interface Track { key: number | string; at: XZ; minD: number; prev: number; done: boolean; stamp: number }

export interface Style {
  tick(dt: number, mode: 'free' | 'travel' | 'busy'): void
  /** moves in the running combo */
  readonly combo: number
  /** the multiplier the next move scores at (1 when no combo) */
  readonly multiplier: number
  /** points so far in the running combo */
  readonly points: number
  hud(): string | null
}

const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)
const angDiff = (a: number, b: number): number => Math.abs(Math.atan2(Math.sin(a - b), Math.cos(a - b)))

export function createStyle(world: GtbWorld, ui: Pick<GtbUi, 'toast'>, deps: StyleDeps): Style {
  let moves = 0, points = 0, mult = 1, idle = 0, slipAcc = 0, holdAcc = 0, tickNo = 0, recklessUntil = -1
  const counts: Partial<Record<Kind, number>> = {}
  let carTracks: Track[] = [], walkTracks: Track[] = []
  // overtakes: which side of the rider each nearby cyclist was last frame (1 ahead, −1 behind), and a cooldown per cyclist
  const passSide = new Map<number, number>(), overtook = new Map<number, number>()
  const pedCool = new Map<string | number, number>()

  const reset = (): void => { moves = 0; points = 0; mult = 1; idle = 0; slipAcc = 0; holdAcc = 0; for (const k of Object.keys(counts)) delete counts[k as Kind] }

  const bank = (): void => {
    if (moves > 0) {
      const money = Math.round(points * STYLE.eurosPerPoint)
      const respect = points >= STYLE.bigPoints ? Math.min(STYLE.respectMax, 1 + Math.floor(points / STYLE.respectPerPoints)) : 0
      const parts = (Object.keys(NAMES) as Kind[]).filter(k => counts[k]).map(k => `${counts[k]} ${NAMES[k][counts[k] === 1 ? 0 : 1]}`)
      if (money > 0 || respect > 0) {
        deps.reward(money, respect || undefined, true)
        // a lone move pays quietly: the toast is for a real combo (a stream of "×1: +€4" was noise)
        if (moves >= STYLE.toastMinMoves) ui.toast(`🔥 STYLE ×${mult - 1 || 1} — ${parts.join(', ')}: +€${money}${respect ? ` +${respect} respect` : ''}`)
      }
    }
    reset()
  }

  const score = (kind: Kind, base: number): void => {
    points += base * mult
    counts[kind] = (counts[kind] ?? 0) + 1
    moves++; idle = 0
    if (mult < STYLE.maxMultiplier) mult++
    // (the live count is on the HUD counter line: no toast per move)
  }

  /** match/update tracks; calls onPass(track, thing, key) once at closest approach */
  function track(list: Track[], things: { key?: number; at: XZ }[], rider: XZ, band: { minM: number; maxM: number }, onPass: (t: Track, i: number) => void): Track[] {
    const out: Track[] = []
    const used = new Set<Track>()
    things.forEach((th, i) => {
      let t: Track | undefined
      if (th.key !== undefined) t = list.find(x => x.key === th.key && !used.has(x))
      else {
        let best: number = STYLE.matchM
        for (const x of list) { if (used.has(x) || typeof x.key !== 'string') continue; const d = dist(x.at, th.at); if (d < best) { best = d; t = x } }
      }
      const d = dist(th.at, rider)
      if (!t) { t = { key: th.key ?? `n${tickNo}_${i}`, at: th.at, minD: d, prev: d, done: false, stamp: tickNo }; }
      else { t.minD = Math.min(t.minD, d); if (d > t.prev + 0.02 && !t.done && t.minD >= band.minM && t.minD <= band.maxM) { t.done = true; onPass(t, i) } else if (d > t.prev + 0.02 && !t.done && t.minD < band.minM) t.done = true; t.prev = d; t.at = th.at }
      used.add(t)
      if (d < STYLE.forgetM || t.done === false) out.push(t)
      else if (d < STYLE.forgetM * 1.5) out.push(t)
    })
    return out
  }

  function tick(dt: number, mode: 'free' | 'travel' | 'busy'): void {
    tickNo++
    const spd = world.speed(), rp = world.pos(), rh = world.heading()
    if (mode === 'busy') { bank(); carTracks = []; walkTracks = []; return }
    const now = world.time()

    // walkers
    if (spd >= STYLE.shave.minMps) {
      walkTracks = track(walkTracks, world.walkers().map(w => ({ key: w.id, at: w.at })), rp, STYLE.shave, (t) => {
        if (spd > STYLE.shave.recklessMps) {
          if ((pedCool.get(t.key) ?? -1) > now) return
          pedCool.set(t.key, now + STYLE.recklessCooldownS)
          ui.toast(RECKLESS_LINES[tickNo % RECKLESS_LINES.length]!)
          reset(); recklessUntil = now + 1
        } else if (now >= recklessUntil) score('shave', STYLE.shave.points)
      })
    } else walkTracks = []

    // overtakes: a cyclist going the same way, passed from behind to in front within a lane's width (the oldest flex in
    // cycling), each one once in a while
    if (spd >= STYLE.overtake.minMps) {
      const h = world.heading(), fx = Math.sin(h), fz = Math.cos(h)
      for (const w of world.walkers() as readonly { id?: number; kind?: string; at: XZ; heading?: number; speed?: number }[]) {
        if (w.kind !== 'cycle' || typeof w.id !== 'number') continue
        const dx = w.at.x - rp.x, dz = w.at.z - rp.z, along = dx * fx + dz * fz, lat = Math.abs(dx * fz - dz * fx)
        if (Math.abs(along) > 12 || lat > STYLE.overtake.latM) { passSide.delete(w.id); continue }
        const same = Math.cos((w.heading ?? h) - h) > 0.8 && spd - (w.speed ?? 0) > STYLE.overtake.fasterMps
        const was = passSide.get(w.id)
        passSide.set(w.id, along > 0 ? 1 : -1)
        if (same && was === 1 && along <= 0 && (overtook.get(w.id) ?? -1) < now) { overtook.set(w.id, now + 20); score('overtake', STYLE.overtake.points) }
      }
      for (const [id, until] of overtook) if (until < now) overtook.delete(id)   // (bounded: crowd ids keep growing)
    } else passSide.clear()

    // cars
    const cars = (deps.cars ? deps.cars() : (world.cars?.() ?? [])) as { id?: number; at: XZ; heading?: number; speed?: number }[]
    if (spd >= STYLE.nearMiss.minMps) {
      carTracks = track(carTracks, cars.map(c => ({ key: typeof c.id === 'number' ? c.id : undefined, at: c.at })), rp, STYLE.nearMiss, () => score('nearMiss', STYLE.nearMiss.points))
    } else carTracks = []

    // slipstream: a moving car 2–8 m dead ahead, same way
    if (spd >= STYLE.slip.minMps) {
      const draft = cars.some(c => {
        const dx = c.at.x - rp.x, dz = c.at.z - rp.z, d = Math.hypot(dx, dz)
        if (d < STYLE.slip.minM || d > STYLE.slip.maxM) return false
        if (c.heading === undefined || (c.speed ?? 0) < STYLE.slip.minCarMps) return false
        return angDiff(Math.atan2(dx, dz), rh) < STYLE.slip.angleRad && angDiff(c.heading, rh) < STYLE.slip.angleRad
      })
      if (draft) { slipAcc += dt; if (slipAcc >= STYLE.slip.chunkS) { slipAcc -= STYLE.slip.chunkS; score('slipstream', STYLE.slip.points) } }
      else slipAcc = Math.max(0, slipAcc - dt)
    } else slipAcc = 0

    // speed hold
    if (spd >= STYLE.hold.minMps) { holdAcc += dt; if (holdAcc >= STYLE.hold.chunkS) { holdAcc -= STYLE.hold.chunkS; score('speedHold', STYLE.hold.points) } }
    else holdAcc = 0

    if (moves > 0) {
      if (spd < STYLE.hold.minMps) idle += dt; else idle = 0
      if (spd < STYLE.minMps || idle >= STYLE.timeoutS) bank()
    }
  }

  return {
    tick,
    get combo() { return moves },
    get multiplier() { return mult },
    get points() { return points },
    hud: () => moves > 0 ? `🔥 ×${mult} · ${Math.round(points)}` : null,
  }
}
