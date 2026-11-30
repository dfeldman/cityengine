/**
 * GRAND THEFT BICYCLE — the contract every part of src/gtb codes against (docs/GTB.md).
 *
 * Layers:
 *   world.ts      GtbWorld — the ONLY file that knows game.ts internals (built inside game.ts, passed in)
 *   ui/*.ts       GtbUi    — all DOM: HUD, dialogue, splash, phone, radio, menus (no game logic)
 *   markers.ts    Markers  — Babylon meshes for beacons, NPCs, parked bikes, croissants, police
 *   core/*.ts     the runtime: state + save, mission runner (MissionCtx), wanted/police, bike theft, interactions
 *   content/*.ts  pure-ish data: NPCs, dialogue, missions, side quests, radio, bikes, places, cheats
 *
 * No human-to-human violence anywhere: the crimes are bike theft, bike-lane infractions and insolence; the police
 * write tickets.
 */
import type { Scene } from '@babylonjs/core/scene'

export interface XZ { x: number; z: number }
export interface LatLon { lat: number; lon: number }
/** a named place id (content/places.ts), a lat/lon, or world x/z. Always snapped to the nearest rideable street. */
export type Place = string | LatLon | XZ

// ------------------------------------------------------------------------------------------------ the world

export interface Walker { id: number; at: XZ }
export interface Car { id: number; at: XZ; heading: number; speed: number }

export interface Blip { id: string; at: XZ; colour: string; glyph?: string; big?: boolean }

export interface GtbWorld {
  readonly scene: Scene
  /** rider, drawn position (world metres; x east, z north) */
  pos(): XZ
  /** radians, as the game uses it */
  heading(): number
  /** world m/s (speedup counted) */
  speed(): number
  /** sim seconds since the ride began (stops while paused) */
  time(): number
  /** metres ridden */
  travelled(): number
  toLocal(ll: LatLon): XZ
  toLatLon(p: XZ): LatLon
  /** nearest point on the rideable graph, null if nothing within 400 m */
  snap(p: XZ): XZ | null
  /** ridden metres from a to b along streets; null when unroutable */
  routeLength(from: XZ, to: XZ): number | null
  /** a polyline along streets from a to b, a point every ~`step` metres (for moving NPCs / police); null if none */
  routePath(from: XZ, to: XZ, step?: number): XZ[] | null
  /** a random rideable point between min and max metres (straight line) from `near` */
  randomStreetPoint(near: XZ, min: number, max: number): XZ | null
  /** "Notre-Dame" / "Rue de Rivoli" / "somewhere" */
  placeName(p: XZ): string
  /** ground height at x/z */
  groundY(p: XZ): number
  /** the GTB-owned GPS target: routes the minimap/GPS line there; null clears. The game's own "arrived" logic is off. */
  setWaypoint(p: XZ | null, label?: string): void
  /** metres left on the GPS route to the waypoint, null without one */
  waypointDistance(): number | null
  /** multiplies world speed (bike stats × boosts). 1 = normal. */
  setSpeedFactor(f: number): void
  /** stop the bike dead (caught, crash) */
  halt(): void
  /** hold the rider still while true (blocking dialogue, shops) */
  hold(on: boolean): void
  /** jump the rider onto the street nearest p */
  teleport(p: XZ): void
  /** recolour the rider's bike (a stolen bike looks different) */
  setBikeColour(frame: string, accent?: string): void
  /** the engine's unoccupied bike (the kit model the player rides), upright; absent in the markers demo */
  standingBike?(spot: { x: number; z: number; heading: number }, look: { frame: string; accent?: string }): { move(s: { x: number; z: number; heading: number }): void; remove(): void }
  /** the engine's bike swap: brake, get off, walk over to bikeAt, get on; resolves with the left bike's handle (null: none), false refused */
  swapBike?(bikeAt: { x: number; z: number; heading: number }, look: { frame: string; accent?: string }): Promise<{ move(s: { x: number; z: number; heading: number }): void; remove(): void } | null | false>
  /** on the bike or on foot */
  locomotion?(): 'bike' | 'foot'
  /** walkers near the rider (spawned locally around them) */
  walkers(): readonly Walker[]
  /** cars and buses near the rider */
  cars(): readonly Car[]
  /** minimap blips, replaced wholesale each call (cheap; call when they change or ~2×/s) */
  setBlips(blips: Blip[]): void
  /** the game's own HUD bits */
  banner(title: string, sub?: string, ms?: number): void
  note(text: string): void
  /** the contextual action pill ("L — Steal bike"); tap does the same as the key */
  action(text: string | null, tap?: () => void): void
  /** true while the game itself is paused or the big map is open */
  paused(): boolean
}

// ------------------------------------------------------------------------------------------------ the UI

export type Speaker = NpcId | 'jm' | 'narrator' | 'stranger'
export interface SpeakerLook { name: string; colour: string; emoji: string }

