/**
 * TOUR MODE as a game mode (src/game/mode.ts, docs/GAME-MODES.md; the tours themselves are src/game/tour.ts).
 *
 * No deliveries. A tour's stops are the GPS's destinations one after another — so the rider's own turn still wins at
 * a junction, and a wrong turn is just a new route — with a card as each announced stop comes up. Anything that drops
 * the route (boarding a cable car, a jump, N) is undone a frame later: the waypoint is sticky. A FREE RIDE has no
 * route, and a card at each sight passed.
 */
import type { GameMode, GameSetup, ModeAction, ModeHost } from './mode.ts'
import type { EndTour } from '../ui/end-screen.ts'
import type { MenuItem } from '../ui/menu.ts'
import { loadLandmarkNotes, noteKey, type LandmarkInfo } from '../ui/landmark-card.ts'
import { isTunnel, nearestOnGraph, planRoute, tourEdgeCost } from '../sim/route.ts'
import { sightsFor } from '../city/sights.ts'
import { Sights, statsOf, TourGuide, toursFor, type GuideEvent } from './tour.ts'
import { TourCard, pickTour } from '../ui/tour.ts'

/** metres ridden between a tour's cards at least, and how far off the next stop must still be for a sight's */
const SIGHT_GAP = 250
const SIGHT_CLEAR = 250
/** sights are looked for every this many frames */
const SIGHT_EVERY = 15
/** ms the last stop's card stays before the end card comes up (none for an unannounced last stop) */
const END_CARD_DELAY = 9000

