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
  race: { ignoreS: 20, callEveryS: 20, zoeShare: 0.35, targetM: 600, tolM: 250, mps: 6.5, countdown: 3, arriveM: 15, money: 25, respect: 4, limitS: 180 },
  busker: { lo: 5, hi: 8, seconds: 15, outGrace: 3, limitS: 70, money: 12, respect: 2 },
  shoutMinSpeed: 9, shoutRadius: 6, shoutEveryS: 40,
  /** a food stand comes first in line below this much energy (couch mode's bar, 0–1) */
  vendor: { hungryBelow: 0.4 },
  /** a good bike left unlocked, owner inside: this long before they come out, s; respect for a clean getaway */
  // (cooldownS: a stolen bike sells at its full value in Gérard's garage, so a chance every few minutes out-earned the story)
  chance: { windowS: 25, respect: 2, cooldownS: 480 },
  /** a yapping dog: hold minSpeed for seconds to outrun it; slower than that for `grace` s and it eats your sandwich (−fine) */
  dog: { minSpeed: 5, seconds: 14, grace: 1.5, fine: 3, money: 4, respect: 1, backM: 4 },
  /** a fan at the kerb: pass within radiusM at lo–hi m/s for a high five; faster is a near-amputation */
  highfive: { radiusM: 2.5, lo: 3, hi: 8, money: 5, respect: 2, seeM: 25 },
  /** a dropped baguette: ride through it within limitS (catch radius catchM) for a snack */
  baguette: { catchM: 3.5, limitS: 45, money: 2, energy: 0.15 },
  /** a demonstration: crowdMin–crowdMax marchers across the street, spread spreadM apart; L to chant for a block */
  manif: { crowdMin: 3, crowdMax: 5, spreadM: 2.5, respect: 3, limitS: 90 },
  /** a flash mob of crowdMin–crowdMax dancers: ride within joinM of the middle at ≤ joinMaxSpeed m/s to join (respect); faster scatters them */
  flashmob: { crowdMin: 4, crowdMax: 6, spreadM: 1.8, joinM: 6, joinMaxSpeed: 4.5,   // (4 m / 3.5 m/s judged a rider still braking)
    respect: 3, limitS: 90 },
  /** a wedding party at the kerb: pass within radiusM; with a bell L rings it (respect bellRespect), without it L waves (respect waveRespect) */
  wedding: { radiusM: 6, bellRespect: 4, waveRespect: 1, limitS: 90 },
  /** a courier offers a shortcut: stay within followM of her for followS s (she rides mps, from a point routeMinM–routeMaxM away); beyond goneM she is gone */
  shortcut: { routeMinM: 300, routeMaxM: 500, minPathM: 200, mps: 7, followM: 25, followS: 25, goneM: 60, boost: 1.15, boostS: 30, respect: 1, limitS: 90 },
}