export interface HudState {
  money: number
  stars: number
  respect: number
  /** street-cred title (core/rank.ts) */
  rank?: string
  /** "Get to Gérard's shop." — null hides */
  objective: string | null
  /** seconds left, null hides */
  timer: number | null
  /** "3/5 croissants" etc., null hides */
  counter: string | null
  completion: number
  radio: string | null
}

export interface DialogueLine {
  who: SpeakerLook
  text: string
  /** choices to pick with 1–4 or a click; absent: Space/Enter/click advances */
  choices?: string[]
  /**
   * 'block' (default): a box at the bottom, the rider held, waits for input.
   * 'ride': a subtitle while riding (phone calls, chatter); auto-advances after `ms` (default from text length);
   *         choices are not allowed in ride mode.
   */
  mode?: 'block' | 'ride'
  ms?: number
}

export type SplashKind = 'passed' | 'failed' | 'busted' | 'exhausted' | 'title' | 'custom'

export interface MenuItem { label: string; detail?: string; price?: number; disabled?: boolean }

export interface PhoneContact { id: string; name: string; emoji: string; colour: string }
export interface PhoneText { from: string; text: string; at: number; read?: boolean }

export interface GtbUi {
  hud(s: HudState): void
  /** resolves with the choice index, or -1 for a plain advance */
  line(l: DialogueLine): Promise<number>
  closeDialogue(): void
  /** the big GTA-style splash ("MISSION PASSED" in huge yellow); resolves when it fades (~3.5 s) */
  splash(kind: SplashKind, title: string, sub?: string): Promise<void>
  /** a small corner notification ("📱 New text from Tonton Gérard") */
  toast(text: string, ms?: number): void
  /** a modal list (shops, garage, mission replay); resolves with the index or -1 for cancel */
  menu(title: string, items: MenuItem[], footer?: string): Promise<number>
  /**
   * The phone (Tab): contacts, texts, cheats. `onCall(id)` when a contact is called; `onCheat(code)` when a code
   * is typed into the phone's keypad; returns the reply shown (e.g. "CHEAT ACTIVATED" or "Nope").
   */
  phone(opts: { contacts: PhoneContact[]; texts: PhoneText[]; onCall(id: string): void; onCheat(code: string): string }): void
  closePhone(): void
  phoneOpen(): boolean
  /** the stats / pause screen (Esc-free; opened from the phone): rows of label/value */
  stats(title: string, rows: [string, string][]): Promise<void>
  /** any modal (dialogue block, menu, phone, stats) open — the core does not start new interactions then */
  busy(): boolean
}

// ------------------------------------------------------------------------------------------------ state

export type NpcId = 'gerard' | 'brigitte' | 'lenteur' | 'zoe' | 'pax' | 'mime' | 'josette' | 'kevin' | 'doc'

export interface GtbStats {
  bikesStolen: number
  timesBusted: number
  timesExhausted: number
  metres: number
  croissants: number
  maxStars: number
  bellsRung: number
  missionsFailed: number
  moneyEarned: number
  cheatsUsed: number
}

export interface GtbState {
  money: number
  respect: number
  stars: number
  /** the bike being ridden (content/bikes.ts id) */
  bike: string
  /** bikes kept at Gérard's garage */
  garage: string[]
  /** mission ids passed */
  done: string[]
  /** collectible ids found */
  collected: string[]
  /** -100..100 per NPC */
  rel: Partial<Record<NpcId, number>>
  /** free-form story flags set by dialogue choices and missions */
  flags: Record<string, number | boolean | string>
  /** owned shop items (bell, horn, beret …) */
  items: string[]
  stats: GtbStats
  texts: PhoneText[]
}

// ------------------------------------------------------------------------------------------------ content

export interface DialogueChoice {
  text: string
  /** node to go to; absent ends the conversation */
  next?: string
  /** state flags to set when picked */
  set?: Record<string, number | boolean | string>
  /** relationship change with the conversation's NPC */
  rel?: number
  /** money change (negative to pay) — a choice the player cannot afford is shown but refused */
  money?: number
  /** what the conversation returns when it ends on this choice (e.g. 'accept', 'refuse') */
  result?: string
  /** only offered when this holds */
  if?: (s: GtbState) => boolean
}

export interface DialogueNode {
  id: string
  who: Speaker
  text: string | ((s: GtbState) => string)
  choices?: DialogueChoice[]
  /** with no choices: the node after this one; absent ends */
  next?: string
  /** returned when the conversation ends on this node */
  result?: string
  set?: Record<string, number | boolean | string>
}

export interface DialogueTree { start: string; nodes: DialogueNode[] }

