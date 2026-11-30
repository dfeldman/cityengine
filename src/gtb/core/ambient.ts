/**
 * GTB ambient street events: one random GTA-style happening at a time while free roaming (tourist asking the way,
 * unlocked Vélib', pigeon ambush, blocked bike lane, street race, busker tempo) plus passer-by shouts.
 * Pure of game internals: world + ui + markers only. The engine ticks it, and asks it for an L action.
 */
import type { GtbState, GtbUi, GtbWorld, MarkerHandle, Markers, SpeakerLook, XZ } from '../api.ts'
import { PLACES } from '../content/places.ts'
import { STRANGER_LINES } from '../content/flavour.ts'
import { VENDORS } from '../content/food.ts'

// tunables
export const AMBIENT = {
  // (2026-11-29, owner: "in the first 5 minutes there is a long gap of just straight cycling": was 60–120 / 90–180)
  firstMinS: 25, firstMaxS: 45, gapMinS: 40, gapMaxS: 80,
  /** on a mission's plain ride to somewhere (no timer), the gap is this much longer: the mission has its own lines */
  travelGapX: 1.5,
  spawnMinM: 90, spawnMaxM: 170, leaveM: 300, expireS: 150, talkRadius: 6, talkMaxSpeed: 4.5,
  tourist: { money: 15, respect: 2 },
  velib: { money: 12, respect: 1, boost: 1.1, boostS: 40 },
  pigeon: { minSpeed: 6, seconds: 10, grace: 1.5, fine: 5, money: 5 },
  van: { radius: 6, money: 10, respect: 3 },
  race: { targetM: 600, tolM: 250, mps: 6.5, countdown: 3, arriveM: 15, money: 25, respect: 4, limitS: 180 },
  busker: { lo: 5, hi: 8, seconds: 15, outGrace: 3, limitS: 70, money: 12, respect: 2 },
  shoutMinSpeed: 9, shoutRadius: 6, shoutEveryS: 40,
  /** a food stand comes first in line below this much energy (couch mode's bar, 0–1) */
  vendor: { hungryBelow: 0.4 },
  /** a good bike left unlocked, owner inside: this long before they come out, s; respect for a clean getaway */
  // (cooldownS: a stolen bike sells at its full value in Gérard's garage, so a chance every few minutes out-earned the story)
  chance: { windowS: 25, respect: 2, cooldownS: 480 },
}

export type AmbientKind = 'tourist' | 'velib' | 'pigeon' | 'van' | 'race' | 'busker' | 'vendor' | 'chance'
const KINDS: AmbientKind[] = ['tourist', 'velib', 'pigeon', 'van', 'race', 'busker', 'vendor', 'chance']
/** the events that fit on a mission's way somewhere: they neither send the rider off the route nor change the bike */
export const TRAVEL_KINDS: readonly AmbientKind[] = ['tourist', 'pigeon', 'vendor']
/**
 * what the rider is doing: 'free' roaming (every event), 'travel' (a mission's untimed ride to somewhere: only
 * TRAVEL_KINDS, at longer gaps), 'busy' (a timed or tricky mission step, or wanted: nothing, and any event ends)
 */
export type AmbientMode = 'free' | 'travel' | 'busy'

export interface AmbientDeps {
  /** money (can be negative) and respect, with a toast */
  reward(money: number, respect?: number): void
  boost?(factor: number, seconds: number): void
  /** couch mode's energy bar, 0–1 (null: no bar) */
  energy?(): number | null
  /** give back this fraction of the bar */
  eat?(fraction: number): void
  money?(): number
  /** street-cred discount on food (core/rank.ts): price × this */
  priceMul?(): number
  /**
   * a steal chance (owner, 2026-11-29: "GTA solves this with … opportunities to steal"): park a good bike at p that the
   * engine's own L steals, with no heat while `quiet()` (the owner is inside); null when none can be placed
   */
  chanceBike?(p: XZ): { name: string; blurb: string; stolen(): boolean; remove(): void; loud(): void } | null
  rand?: () => number
}