export function createTourMode(host: ModeHost, setup: GameSetup): GameMode {
  const tourLocal = (ll: { lat: number; lon: number }): { x: number; z: number } => host.toLocal(ll)
  let guide: TourGuide | null = setup.tour?.pick ? new TourGuide(setup.tour.pick, tourLocal) : null
  // (the landmarks' notes too, wherever the landmarks have been placed: ui/landmark-card.ts)
  let tourNotes: Record<string, LandmarkInfo> = {}
  const cities = setup.region ? [setup.city, setup.region] : [setup.city]
  void loadLandmarkNotes(document.baseURI, cities).then((n) => { tourNotes = n })
  const sights = new Sights(toursFor(setup.city), tourLocal, function* () {
    for (const p of host.places()) {
      const k = noteKey(tourNotes, p.name)
      if (k) yield { name: k, x: p.x, z: p.z, text: tourNotes[k].text, meta: [tourNotes[k].kind, tourNotes[k].year].filter(Boolean).join(', ') }
    }
  }, sightsFor(setup.city))
  /** where the last card of any kind came up (travelled), so a tour's sights are spaced out */
  let lastCardAt = -Infinity
  const tourCard = !setup.freeze ? new TourCard() : null
  /** where the tour began, for its summary */
  let tourFrom = { m: 0, s: 0 }
  let tourPicking = false
  /** a tour just finished: End ride and Keep riding are on the phone's buttons until the rider chooses */
  let tourEndOffered = false
  /** the tours finished this session, for the end screen */
  const sessionTours: EndTour[] = []

  const freeRide = (): void => host.banner('Free ride', 'ride wherever you like')
  const aimGuide = (): void => {
    const t = guide?.target
    if (t) host.setWaypoint({ x: t.x, z: t.z })
  }
  /** the tour given up or finished: a free ride from here */
  const endTour = (): void => { guide = null; host.setWaypoint(null) }
  const nextNamed = (i: number): string | undefined => guide?.stops.slice(i + 1).find((q) => q.n !== null)?.name
  const onGuide = (events: (GuideEvent | null)[]): void => {
    for (const ev of events) {
      if (!ev || !guide) continue
      if (ev.kind === 'approach') {
        const after = nextNamed(ev.stop.i)
        lastCardAt = host.travelled()
        tourCard?.show(`Stop ${ev.stop.n} of ${guide.count}`, ev.stop.name ?? '', ev.stop.text ?? '', after ? `Next: ${after}` : 'The last stop')
        continue
      }
      if (ev.next) { aimGuide(); continue }
      // the last stop: how far, how long, and what now (and the free ride's sights not over its card meanwhile)
      sights.seen(ev.stop.name)
      sights.seen(guide.stops.find((q) => Math.hypot(q.x - ev.stop.x, q.z - ev.stop.z) < 150 && q.name)?.name)
      const g = guide
      const m = host.travelled() - tourFrom.m, s = host.ridden() - tourFrom.s
      const summary = `${host.far(m)} in ${host.clock(s)} · ${g.count} stops`
      sessionTours.push({ name: g.tour.name, stops: g.count })
      host.telemetry('tour:complete', { tour: g.tour.id, stops: g.count, m: Math.round(m), s: Math.round(s) })
      host.telemetryOptions({ tour: 'free' })
      // …and the end of the session on offer: on the card, and on the phone beside the d-pad (a trainer's rider may
      // have nothing else to press), until they choose
      const keepRiding = (): void => { tourEndOffered = false; freeRide() }
      setTimeout(() => {
        tourEndOffered = true
        tourCard?.complete(g.tour.name, summary, [
          { label: '🏁 End ride', run: () => { tourEndOffered = false; host.endSession() } },
          // (the picker needs a keyboard, a mouse or a finger: not offered on the phone)
          { label: 'Choose another tour', run: () => { tourEndOffered = false; void chooseTour() } },
          { label: 'Keep riding', run: keepRiding },
        ], { note: setup.platform ? 'Or 🏁 End ride on your phone' : undefined, focus: !host.touch() })
      }, ev.stop.n !== null ? END_CARD_DELAY : 0)
      endTour()
    }
  }
  /** Menu → Choose a tour, or the end card's button: the picker over the ride, then off to the first stop */
  const chooseTour = async (): Promise<void> => {
    if (tourPicking) return
    tourPicking = true
    tourEndOffered = false
    tourCard?.hide()
    const t = await pickTour(toursFor(setup.city), { speedup: setup.speedup, imperial: host.imperial(), touch: host.touch(), platform: !!setup.platform, city: setup.cityName })
    tourPicking = false
    if (!t) { endTour(); host.telemetryOptions({ tour: 'free' }); freeRide(); return }
    // facing the second stop, so a tour that starts short of a landmark starts looking at it (not the way it came)
    const a0 = tourLocal(t.stops[0]), a1 = t.stops[1] ? tourLocal(t.stops[1]) : a0
    const face = (Math.atan2(a1.x - a0.x, a1.z - a0.z) * 180) / Math.PI
    if (!host.jumpTo(t.stops[0].lat, t.stops[0].lon, face)) { host.banner('Could not start the tour', 'its first stop is off the streets'); return }
    guide = new TourGuide(t, tourLocal)
    tourFrom = { m: host.travelled(), s: host.ridden() }
    host.telemetryOptions({ tour: t.id })
    host.telemetry('tour:start', { tour: t.id, name: t.name })
    host.banner(t.name, `${guide.count} stops`)
  }
  // the tour's progress, for tools/tour-movie and tools/mode-smoke.mjs (read-only): the next stop, how many, and
  // whether it just finished
  ;(window as unknown as Record<string, unknown>).__tour = () => ({ id: guide?.tour.id ?? null, next: guide?.upcoming?.n ?? null, of: guide?.count ?? null, ended: tourEndOffered })

  return {
    id: 'tour',
    start() {
      tourFrom = { m: host.travelled(), s: host.ridden() }
      host.banner(guide ? guide.tour.name : 'Free ride', guide ? `${guide.count} stops` : 'ride wherever you like · Esc → Tour to choose one', 6000)
    },
    step(_dt, f) {
      // whether a stop is coming up or reached (not under the loading screen: the first stop's card is for a rider
      // who can see it); the GPS keeps the stop itself (`waypoint`, sticky)
      const route = host.route()
      if (guide && !f.loading && !tourPicking && !f.aboard) {
        onGuide(guide.update(f.at, route ? route.length : null, route ? route.end : null))
      } else if (!guide && !f.loading && f.frame % SIGHT_EVERY === 0) {
        const s = sights.update(f.at, [], () => !tourCard?.isOpen)
        if (s) tourCard?.show('Sight', s.name, s.text, s.meta)
      }
      // a tour's sights on the way: not over a stop's card, not just before the next stop's, and spaced out
      if (guide && !f.loading && !tourPicking && f.frame % SIGHT_EVERY === 0) {
        const toNext = route ? route.length : Infinity
        const s = sights.update(f.at, guide.stops.filter((q) => q.n !== null), () => !tourCard?.isOpen && toNext > SIGHT_CLEAR && host.travelled() - lastCardAt > SIGHT_GAP, true)
        if (s) {
          tourCard?.show('On the way', s.name, s.text, s.meta)
          lastCardAt = host.travelled()
        }
      }
    },
    held: () => tourPicking,
    // (while the picker is up the old stop is not put back)
    waypoint: () => { const t = guide?.target; return t ? { at: { x: t.x, z: t.z }, sticky: !tourPicking } : null },
    // (keeps out of tunnels and never ends a leg in one: sim/route.ts `tourEdgeCost`)
    plan: (rides, from, to) => planRoute(rides, from, to, nearestOnGraph(rides, to, isTunnel), tourEdgeCost),
    gpsLine: (_line, left) => {
      if (!guide) return undefined
      // which stop and how far to it, then how far ridden of the whole (owner, 2026-10-29: "display current and total
      // distance, as well as current and total waypoints")
      const km = statsOf(guide.tour)?.km
      const d = (m: number): string => (host.imperial() ? (m / 1609.344) : (m / 1000)).toFixed(1)
      const unit = host.imperial() ? 'mi' : 'km'
      const ridden = host.travelled() - tourFrom.m
      return `Stop ${guide.upcoming?.n ?? guide.count}/${guide.count} · ${left} · `
        + (km ? `${d(ridden)} of ${d(km * 1000)} ${unit}` : `${d(ridden)} ${unit} ridden`)
    },
    menu: (): MenuItem[] => [{ label: 'Tour', sub: (): MenuItem[] => guide ? [
      { label: guide.tour.name, info: `stop ${guide.upcoming?.n ?? guide.count} of ${guide.count}` },
      ...(guide.upcoming ? [{ label: 'Next', info: `${guide.upcoming.name ?? ''}${host.route() ? ` · ${host.toGo(host.route()!.length)}` : ''}` }] : []),
      { label: 'Skip this stop', run: () => onGuide([guide?.skip() ?? null]) },
      { label: 'Choose another tour', run: () => void chooseTour() },
      { label: 'End the tour', hint: 'free ride', run: () => { endTour(); freeRide() } },
    ] : [
      { label: 'Free ride', info: 'no route' },
      { label: 'Choose a tour', run: () => void chooseTour() },
    ] }],
    // a tour just finished: what now (first, so they are the big buttons the rider sees)
    actions: (): ModeAction[] => tourEndOffered ? [{ id: 'end', label: '🏁 End ride', first: true }, { id: 'ride-on', label: '🚲 Keep riding', first: true }] : [],
    act: (id) => {
      if (id === 'end') { tourEndOffered = false; tourCard?.hide(); host.endSession() }
      else if (id === 'ride-on') { tourEndOffered = false; tourCard?.hide(); freeRide() }
      else return false
      return true
    },
    record: () => ({ tours: [...sessionTours] }),
    clearRecord: () => { sessionTours.length = 0 },
  }
}
