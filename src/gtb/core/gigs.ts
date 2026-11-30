/**
 * GTB street gigs (owner, 2026-11-29: "there isn't enough frequent content"): 30–120 s jobs a stranger offers at the
 * kerb in free roaming. The pacing director calls offer() into a quiet stretch; the engine ticks it and runs its L action.
 * Pure of game internals: world + ui + markers only. Tunables in GIGS.
 */
import type { GtbUi, GtbWorld, MarkerHandle, Markers, SpeakerLook, XZ } from '../api.ts'
import { GIG_KINDS, GIVERS, NOT_NOW, type GigGiver, type GigKind } from '../content/gigs.ts'

export { GIG_KINDS }
export type { GigKind }

export const GIGS = {
  /** the giver stands this far ahead of the rider, m */
  spawnMinM: 70, spawnMaxM: 140,
  /** an ignored offer lapses after this many seconds / metres */
  expireS: 90, leaveM: 300,
  talkRadius: 6, talkMaxSpeed: 4.5,
  parcel: { minM: 300, maxM: 700, mps: 5, slackS: 20, minS: 40, maxS: 120, arriveM: 12, money: [10, 40] as [number, number], respect: 1 },
  pickpocket: { headM: 25, mps: 6.5, goalMin: 350, goalMax: 550, catchM: 8, money: [12, 22] as [number, number], respect: 2 },
  lost: { spotMin: 170, spotMax: 240, foundM: 8, handM: 8, limitS: 120, money: [8, 18] as [number, number], respect: 1 },
  photo: { minM: 150, maxM: 300, arriveM: 10, stopMps: 1, holdS: 3, limitS: 100, money: [10, 20] as [number, number], respect: 1 },
  slipstream: { lo: 6, hi: 15, needS: 30, outGrace: 5, mps: 8, goalMin: 450, goalMax: 700, limitS: 100, money: [20, 35] as [number, number], respect: 3 },
  cake: { minM: 300, maxM: 600, mps: 4.5, slackS: 30, minS: 60, maxS: 150, arriveM: 12, windowS: 0.5, decel: 5, minV: 1.5, money: [20, 40] as [number, number], respect: 2 },
  scooter: { minM: 300, maxM: 500, mps: 6.8, countdown: 3, arriveM: 15, limitS: 120, money: [18, 32] as [number, number], respect: 2 },
  tour: { legMin: 120, legMax: 250, stops: 3, arriveM: 14, maxMps: 4.5,   // (10 m / 4 m/s: a stop missed by braking a moment late)
    mps: 5, slackS: 40, minS: 70, maxS: 200, money: [20, 38] as [number, number], respect: 2 },
  sprint: { targetMin: 230, targetMax: 280, countdown: 3, mps: 6, arriveM: 12, limitS: 90, money: [18, 30] as [number, number], respect: 2 },
}

export interface GigDeps {
  reward(money: number, respect?: number): void
  /** the pay multiplier the game applies (street cred: core/rank.ts), so the toast says what was paid */
  payMul?(): number
  rand?: () => number
}
export interface GigAction { text: string; run(): Promise<void> }
export interface Gigs {
  tick(dt: number, mode: 'free' | 'travel' | 'busy'): void
  /** start an offer near the rider now; false if none fits */
  offer(kind?: GigKind): boolean
  /** the L action while the rider is next to a waiting giver */
  action(): GigAction | null
  /** the rider accepted and the gig is running */
  readonly engaged: boolean
  /** the kind on offer or running */
  current(): GigKind | null
  /** the HUD line of the gig running now, null with none */
  hud?(): string | null
  /** where the giver of the open offer stands (debug, probes) */
  giverAt?(): XZ | null
  cancel(): void
}

type Outcome = 'win' | 'fail' | null
interface Play {
  handles: MarkerHandle[]
  /** money override (parcel pays by time left); else a random sum in the kind's range */
  pay?(): number
  update(dt: number): Outcome
  /** the HUD line while it runs (else the kind and the seconds so far) */
  hud?(): string
}
interface Offer { kind: GigKind; giver: GigGiver; at: XZ; handles: MarkerHandle[]; npc: MarkerHandle }

const GIG_EMOJI: Record<string, string> = { parcel: '📦', pickpocket: '👜', lost: '🐶', photo: '📸', slipstream: '🚴', sprint: '🏁', cake: '🎂', scooter: '🛴', tour: '🧑‍🤝‍🧑' }
const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

