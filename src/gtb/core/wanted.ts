/**
 * WANTED: stars 0–5 and the Brigade Anti-Cycliste (officers on Segways). Count = stars (5★: 6). They spawn 120–250 m
 * away behind the rider, chase along streets (replanned every ~2 s), and write a ticket (onBusted) when they get
 * close to a slow rider. Heat fades while no cop is near.
 */
import type { GtbState, GtbUi, GtbWorld, Markers, MarkerHandle, WantedSystem, XZ } from '../api.ts'

// tunables
export const WANTED = {
  spawnMin: 120, spawnMax: 250,
  despawnDist: 450,
  speedBase: 7, speedPerStar: 1,    // m/s at 1★, + per extra star
  replanEvery: 2,
  bustNear: 4, bustSlowSpeed: 2.5, bustSlowTime: 1.5,
  bustClose: 2.5, bustCloseTime: 3,
  fadeFar: 80, fadeReset: 60, fadeBase: 8, fadePerStar: 4,
  shoutMin: 14, shoutMax: 28,
}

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
  path: XZ[] | null
  idx: number
  replan: number
}

const d2 = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

export function createWanted(world: GtbWorld, markers: Markers, state: GtbState, ui: GtbUi): WantedSystem {
  const cops: Cop[] = []
  let stars = 0
  let countdown = 0
  let nearTime = 0
  let closeTime = 0
  let shoutT = WANTED.shoutMin

  const target = (): number => (stars >= 5 ? 6 : stars)
  const copSpeed = (): number => WANTED.speedBase + WANTED.speedPerStar * (stars - 1)

  function spawn(): void {
    const me = world.pos()
    const h = world.heading()
    const fx = Math.sin(h), fz = Math.cos(h)
    let best: XZ | null = null
    let bestDot = Infinity
    for (let i = 0; i < 6; i++) {
      const p = world.randomStreetPoint(me, WANTED.spawnMin, WANTED.spawnMax)
      if (!p) continue
      const dot = ((p.x - me.x) * fx + (p.z - me.z) * fz) / Math.max(1, d2(p, me))
      if (dot < bestDot) { bestDot = dot; best = p }
    }
    if (!best) return
    cops.push({ h: markers.police(best), at: { ...best }, heading: 0, path: null, idx: 0, replan: Math.random() * WANTED.replanEvery })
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
    if (stars !== was) { countdown = 0; shoutT = Math.min(shoutT, 4) }
    sync()
  }

  function clear(): void {
    stars = 0
    nearTime = closeTime = countdown = 0
    while (cops.length) drop(cops[0])
    sync()
  }

  function moveCop(c: Cop, me: XZ, dt: number): void {
    c.replan -= dt
    if (c.replan <= 0) {
      c.replan = WANTED.replanEvery
      c.path = world.routePath(c.at, me, 8)
      c.idx = c.path && c.path.length > 1 ? 1 : 0
    }
    let budget = copSpeed() * dt
    while (budget > 0) {
      let goal: XZ
      if (c.path && c.idx < c.path.length) goal = c.path[c.idx]
      else { goal = me; budget *= 0.5 }   // no route: shuffle straight at them, slowly
      const dx = goal.x - c.at.x, dz = goal.z - c.at.z
      const d = Math.hypot(dx, dz)
      if (d < 1e-3) { if (c.path && c.idx < c.path.length) { c.idx++; continue } break }
      c.heading = Math.atan2(dx, dz)
      if (d <= budget) {
        c.at.x = goal.x; c.at.z = goal.z
        budget -= d
        if (c.path && c.idx < c.path.length) c.idx++
        else break
      } else { c.at.x += (dx / d) * budget; c.at.z += (dz / d) * budget; budget = 0 }
    }
    c.h.move(c.at, c.heading)
  }

  function shout(): void {
    if (ui.busy()) return
    void ui.line({
      who: { name: 'Brigade Anti-Cycliste', colour: '#2f5fd0', emoji: '🚓' },
      text: SHOUTS[Math.floor(Math.random() * SHOUTS.length)],
      mode: 'ride',
    })
  }

  const sys: WantedSystem = {
    get stars() { return stars },
    set,
    add(n) { set(stars + n) },
    clear,
    onBusted: null,
    fading() {
      if (stars <= 0) return 0
      return Math.min(1, countdown / (WANTED.fadeBase + WANTED.fadePerStar * stars))
    },
    tick(dt) {
      if (stars <= 0 || dt <= 0) return
      const me = world.pos()
      // keep the squad at strength
      while (cops.length < target()) {
        const n = cops.length
        spawn()
        if (cops.length === n) break
      }
      let nearest = Infinity
      for (const c of cops.slice()) {
        moveCop(c, me, dt)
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
      // fade
      if (nearest < WANTED.fadeReset) countdown = 0
      else if (nearest > WANTED.fadeFar) {
        countdown += dt
        if (countdown >= WANTED.fadeBase + WANTED.fadePerStar * stars) { countdown = 0; set(stars - 1); if (stars <= 0) return }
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
