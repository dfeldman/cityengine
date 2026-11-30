/**
 * GAME MODES — the plug-in interface between the engine (src/game.ts: the city, the bike, the traffic, the HUD) and
 * the games played in it (docs/GAME-MODES.md).
 *
 * One city, several games: THE DELIVERY GAME (src/game/delivery-mode.ts, the default), TOUR MODE
 * (src/game/tour-mode.ts, `?tour=`) and GRAND THEFT BICYCLE (src/gtb/mode.ts, `?gtb=1`, loaded only by dynamic
 * import). Exactly one is active. game.ts never asks WHICH game is on; it asks the active mode — what it replaces,
 * where its GPS goes, whether it holds the rider, what it puts in the menu and on the end screen.
 *
 * A game is two things:
 *  - a GameEntry in src/game/games.ts (static: its id, how it is asked for, what of the host it turns off — known
 *    before its code loads, since the landmark card and the welcome screen are decided at setup);
 *  - a GameMode, made by the entry's `create(host, setup)` (sync, or a Promise for a dynamically imported game).
 *
 * Every hook is optional: a mode that leaves one out gets the engine's own behaviour there.
 */
import type { Scene } from '@babylonjs/core/scene'
import type { CityGraph } from '../city/graph.ts'
import type { Position } from '../sim/navigate.ts'
import type { Route } from '../sim/route.ts'
import type { MenuItem } from '../ui/menu.ts'
import type { EndDelivery, EndTour } from '../ui/end-screen.ts'
import type { Platform } from '../platform.ts'
import type { Tour } from './tour.ts'
import type { TimeOfDay, Weather } from '../render/facade-material.ts'
import type { TestKit } from './testkit.ts'

/** A point in the city, world metres (x east, z north). */
export interface XZ { x: number; z: number }
export interface LatLon { lat: number; lon: number }
/** someone on foot near the rider */
export interface Walker { id: number; at: XZ }
/** a car or bus near the rider: heading in radians, speed in world m/s */
export interface Car { id: number; at: XZ; heading: number; speed: number }
/** a minimap blip; `big` ones are held at the rim of the round map */
export interface Blip { id: string; at: XZ; colour: string; glyph?: string; big?: boolean }

// ------------------------------------------------------------------------------------------------ the static part

/** What the host's own features a game turns off (it brings its own, or does without). */
export interface Replaces {
  /** the landmark card (ui/landmark-card.ts, the I key): off for tours (their stop card has the corner) and GTB */
  landmarkCard?: boolean
  /** the welcome screen over the city at load (tours: the picker was the welcome, main.ts; GTB: its title card) */
  welcome?: boolean
}

/** The game's own settings, as main.ts read them from the URL — what a mode may want of `game()`'s opts. */
export interface GameSetup {
  /** the city's id ('paris-centre') and its region ('paris', 'san-francisco'; '' when none) */
  city: string
  region: string
  /** the city's display name, when the index has one */
  cityName?: string
  /** a still world (shot tools): no cards, no offers */
  freeze: boolean
  /** Dandyhorse (src/platform.ts): the phone's buttons and the session's end; absent standalone */
  platform?: Platform
  /** `?route=auto` (the default) or `manual`: whether a game's stops are routed on the GPS */
  route: 'auto' | 'manual'
  /** the world's speedup over the rider's real speed (play.speedup) */
  speedup: number
  /** seconds an offer waits before it accepts itself (couch/trainer modes); null: offers wait for the rider */
  autoAccept: number | null
  /** the hour and weather the city was loaded at */
  time?: TimeOfDay
  weather?: Weather
  /** tour mode: the tour to ride, null for a free ride */
  tour?: { pick: Tour | null }
}

/** One game in the registry (src/game/games.ts). */
export interface GameEntry {
  /** 'delivery', 'tour', 'gtb' — also what `?game=<id>` asks for */
  id: string
  /** whether game()'s opts ask for this game (checked in registry order; the last entry is the default) */
  wants(o: { gtb?: boolean; tour?: unknown; game?: string }): boolean
  /** what of the host it turns off (read at setup, before the mode is made) */
  replaces: Replaces
  /** put the test kit (src/game/testkit.ts) on window as __testkit, for this game's tools */
  testkit?: boolean
  /** make the mode; a Promise for a game whose code is loaded by dynamic import */
  create(host: ModeHost, setup: GameSetup): GameMode | Promise<GameMode>
}