export interface AmbientAction { text: string; run(): Promise<void> }
export interface Ambient {
  /** `mission`: a mission is running — cancel any event and stay quiet */
  /** `true` is 'busy', `false` 'free' (the old signature) */
  tick(dt: number, mode: AmbientMode | boolean): void
  /** an event running now */
  readonly active: boolean
  /** one the rider is in the middle of (a waiting tourist or van, not yet reached, is not) */
  readonly engaged: boolean
  /** bring the next event forward (core/pacing.ts, after a quiet stretch); false when none can start now */
  kick(): boolean
  /** the L action an event offers right now, if any */
  action(): AmbientAction | null
  /** debug/test: start one now (cancels the current) */
  start(kind: AmbientKind): boolean
  current(): AmbientKind | null
  cancel(): void
}

interface Ev {
  kind: AmbientKind
  handles: MarkerHandle[]
  /** where it stands (for the leave-distance rule); null once engaged */
  anchor: XZ | null
  age: number
  /** per-frame update; true = finished */
  update(dt: number): boolean
  /** whatever outlives the markers (a chance's parked bike), when the event ends any way at all */
  cleanup?(): void
  act?: { text: string; ok(): boolean; run(): Promise<void> }
}

const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)
const DIRS = ['north', 'north-east', 'east', 'south-east', 'south', 'south-west', 'west', 'north-west']
/** x east, z north */
export const compass = (from: XZ, to: XZ): number => Math.round(((Math.atan2(to.x - from.x, to.z - from.z) * 180 / Math.PI + 360) % 360) / 45) % 8
export const compassName = (i: number): string => DIRS[((i % 8) + 8) % 8]

const LANDMARKS = ['hotelDeVille', 'notreDame', 'louvre', 'concorde', 'arc', 'eiffel', 'invalides', 'bastille', 'republique', 'opera', 'pantheon', 'luxembourg',
  'montparnasse', 'sacreCoeur', 'pompidou', 'halles', 'orsay', 'gareDeLyon', 'placeVosges', 'moulinRouge', 'pontNeuf', 'stMichel']

const TOURISTS: SpeakerLook[] = [
  { name: 'Lost tourist', colour: '#ff9f43', emoji: '🧳' }, { name: 'Confused visitor', colour: '#54a0ff', emoji: '🗺️' },
  { name: 'Selfie-stick man', colour: '#ee5a6f', emoji: '🤳' }, { name: 'Bewildered cousin', colour: '#10ac84', emoji: '😵‍💫' },
]
const WRONG = [
  'He thanks you warmly, walks the opposite way, and is last seen in the Seine. A moule vendor fishes him out.',
  'Merci! (He boards a bus to Brussels. It was the right bus, for a different problem.)',
  'He nods gravely, consults his map upside down, and heads off confidently. Paris will deal with it.',
  '"Ah, of course!" He walks into a lamppost. "Is the lamppost also a landmark?"',
]
const PASSER = ['Ding! Ding! Oh. No bell.', 'Is that a Tour de France reject?', 'Bravo! Now brake!', 'You are going very fast for someone with no destination.',
  'Vélo! Vélo! Vélo!', 'Hey! Did you pay for those calves?', 'The bike lane is that way! Oh wait, you are in it. Carry on.']

