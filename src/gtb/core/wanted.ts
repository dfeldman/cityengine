/**
 * WANTED: stars 0–5 and the Brigade Anti-Cycliste (officers on Segways). Count = stars (5★: 6). They spawn 70–140 m (replacements 170–280 m)
 * away behind the rider, chase along the rider's own trail (no routing), and write a ticket (onBusted) when they get
 * close to a slow rider. Heat fades while no cop is near.
 */
import { createHeat, HEAT } from './heat.ts'
import type { GtbState, GtbUi, GtbWorld, Markers, MarkerHandle, WantedSystem, XZ } from '../api.ts'

// tunables
export const WANTED = {
  spawnMin: 70, spawnMax: 140,      // close enough to be seen in the mirror (behind the rider)
  despawnDist: 320,
  respawnMin: 170, respawnMax: 280,   // a cop replacing one that fell behind comes from beyond fadeFar: outrunning them counts
  speedBase: 6.5, speedPerStar: 0.6,    // m/s at 1★, + per extra star (couch riders cruise 6–10 m/s but average 3–5 along a route with lights; 8+1 busted nearly everyone)
  trailStep: 2, trailMax: 400, trailJump: 40, trailJoin: 12, straightNear: 25,   // cops ride the rider's own breadcrumb trail (no routing); a jump > trailJump m (teleport) restarts it
  offTrailSpeed: 0.8,   // × cop speed while cutting across to the trail
  bustNear: 4, bustSlowSpeed: 2.5, bustSlowTime: 2.5,
  bustClose: 2.5, bustCloseTime: 3,
  fadeFar: 150, fadeReset: 100, fadeBase: 8, fadePerStar: 4,   // (after minHeat) heat fades after fadeBase+fadePerStar*stars s with every cop beyond fadeFar m; one within fadeReset restarts it
  /** heat lasts at least minHeat + minHeatPerStar*(stars-1) s since the last crime before the fade clock may even start */
  minHeat: 35, minHeatPerStar: 12,
  shoutMin: 14, shoutMax: 28,
  /**
   * the nearest two officers, once within straightNear, pull up ALONGSIDE (left, then right) instead of riding into the
   * rider's back wheel: in the chase camera they were never seen (owner, 2026-11-29: "make important npcs like jm and
   * the bicycle police visible when appropriate"). This far to the side and ahead, m; the side stays beyond bustClose,
   * so pulling alongside is not itself an arrest (slowing down next to one still is: bustNear).
   */
  alongSide: 3.0, alongAhead: 0.8,
  /** a bell rung at an officer within startleM makes him wobble to a stop for startleS (a horn: ×hornX range and time) */
  startleM: 6, startleS: 3.5, hornX: 1.6,
}

export const STARTLED = [
  '🔔 DING! The officer startles, wobbles, and has a long conversation with his Segway about balance.',
  '🔔 DING! "Is that… regulation pitch?" He stops to check the code. All 400 pages of it.',
  '🔔 DING! The officer salutes the bell on reflex. Lenteur trained them well. Too well.',
  '🔔 DING! Pure muscle memory: he pulls over to inspect your bell from a distance. From further. Further.',
]

export const SHOUTS = [
  'ARRÊTEZ! Your bell is NOT up to code!',
  'Monsieur, this is a pedestrian zone of the SOUL!',
  'We have a warrant for your saddle!',
  'Halt! You are wanted for aggravated pedalling!',
  'Dismount, citizen! Your tyres are insufficiently French!',
  'This is the Brigade Anti-Cycliste! Please stop being a cyclist!',
  'You have the right to remain on a bicycle! Which is the problem!',
  'Stop! Your helmet is giving us a look!',
  'Pull over! Er... get off! Whatever the verb is!',
  'In the name of the Republic, STOP COASTING!',
  'We know where you park, monsieur!',
  'Your cadence is a crime against the city!',
  'Descendez! The Segway is faster! In theory!',
  'We just want to talk. And fine you. Mostly fine you.',
  'That is not your bike and we have the paperwork to prove it!',
  'Halte! You are under arrest for riding with confidence!',
  'Please stop. My Segway is at 4% battery!',
  'Stop in the name of the 16e arrondissement!',
  'A ticket is coming, monsieur. Slowly. Bureaucratically. Inevitably.',
  'You missed a mandatory bell-ringing zone!',
]