// ------------------------------------------------------------------------------------------------ the mode

/** The mode's claim on the GPS (see GameMode.waypoint). */
export interface Waypoint {
  /** where the route goes */
  at: XZ
  /**
   * true: the GPS is the mode's — anything that drops or replaces the route (N, a pin on the map, boarding a cable
   * car) is undone a frame later, and Menu → Clear the route is not offered (tours, GTB). false: the rider may set
   * their own pin meanwhile (deliveries; their compass pill still points at the stop).
   */
  sticky: boolean
}

/** What a frame of riding tells `step`. */
export interface StepFrame {
  /** the rider, drawn position */
  at: XZ
  heading: number
  /** the rider is held still this frame (menu, look-around, a tumble, a station, a mode's own hold) */
  held: boolean
  /** the loading screen is still up */
  loading: boolean
  /** aboard a streetcar, cable car, gondola or wheel */
  aboard: boolean
  /** frames ridden so far (for work done every Nth frame) */
  frame: number
}

/** A button on the Dandyhorse phone, beside the d-pad (platform.ts `actions`). */
export interface ModeAction {
  id: string
  label: string
  /** before the engine's own buttons (the big ones the rider sees) rather than after */
  first?: boolean
}

/** A game played in the city. */
export interface GameMode {
  readonly id: string
  /** the loading screen is gone and the city is in: begin (title card, first banner). Awaited for nothing. */
  start?(): void | Promise<void>
  /**
   * Every frame, after the ride's own update: dt is real seconds, 0 while the game is paused or the big map is open
   * (but NOT while the rider is held: GTB's dialogue runs on). The mode's clock (host.time) has already advanced.
   */
  tick?(dt: number): void
  /** Each frame the rider is on the street (not paused): where the delivery game and the tour guide run. */
  step?(dt: number, f: StepFrame): void
  /** A key, in the capture phase before every game handler: true = consumed (the game never sees it). */
  key?(e: KeyboardEvent): boolean
  /** true while the mode holds the rider still (dialogue, a shop, the tour picker) */
  held?(): boolean
  /** true while the mode has its own modal open: Escape is its, the pause menu stays shut */
  modal?(): boolean
  /**
   * The GPS. Non-null: the route is the mode's — the engine keeps it there if sticky, and does not announce
   * "You have arrived" (arriving is the mode's to say). null: the GPS is the rider's.
   */
  waypoint?(): Waypoint | null
  /** a route planner of the mode's own (tours keep out of tunnels: sim/route.ts `tourEdgeCost`) */
  plan?(rides: CityGraph, from: Position, to: XZ): Route | null
  /**
   * The GPS pill's text, given the engine's own (`line`: "1.2 km", with any scenic route's count) and the bare
   * distance (`left`). A string replaces it, null hides the pill, undefined keeps the engine's.
   */
  gpsLine?(line: string, left: string): string | null | undefined
  /** the mode's own entries in the pause menu (Tour, Deliveries) */
  menu?(): MenuItem[]
  /** the mode's buttons on the phone, when they can be pressed now */
  actions?(): ModeAction[]
  /** a phone button pressed: true when it was one of the mode's */
  act?(id: string): boolean
  /** the rider bumped a car or a walker (after the engine's own topple and banner) */
  collided?(): void
  /**
   * The player asked to get off the bike ('foot') or back on ('bike') — Q, or the menu (src/game/locomotion.ts). Return a
   * reason to refuse it (shown as a note), or null to let it happen. A game's own `setLocomotion` asks this too.
   */
  locomotion?(to: 'bike' | 'foot'): string | null
  /** the rider jumped across the map: anything a jump forfeits is off. A string is added to the banner ("delivery forfeit"). */
  jumped?(): string | null
  /** a transit fare, in dollars, to take off the mode's purse (the delivery game's earnings) */
  fare?(dollars: number): void
  /** the end screen's lines from this mode (EndRecord: deliveries, tours) */
  record?(): { deliveries?: EndDelivery[]; tours?: EndTour[] }
  /** the end screen's Done: the session's tally starts again */
  clearRecord?(): void
  /**
   * The chase camera, overridden (GTB's cutscenes): given the engine's eye and look point, return the ones to use,
   * or null to leave them. Only over the plain ground chase camera (not the high view, not aboard).
   */
  camera?(dt: number, eye: { x: number; y: number; z: number }, look: { x: number; y: number; z: number }, at: XZ, heading: number):
    { eye: { x: number; y: number; z: number }; look: { x: number; y: number; z: number } } | null
}