export function createAmbient(world: GtbWorld, ui: GtbUi, markers: Markers, state: GtbState, deps: AmbientDeps): Ambient {
  const rand = deps.rand ?? Math.random
  const pick = <T>(a: readonly T[]): T => a[Math.floor(rand() * a.length)]
  const chance = (): number => rand()
  void state

  let ev: Ev | null = null
  let nextAt = AMBIENT.firstMinS + chance() * (AMBIENT.firstMaxS - AMBIENT.firstMinS)
  let clock = 0           // seconds of active free roaming
  let lastKind: AmbientKind | null = null
  let nextShout = AMBIENT.shoutEveryS * 0.5
  let shoutClock = 0
  let ref: XZ = { ...world.pos() }
  let dir: XZ | null = null

  const ride = (name: string, colour: string, emoji: string, text: string, ms?: number): void => {
    ui.line({ who: { name, colour, emoji }, text, mode: 'ride', ms }).catch(() => {})
  }
  const pitch = (text: string): void => ride('Jean-Michel', '#e8e8e8', '🚲', text)

  function track(me: XZ): void {
    if (dist(ref, me) >= 10) {
      const d = dist(ref, me)
      dir = { x: (me.x - ref.x) / d, z: (me.z - ref.z) / d }
      ref = { x: me.x, z: me.z }
    }
  }
  /** a rideable point ahead of the rider (falls back to anywhere in range) */
  function ahead(min = AMBIENT.spawnMinM, max = AMBIENT.spawnMaxM): XZ | null {
    const me = world.pos()
    let best: XZ | null = null, bestScore = -2
    for (let i = 0; i < 12; i++) {
      const p = world.randomStreetPoint(me, min, max)
      if (!p) continue
      const d = dist(me, p) || 1
      const score = dir ? ((p.x - me.x) * dir.x + (p.z - me.z) * dir.z) / d : 0
      if (score > bestScore) { best = p; bestScore = score }
      if (score > 0.6) break
    }
    return best
  }
  const nearLandmark = (min: number, max: number, near: XZ, target: number): { key: string; at: XZ } | null => {
    let best: { key: string; at: XZ } | null = null, bd = Infinity
    for (const key of LANDMARKS) {
      const pl = PLACES[key]
      if (!pl) continue
      const raw = world.toLocal(pl)
      const d = dist(near, raw)
      if (d < min || d > max) continue
      const score = Math.abs(d - target) + chance() * 80
      if (score < bd) { bd = score; best = { key, at: world.snap(raw) ?? raw } }
    }
    return best
  }
  const nameOf = (key: string): string => PLACES[key]?.name ?? key
  const hold = async <T>(f: () => Promise<T>): Promise<T> => { world.hold(true); try { return await f() } finally { world.hold(false) } }
  const toast = (t: string, ms?: number): void => ui.toast(t, ms)

  // ------------------------------------------------------------------ events
  function mkTourist(): Ev | null {
    const p = ahead(); if (!p) return null
    const look = pick(TOURISTS)
    const h = markers.npc(p, look)
    const bt = markers.beacon(p, look.colour)
    toast('🧳 Someone ahead is waving at you frantically.')
    pitch('A tourist is waving at me. Statistically he wants directions or my wallet.')
    const e: Ev = {
      kind: 'tourist', handles: [h, bt], anchor: p, age: 0, update: () => false,
      act: {
        text: `L — Talk to the ${look.name.toLowerCase()}`,
        ok: () => dist(world.pos(), p) <= AMBIENT.talkRadius && world.speed() <= AMBIENT.talkMaxSpeed,
        async run() {
          e.anchor = null
          const lm = nearLandmark(300, 4000, p, 1200) ?? nearLandmark(0, 99999, p, 1500)
          if (!lm) { await hold(() => ui.line({ who: look, text: 'Pardon... never mind, I found it. It was in my pocket.' })); return end() }
          const right = compass(p, lm.at)
          const wrong = [...DIRS.keys()].filter(i => i !== right && ![(right + 4) % 8].includes(i))
          const w1 = pick(wrong), opts = [right, w1, pick(wrong.filter(i => i !== w1))]
          for (let i = opts.length - 1; i > 0; i--) { const j = Math.floor(chance() * (i + 1)); [opts[i], opts[j]] = [opts[j], opts[i]] }
          const km = Math.round(dist(p, lm.at) / 100) / 10
          const i = await hold(() => ui.line({
            who: look, text: `Excuse me, bicycle man! Which way to ${nameOf(lm.key)}? My phone says "walk 3 metres" and then dies.`,
            choices: opts.map(d => `That way — ${compassName(d)}, about ${km} km`),
          }))
          if (i >= 0 && opts[i] === right) {
            await hold(() => ui.line({ who: look, text: `${nameOf(lm.key)}! Wonderful! You are the first honest person in Paris! Here, for your trouble.` }))
            deps.reward(AMBIENT.tourist.money, AMBIENT.tourist.respect)
          } else {
            await hold(() => ui.line({ who: look, text: pick(WRONG) }))
            toast('🧭 Wrong way. The tourist has gone to find his own destiny.')
          }
          end()
        },
      },
    }
    return e
  }

  function mkVelib(): Ev | null {
    const p = ahead(); if (!p) return null
    const h = markers.bike(p, '#3fb950', '#ffffff', rand() * Math.PI * 2)
    const bt = markers.beacon(p, '#fff3a0')
    toast("✨ A Vélib' glints on the kerb ahead. Unlocked.")
    pitch("An unlocked Vélib'. Somebody's careless. Somebody's about to be lucky.")
    return {
      kind: 'velib', handles: [h, bt], anchor: p, age: 0, update: () => false,
      act: {
        text: "L — Take the unlocked Vélib'",
        ok: () => dist(world.pos(), p) <= 4,
        async run() {
          deps.reward(AMBIENT.velib.money, AMBIENT.velib.respect)
          deps.boost?.(AMBIENT.velib.boost, AMBIENT.velib.boostS)
          toast("🚲 Finders keepers, says Article 0 of the Code Civil. No heat — it was practically a gift.", 5000)
          end()
        },
      },
    }
  }

  function mkPigeon(): Ev {
    ride('Pigeon', '#8395a7', '🐦', 'Coo. (Translation: I have been saving this since breakfast.)')
    toast('🐦 PIGEON AMBUSH — keep above 6 m/s for 10 s!', 4000)
    let ok = 0, below = 0
    return {
      kind: 'pigeon', handles: [], anchor: null, age: 0,
      update(dt) {
        if (world.speed() >= AMBIENT.pigeon.minSpeed) below = 0; else below += dt
        if (below > AMBIENT.pigeon.grace) {
          deps.reward(-AMBIENT.pigeon.fine)
          toast(`🐦💩 SPLAT. Dry-cleaning: −€${AMBIENT.pigeon.fine}. C'est la vie.`, 4500)
          return true
        }
        ok += dt
        if (ok >= AMBIENT.pigeon.seconds) {
          deps.reward(AMBIENT.pigeon.money, 1)
          toast('🐦 Outpaced! The pigeon files a complaint with the Mairie.', 4000)
          return true
        }
        return false
      },
    }
  }

  function mkVan(): Ev | null {
    const p = ahead(); if (!p) return null
    const look: SpeakerLook = { name: 'Delivery van (hazards ON)', colour: '#ffa502', emoji: '🚚' }
    const h = markers.npc(p, look)
    const bt = markers.beacon(p, '#ffa502')
    toast('🚚 A delivery van is blocking the bike lane ahead. Ride past it and make your feelings known.', 5000)
    pitch('"Two minutes, I am only two minutes." — every delivery driver, for forty minutes.')
    return {
      kind: 'van', handles: [h, bt], anchor: p, age: 0,
      update() {
        if (dist(world.pos(), p) <= AMBIENT.van.radius && world.speed() > 2) {
          deps.reward(AMBIENT.van.money, AMBIENT.van.respect)
          ride('Delivery driver', '#ffa502', '🚚', 'Two minutes! TWO MINUTES! Ah, the cyclist is gone. As predicted.')
          return true
        }
        return false
      },
    }
  }

  function mkRace(): Ev | null {
    const me = world.pos()
    const lm = nearLandmark(AMBIENT.race.targetM - AMBIENT.race.tolM, AMBIENT.race.targetM + AMBIENT.race.tolM, me, AMBIENT.race.targetM)
    if (!lm) return null
    const route = world.routePath(me, lm.at, 5)
    if (!route || route.length < 8) return null
    const start = world.snap({ x: me.x + 3, z: me.z + 3 }) ?? me
    const rider = markers.rider(start, '#ff5252')
    const goal = markers.beacon(lm.at, '#ff5252')
    const name = nameOf(lm.key)
    toast(`🏁 STREET RACE to ${name}! The courier starts in ${AMBIENT.race.countdown} s.`, 5000)
    ride('Courier', '#ff5252', '🛵', `Oi, grand-père! First to ${name} wins. Loser buys the croissants. Trois, deux, un...`)
    const path = [start, ...route]
    let t = 0, announced = false
    return {
      kind: 'race', handles: [rider, goal], anchor: null, age: 0,
      update(dt) {
        t += dt
        const run = Math.max(0, t - AMBIENT.race.countdown) * AMBIENT.race.mps
        const seg = Math.min(path.length - 1, run / 5), i = Math.floor(seg), f = seg - i
        const a = path[i], b = path[Math.min(path.length - 1, i + 1)]
        rider.move({ x: a.x + (b.x - a.x) * f, z: a.z + (b.z - a.z) * f }, Math.atan2(b.x - a.x, b.z - a.z))
        if (t >= AMBIENT.race.countdown && !announced) { announced = true; toast('🏁 GO!', 1500) }
        if (dist(world.pos(), lm.at) <= AMBIENT.race.arriveM) {
          deps.reward(AMBIENT.race.money, AMBIENT.race.respect)
          toast('🏆 You beat a professional courier on a heavy bike. Legs of a champion.', 4500)
          return true
        }
        if (seg >= path.length - 1 || t > AMBIENT.race.limitS) {
          toast('🛵 The courier wins. "Ok boomer-on-a-bike." You owe him croissants in spirit.', 4500)
          return true
        }
        return false
      },
    }
  }

  function mkBusker(): Ev | null {
    const p = ahead(); if (!p) return null
    const look: SpeakerLook = { name: 'Busker', colour: '#a55eea', emoji: '🎻' }
    const h = markers.npc(p, look)
    const bt = markers.beacon(p, '#a55eea')
    toast('🎻 A busker is trying to get your attention.')
    let ridingT = 0, inBand = 0, out = 0, last = -1
    const e: Ev = {
      kind: 'busker', handles: [h, bt], anchor: p, age: 0,
      update(dt) {
        if (!ridingT) return false
        ridingT += dt
        const s = world.speed()
        if (s >= AMBIENT.busker.lo && s <= AMBIENT.busker.hi) { inBand += dt; out = 0 } else out += dt
        if (out > AMBIENT.busker.outGrace && inBand > 0) { inBand = 0; toast(`🎻 Off tempo! Hold ${AMBIENT.busker.lo}–${AMBIENT.busker.hi} m/s. Start again.`, 2500) }
        const k = Math.floor(inBand / 5)
        if (k !== last && k > 0) { last = k; toast(`🎻 In time… ${Math.floor(inBand)}/${AMBIENT.busker.seconds} s`, 1500) }
        if (inBand >= AMBIENT.busker.seconds) {
          deps.reward(AMBIENT.busker.money, AMBIENT.busker.respect)
          ride('Busker', look.colour, look.emoji, 'Magnifique! You have the rhythm of a metronome and the soul of a pigeon. Take this.')
          return true
        }
        if (ridingT > AMBIENT.busker.limitS) { toast('🎻 The busker gives up. "You ride like my ex-wife sings."', 4000); return true }
        return false
      },
      act: {
        text: 'L — Talk to the busker',
        ok: () => dist(world.pos(), p) <= AMBIENT.talkRadius && world.speed() <= AMBIENT.talkMaxSpeed,
        async run() {
          const i = await hold(() => ui.line({
            who: look,
            text: `Monsieur! My accordion needs a tempo. Ride a lap of the block, steady between ${AMBIENT.busker.lo} and ${AMBIENT.busker.hi} m/s for ${AMBIENT.busker.seconds} seconds, and I shall play the soundtrack of your life.`,
            choices: ['Deal. Play it, maestro.', 'I only ride to silence.'],
          }))
          if (i === 0) { e.anchor = null; ridingT = 0.001; toast(`🎻 Hold ${AMBIENT.busker.lo}–${AMBIENT.busker.hi} m/s for ${AMBIENT.busker.seconds} s.`, 3500) } else end()
        },
      },
    }
    return e
  }

  function mkVendor(): Ev | null {
    const p0 = ahead(AMBIENT.spawnMinM * 0.6, AMBIENT.spawnMaxM * 0.8); if (!p0) return null
    // at the kerb, not in the traffic lane (core/bikes.ts places parked bikes the same way)
    const kerb = (world as GtbWorld & { kerb?(p: XZ, side: number): { at: XZ; heading: number } | null }).kerb
    const p = kerb?.call(world, p0, rand() < 0.5 ? 1 : -1)?.at ?? p0
    const v = pick(VENDORS)
    const look = { name: v.name, colour: v.colour, emoji: v.emoji }
    const h = markers.npc(p, look)
    const bt = markers.beacon(p, v.colour)
    // a real stall in front of the seller, its table towards the rider (render/market-stalls.ts)
    const st = markers.stall?.(p, world.pos(), Math.floor(rand() * 1000), v.stall)
    toast(v.spotted, 4500)
    const e: Ev = {
      kind: 'vendor', handles: st ? [h, bt, st] : [h, bt], anchor: p, age: 0, update: () => false,
      act: {
        text: `L — ${v.emoji} Buy food (${v.name.toLowerCase()})`,
        ok: () => dist(world.pos(), p) <= AMBIENT.talkRadius * 1.5 && world.speed() <= AMBIENT.talkMaxSpeed,
        async run() {
          e.anchor = null
          const cash = deps.money?.() ?? Infinity
          const mul = deps.priceMul?.() ?? 1
          const price = (it0: { price: number }): number => Math.max(1, Math.round(it0.price * mul))
          const i = await hold(() => ui.line({
            who: look, text: v.greet,
            choices: [...v.items.map(it => `${it.name} — €${price(it)}${price(it) > cash ? ' (skint)' : ''}`), 'Non merci'],
          }))
          const it = v.items[i]
          if (!it) { toast(`${v.emoji} Another time.`); return end() }
          if (price(it) > cash) { toast(`${v.emoji} €${price(it)}? You have €${cash}. The ${v.name.toLowerCase()} pities you, but not for free.`, 4500); return end() }
          deps.reward(-price(it))
          deps.eat?.(it.energy)
          if (it.boost) deps.boost?.(it.boost.factor, it.boost.seconds)
          toast(`${v.emoji} ${it.line}${deps.energy?.() != null ? `  ⚡ +${Math.round(it.energy * 100)}%` : ''}`, 5000)
          end()
        },
      },
    }
    return e
  }

  let lastChance = -Infinity
  function mkChance(): Ev | null {
    if (!deps.chanceBike || clock - lastChance < AMBIENT.chance.cooldownS) return null
    lastChance = clock
    const p = ahead(AMBIENT.spawnMinM * 0.5, AMBIENT.spawnMaxM * 0.7); if (!p) return null
    const b = deps.chanceBike(p); if (!b) return null
    const bt = markers.beacon(p, '#7dff9a')
    toast(`🔓 ${b.name}, unlocked outside a café ahead. The owner just went in for an espresso. ${AMBIENT.chance.windowS} seconds, maybe.`, 6000)
    pitch(`Unlocked. Untouched. Unwatched. ${b.name}. I am not saying I will. I am saying the universe is asking.`)
    let left = AMBIENT.chance.windowS
    return {
      kind: 'chance', handles: [bt], anchor: p, age: 0,
      cleanup: () => { b.loud(); b.remove() },
      update(dt) {
        if (b.stolen()) {
          deps.reward(0, AMBIENT.chance.respect)
          toast(`🤫 Clean getaway. By the time the espresso is finished, so are you. +${AMBIENT.chance.respect} respect`, 5000)
          return true
        }
        left -= dt
        if (left <= 0) {
          b.loud()
          if (dist(world.pos(), p) < 40) toast("☕ The owner comes out, sees you eyeing their bike, and locks it with a look that could curdle milk.", 5000)
          b.remove()
          return true
        }
        return false
      },
    }
  }

  const makers: Record<AmbientKind, () => Ev | null> = { tourist: mkTourist, velib: mkVelib, pigeon: mkPigeon, van: mkVan, race: mkRace, busker: mkBusker, vendor: mkVendor, chance: mkChance }

  function end(): void {
    if (!ev) return
    for (const h of ev.handles) h.remove()
    ev.cleanup?.()
    ev = null
    nextAt = clock + AMBIENT.gapMinS + chance() * (AMBIENT.gapMaxS - AMBIENT.gapMinS)
  }
  function begin(kind: AmbientKind): boolean {
    if (ev) end()
    const e = makers[kind]()
    if (!e) return false
    ev = e; lastKind = kind
    return true
  }

  // ------------------------------------------------------------------ passer-by shouts
  function shouts(me: XZ): void {
    if (shoutClock < nextShout || world.speed() < AMBIENT.shoutMinSpeed) return
    if (!world.walkers().some(w => dist(w.at, me) <= AMBIENT.shoutRadius)) return
    shoutClock = 0
    nextShout = AMBIENT.shoutEveryS * (0.9 + chance() * 0.4)
    const text = chance() < 0.5 ? pick(STRANGER_LINES) : pick(PASSER)
    ride('Passer-by', '#bbbbbb', '🗣️', text)
  }

  // ------------------------------------------------------------------ the tick
  let mode: AmbientMode = 'free'
  const pool = (): AmbientKind[] => {
    const ks = mode === 'travel' ? [...TRAVEL_KINDS] : KINDS
    return ks.length > 1 ? ks.filter(k => k !== lastKind) : ks
  }
  function tick(dt: number, m: AmbientMode | boolean): void {
    mode = m === true ? 'busy' : m === false ? 'free' : m
    const me = world.pos()
    track(me)
    if (mode === 'busy' || (mode === 'travel' && ev && !TRAVEL_KINDS.includes(ev.kind))) { if (ev) end(); if (mode === 'busy') return }
    if (world.paused() || ui.busy()) return
    clock += mode === 'travel' ? dt / AMBIENT.travelGapX : dt   // longer gaps on a mission's way
    shoutClock += dt
    if (ev) {
      ev.age += dt
      const done = ev.update(dt)
      if (done || (ev.anchor && (dist(me, ev.anchor) > AMBIENT.leaveM || ev.age > AMBIENT.expireS))) end()
    } else if (clock >= nextAt) {
      if (!kick()) nextAt = clock + 20
    }
    shouts(me)
  }

  function kick(): boolean {
    if (ev || mode === 'busy') return false
    const ks = pool()
    // hungry: food first
    const e = deps.energy?.() ?? null
    if (e !== null && e < AMBIENT.vendor.hungryBelow && ks.includes('vendor')) begin('vendor')
    for (let tries = 0; tries < 4 && !ev; tries++) begin(pick(ks))
    return !!ev
  }

  return {
    tick, kick,
    get active() { return !!ev },
    get engaged() { return !!ev && ev.anchor === null },
    action: () => (ev?.act && ev.act.ok() ? { text: ev.act.text, run: ev.act.run } : null),
    start: begin,
    current: () => ev?.kind ?? null,
    cancel: end,
  }
}
