/**
 * THE DELIVERY GAME as a game mode (src/game/mode.ts, docs/GAME-MODES.md; the game's rules are src/game/delivery.ts,
 * 2026-09-29). A job offer pops up — pick up at one building, deliver to another — and the rider takes it (Y) or not
 * (X, or just ignore it: then it is a free ride and nothing at all happens). What it asks of the city is answered by
 * the host (ModeHost.city).
 *
 * THE KITCHENS (owner, 2026-10-01): invented restaurants at fixed places, where jobs start. San Francisco's are in
 * runtime/data/cities/san-francisco/restaurants.json, Paris's in runtime/data/cities/paris-centre/restaurants.json; a city without any keeps the old
 * building-to-building jobs. The LEVEL sets how far a drop-off may be (500 m at level 1): it rises every three
 * deliveries in this city (kept in the browser), or `?level=` sets it.
 */
import type { GameMode, GameSetup, ModeAction, ModeHost, XZ } from './mode.ts'
import type { EndDelivery } from '../ui/end-screen.ts'
import type { MenuItem } from '../ui/menu.ts'
import { ATE_LINES, PARIS_ATE_LINES, DEFAULTS as DELIVERY_DEFAULTS, Delivery, rate, type DeliveryEvent, type Job, type Source, type Stop } from './delivery.ts'
import { DeliveryCard } from '../ui/delivery-card.ts'
import { BAY_CROSSINGS } from '../city/sf/bridges.ts'
import SF_KITCHENS from '../../runtime/data/cities/san-francisco/restaurants.json'
import PARIS_KITCHENS from '../../runtime/data/cities/paris-centre/restaurants.json'

/** a steady rider's pace, m/s before the world's speedup: what the customer's stars and the "very late" mark judge by */
const PACE = 6.5
/** very late: past this many times the expected time, the pass (eat the order) is offered */
const VERY_LATE = 1.7
/** seconds between the "running very late" hints */
const EAT_HINT_EVERY = 60
/** deliveries per level */
const PER_LEVEL = 3