// ------------------------------------------------------------------------------------------------ the host

/** Things in the city a game may ask about (game.ts answers from the streets and the baked tiles). */
export interface CityQueries {
  /** buildings whose first corner is within `r` metres of (x, z): id, footprint (flat x, z pairs), height and foot */
  buildingsNear(x: number, z: number, r: number): { id: number; ring: number[]; height: number; baseY: number }[]
  /** the nearest point on a rideable street (not a tunnel, not a deck) to a footprint, and how far: a building's door */
  streetPoint(ring: number[]): { d: number; x: number; z: number }
  /** the nearest intersection of two or more named streets within `reach` metres: "Geary Blvd & Fillmore St" */
  junctionNear(x: number, z: number, reach: number): { name: string; d: number } | null
  /** whether a building-bearing tile of the city covers (x, z), loaded or not */
  builtAt(x: number, z: number): boolean
  /** the nearest named street within 250 m, for a place whose tiles are not in yet */
  nameAt(x: number, z: number): string | null
}

/** What the engine offers a mode. Built once in game.ts; every member is live (read it when needed, don't cache). */
/** an unoccupied bike in the street (ModeHost.standingBike, swapBike) */
export interface StandingBikeHandle {
  readonly spot: { x: number; z: number; heading: number }
  move(spot: { x: number; z: number; heading: number }): void
  recolour(look: { frame: string; accent?: string }): void
  remove(): void
}

export interface ModeHost {
  readonly scene: Scene
  /** the ride graph (the streets the bike can take) */
  readonly rides: CityGraph
  /** edges a mode should never put the rider on (the gondola, lifts) */
  skipEdge(e: { id: number; name?: string }): boolean
  /** the HUD's top corner, where a mode's own cards may sit */
  readonly corner: HTMLElement

  // the rider
  /** drawn position */
  pos(): XZ
  /** radians, as the game uses it */
  heading(): number
  /** world m/s (speedup counted) */
  speed(): number
  /** metres ridden this session */
  travelled(): number
  /** the rider's ground height as drawn (bridges and decks counted) */
  riderY(): number
  /** a vehicle or cyclist ahead is holding the rider's speed down this step (sim/ride.ts limit 'leader') */
  heldAhead?(): boolean
  /** the MODE'S clock: seconds the game has not been paused (runs while the rider is held) */
  time(): number
  /** seconds actually ridden (not paused, not held) */
  ridden(): number

  // places
  toLocal(ll: LatLon): XZ
  toLatLon(p: XZ): LatLon
  /** ground height at x/z */
  groundY(p: XZ): number
  /** the placed landmarks and the city's own, with world positions */
  landmarks(): { x: number; z: number; name: string }[]
  /** every named place for notes: the placed landmarks and the landmark areas' centres */
  places(): Iterable<{ x: number; z: number; name: string }>
  readonly city: CityQueries
  /** how much room behind (x, z) along (dx, dz), up to `want` metres (the camera's clearance) */
  clearBehind(x: number, z: number, dx: number, dz: number, want: number): number

  // the GPS
  /** route the GPS to p now (null clears the route). The mode says it owns it with `waypoint()`. */
  setWaypoint(p: XZ | null): void
  /** the current route: metres left and where it ends on the street; null without one */
  route(): { length: number; end: XZ } | null
  /** metres left on the route to the mode's own waypoint; null when the GPS is not on it */
  waypointDistance(): number | null