export interface NpcDef {
  id: NpcId
  name: string
  /** "your uncle", "crime boss" — shown under the name */
  role: string
  colour: string
  emoji: string
  /** one paragraph for writers: how they talk */
  voice: string
  /** where they hang out when no mission is on */
  home: Place
  /** idle chat when the player talks to them outside missions; may branch on state */
  hub(s: GtbState): DialogueTree
  /** random phone call / text lines (texts arrive now and then while riding) */
  texts: string[]
  /** what they say when phoned with nothing to discuss */
  phoneLines: string[]
}

export interface BikeDef {
  id: string
  name: string
  /** the joke, one line */
  blurb: string
  /** multiplies world speed */
  speed: number
  frame: string
  accent: string
  /** street value when sold at Gérard's (€) */
  value: number
  /** how often it shows up parked, relative (0 = never parked; mission-only) */
  rarity: number
  /** wanted stars for stealing it */
  heat: number
}

export interface ShopItem { id: string; name: string; blurb: string; price: number; shop: 'bell' | 'doc' | 'paint' }

export interface RadioStation { id: string; name: string; genre: string; lines: string[] }

export interface CheatDef { code: string; blurb: string; apply(ctx: CheatCtx): string }
export interface CheatCtx { state: GtbState; world: GtbWorld; setWanted(n: number): void; giveMoney(n: number): void; setBike(id: string): void; boost(factor: number, seconds: number): void; flags: Record<string, unknown> }

// ------------------------------------------------------------------------------------------------ missions

export class MissionFailed extends Error {
  constructor(reason: string) { super(reason); this.name = 'MissionFailed' }
}

export interface MissionCtx {
  readonly world: GtbWorld
  readonly ui: GtbUi
  readonly state: GtbState
  /** a blocking dialogue line (rider held) */
  say(who: Speaker, text: string): Promise<void>
  /** a riding subtitle (phone call / chatter while moving), resolves when it has shown */
  radio(who: Speaker, text: string): Promise<void>
  /** a blocking choice; resolves with the index */
  choose(who: Speaker, text: string, options: string[]): Promise<number>
  /** run a dialogue tree (rider held); resolves with the result of the last node/choice ('' if none) */
  talk(tree: DialogueTree, npc?: NpcId): Promise<string>
  /** the HUD objective line */
  objective(text: string | null): void
  /** wait for the rider to reach a place; MissionFailed('Too slow!') when timeLimit (s) passes */
  goTo(place: Place, opts?: { radius?: number; timeLimit?: number; label?: string }): Promise<void>
  /** ride through checkpoints in order (a race when `rival` is given: the rival's time is distance / mps) */
  checkpoints(places: Place[], opts?: { timeLimit?: number; rival?: { name: string; mps: number }; label?: string }): Promise<{ seconds: number; beatRival: boolean }>
  /** put a target bike at `at` and wait until stolen (L next to it); the bike becomes the ridden one; heat applies */
  stealBike(opts: { at: Place; bike: string; label?: string; timeLimit?: number; /** false: the bike you swapped away vanishes (someone rode off on it) */ leaveOld?: boolean }): Promise<void>
  /** set the wanted level now (0–5) */
  setWanted(stars: number): void
  /** wait until the wanted level is 0 (fail when busted) */
  loseHeat(opts?: { timeLimit?: number }): Promise<void>
  /** follow a marker that rides from `from` to `to` at `mps`; fail when it gets more than maxGap ahead (or closer than minGap: spotted) */
  follow(opts: { from: Place; to: Place; mps: number; label: string; maxGap?: number; minGap?: number }): Promise<void>
  /** collect markers (ride through them); resolves with the count got; fails on timeLimit only if `all` */
  collect(points: Place[], opts?: { timeLimit?: number; label?: string; all?: boolean }): Promise<number>
  /** pick up at A, drop at B. `fragile`: hardest allowed deceleration in m/s² before the cargo is ruined */
  deliver(opts: { pickup: Place; dropoff: Place; cargo: string; timeLimit?: number; fragile?: number }): Promise<void>
  /** wait for anything; resolves when pred() is true; MissionFailed(failText) after timeLimit */
  waitFor(pred: () => boolean, opts?: { timeLimit?: number; failText?: string }): Promise<void>
  /** wait n seconds of sim time */
  wait(seconds: number): Promise<void>
  /** n cheering riders follow the player for the rest of the mission (Critical Mass) */
  followers(n: number): void
  /** a phone text arrives */
  text(from: NpcId, message: string): void
  /** money / respect change now, with a toast */
  reward(money: number, respect?: number): void
  /** relationship change */
  rel(npc: NpcId, delta: number): void
  /** fail the mission now */
  fail(reason: string): never
  /** a place → snapped world x/z */
  at(place: Place): XZ
  /** a story character rides with the player (trailing just behind/beside on their path) until null or mission end */
  companion(who: NpcId | 'jm' | null): void
  /** switch who the player rides as mid-mission (a ZOÉ chapter that hands over to JM, or back); reset at mission end */
  setLead(lead: 'jm' | 'zoe'): void
  /** a street event on the way now: 'vendor' (food stand), 'tourist', 'pigeon'; where it waits, or null if it couldn't be placed */
  street?(kind: 'vendor' | 'tourist' | 'pigeon'): XZ | null
  /** a temporary marker (beacon) the mission owns; removed at mission end */
  beacon(place: Place, colour?: string): { remove(): void }
}