export function createGigs(world: GtbWorld, ui: GtbUi, markers: Markers, deps: GigDeps): Gigs {
  const rand = deps.rand ?? Math.random
  const pick = <T>(a: readonly T[]): T => a[Math.floor(rand() * a.length) % a.length]
  const toast = (t: string, ms?: number): void => ui.toast(t, ms)
  const say = (who: SpeakerLook, text: string): void => { ui.line({ who, text, mode: 'ride' }).catch(() => {}) }
  const hold = async <T>(f: () => Promise<T>): Promise<T> => { world.hold(true); try { return await f() } finally { world.hold(false) } }
  const route = (a: XZ, b: XZ): number => world.routeLength?.(a, b) ?? dist(a, b)

  let off: Offer | null = null
  let play: (Play & { kind: GigKind; giver: GigGiver; t: number }) | null = null
  let offerAge = 0
  let talking = false
  let last: GigKind | null = null
  let ref: XZ = { ...world.pos() }
  let dir: XZ | null = null

  function track(me: XZ): void {
    const d = dist(ref, me)
    if (d >= 10) { dir = { x: (me.x - ref.x) / d, z: (me.z - ref.z) / d }; ref = { x: me.x, z: me.z } }
  }
  function ahead(): XZ | null {
    const me = world.pos()
    let best: XZ | null = null, bs = -2
    for (let i = 0; i < 12; i++) {
      const p = world.randomStreetPoint(me, GIGS.spawnMinM, GIGS.spawnMaxM)
      if (!p) continue
      const d = dist(me, p) || 1
      const s = dir ? ((p.x - me.x) * dir.x + (p.z - me.z) * dir.z) / d : 0
      if (s > bs) { best = p; bs = s }
      if (s > 0.6) break
    }
    return best
  }
  const money = (r: [number, number]): number => Math.round(r[0] + (r[1] - r[0]) * rand())
  /** a path point `s` metres along a polyline sampled every `step` */
  function along(path: XZ[], s: number, step: number): { p: XZ; h: number; end: boolean } {
    const seg = Math.min(path.length - 1, Math.max(0, s / step)), i = Math.floor(seg), f = seg - i
    const a = path[i], b = path[Math.min(path.length - 1, i + 1)]
    return { p: { x: a.x + (b.x - a.x) * f, z: a.z + (b.z - a.z) * f }, h: Math.atan2(b.x - a.x, b.z - a.z), end: seg >= path.length - 1 }
  }
  const STEP = 5

  // ------------------------------------------------------------------ the gigs (accept stage -> a Play)
  const BUILD: Record<GigKind, (o: Offer) => Play | null> = {
    parcel(o) {
      const c = GIGS.parcel, me = world.pos()
      const dest = world.randomStreetPoint(me, c.minM, c.maxM); if (!dest) return null
      const len = route(me, dest) ?? dist(me, dest)
      const limit = Math.max(c.minS, Math.min(c.maxS, len / c.mps + c.slackS))
      const bt = markers.beacon(dest, '#f6e58d')
      world.setWaypoint(dest, 'Parcel')
      toast(`📦 Deliver the parcel: ${Math.round(len)} m, ${Math.round(limit)} s.`, 5000)
      let t = 0, warned = false
      return {
        handles: [bt],
        pay: () => Math.round(c.money[0] + (c.money[1] - c.money[0]) * Math.max(0, 1 - t / limit)),
        hud: () => `📦 parcel · ${Math.max(0, Math.ceil(limit - t))} s · ${Math.round(dist(world.pos(), dest))} m`,
        update(dt) {
          t += dt
          if (dist(world.pos(), dest) <= c.arriveM) return 'win'
          if (!warned && t > limit - 15) { warned = true; toast('⏱️ 15 seconds left on the parcel!', 2500) }
          return t > limit ? 'fail' : null
        },
      }
    },
    pickpocket(o) {
      const c = GIGS.pickpocket
      const goal = world.randomStreetPoint(o.at, c.goalMin, c.goalMax); if (!goal) return null
      const rt = world.routePath(o.at, goal, STEP); if (!rt || rt.length < 6) return null
      const path = [o.at, ...rt]
      const start = along(path, c.headM, STEP)
      const thief = markers.rider(start.p, '#2f3640', 'Thief')
      const gb = markers.beacon(goal, '#2f3640')
      world.setWaypoint(goal, "The thief's bolt-hole")   // (cut him off before he gets there)
      toast('🦹 The bag thief is getting away! Catch up within 8 m.', 4500)
      let run = c.headM
      return {
        handles: [thief, gb],
        update(dt) {
          run += c.mps * dt
          const s = along(path, run, STEP)
          thief.move(s.p, s.h)
          if (dist(world.pos(), s.p) <= c.catchM) return 'win'
          return s.end ? 'fail' : null
        },
      }
    },
    lost(o) {
      const c = GIGS.lost, it = o.giver.item ?? { name: 'Lost thing', colour: '#ffa502', emoji: '❓' }
      const spot = world.randomStreetPoint(o.at, c.spotMin, c.spotMax); if (!spot) return null
      const item = markers.npc(spot, it), bt = markers.beacon(spot, it.colour)
      world.setWaypoint(spot, it.name)
      toast(`🔎 Find ${it.name.toLowerCase()} — head for the marker.`, 4500)
      let t = 0, found = false
      return {
        handles: [item, bt],
        update(dt) {
          t += dt
          const me = world.pos()
          if (!found && dist(me, spot) <= c.foundM) {
            found = true
            item.setVisible(false); bt.move(o.at)
            world.setWaypoint(o.at, 'Bring it back')
            toast(`${it.emoji} Found! Now bring it back.`, 3500)
            say(it, pick(o.giver.found ?? ['Found it! Now take it back.']))
          } else if (found && dist(me, o.at) <= c.handM) return 'win'
          return t > c.limitS ? 'fail' : null
        },
      }
    },
    photo(o) {
      const c = GIGS.photo, me = world.pos()
      const spot = world.randomStreetPoint(me, c.minM, c.maxM); if (!spot) return null
      const bt = markers.beacon(spot, '#fd79a8')
      world.setWaypoint(spot, 'Viewpoint')
      toast(`📸 Ride to the viewpoint, then stop and hold still for ${c.holdS} s.`, 5000)
      let t = 0, still = 0
      return {
        handles: [bt],
        update(dt) {
          t += dt
          if (dist(world.pos(), spot) <= c.arriveM && world.speed() < c.stopMps) {
            still += dt
            if (still >= c.holdS) return 'win'
          } else still = 0
          return t > c.limitS ? 'fail' : null
        },
      }
    },
    slipstream(o) {
      const c = GIGS.slipstream
      const goal = world.randomStreetPoint(o.at, c.goalMin, c.goalMax); if (!goal) return null
      const rt = world.routePath(o.at, goal, STEP); if (!rt || rt.length < 6) return null
      const path = [o.at, ...rt]
      o.npc.setVisible(false)
      const pro = markers.rider(o.at, '#ffd32a', 'Pro')
      toast(`🚴 Stay ${c.lo}–${c.hi} m behind the pro for ${c.needS} s.`, 5000)
      let run = 0, t = 0, inBand = 0, out = 0, count = false
      return {
        handles: [pro],
        update(dt) {
          t += dt
          // he waits for the rider to roll before launching
          if (!count && dist(world.pos(), o.at) < c.hi) count = true
          if (count) run += c.mps * dt
          const s = along(path, run, STEP)
          pro.move(s.p, s.h)
          const d = dist(world.pos(), s.p)
          if (count && d >= c.lo && d <= c.hi) { inBand += dt; out = 0 } else if (count) out += dt
          if (inBand >= c.needS) return 'win'
          if (out > c.outGrace || t > c.limitS || s.end) return 'fail'
          return null
        },
      }
    },
    cake(o) {
      const c = GIGS.cake, me = world.pos()
      const dest = world.randomStreetPoint(me, c.minM, c.maxM); if (!dest) return null
      const len = route(me, dest)
      const limit = Math.max(c.minS, Math.min(c.maxS, len / c.mps + c.slackS))
      const bt = markers.beacon(dest, '#ff9ff3')
      world.setWaypoint(dest, 'Wedding cake')
      toast(`🎂 Deliver the wedding cake gently: ${Math.round(len)} m, ${Math.round(limit)} s. No hard braking!`, 5000)
      let t = 0, warned = false
      const samples: { t: number; v: number }[] = []
      let lastAt = world.pos()
      return {
        handles: [bt],
        hud: () => `🎂 cake · ${Math.max(0, Math.ceil(limit - t))} s · ${Math.round(dist(world.pos(), dest))} m`,
        update(dt) {
          t += dt
          if (dist(world.pos(), dest) <= c.arriveM) return 'win'
          // a dialogue or pause holds the bike, a teleport jumps it: the stop is theirs, not the rider's braking
          const here = world.pos()
          if (ui.busy() || world.paused?.() || dist(here, lastAt) > 15) samples.length = 0
          lastAt = here
          const v = world.speed()
          samples.push({ t, v })
          while (samples.length > 2 && t - samples[1].t >= c.windowS) samples.shift()
          const s0 = samples[0], span = t - s0.t
          if (span >= c.windowS * 0.8 && s0.v > c.minV && (s0.v - v) / span > c.decel) { toast('🎂💥 The cake is ruined!', 3000); return 'fail' }
          if (!warned && t > limit - 15) { warned = true; toast('⏱️ 15 seconds left on the cake!', 2500) }
          return t > limit ? 'fail' : null
        },
      }
    },
    scooter(o) {
      const c = GIGS.scooter, me = world.pos()
      const target = world.randomStreetPoint(me, c.minM, c.maxM); if (!target) return null
      const rt = world.routePath(me, target, STEP); if (!rt || rt.length < 4) return null
      const start = world.snap({ x: me.x + 3, z: me.z + 3 }) ?? me
      o.npc.setVisible(false)
      const rival = markers.scooter(start)
      const gb = markers.beacon(target, '#00cec9')
      world.setWaypoint(target, 'Scooter race finish')
      const path = [start, ...rt]
      const d0 = dist(me, target)
      toast(`🛴 Race the scooter to the beacon! Go in ${c.countdown} s.`, 4000)
      let t = 0, announced = false, ran = 0
      return {
        handles: [rival, gb],
        hud: () => `🛴 race · you +${Math.round(Math.max(0, d0 - dist(world.pos(), target)))} m / them +${Math.round(ran)} m`,
        update(dt) {
          t += dt
          ran = Math.max(0, t - c.countdown) * c.mps
          const s = along(path, ran, STEP)
          rival.move(s.p, s.h)
          if (t >= c.countdown && !announced) { announced = true; toast('🛴 GO!', 1500) }
          if (dist(world.pos(), target) <= c.arriveM) return 'win'
          // (the rival must really be there: a tie goes to the rider)
          return s.end || dist(s.p, target) <= c.arriveM * 0.6 || t > c.limitS ? 'fail' : null
        },
      }
    },
    tour(o) {
      const c = GIGS.tour
      const stops: XZ[] = []
      let from = world.pos(), len = 0
      for (let i = 0; i < c.stops; i++) {
        const p = world.randomStreetPoint(from, c.legMin, c.legMax); if (!p) return null
        len += route(from, p); stops.push(p); from = p
      }
      const limit = Math.max(c.minS, Math.min(c.maxS, len / c.mps + c.slackS))
      const bt = markers.beacon(stops[0], '#fdcb6e')
      world.setWaypoint(stops[0], 'Tour stop 1')
      toast(`🧑‍🤝‍🧑 Lead the tour: ${c.stops} stops, ${Math.round(limit)} s. Arrive under ${c.maxMps} m/s so the tourists keep up.`, 5500)
      let t = 0, i = 0, scolded = 0
      return {
        handles: [bt],
        hud: () => `🧑‍🤝‍🧑 tour · stop ${Math.min(i + 1, c.stops)}/${c.stops} · ${Math.max(0, Math.ceil(limit - t))} s`,
        update(dt) {
          t += dt; scolded = Math.max(0, scolded - dt)
          if (dist(world.pos(), stops[i]) <= c.arriveM) {
            if (world.speed() < c.maxMps) {
              i++
              if (i >= c.stops) return 'win'
              bt.move(stops[i]); world.setWaypoint(stops[i], `Tour stop ${i + 1}`)
              toast(`🧑‍🤝‍🧑 Stop ${i}/${c.stops} done. On to the next!`, 2500)
            } else if (scolded <= 0) { scolded = 4; toast('🐌 Slower! The tourists cannot keep up.', 2000) }
          }
          return t > limit ? 'fail' : null
        },
      }
    },
    sprint(o) {
      const c = GIGS.sprint, me = world.pos()
      const target = world.randomStreetPoint(me, c.targetMin, c.targetMax); if (!target) return null
      const rt = world.routePath(me, target, STEP); if (!rt || rt.length < 4) return null
      const start = world.snap({ x: me.x + 3, z: me.z + 3 }) ?? me
      o.npc.setVisible(false)
      const rival = markers.rider(start, '#ff4757', 'Courier')
      const gb = markers.beacon(target, '#ff4757')
      world.setWaypoint(target, 'Sprint finish')
      const path = [start, ...rt]
      toast(`🏁 Sprint! First to the beacon in ${c.countdown} s.`, 4000)
      let t = 0, announced = false
      return {
        handles: [rival, gb],
        update(dt) {
          t += dt
          const s = along(path, Math.max(0, t - c.countdown) * c.mps, STEP)
          rival.move(s.p, s.h)
          if (t >= c.countdown && !announced) { announced = true; toast('🏁 GO!', 1500) }
          if (dist(world.pos(), target) <= c.arriveM) return 'win'
          return s.end || t > c.limitS ? 'fail' : null
        },
      }
    },
  }

  // ------------------------------------------------------------------ lifecycle
  function clearOffer(): void { if (off) { for (const h of off.handles) h.remove(); off = null } }
  function clearPlay(): void { if (play) { for (const h of play.handles) h.remove(); play = null } world.setWaypoint(null) }
  function cancel(): void { clearOffer(); clearPlay(); offerAge = 0 }

  function finish(res: 'win' | 'fail'): void {
    const p = play; if (!p) return
    const c = GIGS[p.kind]
    const pay = p.pay ? p.pay() : money(c.money)
    const giver = p.giver
    clearPlay()
    if (res === 'win') {
      const paid = Math.round(pay * (deps.payMul?.() ?? 1))
      deps.reward(paid, c.respect)
      toast(`✅ Gig done: +€${paid}${c.respect ? `  ·  respect +${c.respect}` : ''}`, 3500)
      say(giver.look, pick(giver.win))
    } else {
      toast('❌ Gig failed.', 3000)
      say(giver.look, pick(giver.fail))
    }
  }

  function makeOffer(kind: GigKind): boolean {
    const at = ahead(); if (!at) return false
    const giver = pick(GIVERS[kind])
    const npc = kind === 'slipstream' || kind === 'sprint' ? markers.rider(at, giver.look.colour, giver.look.name) : markers.npc(at, giver.look)
    const bt = markers.beacon(at, giver.look.colour)
    off = { kind, giver, at, handles: [npc, bt], npc }
    offerAge = 0
    last = kind
    toast(`${giver.look.emoji} ${giver.look.name} is signalling you. A little job?`)
    return true
  }

  return {
    get engaged() { return play !== null },
    current: () => play?.kind ?? off?.kind ?? null,
    giverAt: () => (off ? { ...off.at } : null),
    hud: () => (play ? play.hud?.() ?? `${GIG_EMOJI[play.kind]} ${play.kind} · ${Math.floor(play.t)} s` : null),
    cancel,
    offer(kind) {
      if (off || play) return false
      if (kind) return makeOffer(kind)
      const kinds = GIG_KINDS.filter(k => k !== last)
      const start = Math.floor(rand() * kinds.length)
      for (let i = 0; i < kinds.length; i++) if (makeOffer(kinds[(start + i) % kinds.length])) return true
      return makeOffer(last ?? GIG_KINDS[0])
    },
    action() {
      const o = off
      if (!o || play || talking) return null
      if (dist(world.pos(), o.at) > GIGS.talkRadius || world.speed() > GIGS.talkMaxSpeed) return null
      return {
        text: `L — Talk to ${o.giver.look.name}`,
        async run() {
          if (off !== o || talking) return
          talking = true
          let i = -1
          try { i = await hold(() => ui.line({ who: o.giver.look, text: pick(o.giver.offer), choices: ['Deal', 'Not now'] })) } finally { talking = false }
          if (off !== o) return
          if (i !== 0) { say(o.giver.look, pick(NOT_NOW)); cancel(); return }
          const p = BUILD[o.kind](o)
          if (!p) { toast('🤷 The job fell through.'); cancel(); return }
          // the giver stays for lost (the hand-over point); for the rest the gig's own markers take over
          const keep = o.kind === 'lost' ? [o.npc] : []
          for (const h of o.handles) if (!keep.includes(h)) h.remove()
          const giver = o.giver, kind = o.kind
          off = null
          play = { ...p, handles: [...keep, ...p.handles], kind, giver, t: 0 }
        },
      }
    },
    tick(dt, mode) {
      if (mode !== 'free') { if (off) cancel(); }
      if (mode === 'free') track(world.pos())
      if (play) {
        const p = play
        play.t += dt
        const r = p.update(dt)
        if (r && play === p) finish(r)
        return
      }
      if (off && !talking) {
        offerAge += dt
        if (offerAge > GIGS.expireS || dist(world.pos(), off.at) > GIGS.leaveM) cancel()
      }
    },
  }
}
