/**
 * GTB mission scope + MissionCtx. Every step is a poll run from the runtime's tick (sim time from world.time()), and
 * everything a mission makes (beacons, blips, riders, target bikes, waypoint, HUD lines) is cleaned up when it ends.
 */
import { MissionFailed } from '../api.ts'
import type { Blip, BikeTheft, GtbState, GtbUi, GtbWorld, MarkerHandle, Markers, MissionCtx, MissionDef, NpcId, Place, WantedSystem, XZ } from '../api.ts'
import type { Dialogue } from './dialogue.ts'

// tunables
/** time limits ×TIME_SLACK (except waitFor); race rivals and follow targets slowed — real riders progress 3–5 m/s along routes */
export const TIME_SLACK = 1.5, RIVAL_SCALE = 0.62, FOLLOW_SCALE = 0.8

export const GOTO_RADIUS = 8
export const CHECKPOINT_RADIUS = 10
export const COLLECT_RADIUS = 4
export const FOLLOW_MAX_GAP = 120
export const FOLLOW_GRACE_S = 4
export const FRAGILE_WINDOW_S = 0.3
export const FOLLOWER_SPACING_M = 4
/** follow(): re-aim the GPS (a full replan in game.ts) only when the target moved this far or this long ago */
export const FOLLOW_WP_M = 25, FOLLOW_WP_S = 3
/** companion(): metres behind the rider along their trail, metres to the side (+ right), catch-up speed factor and
 * floor (m/s), and the gap past which they just reappear behind the rider (a teleport) */
// (was 5 m back: with the chase camera 7.5 m behind, the companion rode just under it, out of the picture)
export const COMPANION_BACK_M = 2, COMPANION_SIDE_M = 1.4, COMPANION_CATCHUP = 1.4, COMPANION_MIN_MPS = 3, COMPANION_SNAP_M = 60
/** Zoé's jersey on her companion rider */
export const COMPANION_ZOE = '#e3a72f'
const BEACON_YELLOW = '#ffd23a', BEACON_NEXT = '#8a7a3a', BEACON_TARGET = '#ff5a3a', BEACON_PICKUP = '#4ad0ff'
const FOLLOWER_COLOURS = ['#ff4a6a', '#4aa8ff', '#5adf6a', '#ffb43a', '#c86aff', '#3ae0d0', '#ff7ad0', '#f0f040']

export interface MissionHost {
  world: GtbWorld; ui: GtbUi; state: GtbState; markers: Markers; wanted: WantedSystem; bikes: BikeTheft; dialogue: Dialogue
  resolve(p: Place): XZ
  /** target bike ids stolen so far */
  stolen: Set<string>
  /** the rider's recent path, newest last, a point every ~1 m */
  trail(): readonly XZ[]
  text(from: NpcId, message: string): void
  reward(money: number, respect?: number): void
  rel(npc: NpcId, delta: number): void
  /** who the player rides as; setLead switches (reset by the runner at mission end) */
  lead(): 'jm' | 'zoe'
  setLead(lead: 'jm' | 'zoe'): void
  /** a street event now, on the way (core/ambient.ts kinds that fit a mission's ride: 'vendor', 'tourist', 'pigeon') */
  street?(kind: string): XZ | null
  rand(): number
  /** PLACES[id].name */
  placeName(id: string): string | undefined
  /** remove the bike the player just left behind when stealing (stealBike leaveOld: false) */
  dropLeftBike?(): void
}

interface Waiter { step(): void; reject(e: unknown): void }

export interface MissionScope {
  def: MissionDef
  ctx: MissionCtx
  dead: boolean
  /** rejects with MissionFailed when the mission is aborted from outside (busted, debug) */
  aborted: Promise<never>
  abort(reason: string): void
  tick(dt: number): void
  cleanup(): void
  blips: Map<string, Blip>
  objective: string | null
  timer: number | null
  counter: string | null
  /** untimed goTo legs being ridden now (>0: a plain ride to somewhere: core/pacing.ts may fill it) */
  travel: number
  /** the story character riding along (ctx.companion), null without one */
  companion(): { who: NpcId | 'jm'; pos: XZ } | null
}

const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

/** the point `back` metres behind the rider along their trail (newest last), with the path heading there; a trail
 * jump (a teleport) or a short trail ends at the rider, behind them along `heading` */