  // the ride
  /** world speed = the ride's base speedup × f (bike stats, boosts); 1 = normal */
  setSpeedFactor(f: number): void
  /** stop the bike dead */
  halt(): void
  /** put the rider on the street nearest p (a short move: no forfeits, the tiles stay) */
  teleport(p: XZ): void
  /** the map jump (window.__jump): anywhere, facing `bearing` degrees; false when there is no street there */
  jumpTo(lat: number, lon: number, bearing?: number): boolean
  /** couch mode's energy bar, 0 … 1; null without one */
  energy(): number | null
  /** fill the bar and lift the bonk */
  refillEnergy(): void
  /** give back this fraction of the energy bar (food) */
  addEnergy?(fraction: number): void
  /** true while the game is paused or the big map is open */
  paused(): boolean
  /** true while the ride is frozen (look-around, an observation deck) */
  frozen(): boolean

  // on the bike or on foot (src/game/locomotion.ts)
  /** what the player is now; on foot the gait (stand, walk, run) follows the speed */
  locomotion(): 'bike' | 'foot'
  /** true from the request until the body has got off or on */
  switchingLocomotion(): boolean
  /**
   * Brake to a stop and get off ('foot': the bike left standing, or put away with bike:'hide'), or get on ('bike': the
   * bike at `bikeAt`, else the player's own parked bike if near, else one at hand). Resolves true once done.
   */
  setLocomotion(to: 'bike' | 'foot', opts?: { bike?: 'park' | 'hide'; bikeAt?: { x: number; z: number; heading: number } }): Promise<boolean>
  /** where the player's own bike stands after a 'park' dismount, or null */
  parkedBike(): { x: number; z: number; heading: number } | null
  /**
   * A bike standing in the street, upright, nobody on it (render/standing-bikes.ts): the same model the player rides.
   * A game's parked bikes, to steal or hire; remove() when done with it.
   */
  standingBike(spot: { x: number; z: number; heading: number }, look: { frame: string; accent?: string }): StandingBikeHandle
  /**
   * Off this bike and onto the one at `bikeAt` (a game removes its own standing bike there first: the rider draws it from
   * then on), coloured `look`. The bike got off stays standing: resolves with its handle (null when on foot with none
   * parked), or false when refused. No bikejacking: the bike at `bikeAt` is an empty one.
   */
  swapBike(bikeAt: { x: number; z: number; heading: number }, look: { frame: string; accent?: string }): Promise<StandingBikeHandle | null | false>

  // the rider's look
  setBikeColour(frame: string, accent?: string): void
  /** dress the player as someone else; null gives back the rider's own look */
  dressRider(look: { skin: string; hair: string; top: string; bottom: string } | null): void
  /** become somebody else entirely (an avatar-kit spec: build, hair, clothes; render/rider.ts `wear`) */
  wearRider?(spec: unknown): void

  // the people and cars round the rider (sim/crowd.ts, sim/traffic.ts)
  walkers(): readonly Walker[]
  cars(): readonly Car[]

  // the HUD
  banner(title: string, sub?: string, ms?: number): void
  note(text: string): void
  /** the contextual action pill; tap does the same as the key; null hides */
  action(text: string | null, tap?: () => void): void
  /** minimap blips (GTB), replaced wholesale */
  setBlips(b: Blip[]): void
  /** numbered stop pins on the minimap (a delivery's 1 and 2); `next` is the one to ride to now */
  setPins(p: { at: XZ; n: 1 | 2; next?: boolean }[]): void
  /** a building lit up as a beacon, with its door on the street; null puts it out */
  beacon(b: { ring: number[]; baseY: number; height: number; kind: 'pickup' | 'dropoff'; door: { x: number; y: number; z: number } } | null): void
  /** the game's sound effects */
  sound(name: 'pickup' | 'spoiled'): void
  /** units: miles on? */
  imperial(): boolean
  /** a touch screen (tap, not keys) */
  touch(): boolean
  /** "1.2 km" / "0.8 mi" — the GPS's own distance text */
  toGo(m: number): string
  /** "12.3 km" ridden, and "1:02:03" */
  far(m: number): string
  clock(s: number): string
  /** a telemetry event (src/telemetry.ts), and the session's option tags */
  telemetry(event: string, data?: unknown): void
  telemetryOptions(o: Record<string, unknown>): void
  /** end the session: Dandyhorse's end, or the end screen standalone */
  endSession(): void
  /** TEST ONLY (src/game/testkit.ts): the headless tools' cruise control and ghost traffic */
  readonly testkit: TestKit
}