export interface MissionDef {
  id: string
  title: string
  giver: NpcId | 'stranger'
  kind: 'story' | 'side'
  /** mission ids that must be done first (story missions: the previous one) */
  requires?: string[]
  /** extra availability rule */
  available?: (s: GtbState) => boolean
  /**
   * an open-world mission: the free-roam systems keep running through it (segments start, street events and food
   * stands come as on a plain ride; core/engine.ts ambientMode) — for missions whose rule IS one of them
   */
  open?: boolean
  /** where its start marker stands */
  at: Place
  /** one line on the mission list / start prompt */
  blurb: string
  reward: { money: number; respect: number }
  /** the script; throw MissionFailed (ctx.fail) to fail. Reward is paid by the runner after it returns. */
  run(ctx: MissionCtx): Promise<void>
  /** shown on the MISSION PASSED splash */
  passText?: string
  /** repeatable (side activities) */
  repeatable?: boolean
  /** who the player rides as for this mission (default 'jm'); 'zoe' = a ZOÉ chapter (rider dressed as her, HUD tag) */
  lead?: 'jm' | 'zoe'
}

// ------------------------------------------------------------------------------------------------ markers (markers.ts)

export interface MarkerHandle {
  move(p: XZ, heading?: number): void
  setVisible(v: boolean): void
  remove(): void
  /** an officer stopped by a bell wobbles on his Segway (police markers only) */
  stunned?(on: boolean): void
}

/** createMarkers(world): Markers — all meshes GTB puts in the world. Cheap primitives, no downloads. */
export interface Markers {
  /** the tall translucent GTA-style cylinder of light (mission starts, destinations, checkpoints) */
  beacon(p: XZ, colour?: string): MarkerHandle
  /** a story NPC standing at the kerb: a simple figure in their colour + a floating emoji + name label */
  npc(p: XZ, look: SpeakerLook): MarkerHandle
  /** a parked bike (frame/accent colours), stealable */
  bike(p: XZ, frame: string, accent: string, heading?: number): MarkerHandle
  /** a spinning golden croissant collectible */
  croissant(p: XZ): MarkerHandle
  /** a Brigade Anti-Cycliste officer on a Segway, flashing blue light */
  police(p: XZ): MarkerHandle
  /** another cyclist (rival racer, follow target, Critical Mass parade) */
  rider(p: XZ, colour: string, who?: string): MarkerHandle
  /** one of PAX's rental e-scooters (with rider) */
  scooter(p: XZ): MarkerHandle
  /** a market stall for a street vendor standing at `seller`, its table facing `face` (optional: fakes may omit it) */
  stall?(seller: XZ, face: XZ, seed?: number, trade?: 'produce' | 'flowers' | 'cheese' | 'bread' | 'fish'): MarkerHandle
  /** animations (spin, bob, flash) */
  tick(dt: number): void
}

// ------------------------------------------------------------------------------------------------ core systems

/** core/wanted.ts: createWanted(world, markers, state, ui) */
export interface WantedSystem {
  readonly stars: number
  set(n: number): void
  add(n: number): void
  clear(): void
  tick(dt: number): void
  /** called once when the police catch the rider (VERBALISÉ): the runtime fines, confiscates, splashes */
  onBusted: (() => void) | null
  /** 0..1: how close the heat is to fading (for the flashing stars) */
  fading(): number
}

export interface ParkedBike { id: string; bike: BikeDef; at: XZ; target?: boolean; heading?: number }

/** core/bikes.ts: createBikeTheft(world, markers, state) — parked bikes appear along streets near the rider */
export interface BikeTheft {
  tick(dt: number): void
  /** the nearest stealable bike within r metres */
  nearest(p: XZ, r: number): ParkedBike | null
  /** take it: removes the marker, returns it (the runtime swaps the ridden bike and adds heat) */
  steal(id: string): ParkedBike | null
  /** a mission's target bike (always there until stolen or removed) */
  spawnTarget(p: XZ, bikeId: string): string
  remove(id: string): void
  /** drop the current ridden bike at p as a parked one (when swapping) */
  leave(p: XZ, bikeId: string): void
  /** a bike the engine left standing on a swap (world.swapBike), taken in as a parked one; returns its id */
  adopt?(h: { move(s: { x: number; z: number; heading: number }): void; remove(): void }, bikeId: string): string
}