export type AmbientKind = 'tourist' | 'velib' | 'pigeon' | 'van' | 'race' | 'busker' | 'vendor' | 'chance' | 'dog' | 'highfive' | 'baguette' | 'manif' | 'flashmob' | 'wedding' | 'shortcut'
const KINDS: AmbientKind[] = ['tourist', 'velib', 'pigeon', 'van', 'race', 'busker', 'vendor', 'chance', 'dog', 'highfive', 'baguette', 'manif', 'flashmob', 'wedding', 'shortcut']
/** the events that fit on a mission's way somewhere: they neither send the rider off the route nor change the bike */
export const TRAVEL_KINDS: readonly AmbientKind[] = ['tourist', 'pigeon', 'vendor', 'dog', 'highfive', 'baguette']   // (not the flash mob: joining is a detour)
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
  /** Zoé may be the one who challenges JM to a street race (after story3, JM riding) */
  zoeRaces?(): boolean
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
  /** where the current event waits to be reached (null once engaged, or none) — a map blip */
  at?(): XZ | null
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
    // now and then it's Zoé herself (once JM knows her, and only when he's the one riding): her own body on the bike
    const zoe = !!deps.zoeRaces?.() && rand() < AMBIENT.race.zoeShare
    const rider = zoe ? markers.rider(start, '#e3a72f', 'zoe') : markers.rider(start, '#ff5252')
    const goal = markers.beacon(lm.at, '#ff5252')
    const name = nameOf(lm.key)
    toast(`🏁 STREET RACE to ${name}! ${zoe ? 'Zoé' : 'The courier'} starts in ${AMBIENT.race.countdown} s.`, 5000)
    if (zoe) ride('Zoé', '#e3a72f', '🚲', `race you to ${name}. loser explains to gérard why we're late. trois. deux. (she's already gone)`)
    else ride('Courier', '#ff5252', '🛵', `Oi, grand-père! First to ${name} wins. Loser buys the croissants. Trois, deux, un...`)
    const path = [start, ...route]
    let t = 0, announced = false
    // not racing (no progress towards the finish for ignoreS) ends it: an ignored race held everything else up for 3 min
    let bestD = dist(me, lm.at), stale = 0, nextCall = AMBIENT.race.countdown + AMBIENT.race.callEveryS
    const who = zoe ? 'Zoé' : 'The courier'
    return {
      kind: 'race', handles: [rider, goal], anchor: null, age: 0,
      update(dt) {
        t += dt
        const run = Math.max(0, t - AMBIENT.race.countdown) * AMBIENT.race.mps
        const seg = Math.min(path.length - 1, run / 5), i = Math.floor(seg), f = seg - i
        const a = path[i], b = path[Math.min(path.length - 1, i + 1)]
        const rivalAt = { x: a.x + (b.x - a.x) * f, z: a.z + (b.z - a.z) * f }
        rider.move(rivalAt, Math.atan2(b.x - a.x, b.z - a.z))
        if (t >= AMBIENT.race.countdown && !announced) { announced = true; toast('🏁 GO!', 1500) }
        const dNow = dist(world.pos(), lm.at)
        // (only while riding, after the countdown: a red light is not quitting)
        if (dNow < bestD - 5) { bestD = dNow; stale = 0 } else if (announced && world.speed() > 1.5) stale += dt
        if (announced && stale > AMBIENT.race.ignoreS) {
          toast(zoe ? '🚲 Zoé looks back, sees you sightseeing, and waves without turning round. Race abandoned. By you.' : '🛵 The courier shrugs: "Not racing? Fine." Race over.', 4000)
          return true
        }
        if (announced && t >= nextCall) {
          nextCall = t + AMBIENT.race.callEveryS
          // like with like: both as the crow flies to the finish
          const dThem = dist(rivalAt, lm.at)
          toast(dThem < dNow ? `🏁 ${who} is ahead — ${Math.round(dNow)} m to go` : `🏁 You lead! ${Math.round(dNow)} m to ${name}`, 2500)
        }
        if (dist(world.pos(), lm.at) <= AMBIENT.race.arriveM) {
          deps.reward(AMBIENT.race.money, AMBIENT.race.respect)
          toast(zoe ? '🏆 You beat Zoé. She says she let you. She did not let you. ♥' : '🏆 You beat a professional courier on a heavy bike. Legs of a champion.', 4500)
          return true
        }
        if (seg >= path.length - 1 || t > AMBIENT.race.limitS) {
          toast(zoe ? '🚲 Zoé wins. "ok boomer-on-a-bike." She is already holding two croissants. One is yours. Probably.' : '🛵 The courier wins. "Ok boomer-on-a-bike." You owe him croissants in spirit.', 4500)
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
    const p = ahead(AMBIENT.spawnMinM * 0.5, AMBIENT.spawnMaxM * 0.7); if (!p) return null
    const b = deps.chanceBike(p); if (!b) return null
    lastChance = clock   // (only once one is really there)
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

  function mkDog(): Ev {
    const look: SpeakerLook = { name: 'Small dog', colour: '#c8a165', emoji: '🐕' }
    const behind = (): XZ => { const me = world.pos(), d = dir ?? { x: 1, z: 0 }, q = { x: me.x - d.x * AMBIENT.dog.backM, z: me.z - d.z * AMBIENT.dog.backM }; return world.snap(q) ?? q }
    const h = markers.npc(behind(), look)
    toast(`🐕 A small dog bolts after you, yapping — keep above ${AMBIENT.dog.minSpeed} m/s for ${AMBIENT.dog.seconds} s!`, 4500)
    ride('Small dog', look.colour, look.emoji, 'Yap yap YAP. (Translation: that sandwich is mine, cycliste.)')
    let ok = 0, slow = 0
    return {
      kind: 'dog', handles: [h], anchor: null, age: 0,
      update(dt) {
        const me = world.pos(), d = dir ?? { x: 1, z: 0 }
        h.move(behind(), Math.atan2(d.x, d.z))
        void me
        if (world.speed() >= AMBIENT.dog.minSpeed) slow = 0; else slow += dt
        if (slow > AMBIENT.dog.grace) {
          deps.reward(-AMBIENT.dog.fine)
          toast(`🐕🥪 The dog steals your sandwich. Lunch: −€${AMBIENT.dog.fine}. He does not share.`, 4500)
          return true
        }
        ok += dt
        if (ok >= AMBIENT.dog.seconds) {
          deps.reward(AMBIENT.dog.money, AMBIENT.dog.respect)
          toast('🐕 Outrun! The dog sits down, panting, and reconsiders his life choices.', 4000)
          return true
        }
        return false
      },
    }
  }

  function mkHighfive(): Ev | null {
    const p = ahead(); if (!p) return null
    const look: SpeakerLook = { name: 'Tour fan', colour: '#f1c40f', emoji: '🙌' }
    const h = markers.npc(p, look)
    const bt = markers.beacon(p, '#f1c40f')
    toast('🙌 A fan at the kerb holds out a hand. Pass close, at a friendly pace.')
    ride('Tour fan', look.colour, look.emoji, 'Allez, allez, allez! Tape-moi la main, champion!')
    const c = AMBIENT.highfive
    let near = false
    return {
      kind: 'highfive', handles: [h, bt], anchor: p, age: 0,
      update() {
        const d = dist(world.pos(), p), s = world.speed()
        if (d <= c.radiusM) {
          if (s > c.hi) { toast('🙌 You nearly took his arm off! He is still waving it, in a new direction.', 4500); return true }
          if (s >= c.lo) {
            deps.reward(c.money, c.respect)
            toast('🙌 CLAP! A perfect high five. The crowd of one goes wild.', 4000)
            return true
          }
          return false   // too slow: he is still holding his hand out
        }
        if (d <= c.seeM) near = true
        if (near && d > c.seeM + 10) { toast('🙌 You missed him. He lowers his hand and shouts "Même pas un bonjour!"', 3500); return true }
        return false
      },
    }
  }

  function mkBaguette(): Ev | null {
    const p = ahead(); if (!p) return null
    const look: SpeakerLook = { name: 'Dropped baguette', colour: '#d9a441', emoji: '🥖' }
    const h = markers.npc(p, look)
    const bt = markers.beacon(p, '#d9a441')
    toast('🥖 A bakery bike ahead just dropped a baguette! Ride through it before it hits the gutter.', 4500)
    ride('Boulanger', '#d9a441', '🥖', 'Ma baguette! Elle est tombée! Rattrapez-la, monsieur, c\'est pour le déjeuner du maire!')
    let left = AMBIENT.baguette.limitS
    return {
      kind: 'baguette', handles: [h, bt], anchor: p, age: 0,
      update(dt) {
        if (dist(world.pos(), p) <= AMBIENT.baguette.catchM) {
          deps.reward(AMBIENT.baguette.money, 0)
          deps.eat?.(AMBIENT.baguette.energy)
          toast('🥖 Caught it, one-handed! Crunchy, warm, and legally yours. Snack time.', 4500)
          return true
        }
        left -= dt
        if (left <= 0) { toast('🥖 The baguette hits the gutter. A pigeon is already negotiating.', 4000); return true }
        return false
      },
    }
  }

  function mkManif(): Ev | null {
    const p = ahead(); if (!p) return null
    const look: SpeakerLook = { name: 'Manifestant', colour: '#e74c3c', emoji: '📢' }
    const c = AMBIENT.manif
    const n = c.crowdMin + Math.floor(rand() * (c.crowdMax - c.crowdMin + 1))
    // across the street: perpendicular to the rider's heading
    const d = dir ?? { x: 1, z: 0 }
    const handles: MarkerHandle[] = []
    for (let i = 0; i < n; i++) {
      const o = (i - (n - 1) / 2) * c.spreadM
      const q = { x: p.x - d.z * o, z: p.z + d.x * o }
      handles.push(markers.npc(world.snap(q) ?? q, { ...look, emoji: pick(['📢', '🪧', '🚩']) }))
    }
    handles.push(markers.beacon(p, '#e74c3c'))
    toast('📢 MANIF! A demonstration fills the street ahead. Nobody is getting through. Join in, or take a side street.', 5000)
    pitch('A manif. In Paris. On a weekday. Truly, I am surprised by nothing.')
    let left = c.limitS
    const e: Ev = {
      kind: 'manif', handles, anchor: p, age: 0,
      update(dt) { left -= dt; if (left <= 0) { toast('📢 The march moves on towards République. The street is yours again.', 3500); return true } return false },
      act: {
        text: 'L — Join the chant for a block',
        ok: () => dist(world.pos(), p) <= AMBIENT.talkRadius * 2 && world.speed() <= AMBIENT.talkMaxSpeed,
        async run() {
          e.anchor = null
          const i = await hold(() => ui.line({
            who: look, text: 'Camarade à vélo! We are marching for... more bike lanes! Or fewer Mondays! Both! Chant with us!',
            choices: ['"Des pistes! Des pistes!"', '"Du pain! Du vélo! Du fromage!"', 'Sorry, wrong crowd.'],
          }))
          if (i === 0 || i === 1) {
            await hold(() => ui.line({ who: look, text: i === 0 ? 'DES PISTES! DES PISTES! You have the lungs of a revolution!' : 'DU FROMAGE! Magnifique. The slogan committee will hear of this.', mode: 'ride' }))
            deps.reward(0, c.respect)
            toast(`📢 You chant for a whole block, bell in hand. +${c.respect} respect`, 4500)
          } else toast('📢 The marchers wave you off, slightly offended. Détour, then.', 3500)
          end()
        },
      },
    }
    return e
  }

  function mkFlashmob(): Ev | null {
    const p = ahead(); if (!p) return null
    const c = AMBIENT.flashmob
    const n = c.crowdMin + Math.floor(rand() * (c.crowdMax - c.crowdMin + 1))
    const handles: MarkerHandle[] = []
    for (let i = 0; i < n; i++) {
      const a = (i / n) * Math.PI * 2, r = c.spreadM
      const q = { x: p.x + Math.cos(a) * r, z: p.z + Math.sin(a) * r }
      handles.push(markers.npc(world.snap(q) ?? q, { name: 'Danseur', colour: '#ff6bd6', emoji: i % 2 ? '🕺' : '💃' }))
    }
    handles.push(markers.beacon(p, '#ff6bd6'))
    toast('💃 FLASH MOB! A crowd bursts into dance ahead. Roll through the middle, slowly, and join in.', 5000)
    pitch('A flash mob. Do not make eye contact. Do not make eye contact. I am making eye contact.')
    let left = c.limitS
    return {
      kind: 'flashmob', handles, anchor: p, age: 0,
      update(dt) {
        if (dist(world.pos(), p) <= c.joinM) {
          if (world.speed() <= c.joinMaxSpeed) {
            deps.reward(0, c.respect)
            toast(`🕺 You wobble through the choreography with total commitment. The crowd roars. +${c.respect} respect`, 4500)
          } else toast('📱 You scatter a flash mob — 400 phones filmed it. You are already trending, in the wrong way.', 4500)
          return true
        }
        left -= dt
        if (left <= 0) { toast('💃 The flash mob finishes its number, bows, and vanishes into the Métro.', 3500); return true }
        return false
      },
    }
  }

  function mkWedding(): Ev | null {
    const p0 = ahead(AMBIENT.spawnMinM * 0.6, AMBIENT.spawnMaxM * 0.8); if (!p0) return null
    const kerb = (world as GtbWorld & { kerb?(p: XZ, side: number): { at: XZ; heading: number } | null }).kerb
    const p = kerb?.call(world, p0, rand() < 0.5 ? 1 : -1)?.at ?? p0
    const c = AMBIENT.wedding
    const look: SpeakerLook = { name: 'Bride', colour: '#ffffff', emoji: '👰' }
    const handles: MarkerHandle[] = [markers.npc(p, look)]
    for (let i = 0; i < 2; i++) { const q = { x: p.x + (i ? 1.4 : -1.4), z: p.z + 0.8 }; handles.push(markers.npc(world.snap(q) ?? q, { name: 'Guest', colour: '#9b59b6', emoji: i ? '🤵' : '🎩' })) }
    handles.push(markers.beacon(p, '#ffffff'))
    toast('👰 A wedding party waves from the kerb ahead. Confetti is imminent.', 4500)
    ride('Bride', look.colour, look.emoji, 'Monsieur le cycliste! Un petit signe pour les mariés!')
    const hasBell = (): boolean => state.items.some(i => /bell/i.test(i))
    let left = c.limitS
    return {
      kind: 'wedding', handles, anchor: p, age: 0,
      update(dt) { left -= dt; if (left <= 0) { toast('👰 The wedding party heads into the mairie. Vive les mariés, anyway.', 3500); return true } return false },
      act: {
        get text() { return hasBell() ? 'L — Ring for the newlyweds' : 'L — Wave' },
        ok: () => dist(world.pos(), p) <= c.radiusM,
        async run() {
          if (hasBell()) {
            deps.reward(0, c.bellRespect)
            toast(`🔔 Ding-ding! Confetti everywhere, a guest weeps, the bride tips her bouquet at you. +${c.bellRespect} respect`, 5000)
          } else {
            deps.reward(0, c.waveRespect)
            toast(`👋 You wave. They wave back. Somebody mutters you could have had a bell. +${c.waveRespect} respect`, 4500)
          }
          end()
        },
      },
    }
  }

  function mkShortcut(): Ev | null {
    const me = world.pos(), c = AMBIENT.shortcut
    const goal = world.randomStreetPoint(me, c.routeMinM, c.routeMaxM); if (!goal) return null
    const route = world.routePath(me, goal, 5)
    if (!route || route.length < 2) return null
    const start = world.snap({ x: me.x + 3, z: me.z + 3 }) ?? me
    const path = [start, ...route]
    const cum = [0]
    for (let i = 1; i < path.length; i++) cum.push(cum[i - 1] + dist(path[i - 1], path[i]))
    const total = cum[cum.length - 1]
    if (total < c.minPathM) return null
    const rider = markers.rider(start, '#4ecdc4')
    toast('🛵 A courier slows beside you: "Suis-moi! I know a shortcut!" Stay close.', 5000)
    ride('Courier', '#4ecdc4', '🛵', 'Suis-moi, grand-père! Un raccourci! (It is mostly legal.)')
    let t = 0, near = 0
    return {
      kind: 'shortcut', handles: [rider], anchor: null, age: 0,
      update(dt) {
        t += dt
        const run = Math.min(total, t * c.mps)
        let i = 1; while (i < cum.length - 1 && cum[i] < run) i++
        const a = path[i - 1], b = path[i], f = cum[i] > cum[i - 1] ? (run - cum[i - 1]) / (cum[i] - cum[i - 1]) : 0
        const at = { x: a.x + (b.x - a.x) * f, z: a.z + (b.z - a.z) * f }
        rider.move(at, Math.atan2(b.x - a.x, b.z - a.z))
        const d = dist(world.pos(), at)
        if (d > c.goneM) { toast('🛵 The courier disappears round a corner. "Trop lent!" No harm done.', 3500); return true }
        if (d <= c.followM) near += dt
        if (near >= c.followS) {
          deps.boost?.(c.boost, c.boostS)
          deps.reward(0, c.respect)
          toast('🛵 She skids to a stop: "Tiens — lights are green all the way down. Trust me." Tailwind!', 5000)
          return true
        }
        if (run >= total || t > c.limitS) { toast('🛵 The shortcut ends at a dead end and a very smug cat. Courier gone.', 3500); return true }
        return false
      },
    }
  }

  const makers: Record<AmbientKind, () => Ev | null> = { tourist: mkTourist, velib: mkVelib, pigeon: mkPigeon, van: mkVan, race: mkRace, busker: mkBusker, vendor: mkVendor, chance: mkChance,
    dog: mkDog, highfive: mkHighfive, baguette: mkBaguette, manif: mkManif, flashmob: mkFlashmob, wedding: mkWedding, shortcut: mkShortcut }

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
    at: () => (ev?.anchor ? { ...ev.anchor } : null),
    action: () => (ev?.act && ev.act.ok() ? { text: ev.act.text, run: ev.act.run } : null),
    start: begin,
    current: () => ev?.kind ?? null,
    cancel: end,
  }
}