export function trailBehind(trail: readonly XZ[], me: XZ, heading: number, back: number): { p: XZ; heading: number } {
  let left = back, a = me
  for (let i = trail.length - 1; i >= 0; i--) {
    const b = trail[i], seg = dist(a, b)
    if (seg > 15) break   // a jump: the trail before it is somewhere else
    if (seg >= left && seg > 0) {
      const t = left / seg
      return { p: { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }, heading: Math.atan2(a.x - b.x, a.z - b.z) }
    }
    left -= seg
    a = b
  }
  return { p: { x: me.x - Math.sin(heading) * back, z: me.z - Math.cos(heading) * back }, heading }
}

/** a point `d` metres along a polyline; also the heading there */
export function along(path: XZ[], d: number): { p: XZ; heading: number; end: boolean } {
  let left = d
  for (let i = 1; i < path.length; i++) {
    const a = path[i - 1], b = path[i], seg = dist(a, b)
    if (left <= seg && seg > 0) {
      const t = left / seg
      return { p: { x: a.x + (b.x - a.x) * t, z: a.z + (b.z - a.z) * t }, heading: Math.atan2(b.x - a.x, b.z - a.z), end: false }
    }
    left -= seg
  }
  const n = path.length
  const h = n > 1 ? Math.atan2(path[n - 1].x - path[n - 2].x, path[n - 1].z - path[n - 2].z) : 0
  return { p: path[n - 1], heading: h, end: true }
}

export function pathLength(path: XZ[]): number {
  let s = 0
  for (let i = 1; i < path.length; i++) s += dist(path[i - 1], path[i])
  return s
}