interface Cop {
  h: MarkerHandle
  at: XZ
  heading: number
  /** alongside slot (0 left, 1 right) while close */
  slot?: number
  /** startled by a bell: stands still this many more seconds */
  stun?: number
  /** absolute index into the rider's trail while following it; null: routing to it */
  ti: number | null
  /** speed multiplier (the tandem is faster than a Segway) */
  mul: number
}

const d2 = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

export function createWanted(world: GtbWorld, markers: Markers, state: GtbState, ui: GtbUi): WantedSystem {
  const cops: Cop[] = []
  const heat = createHeat(world, ui)
  let peak = 0
  let stars = 0
  let countdown = 0
  /** seconds since the last crime (a fade step down does not restart it) */
  let heatT = 0
  const minHeat = (): number => WANTED.minHeat + WANTED.minHeatPerStar * Math.max(0, stars - 1)
  let nearTime = 0
  let closeTime = 0
  let shoutT = WANTED.shoutMin

  const target = (): number => (stars >= 5 ? 6 : stars)
  const copSpeed = (): number => WANTED.speedBase + WANTED.speedPerStar * (stars - 1)

  /** cops due from close by (a fresh crime); replacements for ones left behind spawn far */
  let nearDue = 0
  function spawn(): void {
    const near = nearDue > 0
    if (near) nearDue--
    const me = world.pos()
    const h = world.heading()
    const fx = Math.sin(h), fz = Math.cos(h)
    let best: XZ | null = null
    let bestDot = Infinity
    for (let i = 0; i < 10; i++) {
      const p = world.randomStreetPoint(me, near ? WANTED.spawnMin : WANTED.respawnMin, near ? WANTED.spawnMax : WANTED.respawnMax)
      if (!p) continue
      const dot = ((p.x - me.x) * fx + (p.z - me.z) * fz) / Math.max(1, d2(p, me))
      if (dot < bestDot) { bestDot = dot; best = p }
    }
    // behind the rider on their own trail when it reaches back far enough; else a random street point that routes to it
    const lo = near ? WANTED.spawnMin : WANTED.respawnMin, hi = near ? WANTED.spawnMax : WANTED.respawnMax
    const ti = trailBack(lo + Math.random() * (hi - lo))
    if (ti !== null) best = { ...trail[ti] }
    if (!best) return
    const tandem = stars >= HEAT.tandemStars && !cops.some(c => c.mul > 1)
    cops.push({ h: tandem ? heat.tandem(best) : markers.police(best), at: { ...best }, heading: 0, ti: ti === null ? null : trailBase + ti, mul: tandem ? HEAT.tandemSpeedMul : 1 })
  }

  function drop(c: Cop): void { c.h.remove(); cops.splice(cops.indexOf(c), 1) }

  function sync(): void {
    state.stars = stars
    if (stars > state.stats.maxStars) state.stats.maxStars = stars
    while (cops.length > target()) {
      const me = world.pos()
      let far = cops[0]
      for (const c of cops) if (d2(c.at, me) > d2(far.at, me)) far = c
      drop(far)
    }
    if (stars === 0) countdown = 0
  }

  function set(n: number): void {
    const was = stars
    stars = Math.max(0, Math.min(5, Math.round(n)))
    peak = stars === 0 ? 0 : Math.max(peak, stars)
    if (stars !== was || n >= was) countdown = 0   // a fresh crime restarts the fade, even at the same level
    if (n >= was && stars > 0) heatT = 0
    nearDue = stars > was || (n >= was && stars > 0) ? Math.max(0, target() - cops.length) || 1 : 0
    if (stars > was) shoutT = Math.min(shoutT, 4)
    sync()
  }

  function clear(): void {
    stars = 0
    peak = 0
    nearTime = closeTime = countdown = heatT = 0
    while (cops.length) drop(cops[0])
    heat.clear()
    sync()
  }

  // the rider's breadcrumb trail: cops behind them simply ride it (routePath costs 10–75 ms a call)
  const trail: XZ[] = []
  let trailBase = 0
  function record(me: XZ): void {
    const last = trail[trail.length - 1]
    if (last && d2(last, me) > WANTED.trailJump) { trailBase += trail.length; trail.length = 0 }
    const l = trail[trail.length - 1]
    if (!l || d2(l, me) >= WANTED.trailStep) {
      trail.push({ x: me.x, z: me.z })
      if (trail.length > WANTED.trailMax) { trail.shift(); trailBase++ }
    }
  }
  /** a point `back` metres back along the trail, or null when the trail is too short */
  function trailBack(back: number): number | null {
    const i = trail.length - 1 - Math.round(back / WANTED.trailStep)
    return i >= 0 && trail.length > 1 ? i : null
  }
  /** where an officer rides when close: beside the rider (slot 0 left, 1 right), else at them */
  function slotPoint(slot: number, me: XZ): XZ {
    if (slot > 1) return me
    const h = world.heading(), fx = Math.sin(h), fz = Math.cos(h)
    const side = (slot === 0 ? -1 : 1) * WANTED.alongSide
    // right of a heading (x east, z north) is (cos h, −sin h)
    return { x: me.x + fx * WANTED.alongAhead + Math.cos(h) * side, z: me.z + fz * WANTED.alongAhead - Math.sin(h) * side }
  }
  function moveCop(c: Cop, me0: XZ, dt: number, slot = 9): void {
    if (c.stun && c.stun > 0) { c.stun -= dt; c.slot = undefined; c.h.stunned?.(c.stun > 0); return }
    const me = d2(c.at, me0) <= WANTED.straightNear ? slotPoint(slot, me0) : me0
    if (c.ti !== null && c.ti < trailBase) c.ti = null   // the trail moved on (or restarted): route back to it
    if (c.ti === null) {
      // close enough to the trail to join it?
      for (let i = trail.length - 1; i >= 0; i--) if (d2(trail[i], c.at) <= WANTED.trailJoin) { c.ti = trailBase + i; break }
    }
    if (c.ti !== null) {
      let budget = copSpeed() * c.mul * dt
      while (budget > 0) {
        const k = c.ti - trailBase
        const goal = d2(c.at, me) <= WANTED.straightNear || k >= trail.length ? me : trail[k]
        const dx = goal.x - c.at.x, dz = goal.z - c.at.z
        const d = Math.hypot(dx, dz)
        if (d < 1e-3) { if (goal === me) break; c.ti++; continue }
        c.heading = Math.atan2(dx, dz)
        if (d <= budget) { c.at.x = goal.x; c.at.z = goal.z; budget -= d; if (goal === me) break; c.ti++ }
        else { c.at.x += (dx / d) * budget; c.at.z += (dz / d) * budget; budget = 0 }
      }
      c.h.move(c.at, c.heading)
      return
    }
    // off the trail (spawned before it reached back far enough, or it was cut by a teleport): head for its nearest
    // point, else the rider, in a straight line. No routePath here: it costs 10–600 ms a call on the full graph, and
    // a cop this far back is behind the camera anyway.
    let goal: XZ = me, bd = Infinity
    for (let i = trail.length - 1; i >= 0; i -= 4) { const dd = d2(trail[i], c.at); if (dd < bd) { bd = dd; goal = trail[i] } }
    const dx = goal.x - c.at.x, dz = goal.z - c.at.z
    const d = Math.hypot(dx, dz)
    if (d > 1e-3) {
      const step = Math.min(d, copSpeed() * c.mul * WANTED.offTrailSpeed * dt)
      c.heading = Math.atan2(dx, dz)
      c.at.x += (dx / d) * step; c.at.z += (dz / d) * step
    }
    c.h.move(c.at, c.heading)
  }

  function shout(): void {
    // never over a dialogue or a mission's phone call (a new line would cut it off)
    if (ui.busy() || (ui as GtbUi & { subtitle?(): boolean }).subtitle?.()) return
    void ui.line({
      who: { name: 'Brigade Anti-Cycliste', colour: '#2f5fd0', emoji: '🚓' },
      text: SHOUTS[Math.floor(Math.random() * SHOUTS.length)],
      mode: 'ride',
    })
  }

  heat.onRoadblockHit = () => { sys.add(1); sys.onRoadblockHit?.() }
  const sys: WantedSystem & { onRoadblockHit: (() => void) | null; roadblocks(): XZ[]; startle(horn?: boolean, longer?: number): number; cops(): { at: XZ; heading: number; trail: boolean }[] } = {
    /** a bell (or a horn: louder, further) at the Brigade: officers near enough wobble to a stop; how many */
    startle(horn = false, longer = 1) {
      const me = world.pos(), k = horn ? WANTED.hornX : 1
      let n = 0
      for (const c of cops) if (d2(c.at, me) <= WANTED.startleM * k && !(c.stun && c.stun > 0)) { c.stun = WANTED.startleS * k * longer; c.slot = undefined; n++ }
      return n
    },
    /** debug: the officers */
    cops: () => cops.map(c => ({ at: { ...c.at }, heading: c.heading, trail: c.ti !== null })),
    roadblocks: () => heat.roadblocks(),
    get stars() { return stars },
    set,
    add(n) { set(stars + n) },
    clear,
    onBusted: null,
    onRoadblockHit: null as (() => void) | null,
    fading() {
      if (stars <= 0 || heatT < minHeat()) return 0
      return Math.min(1, countdown / (WANTED.fadeBase + WANTED.fadePerStar * stars))
    },
    tick(dt) {
      if (dt <= 0) return
      const me = world.pos()
      record(me)
      heat.tick(dt, stars)
      if (stars <= 0) return
      // keep the squad at strength
      while (cops.length < target()) {
        const n = cops.length
        spawn()
        if (cops.length === n) break
      }
      let nearest = Infinity
      // the two alongside slots are sticky: taken on coming within straightNear, let go beyond twice that (re-sorting by
      // distance each tick swapped them, and an officer crossing the rider's line came within bustClose)
      for (const c of cops) if (c.slot !== undefined && d2(c.at, me) > WANTED.straightNear * 2) c.slot = undefined
      for (const c of cops) {
        if (c.slot !== undefined || c.mul !== 1 || d2(c.at, me) > WANTED.straightNear) continue
        const taken = new Set(cops.map(o => o.slot))
        const free = [0, 1].find(s => !taken.has(s))
        if (free !== undefined) c.slot = free
      }
      for (const c of cops.slice()) {
        moveCop(c, me, dt, c.slot ?? 9)
        const d = d2(c.at, me)
        if (d > WANTED.despawnDist) { drop(c); continue }
        if (d < nearest) nearest = d
      }
      // busted
      const speed = world.speed()
      nearTime = nearest < WANTED.bustNear && speed < WANTED.bustSlowSpeed ? nearTime + dt : 0
      closeTime = nearest < WANTED.bustClose ? closeTime + dt : 0
      if (nearTime >= WANTED.bustSlowTime || closeTime >= WANTED.bustCloseTime) {
        const cb = sys.onBusted
        clear()
        cb?.()
        return
      }
      // fade (never before the minimum heat time)
      heatT += dt
      if (heatT < minHeat()) countdown = 0
      else if (nearest < WANTED.fadeReset) countdown = 0
      else if (nearest > WANTED.fadeFar) {
        countdown += dt * (heat.droneNear() ? HEAT.droneFadeMul : 1)
        if (countdown >= WANTED.fadeBase + WANTED.fadePerStar * stars) {
          countdown = 0
          const was = peak
          set(stars - 1)
          if (stars <= 0) { heat.clear(); if (was >= 3) ui.toast(HEAT.lostToast); return }
        }
      }
      // shouts
      shoutT -= dt
      if (shoutT <= 0) {
        shoutT = WANTED.shoutMin + Math.random() * (WANTED.shoutMax - WANTED.shoutMin)
        if (nearest < 150) shout()
      }
    },
  }
  return sys
}