export function createDeliveryMode(host: ModeHost, setup: GameSetup): GameMode {
  const paris = setup.region === 'paris'
  // the long jobs over the Bay Bridge (src/city/sf/bridges.ts), in this city's metres
  const crossings = (setup.region === 'san-francisco' ? BAY_CROSSINGS : []).map((c) => {
    const f = host.toLocal({ lat: c.from.lat, lon: c.from.lon })
    return { name: c.name, chance: c.chance, from: { x: f.x, z: f.z, r: c.from.r },
      places: c.places.map((p) => ({ name: p.name, ...host.toLocal({ lat: p.lat, lon: p.lon }) })) }
  })
  const kitchenList = setup.region === 'san-francisco' ? SF_KITCHENS.restaurants : paris ? PARIS_KITCHENS.restaurants : []
  const kitchens: Source[] = kitchenList.map((k) => ({ ...k, ...host.toLocal({ lat: k.lat, lon: k.lon }) }))
  const DELIVERED_KEY = `sr-delivered:${setup.city}`
  // what the deliveries have earned, kept like the count (the receipt adds to it; shown by the energy bar)
  const EARNED_KEY = `sr-earned:${setup.city}`
  let earned = 0
  try { earned = Number(localStorage.getItem(EARNED_KEY)) || 0 } catch { /* private mode */ }
  let delivered = 0
  try { delivered = Number(localStorage.getItem(DELIVERED_KEY)) || 0 } catch { /* private mode: start at 0 */ }
  const askedLevel = Number(new URLSearchParams(location.search).get('level'))
  const levelFor = (n: number): number => askedLevel > 0 ? askedLevel : Math.min(DELIVERY_DEFAULTS.levels.length, 1 + Math.floor(n / PER_LEVEL))
  const delivery = new Delivery({ ...host.city, streetDistance: (ring) => host.city.streetPoint(ring).d },
    { crossings, autoAccept: setup.autoAccept, sources: kitchens })
  delivery.level = levelFor(delivered)
  const deliveryCard = new DeliveryCard()
  if (!setup.freeze) {
    deliveryCard.cash(earned)
    const cash = document.querySelector('.sr-cash')
    if (cash) host.corner.appendChild(cash)
  }
  const expected = (job: Job): number => Delivery.expected(job, PACE * setup.speedup, paris)
  // the target building, lit up (render/beacon.ts), with its "door" on the street for the marker
  const light = (s: Stop | null, kind: 'pickup' | 'dropoff'): void =>
    host.beacon(s ? { ring: s.ring, baseY: s.baseY ?? 0, height: s.height ?? 10, kind, door: doorOf(s) } : null)
  const doorOf = (s: Stop): { x: number; y: number; z: number } => {
    const p = host.city.streetPoint(s.ring)
    return { x: p.x, z: p.z, y: host.groundY(p) }
  }
  /*
   * AUTO-ROUTING (`?route=auto`, the default): the job's stop is the destination — its door on the street — and
   * the navigator follows the planned route turn by turn, as it does for a pinned destination (the GPS). The plan is
   * on the ride network, which is what keeps it off the freeways nobody rides (src/city/ridegraph.ts). Not sticky:
   * a pin the rider sets meanwhile is theirs (the compass pill still points at the stop).
   */
  let routed: XZ | null = null
  const routeTo = (s: Stop | null): void => {
    if (setup.route === 'manual') return
    if (!s) { routed = null; host.setWaypoint(null); return }
    const p = host.city.streetPoint(s.ring)
    routed = { x: p.x, z: p.z }
    host.setWaypoint(routed)
  }
  // [#303 HOOK, 2026-10-17] this session's jobs, for the end screen on Dandyhorse (src/ui/end-screen.ts, src/platform.ts)
  const sessionJobs: EndDelivery[] = []
  const acceptedJobs = new Set<number>()
  const jobLine = (job: Job, outcome: EndDelivery['outcome'], stars: number, dollars: number, seconds: number): void => {
    sessionJobs.push({ emoji: job.item?.emoji ?? '📦', what: job.item?.name ?? 'A parcel', from: job.source?.name ?? job.pickup.label,
      to: job.dropoff.label, stars, dollars, seconds, outcome })
    host.telemetry(`delivery:${outcome}`, { job: job.id, item: job.item?.name, stars, dollars, seconds: Math.round(seconds) })
  }
  // the "running very late" hint: for a few seconds a minute, once very late
  let eatHint = 0
  const onDelivery = (events: DeliveryEvent[]): void => {
    for (const ev of events) {
      if (ev.kind === 'offer') {
        const take = (): void => onDelivery(delivery.accept())
        const skip = (): void => onDelivery(delivery.decline())
        deliveryCard.offer(ev.job, setup.autoAccept ?? DELIVERY_DEFAULTS.offerLasts, take, skip, setup.route !== 'manual', setup.autoAccept !== null)
        // trainer mode: on the phone too, beside the d-pad (src/platform.ts `offer`)
        setup.platform?.offer(`${ev.job.item?.emoji ?? '📦'} ${ev.job.item?.name ?? 'a parcel'}: ${ev.job.pickup.label} → ${ev.job.dropoff.label}`, setup.autoAccept ?? DELIVERY_DEFAULTS.offerLasts, take, skip)
      } else if (ev.kind === 'offerExpired' || ev.kind === 'declined') {
        deliveryCard.hideOffer()
        setup.platform?.endOffer()
      } else if (ev.kind === 'accepted') {
        acceptedJobs.add(ev.job.id)   // [#303 HOOK]
        host.telemetry('delivery:accept', { job: ev.job.id, item: ev.job.item?.name, from: ev.job.pickup.label, to: ev.job.dropoff.label })
        deliveryCard.hideOffer()
        setup.platform?.endOffer()
        const what = ev.job.item ? `${ev.job.item.emoji} ` : ''
        deliveryCard.going(`1 · Pick up ${what}${ev.job.source ? 'at' : 'near'} ${ev.job.pickup.label}`)
        light(ev.job.pickup, 'pickup')
        routeTo(ev.job.pickup)
        host.banner('Go!', `pick up ${ev.job.item ? `the ${ev.job.item.name} ` : ''}${ev.job.source ? 'at' : 'near'} ${ev.job.pickup.label}`, 3000)
      } else if (ev.kind === 'pickedUp') {
        const what = ev.job.item ? `${ev.job.item.emoji} ` : ''
        deliveryCard.going(`2 · Deliver ${what}near ${ev.job.dropoff.label}`)
        light(ev.job.dropoff, 'dropoff')
        routeTo(ev.job.dropoff)
        host.sound('pickup')
        host.banner('Picked up!', `${ev.job.item?.fragile ? 'FRAGILE — no crashes! ' : ''}now deliver near ${ev.job.dropoff.label}`, 3000)
      } else if (ev.kind === 'stopMoved') {
        // (a far stop pinned to its building once its tiles came in: light that, and route to its door — if it is
        // the leg being ridden; a pickup pinned while still on offer just waits)
        if (ev.stop === 'dropoff' || delivery.phase === 'toPickup') {
          light(ev.job[ev.stop], ev.stop)
          routeTo(ev.job[ev.stop])
        }
      } else if (ev.kind === 'forfeit') {
        // a jump on the map: the job is off, unpaid (no teleporting to the door). And an offer still on the card goes
        // with it (owner, 2026-10-05: a jump with the offer open left it stuck — the job was gone, so its buttons did
        // nothing and it never timed out)
        deliveryCard.hideOffer()
        setup.platform?.endOffer()
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        host.banner('Delivery forfeit', `jumped away from the ${ev.job.item?.name ?? 'order'} · job cancelled, no pay`, 4500)
        if (acceptedJobs.has(ev.job.id)) jobLine(ev.job, 'forfeit', 0, 0, 0)   // [#303 HOOK]
      } else if (ev.kind === 'spoiled') {
        // a fragile item and a collision: the job is off
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        host.sound('spoiled')
        host.banner(`${ev.job.item?.emoji ?? ''} Splat!`, `the ${ev.job.item?.name ?? 'delivery'} did not survive · job cancelled`, 4500)
        jobLine(ev.job, 'spoiled', 0, 0, 0)   // [#303 HOOK]
      } else if (ev.kind === 'eaten') {
        // the pass: full energy, no pay, one star, and the customer has something to say
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        eatHint = 0
        host.refillEnergy()
        const ate = paris ? PARIS_ATE_LINES : ATE_LINES
        const line = ate[Math.floor(Math.random() * ate.length)]
        deliveryCard.receipt(ev.job, { stars: 1, fee: 0, tip: 0, line }, ev.seconds, null, `Ate the ${ev.job.item?.name ?? 'order'}`)
        host.banner(`${ev.job.item?.emoji ?? '🍽'} Mmm.`, 'full energy · no pay for this one', 3500)
        jobLine(ev.job, 'eaten', 1, 0, ev.seconds)   // [#303 HOOK]
      } else if (ev.kind === 'delivered') {
        deliveryCard.going(null)
        light(null, 'pickup')
        routeTo(null)
        delivered++
        try { localStorage.setItem(DELIVERED_KEY, String(delivered)) } catch { /* fine */ }
        const was = delivery.level
        delivery.level = levelFor(delivered)
        // the customer's stars and the pay (game/delivery.ts `rate`): judged at a steady rider's pace in this mode
        const r = rate(ev.job, ev.seconds, ev.bumps, was, PACE * setup.speedup, Math.random(), paris)
        earned += r.fee + r.tip
        try { localStorage.setItem(EARNED_KEY, earned.toFixed(2)) } catch { /* fine */ }
        deliveryCard.receipt(ev.job, r, ev.seconds, delivery.level > was ? delivery.level : null)
        deliveryCard.cash(earned, true)
        jobLine(ev.job, 'delivered', r.stars, r.fee + r.tip, ev.seconds)   // [#303 HOOK]
      }
    }
  }
  addEventListener('keydown', (e) => { if (deliveryCard.key(e.code)) e.preventDefault() })
  // E eats the order you are carrying (the pass); the hint comes up, for a few seconds a minute, once you are very late
  addEventListener('keydown', (e) => {
    if (e.code !== 'KeyE' || host.frozen() || (e.target instanceof HTMLElement && e.target.closest('input, textarea, select'))) return
    onDelivery(delivery.eat())
  })
  // the Delivery instance, for probes (tools/mode-smoke.mjs wraps its `update`)
  ;(window as unknown as Record<string, unknown>).__delivery = delivery
  const veryLateNow = (): boolean => delivery.phase === 'toDropoff' && !!delivery.job && (delivery.elapsed ?? 0) > expected(delivery.job) * VERY_LATE

  return {
    id: 'delivery',
    step(dt, f) {
      // its clock runs with the ride (not while frozen or paused), and it watches the rider
      if (!f.held) onDelivery(delivery.update(dt, f.at))
      // very late with the order on board (past the one-star mark): offer the pass, for a few seconds every minute
      const veryLate = !f.held && veryLateNow()
      // the pass, as a button too: a phone has no E (owner, 2026-10-03)
      host.action(veryLate ? `${delivery.job?.item?.emoji ?? '🍽'} Eat the ${delivery.job?.item?.name ?? 'order'}` : null, () => onDelivery(delivery.eat()))
      if (veryLate && delivery.job) {
        eatHint -= dt
        if (eatHint <= 0) { host.banner(`${delivery.job.item?.emoji ?? '🍽'} Running very late…`, `${host.touch() ? 'tap 🍽 below' : 'press E'} to eat the ${delivery.job.item?.name ?? 'order'} — full energy, no pay`, 5000); eatHint = EAT_HINT_EVERY }
      }
      deliveryCard.navigate(delivery.target, { x: f.at.x, z: f.at.z, heading: f.heading }, delivery.elapsed)
      // the two stops on the maps, no route between them
      const job = delivery.phase === 'toPickup' || delivery.phase === 'toDropoff' ? delivery.job : null
      // only the stop to ride to NOW has colour (owner: "show the beacon to where you have to go next"); the pickup,
      // once made, is gone, and the drop-off waits as a small grey 2 until then
      host.setPins(!job ? [] : delivery.phase === 'toPickup'
        ? [{ at: job.pickup, n: 1, next: true }, { at: job.dropoff, n: 2 }]
        : [{ at: job.dropoff, n: 2, next: true }])
      deliveryCard.colour(delivery.phase === 'toDropoff' ? 'dropoff' : 'pickup')
    },
    // the job's stop, while it is routed (not sticky: the rider's own pin wins meanwhile)
    waypoint: () => (routed ? { at: routed, sticky: false } : null),
    // (not during a delivery, whose compass pill already says how far)
    gpsLine: () => (delivery.job ? null : undefined),
    menu: (): MenuItem[] => [{ label: 'Deliveries', sub: (): MenuItem[] => [
      { label: 'Earned', info: `$${earned.toFixed(2)}` },
      { label: 'Delivered', info: String(delivered) },
      { label: 'Level', info: String(delivery.level) },
      ...(delivery.phase === 'toDropoff' ? [{ label: 'Eat the order', hint: 'full energy, no pay', run: () => onDelivery(delivery.eat()) }] : []),
    ] }],
    actions: (): ModeAction[] => veryLateNow() && delivery.job
      ? [{ id: 'eat', label: `${delivery.job.item?.emoji ?? '🍽'} Eat the ${delivery.job.item?.name ?? 'order'}` }] : [],
    act: (id) => { if (id !== 'eat') return false; onDelivery(delivery.eat()); return true },
    collided: () => onDelivery(delivery.collided()),
    // any delivery under way is forfeit, else a jump to the door would complete it
    jumped: () => { const forfeit = delivery.forfeit(); onDelivery(forfeit); return forfeit.length ? 'delivery forfeit' : null },
    // the fare comes off the takings (it may go below zero: travel is never refused)
    fare: (dollars) => {
      earned -= dollars
      try { localStorage.setItem(EARNED_KEY, earned.toFixed(2)) } catch { /* fine */ }
      deliveryCard.cash(earned, true)
    },
    record: () => ({ deliveries: [...sessionJobs] }),
    clearRecord: () => { sessionJobs.length = 0 },
  }
}