const fmtTime = (s: number): string => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, '0')}`

export function createScope(def: MissionDef, h: MissionHost): MissionScope {
  const { world, ui, state, markers, wanted, bikes, dialogue } = h
  const waiters = new Set<Waiter>()
  const cleanups: (() => void)[] = []
  let rejectAbort: (e: unknown) => void = () => {}
  const aborted = new Promise<never>((_, rej) => { rejectAbort = rej })
  aborted.catch(() => {})
  let blipN = 0
  let tickDt = 0
  let mate: { who: NpcId | 'jm'; pos: XZ; drop(): void } | null = null

  const scope: MissionScope = {
    def, dead: false, aborted, blips: new Map(), objective: null, timer: null, counter: null, travel: 0,
    companion: () => mate && !scope.dead ? { who: mate.who, pos: mate.pos } : null,
    ctx: null as unknown as MissionCtx,
    abort(reason: string) {
      if (scope.dead) return
      scope.dead = true
      const err = new MissionFailed(reason)
      for (const w of [...waiters]) w.reject(err)
      waiters.clear()
      rejectAbort(err)
      dialogue.release()
    },
    tick(dt) { tickDt = dt; for (const w of [...waiters]) w.step() },
    cleanup() {
      scope.dead = true
      // a passed (or force-passed) mission may leave steps pending (a race's loser, a zombie script): end them, quietly
      const over = new MissionFailed('Mission over.')
      for (const w of [...waiters]) w.reject(over)
      waiters.clear()
      for (const c of cleanups.splice(0).reverse()) { try { c() } catch (e) { console.warn('gtb: cleanup', e) } }
      scope.blips.clear()
      scope.objective = scope.timer = scope.counter = null
      world.setWaypoint(null)
    },
  }

  const alive = (): void => { if (scope.dead) throw new MissionFailed('Mission over.') }
  const own = (c: () => void): (() => void) => {
    let done = false
    const once = (): void => { if (!done) { done = true; c() } }
    cleanups.push(once)
    return once
  }
  const handle = (m: MarkerHandle): MarkerHandle & { drop(): void } => {
    const drop = own(() => m.remove())
    return { move: (p, hd) => m.move(p, hd), setVisible: v => m.setVisible(v), remove: drop, drop }
  }
  const blip = (b: Omit<Blip, 'id'>): (() => void) => {
    const id = `m${blipN++}`
    scope.blips.set(id, { ...b, id })
    return own(() => scope.blips.delete(id))
  }

  /** run fn each tick until it returns a value (resolve) or throws (reject) */
  function poll<T>(fn: () => T | undefined): Promise<T> {
    alive()
    return new Promise<T>((resolve, reject) => {
      const w: Waiter = {
        step() {
          try {
            const v = fn()
            if (v !== undefined) { waiters.delete(w); resolve(v) }
          } catch (e) { waiters.delete(w); reject(e) }
        },
        reject(e) { waiters.delete(w); reject(e) },
      }
      waiters.add(w)
    })
  }

  /** a time limit from now: the timer HUD while running; throws MissionFailed(msg) when it runs out */
  function limit(seconds: number | undefined, msg = 'Too slow!', slack = true): { check(): void; left(): number; over(): boolean } {
    // content writers timed missions at ~6.5–8 m/s; real progress through Paris (lights, junctions, traffic) is 3–5 m/s
    if (seconds !== undefined && slack) seconds *= TIME_SLACK
    const t0 = world.time()
    const left = (): number => seconds === undefined ? Infinity : seconds - (world.time() - t0)
    return {
      left, over: () => left() <= 0,
      check() {
        if (seconds === undefined) return
        const l = left()
        scope.timer = Math.max(0, l)
        if (l <= 0) throw new MissionFailed(msg)
      },
    }
  }

  const at = (p: Place): XZ => h.resolve(p)
  const placeLabel = (p: Place, xz: XZ): string => typeof p === 'string' ? (h.placeName(p) ?? world.placeName(xz)) : world.placeName(xz)

  const ctx: MissionCtx = {
    world, ui, state,
    say: (who, text) => { alive(); return dialogue.say(who, text, aborted) },
    radio: (who, text) => { alive(); return dialogue.radio(who, text, aborted) },
    choose: (who, text, options) => { alive(); return dialogue.choose(who, text, options, aborted) },
    talk: (tree, npc) => { alive(); return dialogue.talk(tree, npc, aborted) },
    objective(text) { alive(); scope.objective = text },

    async goTo(place, opts = {}) {
      alive()
      const p = at(place), r = opts.radius ?? GOTO_RADIUS
      const label = opts.label ?? placeLabel(place, p)
      const b = handle(markers.beacon(p, BEACON_YELLOW)), bl = blip({ at: p, colour: BEACON_YELLOW, big: true })
      world.setWaypoint(p, label)
      const prevObj = scope.objective
      if (opts.label || !scope.objective) scope.objective = `Go to ${label}.`
      const lim = limit(opts.timeLimit)
      const plain = opts.timeLimit === undefined
      if (plain) scope.travel++
      try {
        await poll(() => { lim.check(); return dist(world.pos(), p) <= r ? true : undefined })
      } finally {
        if (plain) scope.travel--
        b.drop(); bl(); scope.timer = null; world.setWaypoint(null)
        if (scope.objective === `Go to ${label}.`) scope.objective = prevObj
      }
    },

    async checkpoints(places, opts = {}) {
      alive()
      const pts = places.map(at)
      const t0 = world.time()
      const lim = limit(opts.timeLimit)
      let rivalTime = Infinity
      let ghost: (MarkerHandle & { drop(): void }) | null = null
      let ghostPath: XZ[] | null = null
      if (opts.rival) {
        const route: XZ[] = []
        let prev = world.pos(), len = 0
        for (const q of pts) {
          len += world.routeLength(prev, q) ?? dist(prev, q) * 1.3
          const seg = world.routePath(prev, q, 3) ?? [prev, q]
          route.push(...seg)
          prev = q
        }
        rivalTime = len / Math.max(0.1, opts.rival.mps * RIVAL_SCALE)
        ghostPath = route.length > 1 ? route : null
        if (ghostPath) ghost = handle(markers.rider(ghostPath[0], '#ff4a3a'))
      }
      const label = opts.label ?? 'Ride through the checkpoints'
      try {
        for (let i = 0; i < pts.length; i++) {
          const cur = handle(markers.beacon(pts[i], BEACON_YELLOW)), cb = blip({ at: pts[i], colour: BEACON_YELLOW, big: true, glyph: String(i + 1) })
          const nxt = i + 1 < pts.length ? handle(markers.beacon(pts[i + 1], BEACON_NEXT)) : null
          const nb = i + 1 < pts.length ? blip({ at: pts[i + 1], colour: BEACON_NEXT }) : null
          world.setWaypoint(pts[i], `${label} ${i + 1}/${pts.length}`)
          scope.objective = `${label} — checkpoint ${i + 1}/${pts.length}.`
          try {
            await poll(() => {
              lim.check()
              const el = world.time() - t0
              const rv = opts.rival ? ` · ${opts.rival.name} ${fmtTime(rivalTime)}` : ''
              scope.counter = `${i}/${pts.length}${rv} · ${fmtTime(el)}`
              if (ghost && ghostPath) { const a = along(ghostPath, el * opts.rival!.mps * RIVAL_SCALE); ghost.move(a.p, a.heading) }
              return dist(world.pos(), pts[i]) <= CHECKPOINT_RADIUS ? true : undefined
            })
          } finally { cur.drop(); cb(); nxt?.drop(); nb?.() }
        }
      } finally { ghost?.drop(); scope.counter = null; scope.timer = null; world.setWaypoint(null) }
      const seconds = world.time() - t0
      return { seconds, beatRival: seconds < rivalTime }
    },

    async stealBike(opts) {
      alive()
      const p = at(opts.at)
      const id = bikes.spawnTarget(p, opts.bike)
      const rm = own(() => { if (!h.stolen.has(id)) bikes.remove(id) })
      const bl = blip({ at: p, colour: BEACON_TARGET, big: true, glyph: 'B' })
      const b = handle(markers.beacon(p, BEACON_TARGET))
      const label = opts.label ?? 'Steal the marked bike'
      world.setWaypoint(p, label)
      // a label that's a sentence ('Steal the fixie…') reads as is; a bare bike name gets the verb
      scope.objective = /^(steal|nick|take|grab|borrow|liberate)\b/i.test(label) ? `${label} (L next to it).` : `Steal: ${label} (L next to it).`
      const lim = limit(opts.timeLimit)
      try {
        await poll(() => { lim.check(); return h.stolen.has(id) ? true : undefined })
        if (opts.leaveOld === false) h.dropLeftBike?.()
      } finally { rm(); bl(); b.drop(); scope.timer = null; world.setWaypoint(null) }
    },

    setWanted(n) { alive(); wanted.set(n) },

    async loseHeat(opts = {}) {
      alive()
      const prev = scope.objective
      scope.objective = 'Lose the Brigade Anti-Cycliste.'
      const lim = limit(opts.timeLimit, 'They wrote you a ticket.')
      try { await poll(() => { lim.check(); return wanted.stars <= 0 ? true : undefined }) } finally { scope.timer = null; scope.objective = prev }
    },

    async follow(opts) {
      alive()
      const from = at(opts.from), to = at(opts.to)
      const path = world.routePath(from, to, 2) ?? [from, to]
      const scoot = /scoot|trott|pax/i.test(opts.label)
      // following Zoé while playing JM: her own rider (markers.ts ZOE_RIDER, passed as the colour)
      const zoe = h.lead() === 'jm' && /zo[eé]/i.test(opts.label)
      const m = handle(scoot ? markers.scooter(from) : markers.rider(from, zoe ? 'zoe' : '#ffffff'))
      const fb: Blip = { id: `m${blipN++}`, at: from, colour: '#ff4a3a', big: true }
      scope.blips.set(fb.id, fb)
      const bl = own(() => scope.blips.delete(fb.id))
      const maxGap = opts.maxGap ?? FOLLOW_MAX_GAP, minGap = opts.minGap ?? 0
      const t0 = world.time()
      let lastWp = -1, wpAt: XZ | null = null
      scope.objective = `Follow ${opts.label}.`
      try {
        await poll(() => {
          const el = world.time() - t0
          const a = along(path, el * opts.mps * FOLLOW_SCALE)
          m.move(a.p, a.heading)
          fb.at = a.p
          if (!wpAt || el - lastWp > FOLLOW_WP_S || dist(wpAt, a.p) > FOLLOW_WP_M) { lastWp = el; wpAt = { x: a.p.x, z: a.p.z }; world.setWaypoint(a.p, opts.label) }
          const gap = dist(world.pos(), a.p)
          // the band on the HUD: too close and they spot you, too far and you lose them (it was only "42 m": nobody knew)
          scope.counter = `${Math.round(gap)} m (keep ${minGap}–${maxGap} m)`
          if (el > FOLLOW_GRACE_S) {
            if (gap > maxGap) throw new MissionFailed(`You lost ${opts.label}.`)
            if (minGap > 0 && gap < minGap) throw new MissionFailed(`${opts.label} spotted you!`)
          }
          return a.end && gap <= maxGap ? true : undefined
        })
      } finally { m.drop(); bl(); scope.counter = null; world.setWaypoint(null) }
    },

    async collect(points, opts = {}) {
      alive()
      const left = points.map(at).map(p => ({ p, m: handle(markers.croissant(p)), b: blip({ at: p, colour: '#ffd23a' }) }))
      const n = left.length
      let got = 0
      const lim = limit(opts.timeLimit, 'Out of time!')
      const what = opts.label ?? 'collected'
      scope.objective = opts.label ? `Collect the ${opts.label}.` : 'Collect them all.'
      let lastWp = -1, aimed: XZ | null = null
      try {
        return await poll(() => {
          scope.counter = `${got}/${n} ${what}`
          const me = world.pos()
          for (let i = left.length - 1; i >= 0; i--) {
            if (dist(me, left[i].p) <= COLLECT_RADIUS) { left[i].m.drop(); left[i].b(); left.splice(i, 1); got++ }
          }
          if (!left.length) return got
          if (lim.over()) { if (opts.all) throw new MissionFailed('Out of time!'); return got }
          lim.check()
          const t = world.time()
          if (t - lastWp > 1) {
            lastWp = t
            let best = left[0]
            for (const l of left) if (dist(me, l.p) < dist(me, best.p)) best = l
            if (best.p !== aimed) { aimed = best.p; world.setWaypoint(best.p, opts.label) }   // a replan only when the target changes
          }
          return undefined
        })
      } finally { for (const l of left) { l.m.drop(); l.b() } scope.counter = null; scope.timer = null; world.setWaypoint(null) }
    },

    async deliver(opts) {
      alive()
      const pick = at(opts.pickup), drop = at(opts.dropoff)
      const lim = limit(opts.timeLimit)
      const step = async (p: XZ, colour: string, objective: string, fragile: boolean): Promise<void> => {
        const b = handle(markers.beacon(p, colour)), bl = blip({ at: p, colour, big: true })
        world.setWaypoint(p, objective)
        scope.objective = objective
        const samples: { t: number; v: number }[] = []
        let lastAt = world.pos()
        try {
          await poll(() => {
            lim.check()
            // a teleport (a jump of > 15 m between polls) halts the bike: not braking — start the window afresh
            const here = world.pos()
            if (dist(here, lastAt) > 15) samples.length = 0
            // a dialogue or menu holds the bike (a street event on the way: a food stand, a tourist): the stop is the hold's, not
            // the rider's braking — the cargo is not bruised by talking
            if (ui.busy()) samples.length = 0
            // a car or a cyclist cutting in snaps the speed down by itself (sim/ride.ts holds the rider to the leader):
            // not the rider's doing, so not counted. A crash still is.
            const held = (world as { heldAhead?(): boolean }).heldAhead
            if (held?.call(world)) samples.length = 0
            lastAt = here
            if (fragile && opts.fragile !== undefined) {
              const t = world.time(), v = world.speed()
              samples.push({ t, v })
              while (samples.length > 2 && t - samples[1].t >= FRAGILE_WINDOW_S) samples.shift()
              const s0 = samples[0], span = t - s0.t
              if (span >= FRAGILE_WINDOW_S * 0.8 && s0.v > 1.5) {
                const decel = (s0.v - v) / span
                if (decel > opts.fragile) throw new MissionFailed(`The ${opts.cargo} is bruised.`)
              }
            }
            return dist(world.pos(), p) <= GOTO_RADIUS ? true : undefined
          })
        } finally { b.drop(); bl() }
      }
      try {
        await step(pick, BEACON_PICKUP, `Pick up the ${opts.cargo}.`, false)
        ui.toast(`📦 Got the ${opts.cargo}${opts.fragile !== undefined ? ' — gently!' : ''}`)
        await step(drop, BEACON_YELLOW, `Deliver the ${opts.cargo} to ${placeLabel(opts.dropoff, drop)}.`, true)
      } finally { scope.timer = null; world.setWaypoint(null) }
    },

    async waitFor(pred, opts = {}) {
      const lim = limit(opts.timeLimit, opts.failText ?? 'Too slow!', false)   // waitFor: the time IS the rule (custom mechanics)
      try { await poll(() => { if (pred()) return true; lim.check(); return undefined }) } finally { if (opts.timeLimit !== undefined) scope.timer = null }
    },

    async wait(seconds) {
      const t0 = world.time()
      await poll(() => world.time() - t0 >= seconds ? true : undefined)
    },

    followers(n) {
      alive()
      const ms: MarkerHandle[] = []
      for (let i = 0; i < n; i++) {
        const c = FOLLOWER_COLOURS[Math.floor(h.rand() * FOLLOWER_COLOURS.length)]
        ms.push(handle(markers.rider(world.pos(), c)))
      }
      const offsets = ms.map(() => (h.rand() - 0.5) * 3)
      const w: Waiter = {
        step() {
          const tr = h.trail()
          if (tr.length < 2) return
          ms.forEach((m, i) => {
            const k = Math.max(0, tr.length - 1 - Math.round((i + 1) * FOLLOWER_SPACING_M))
            const a = tr[k], b = tr[Math.min(tr.length - 1, k + 1)]
            const hd = Math.atan2(b.x - a.x, b.z - a.z)
            m.move({ x: a.x + Math.cos(hd) * offsets[i], z: a.z - Math.sin(hd) * offsets[i] }, hd)
          })
        },
        reject() {},
      }
      waiters.add(w)
      own(() => waiters.delete(w))
    },

    companion(who) {
      alive()
      mate?.drop()
      mate = null
      if (!who) return
      const me = world.pos()
      const start = trailBehind(h.trail(), me, world.heading(), COMPANION_BACK_M)
      const side = (q: { p: XZ; heading: number }): XZ => ({ x: q.p.x + Math.cos(q.heading) * COMPANION_SIDE_M, z: q.p.z - Math.sin(q.heading) * COMPANION_SIDE_M })
      const pos = side(start)
      const m = handle(who === 'zoe' ? markers.rider(pos, COMPANION_ZOE, 'zoe') : markers.rider(pos, dialogue.look(who).colour, who))
      m.move(pos, start.heading)
      let hd = start.heading
      const w: Waiter = {
        step() {
          const me = world.pos()
          const q = trailBehind(h.trail(), me, world.heading(), COMPANION_BACK_M)
          const tgt = side(q)
          const gap = dist(pos, tgt)
          if (gap > COMPANION_SNAP_M || dist(pos, me) > COMPANION_SNAP_M) { pos.x = tgt.x; pos.z = tgt.z; hd = q.heading }
          else if (gap > 1e-3) {
            const stepM = Math.min(gap, Math.max(world.speed() * COMPANION_CATCHUP, COMPANION_MIN_MPS) * tickDt)
            const k = stepM / gap
            pos.x += (tgt.x - pos.x) * k; pos.z += (tgt.z - pos.z) * k
            if (stepM > 0.02) hd = q.heading
          }
          m.move(pos, hd)
        },
        reject() {},
      }
      waiters.add(w)
      const unwait = own(() => waiters.delete(w))
      const me2 = { who, pos, drop: () => { unwait(); m.drop(); if (mate === me2) mate = null } }
      mate = me2
    },
    text(from, message) { h.text(from, message) },
    reward(money, respect) { alive(); h.reward(money, respect) },
    rel(npc, delta) { h.rel(npc, delta) },
    setLead(lead) { alive(); h.setLead(lead) },
    street(kind) { alive(); return h.street?.(kind) ?? null },
    fail(reason): never { throw new MissionFailed(reason) },
    at,
    beacon(place, colour) {
      alive()
      const p = at(place)
      const b = handle(markers.beacon(p, colour ?? BEACON_YELLOW)), bl = blip({ at: p, colour: colour ?? BEACON_YELLOW })
      return { remove() { b.drop(); bl() } }
    },
  }
  // Every promise a step returns gets a no-op catch, so a fire-and-forget `void ctx.radio(...)` (or a race's loser)
  // that rejects when the mission is aborted / over never surfaces as an unhandled rejection; awaiting callers still
  // see the rejection. A step called after the mission is over rejects (instead of throwing synchronously).
  const quiet = ctx as unknown as Record<string, unknown>
  for (const k of ['say', 'radio', 'choose', 'talk', 'goTo', 'checkpoints', 'stealBike', 'loseHeat', 'follow', 'collect', 'deliver', 'waitFor', 'wait'] as const) {
    const f = quiet[k] as (...a: unknown[]) => Promise<unknown>
    quiet[k] = (...a: unknown[]): Promise<unknown> => {
      let p: Promise<unknown>
      try { p = f.apply(ctx, a) } catch (e) { p = Promise.reject(e) }
      p.catch(() => {})
      return p
    }
  }
  scope.ctx = ctx
  return scope
}

