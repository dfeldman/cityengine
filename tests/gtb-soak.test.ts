import { describe, expect, it } from 'vitest'
import type { BikeTheft, DialogueLine, GtbUi, GtbWorld, MarkerHandle, Markers, MissionDef, NpcDef, WantedSystem, XZ } from '../src/gtb/api.ts'
import { createRuntimeWith, type GtbContent } from '../src/gtb/core/engine.ts'
import { defaultState } from '../src/gtb/core/state.ts'
import { PHONE_CALLS } from '../src/gtb/content/calls.ts'
import { SEGMENTS } from '../src/gtb/content/segments.ts'

/**
 * Headless soak of the GTB runtime: a fake rider rides a random walk (with stops, errands to markers, segment runs),
 * fake walkers/cars/cops move around it, and the runtime is ticked for ~30 simulated minutes at dt = 0.1 with random
 * interventions (wanted stars, busts, missions, keys, the phone). Asserts nothing throws, markers stay bounded, the GPS
 * pin is not leaked, money stays finite, and each pacing beat (call, street event, gig, style bank) happened.
 */

const SIM_S = 1800, DT = 0.1, FLUSH_EVERY = 5
const flush = (): Promise<void> => new Promise(r => setImmediate(r))

/** mulberry32: a seeded rng so a failure replays */
function rng(seed: number): () => number {
  let a = seed >>> 0
  return () => { a = (a + 0x6D2B79F5) >>> 0; let t = a; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
}

const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

function build(seed: number) {
  const R = rng(seed)       // the world's randomness (engine gets its own stream)
  const E = rng(seed + 1)   // the engine's rand
  const between = (a: number, b: number): number => a + (b - a) * R()

  // ------------------------------------------------------------------ the fake world
  const toLocal = (ll: { lat: number; lon: number }): XZ => ({ x: (ll.lon - 2.332) * 73000, z: (ll.lat - 48.8605) * 111000 })
  const w = {
    pos: { x: 0, z: 0 } as XZ, heading: 0, speed: 5, t: 0, held: 0, energy: 1,
    wp: null as XZ | null, wpSets: 0, paused: false,
  }
  type Walker = { id: number; at: XZ; vx: number; vz: number }
  type Car = { id: number; at: XZ; heading: number; speed: number; ttl: number }
  let walkers: Walker[] = [], cars: Car[] = [], nextId = 1
  const cops: { at: XZ }[] = []

  const world = {
    scene: null as never,
    pos: () => w.pos, heading: () => w.heading, speed: () => w.speed, time: () => w.t, travelled: () => 0,
    toLocal, toLatLon: () => ({ lat: 0, lon: 0 }), snap: (p: XZ) => p,
    routeLength: (a: XZ, b: XZ) => dist(a, b) * 1.2,
    routePath: (a: XZ, b: XZ, step = 5) => {
      const d = dist(a, b), n = Math.max(2, Math.ceil(d / step)), out: XZ[] = []
      for (let i = 1; i <= n; i++) out.push({ x: a.x + (b.x - a.x) * i / n, z: a.z + (b.z - a.z) * i / n })
      return out
    },
    randomStreetPoint: (near: XZ, min: number, max: number) => {
      const a = R() * Math.PI * 2, d = between(min, max)
      return { x: near.x + Math.sin(a) * d, z: near.z + Math.cos(a) * d }
    },
    placeName: () => 'somewhere', groundY: () => 0,
    setWaypoint(p: XZ | null) { w.wp = p ? { ...p } : null; if (p) w.wpSets++ },
    waypointDistance: () => (w.wp ? dist(w.wp, w.pos) : null),
    setSpeedFactor() {}, halt() { w.speed = 0 },
    hold(on: boolean) { w.held += on ? 1 : -1 },
    teleport(p: XZ) { w.pos = { ...p } },
    setBikeColour() {}, walkers: () => walkers, cars: () => cars, setBlips() {}, banner() {}, note() {}, action() {}, paused: () => w.paused,
  } satisfies GtbWorld
  Object.assign(world, {
    energy: () => w.energy,
    addEnergy: (f: number) => { w.energy = Math.min(1, w.energy + f) },
    refillEnergy: () => { w.energy = 1 },
  })

  // ------------------------------------------------------------------ the fake ui: lines/splashes/menus resolve in sim time
  const pending: { at: number; fire(): void }[] = []
  const later = <T>(s: number, v: () => T): Promise<T> => new Promise(res => pending.push({ at: w.t + s, fire: () => res(v()) }))
  let modal = 0, phoneOn = false
  let phoneOpts: { onCall(id: string): void; onCheat(c: string): string } | null = null
  const lines: { who: string; text: string; mode: string }[] = []
  const toasts: string[] = []
  const splashes: string[] = []
  const ui: GtbUi = {
    hud() {}, closeDialogue() {}, toast(t: string) { toasts.push(t) },
    closePhone() { phoneOn = false }, phone(o) { phoneOn = true; phoneOpts = o as never }, phoneOpen: () => phoneOn,
    busy: () => modal > 0 || phoneOn,
    line(l: DialogueLine) {
      lines.push({ who: l.who?.name ?? '', text: l.text, mode: l.mode ?? 'block' })
      if (l.mode === 'ride') return later(between(1.5, 4), () => -1)
      modal++
      return later(between(0.5, 3), () => l.choices ? (R() < 0.75 ? 0 : Math.floor(R() * l.choices.length)) : -1).finally(() => { modal-- })
    },
    splash(kind, title) { splashes.push(`${kind}:${title}`); modal++; return later(between(1, 3), () => undefined).finally(() => { modal-- }) },
    menu(_t, items) { modal++; return later(between(0.5, 2), () => (R() < 0.2 ? -1 : Math.floor(R() * items.length))).finally(() => { modal-- }) },
    stats() { modal++; return later(1, () => undefined).finally(() => { modal-- }) },
  }

  // ------------------------------------------------------------------ markers: every create/remove counted
  const live = new Map<number, { kind: string; at: XZ; visible: boolean }>()
  let created = 0, removed = 0, doubleRemoved = 0, maxLive = 0, markerId = 0
  const overLimit: string[] = []
  const mk = (kind: string) => (p: XZ): MarkerHandle => {
    const id = ++markerId
    const rec = { kind, at: { ...p }, visible: true }
    live.set(id, rec); created++
    if (live.size > maxLive) maxLive = live.size
    if (live.size >= 60) overLimit.push(`${kind}@${w.t.toFixed(0)}s live=${live.size}`)
    return {
      move(q: XZ) { rec.at = { ...q } }, setVisible(v: boolean) { rec.visible = v },
      remove() { if (live.delete(id)) removed++; else doubleRemoved++ },
    }
  }
  const markers: Markers = { beacon: mk('beacon'), npc: mk('npc'), bike: mk('bike'), croissant: mk('croissant'), police: mk('police'), rider: mk('rider'), scooter: mk('scooter'), tick() {} }

  // ------------------------------------------------------------------ wanted, bikes, content
  const wanted = {
    stars: 0, onBusted: null as (() => void) | null, fading: () => 0, tick() {},
    set(n: number) { this.stars = Math.max(0, Math.min(5, Math.round(n))); if (this.stars === 0) cops.length = 0 },
    add(n: number) { this.set(this.stars + n) },
    clear() { this.set(0) },
    cops: () => cops,
  }
  const bikes: BikeTheft = { tick() {}, nearest: () => null, steal: () => null, spawnTarget: () => 't', remove() {}, leave() {} }

  const npc = (id: string, name: string): NpcDef => ({
    id, name, role: '', colour: '#fff', emoji: '🙂', voice: '', home: { x: 9000, z: 9000 },
    hub: () => ({ start: 'a', nodes: [{ id: 'a', who: id as never, text: 'Hi.' }] }), texts: ['hello'], phoneLines: ['Ça va?'],
  }) as unknown as NpcDef
  const npcs: Record<string, NpcDef> = {}
  for (const [id, name] of [['gerard', 'Gérard'], ['brigitte', 'Brigitte'], ['zoe', 'Zoé'], ['pax', 'Pax'], ['kevin', 'Kevin'], ['josette', 'Josette'], ['doc', 'Doc'], ['mime', 'Mime'], ['lenteur', 'Lenteur']]) npcs[id] = npc(id, name)

  const mission = (id: string, run: MissionDef['run'], extra: Partial<MissionDef> = {}): MissionDef =>
    ({ id, title: id, giver: 'stranger', kind: 'side', at: { x: 9000, z: -9000 }, blurb: '', reward: { money: 40, respect: 2 }, repeatable: true, run, ...extra })
  const ahead = (d: number): XZ => ({ x: w.pos.x + (R() - 0.5) * 2 * d, z: w.pos.z + (R() - 0.5) * 2 * d })
  const missions: MissionDef[] = [
    mission('soak-go', ctx => ctx.goTo(ahead(150))),
    mission('soak-timed', ctx => ctx.goTo(ahead(250), { timeLimit: 45 })),
    mission('soak-talk', async ctx => { await ctx.say('gerard', 'Neveu!'); await ctx.goTo(ahead(120)) }),
    mission('soak-wait', ctx => ctx.wait(8)),
  ]
  const content: GtbContent = {
    missions, npcs, bikes: [{ id: 'starter', name: 'Starter', blurb: '', speed: 1, frame: '#fff', accent: '#000', value: 0, rarity: 0, heat: 0 }],
    starterBike: 'starter', shop: [], radio: [{ id: 'r1', name: 'R1', genre: 'x', lines: ['la la'] }, { id: 'r2', name: 'R2', genre: 'y', lines: ['na na'] }] as never, cheats: [], croissants: [], busted: ['b'], stranger: ['Hé!'], quips: ['q'],
    calls: PHONE_CALLS,
  }
  const state = defaultState('starter')
  state.money = 200
  // the runtime's debug hook (window.__gtb) lets the soak force a gig offer now and then, like a pacing kick would
  const g = globalThis as unknown as { window?: { __gtb?: { gigs: { offer(k?: string): boolean; current(): string | null } } } }
  g.window = {}
  const rt = createRuntimeWith(world as GtbWorld, { ui, markers, wanted: wanted as WantedSystem, bikes, state, fresh: false, content, rand: E, storage: null })

  // ------------------------------------------------------------------ the fake rider, walkers, cars
  const key = (code: string): boolean => rt.key({ code, repeat: false, preventDefault() {}, stopPropagation() {} } as unknown as KeyboardEvent)
  type Goal = { at: XZ; until: number; stopAt: number } | null
  let goal: Goal = null, restUntil = 0, wander = 0, targetSpeed = 6, nextDecision = 0
  let segPlan: { b: XZ } | null = null
  let nextCar = 3, nextPed = 5, nextStars = 90, nextStart = 60, nextKey = 30, nextSeg = 200, nextCrowd = 0, nextCop = 0
  let starsSince = -1
  let crowdBoost = 0
  const errors: unknown[] = []
  const stats = { keysL: 0, missionsStarted: 0, busts: 0, segRuns: 0, errands: 0, maxStars: 0 }

  const dbg = (): NonNullable<NonNullable<typeof g.window>['__gtb']> => g.window!.__gtb!
  let nextGig = 90
  function fwd(): XZ { return { x: Math.sin(w.heading), z: Math.cos(w.heading) } }
  function steer(to: XZ, rate = 1.5): void {
    const want = Math.atan2(to.x - w.pos.x, to.z - w.pos.z)
    const d = Math.atan2(Math.sin(want - w.heading), Math.cos(want - w.heading))
    w.heading += Math.max(-rate * DT, Math.min(rate * DT, d))
  }

  function decide(): void {
    nextDecision = w.t + between(8, 20)
    goal = null
    if (w.wp && R() < 0.85) { goal = { at: w.wp, until: w.t + 90, stopAt: 3 }; targetSpeed = between(5, 9); return }
    const cand = [...live.values()].filter(m => m.visible && dist(m.at, w.pos) > 6 && dist(m.at, w.pos) < 450)
    if (cand.length && R() < 0.8) {
      const folk = cand.filter(c => c.kind === 'npc')   // a stranger waving: go and talk
      const pool = folk.length && R() < 0.7 ? folk : cand
      const m = pool[Math.floor(R() * pool.length)]
      goal = { at: m.at, until: w.t + 60, stopAt: 3 }; targetSpeed = between(4, 8); stats.errands++; return
    }
    targetSpeed = between(3, 10)
    if (R() < 0.25) restUntil = w.t + between(4, 14)
  }

  function moveRider(): void {
    if (w.held > 0 || w.paused) { w.speed = 0; return }
    if (w.t < restUntil) { w.speed = Math.max(0, w.speed - 4 * DT); return }
    if (w.t >= nextDecision && !segPlan) decide()
    let tgt = targetSpeed
    if (segPlan) { steer(segPlan.b, 3); if (dist(w.pos, segPlan.b) < 20) segPlan = null; tgt = between(7, 10) }
    else if (goal) {
      steer(goal.at)
      const d = dist(goal.at, w.pos)
      if (d < goal.stopAt + 2) { tgt = 0; if (w.speed < 1 || w.t > goal.until) { restUntil = w.t + between(2, 6); goal = null } else if (d < 8) tgt = 2 }
      else if (w.t > goal.until) goal = null
    } else { wander += (R() - 0.5) * 0.6; w.heading += wander * DT * 0.5; wander *= 0.97 }
    // accelerate toward target
    w.speed += Math.max(-4 * DT, Math.min(2 * DT, tgt - w.speed))
    w.speed = Math.max(0, Math.min(10, w.speed))
    const f = fwd()
    w.pos = { x: w.pos.x + f.x * w.speed * DT, z: w.pos.z + f.z * w.speed * DT }
  }

  function moveCrowd(): void {
    const me = w.pos
    // keep ~40 walkers around the rider; those left behind are respawned ahead
    for (const p of walkers) {
      p.at = { x: p.at.x + p.vx * DT, z: p.at.z + p.vz * DT }
      if (dist(p.at, me) > 90) { const a = R() * Math.PI * 2, d = between(20, 70); p.at = { x: me.x + Math.sin(a) * d, z: me.z + Math.cos(a) * d } }
    }
    while (walkers.length < 40) { const a = R() * Math.PI * 2, d = between(15, 70); walkers.push({ id: nextId++, at: { x: me.x + Math.sin(a) * d, z: me.z + Math.cos(a) * d }, vx: between(-1.3, 1.3), vz: between(-1.3, 1.3) }) }
    // a rider who stops draws a crowd (tourists); sometimes the rider is parked where one already stands
    if (w.speed < 0.5 && w.t >= nextCrowd) {
      nextCrowd = w.t + 3
      let near = walkers.filter(p => dist(p.at, me) <= 12).length
      for (const p of walkers) if (near < 6 && dist(p.at, me) > 12) { const a = R() * Math.PI * 2, d = between(3, 10); p.at = { x: me.x + Math.sin(a) * d, z: me.z + Math.cos(a) * d }; p.vx = p.vz = 0; near++ }
    }
    // a pedestrian steps into the lane ahead, close (close shave / reckless)
    if (w.t >= nextPed && w.speed >= 4) {
      nextPed = w.t + between(8, 25)
      const f = fwd(), side = (R() < 0.5 ? -1 : 1) * between(1.1, 1.7), ahead = between(18, 30)
      const p = walkers.find(q => dist(q.at, me) > 30)
      if (p) { p.at = { x: me.x + f.x * ahead + f.z * side, z: me.z + f.z * ahead - f.x * side }; p.vx = p.vz = 0 }
    }
    // cars: oncoming close passes and cars to draft behind, plus wanderers
    cars = cars.filter(c => c.ttl > 0 && dist(c.at, me) < 150)
    for (const c of cars) { c.ttl -= DT; c.at = { x: c.at.x + Math.sin(c.heading) * c.speed * DT, z: c.at.z + Math.cos(c.heading) * c.speed * DT } }
    if (w.t >= nextCar && w.speed >= 3) {
      nextCar = w.t + between(6, 18)
      const f = fwd()
      if (R() < 0.6) {   // oncoming, offset 1.5–2.4 m
        const side = (R() < 0.5 ? -1 : 1) * between(1.5, 2.4)
        cars.push({ id: nextId++, at: { x: me.x + f.x * 40 + f.z * side, z: me.z + f.z * 40 - f.x * side }, heading: w.heading + Math.PI, speed: between(6, 11), ttl: 8 })
      } else {           // ahead, same way, 4–7 m: a slipstream
        cars.push({ id: nextId++, at: { x: me.x + f.x * between(4, 7), z: me.z + f.z * between(4, 7) }, heading: w.heading, speed: Math.max(4, w.speed - 0.2), ttl: 12 })
      }
    }
    // cops close in slowly while wanted; officers within 40 m break a hide
    if (wanted.stars > 0) {
      if (!cops.length) { for (let i = 0; i < 2; i++) { const a = R() * Math.PI * 2; cops.push({ at: { x: me.x + Math.sin(a) * 160, z: me.z + Math.cos(a) * 160 } }) } }
      for (const c of cops) { const d = dist(c.at, me) || 1; const s = w.speed > 2 ? 6 : 0.7; c.at = { x: c.at.x + (me.x - c.at.x) / d * s * DT, z: c.at.z + (me.z - c.at.z) / d * s * DT } }
    }
  }

  /** the soak's driver for one tick: moves everything, then the random interventions */
  function drive(): void {
    // energy: drains with effort; the vendor (ambient) refills it
    w.energy = Math.max(0, w.energy - 0.0007 * DT * (w.speed / 6))
    moveRider()
    moveCrowd()
    if (modalFree()) interventions()
    // L: the rider stops by something and presses the action key
    if (rt.actionText() && w.speed < 4 && !ui.busy() && R() < 0.3) { stats.keysL++; key('KeyL') }
    // the phone: open, call someone, type a cheat, close
    if (phoneOn && R() < 0.05) {
      if (phoneOpts) { if (R() < 0.5) phoneOpts.onCall(['gerard', 'zoe', 'nobody'][Math.floor(R() * 3)]); else phoneOpts.onCheat('NOTACHEAT') }
      key('Tab')
    }
  }
  const modalFree = (): boolean => modal === 0 && !phoneOn

  function interventions(): void {
    const t = w.t
    const roam = !rt.running() && wanted.stars === 0
    if (t >= nextStars) {
      nextStars = t + between(150, 300)
      if (R() < 0.5) { wanted.set(1 + Math.floor(R() * 3)); starsSince = t; stats.maxStars = Math.max(stats.maxStars, wanted.stars) }
    }
    if (wanted.stars > 0 && starsSince < 0) starsSince = t
    if (wanted.stars === 0) starsSince = -1
    // the Brigade catches the rider after a while unless a crowd lost them first
    if (wanted.stars > 0 && starsSince >= 0 && t - starsSince > between(80, 160)) {
      const hook = wanted.onBusted
      if (hook) { stats.busts++; hook() }
      starsSince = -1
    }
    if (t >= nextStart && roam) {
      nextStart = t + between(120, 260)
      const m = missions[Math.floor(R() * missions.length)]
      stats.missionsStarted++
      void rt.start(m.id).catch(e => errors.push(e))
    }
    // a segment run: appear before a start gate heading for the finish
    if (t >= nextSeg && roam && !ui.busy()) {
      nextSeg = t + between(300, 500)
      const s = SEGMENTS[Math.floor(R() * SEGMENTS.length)]
      const a = toLocal(s.start), b = toLocal(s.end), L = dist(a, b) || 1
      const h = Math.atan2(b.x - a.x, b.z - a.z)
      w.pos = { x: a.x - (b.x - a.x) / L * 30, z: a.z - (b.z - a.z) / L * 30 }; w.heading = h; w.speed = 8
      goal = null; restUntil = 0
      // a fast ride through the gate, then on to the finish at par pace
      segPlan = { b }; stats.segRuns++
    }
    if (t >= nextGig && roam) {
      nextGig = t + between(100, 200)
      if (!dbg().gigs.current()) dbg().gigs.offer(['parcel', 'pickpocket', 'lost', 'photo', 'slipstream', 'sprint'][Math.floor(R() * 6)])
    }
    if (t >= nextKey) {
      nextKey = t + between(15, 45)
      const k = ['Tab', 'Comma', 'Period', 'KeyK', 'Backquote'][Math.floor(R() * 5)]
      key(k)
      if (k === 'Tab' || k === 'Backquote') { /* closed by drive() a few ticks later */ }
    }
    if (R() < 0.001) { w.paused = true; pending.push({ at: t + between(1, 4), fire: () => { w.paused = false } }) }
    if (R() < 0.0005 && rt.running()) rt.fail('soak fail')
  }

  // ------------------------------------------------------------------ the loop
  async function run(seconds: number): Promise<void> {
    const n = Math.round(seconds / DT)
    for (let i = 0; i < n; i++) {
      w.t += DT
      for (let j = pending.length - 1; j >= 0; j--) if (pending[j].at <= w.t) { const [p] = pending.splice(j, 1); p.fire() }
      try { drive(); rt.tick(DT) } catch (e) { errors.push(e); if (errors.length > 5) return }
      if (i % FLUSH_EVERY === 0) await flush()
    }
  }

  /** end of the soak: drop everything that may own the GPS pin */
  async function wind(): Promise<void> {
    segPlan = null
    if (rt.running()) rt.fail('wind down')
    wanted.set(2)                // the heat on: gigs, segments and ambient all stand down
    w.speed = 0; restUntil = Infinity
    for (let i = 0; i < 4; i++) { w.t += 0.5; rt.tick(0.5); await flush() }
    wanted.clear()
    for (let i = 0; i < 6; i++) { w.t += 0.5; rt.tick(0.5); for (const p of pending.splice(0)) p.fire(); await flush() }
  }

  return { w, rt, state, lines, toasts, splashes, errors, live, stats, run, wind, wanted, ui, marks: () => ({ created, removed, doubleRemoved, maxLive, overLimit }), key, step: async (n: number, dt = 0.5) => { for (let i = 0; i < n; i++) { w.t += dt; rt.tick(dt); await flush() } } }
}

describe('GTB soak', () => {
  it('30 simulated minutes of riding, events, calls, gigs, heat and missions (6 seeds) without a throw, leak or NaN', async () => {
    const unhandled: unknown[] = []
    const onUnhandled = (e: unknown): void => { unhandled.push(e) }
    process.on('unhandledRejection', onUnhandled)
    const warns: string[] = []
    const origWarn = console.warn
    console.warn = (...a: unknown[]): void => { warns.push(a.map(String).join(' ')) }
    const t0 = Date.now()
    const seen = { call: 0, ambient: 0, gigOffer: 0, gigDone: 0, bank: 0, hide: 0, segment: 0 }
    try {
      for (const seed of [20261129, 7, 42, 1234, 99, 31337]) {
        const f = build(seed)
        await f.step(8)   // past the title screen
        await f.run(SIM_S)
        expect(f.errors, `seed ${seed}`).toEqual([])
        await f.wind()
        await new Promise(r => setTimeout(r, 20))

        const m = f.marks()
        const call = f.lines.some(l => l.text.startsWith('📞')) || Object.keys(f.state.flags).some(k => k.startsWith('call_'))
        const gigOffer = f.toasts.some(t => /is signalling you/.test(t))
        const gigDone = f.toasts.some(t => /Gig done|Gig failed/.test(t))
        const bank = f.toasts.some(t => t.startsWith('🔥 STYLE'))
        const ambient = f.toasts.some(t => /🥖|🚲|🕊|🚐|🏁|🎻|🥐|☕|tourist|Tourist|lost|Lost/.test(t)) || f.lines.some(l => /Lost tourist|Confused visitor|Selfie-stick|Bewildered|busker|Busker|Vendor|vendor/i.test(l.who))
        seen.call += +call; seen.ambient += +ambient; seen.gigOffer += +gigOffer; seen.gigDone += +gigDone; seen.bank += +bank
        seen.hide += +f.toasts.some(t => t.startsWith('🫥')); seen.segment += +f.toasts.some(t => /SEGMENT|KOM|Segment/.test(t))
        console.log(`[soak ${seed}] ${((Date.now() - t0) / 1000).toFixed(1)}s wall; money €${f.state.money}; markers ${m.created}/${m.removed} dbl ${m.doubleRemoved} maxLive ${m.maxLive}; `
          + `lines ${f.lines.length}, toasts ${f.toasts.length}, splashes ${f.splashes.length}; ${JSON.stringify(f.stats)}; call=${call} gigOffer=${gigOffer} gigDone=${gigDone} bank=${bank} ambient=${ambient}`)

        expect(m.overLimit, `seed ${seed}`).toEqual([])
        expect(m.maxLive).toBeLessThan(60)
        expect(Number.isFinite(f.state.money), `seed ${seed}`).toBe(true)
        expect(f.state.money).toBeGreaterThanOrEqual(0)
        expect(Number.isFinite(f.state.respect), `seed ${seed}`).toBe(true)
        expect(f.w.held, `seed ${seed} hold balance`).toBeGreaterThanOrEqual(0)
        expect(f.w.wp, `seed ${seed} waypoint left set`).toBeNull()
        expect(f.rt.running()).toBeNull()
      }
      console.log('[soak] seeds with each beat:', JSON.stringify(seen))
      expect(unhandled).toEqual([])
      expect(seen.call).toBeGreaterThan(0)
      expect(seen.ambient).toBeGreaterThan(0)
      expect(seen.gigOffer).toBeGreaterThan(0)
      expect(seen.bank).toBeGreaterThan(0)
      expect(seen.gigDone).toBeGreaterThan(0)
      expect(seen.hide).toBeGreaterThan(0)
      expect(seen.segment).toBeGreaterThan(0)
      expect(warns.filter(w => /money change not a number|Unhandled|TypeError|undefined/i.test(w))).toEqual([])
    } finally {
      console.warn = origWarn
      process.off('unhandledRejection', onUnhandled)
      delete (globalThis as { window?: unknown }).window
    }
  }, 60000)
})
