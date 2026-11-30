/**
 * GTB core runtime (docs/GTB.md): the mission runner, NPCs, bike theft, wanted/busted, shops, garage, croissants,
 * radio, phone, HUD, save. Takes every dependency injected (createRuntimeWith) so tests can drive it with fakes;
 * core/runtime.ts wires the real UI, markers, wanted, bikes and content.
 */
import { MissionFailed } from '../api.ts'
import type {
  BikeDef, BikeTheft, Blip, CheatCtx, CheatDef, GtbState, GtbUi, GtbWorld, MarkerHandle, Markers, MenuItem, MissionDef, NpcDef,
  NpcId, PhoneContact, Place, RadioStation, ShopItem, WantedSystem, XZ,
} from '../api.ts'
import type { GtbRuntime } from '../index.ts'
import { PLACES } from '../content/places.ts'
import { ACHIEVEMENTS, checkAchievements } from '../content/achievements.ts'
import { newsLines } from '../content/news.ts'
import { createDialogue } from './dialogue.ts'
import { createAmbient } from './ambient.ts'
import { COMPANION_BACK_M, COMPANION_SIDE_M, COMPANION_SNAP_M, COMPANION_ZOE, createScope, trailBehind, type MissionScope } from './missions.ts'
import { createPacing } from './pacing.ts'
import { createGigs } from './gigs.ts'
import { createStyle } from './style.ts'
import { createSegments } from './segments.ts'
import { createHide } from './hide.ts'
import { createChallenges } from './challenges.ts'
import { STARTLED } from './wanted.ts'
import { perks, rankIndex, RANKS } from './rank.ts'
import { UPGRADES, upgradeMul } from '../content/upgrades.ts'
import { SEGMENTS } from '../content/segments.ts'
import { TRAVEL_KINDS, type AmbientKind, type AmbientMode } from './ambient.ts'
import type { PhoneCall } from '../content/calls.ts'
import type { SpeakerLook } from '../api.ts'
import { createBody } from './body.ts'
import { createEstate } from './estate.ts'
import { saveState, SAVE_KEY } from './state.ts'
import { showTitle, overlayKey } from '../ui/title.ts'
import { MISSION_MOOD, MISSION_SCORE, WANTED_CUE } from '../content/score.ts'
import type { GtbWorldExtras } from '../world.ts'
import { recapLines } from './cinema.ts'

// tunables
const START_RADIUS = 8
/** seconds a rider is held inside the next story mission's beacon (once per approach) */
const START_HOLD_S = 5
/** after a story mission fails, ask "Retry (from here)?" */
const RETRY_ON_FAIL = true
/** ÉPUISÉ in these (the tutorial) is only a splash, a fine and a refill: no fail, no hospital */
const SOFT_EXHAUST_MISSIONS = ['story1', 'story2']
/** the nearest cop's distance + bearing on the HUD while wanted (relative bearing beyond ±COP_BACK_DEG is ⬇️) */
const COP_BACK_DEG = 120, COP_AHEAD_DEG = 30
const NPC_RADIUS = 6, NPC_SPAWN_M = 600, NPC_MAX_SPEED = 4
/** a parked bike is offered within STEAL_RADIUS, and stays offered for STEAL_GRACE_S after riding past (up to STEAL_GRACE_M): couch riders roll at 4–10 m/s */
const STEAL_RADIUS = 8, STEAL_GRACE_S = 1.5, STEAL_GRACE_M = 16
/** a shopkeeper chats before the menu at most once per SHOP_CHAT_S */
const SHOP_CHAT_S = 300
const SHOP_RADIUS = 10, PAINT_RADIUS = 10, RESPRAY_PRICE = 100
const CROISSANT_SPAWN_M = 300, CROISSANT_RADIUS = 5, CROISSANT_MONEY = 25, CROISSANT_COUNT = 50
const START_BEACON_M = 900
const BLIP_EVERY_S = 0.5, AUTOSAVE_S = 60, RADIO_LINE_S = 12
const TEXT_MIN_S = 180, TEXT_MAX_S = 360
/** share of the pacing director's street-event slots given to a quick gig (core/gigs.ts) in free roam */
const PACING_GIG_SHARE = 0.4
/** Zoé riding along in free roam (the phone's "Ride with Zoé"): a line every this many seconds */
const ZOE_RIDE_LINE_S = 70
/** seconds of riding together per bump of her meter, and the bump */
const ZOE_RIDE_HEART_S = 300, ZOE_RIDE_HEART = 4
const JM_RIDE_LINES = [
  "Did you know this street was cobbled in 1852? I didn't. I read it on a sign. Just now.",
  'Tonton says we should come for soup. The soup says nothing. The soup has given up.',
  'In the commune we rode in silence for hours. This is better. You can tell me to be quiet.',
  'I timed that last stretch. We were very fast. I was mostly drafting you. Thank you.',
  "That pigeon has been following us since République. I think it likes you. Everyone does.",
  "Your mother called me. I don't know how she got my number. She asked about my intentions. I said 'cycling'.",
]
const ZOE_RIDE_LINES = [
  'you brake like you\'re apologising to the road.',
  'that café does the good croissants. the ones gérard pretends he baked.',
  'left here. no, my left. you have a left, right?',
  'i timed you on that last block. i\'m not telling you. it\'s for your own good.',
  'maman says hi. she says it like a warning.',
  'that pigeon has followed us for three streets. respect.',
  'if lenteur shows up, you\'re the distraction. i\'m the getaway.',
  'this is nice. don\'t make it weird.',
  'race you to the next light. (she\'s already gone. she comes back. she pretends she didn\'t.)',
  'seven years of gravel and you still can\'t corner. impressive, honestly.',
]
/** JM outside Gérard's shop when Zoé roams: a word if she stops (JM, then her reply) */
const JM_HUB_LINES: [string, string][] = [
  ["Tonton made soup. Again. It's the same soup. He says it's 'aged'.", 'soup isn\'t cheese. tell him.'],
  ['I timed myself on the canal segment. I was… not fast.', 'i know. it\'s on the app. everyone knows.'],
  ["You look like you've been somewhere. Somewhere with sirens.", 'you look like you\'ve been here. for six hours.'],
  ['Want to get a crêpe? I know a stand. Gérard says they owe him.', 'they don\'t owe him. nobody owes him. yes.'],
  ['The Brigade stopped me for my bell. It was too loud. Then too quiet.', 'lenteur has a file on you now. welcome.'],
]
/** besides the quiet-filler: a gig offered every this many seconds of free roam (the toast stream rarely leaves 28 s quiet) */
const GIG_EVERY_MIN_S = 75, GIG_EVERY_MAX_S = 140
const SHOUT_CHANCE = 0.4
const FINE_BASE = 50, FINE_PER_STAR = 50
const TRAIL_STEP_M = 1, TRAIL_MAX = 400
const WAYPOINT_ARRIVE_M = 15
/** the bike just left behind on a swap is not offered for stealing back for this long, or until this far away */
const LEFT_BIKE_S = 3, LEFT_BIKE_M = 6
const SIDE_COLOUR = '#4ad0ff'
/** ZOÉ chapters (docs/GTB.md "The leads"): the rider dressed as her, her bike, her speed. Not a content/bikes.ts bike: state.bike stays JM's */
export const ZOE_LOOK = { skin: '#b06f43', hair: '#16110e', top: '#d8a12a', bottom: '#111111' }
export const ZOE_BIKE = { id: 'zoe-fixie', frame: '#1c1c1c', accent: '#e0a020', speed: 1.15 }
/** where a switch to Zoé lands without a saved spot or a zoeSpot place: Benali Cycles, Belleville */
const SWITCH_ZOE_FALLBACK = { lat: 48.8718, lon: 2.3808 }
export const LEAD_COLOURS: Record<'jm' | 'zoe', string> = { jm: '#e8e8e8', zoe: '#e0a020' }
/** a change of Zoé's meter this big gets a toast, at most once per REL_TOAST_S */
const REL_TOAST_MIN = 5, REL_TOAST_S = 8
/** seconds the MISSION_SCORE pass cue plays after MISSION PASSED */
const PASS_CUE_S = 20
/** WANTED_CUE from this many stars */
const CHASE_CUE_STARS = 3
/** Docteur Dopage boosts: item id → speed factor × seconds */
export const DOC_BOOSTS: Record<string, { factor: number; seconds: number }> = { espresso: { factor: 1.25, seconds: 60 } }
const DOC_DEFAULT = { factor: 1.2, seconds: 60 }

export interface GtbContent {
  /** story missions in order, then side */
  missions: MissionDef[]
  npcs: Record<string, NpcDef>
  bikes: BikeDef[]
  starterBike: string
  shop: ShopItem[]
  radio: RadioStation[]
  cheats: CheatDef[]
  croissants: { id: string; name: string; lat: number; lon: number }[]
  busted: string[]
  stranger: string[]
  quips: string[]
  /** the pacing director's phone calls (content/calls.ts) */
  calls?: PhoneCall[]
}

/** the audio module's surface (src/gtb/audio.ts); every method optional so a fake can be {} */
export interface GtbAudioLike {
  jingle?(kind: 'passed' | 'failed' | 'busted' | 'exhausted' | 'title'): void
  ring?(): void; textPing?(): void; bell?(): void; horn?(): void; coin?(): void; croissant?(): void; steal?(): void
  siren?(on: boolean): void
  radio?(stationId: string | null): void
  /** the music score (content/score.ts cues); null = off */
  score?(cue: string | null): void
}

export interface RuntimeDeps {
  ui: GtbUi & { key?(e: KeyboardEvent): boolean; action?(text: string | null, tap?: () => void): void }
  markers: Markers
  wanted: WantedSystem
  bikes: BikeTheft
  state: GtbState
  /** no save was found: show the welcome */
  fresh: boolean
  content: GtbContent
  audio?: GtbAudioLike
  storage?: Storage | null
  rand?: () => number
}

export interface GtbRuntimeDebug extends GtbRuntime {
  state: GtbState
  start(id: string): Promise<void>
  /** replay a completed story mission: no reward, no progress change */
  replay(id: string): Promise<void>
  /** the mission currently running */
  running(): string | null
  pass(): void
  fail(reason?: string): void
  /** the current action pill text */
  actionText(): string | null
  /** free-roam character switch (the phone's Missions menu); false when refused (mission on, before story6, the break) */
  switchLead(to: 'jm' | 'zoe'): Promise<boolean>
  /** who the player rides as now */
  lead(): 'jm' | 'zoe'
  interact(): boolean
}

/** a blocking dialogue's speaker this near (m) gets a two-shot, else the camera orbits the rider */
const CINE_TWO_SHOT_M = 20
/** scene partner (a story NPC whose home figure is hidden, e.g. mid-mission): metres ahead / to the right of the rider
 * it stands, and how long (s) it lingers after the last blocking line */
const PARTNER_AHEAD_M = 2.2, PARTNER_RIGHT_M = 1.5, PARTNER_LINGER_S = 4
const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)

export function createRuntimeWith(world0: GtbWorld, deps: RuntimeDeps): GtbRuntimeDebug {
  // the game's hold is one boolean: count GTB's holders (start beacon, welcome, menus, dialogue, ambient, title) so one
  // releasing never frees the rider another still holds. A prototype child keeps world's getters and extras visible.
  let holdN = 0
  const world: GtbWorld = Object.create(world0) as GtbWorld
  world.hold = (on: boolean): void => {
    if (on) { if (holdN++ === 0) world0.hold(true) }
    else if (holdN > 0 && --holdN === 0) world0.hold(false)
  }
  const { ui, markers, wanted, bikes, state, content } = deps
  const audio = deps.audio ?? {}
  const rand = deps.rand ?? Math.random
  const storage = deps.storage ?? null
  const pick = <T>(a: readonly T[]): T | undefined => a.length ? a[Math.floor(rand() * a.length)] : undefined
  const npcs = content.npcs
  const bikeDef = (id: string): BikeDef => content.bikes.find(b => b.id === id) ?? content.bikes.find(b => b.id === content.starterBike) ?? content.bikes[0]
  /** a replay in progress (startMission(m, true)): the snapshot it restores, and croissant money picked up meanwhile */
  type ReplaySnap = Pick<GtbState, 'flags' | 'rel' | 'money' | 'items' | 'bike' | 'garage' | 'stats' | 'respect' | 'done'>
  let replaying: { snap: ReplaySnap; keptMoney: number } | null = null
  /** flags a replay keeps (earned achievements, property income, eggs): restoring them would re-fire / lose them */
  const REPLAY_KEEP_FLAG = /^(ach_|propcash_|egg_)/
  /** what a replay restores: its snapshot, plus what the world (not the mission) gave meanwhile */
  function replayRestore(r: { snap: ReplaySnap; keptMoney: number }): ReplaySnap {
    const s = structuredClone(r.snap)
    for (const [k, v] of Object.entries(state.flags)) if (REPLAY_KEEP_FLAG.test(k)) s.flags[k] = v
    s.money = Math.max(0, s.money + r.keptMoney)
    s.stats.metres = state.stats.metres; s.stats.croissants = state.stats.croissants; s.stats.moneyEarned += r.keptMoney
    return s
  }
  // mid-replay autosaves write the state the replay will restore (a reload mid-replay must not keep its rewards)
  const save = (): void => saveState(storage, replaying ? { ...state, ...replayRestore(replaying) } : state)

  // ---------------------------------------------------------------- money, rel, texts
  function addMoney(d: number): void {
    if (!Number.isFinite(d)) { console.warn('gtb: money change not a number', d); return }
    if (!Number.isFinite(state.money)) state.money = 0
    state.money = Math.max(0, Math.round(state.money + d))
    if (d > 0) { state.stats.moneyEarned += d; audio.coin?.() }
  }
  let relToastT = -Infinity
  function rel(npc: NpcId, d: number): void {
    if (!Number.isFinite(d)) return
    const was = state.rel[npc] ?? 0
    state.rel[npc] = Math.max(-100, Math.min(100, was + d))
    const ch = state.rel[npc]! - was
    if (npc === 'zoe' && Math.abs(ch) >= REL_TOAST_MIN && world.time() - relToastT >= REL_TOAST_S) {
      relToastT = world.time()
      ui.toast(`${ch > 0 ? '♥' : '💔'} Zoé will remember that.`)
    }
  }
  /** Zoé's meter as five hearts */
  const hearts = (v = state.rel.zoe ?? 0): string => { const n = Math.max(0, Math.min(5, Math.round((v + 100) / 40))); return '♥'.repeat(n) + '♡'.repeat(5 - n) }
  function text(from: NpcId, message: string): void {
    const n = npcs[from]
    if (n) state.flags[`met_${from}`] = true
    state.texts.push({ from: n?.name ?? from, text: message, at: world.time() })
    if (state.texts.length > 100) state.texts.splice(0, state.texts.length - 100)
    ui.toast(`📱 ${n?.name ?? from}: ${message}`, 5000)
    audio.textPing?.()
  }
  /** respect, and a RANK UP when it crosses a street-cred title (core/rank.ts) */
  function addRespect(n: number): void {
    if (!Number.isFinite(n) || !n) return
    const was = rankIndex(state.respect)
    state.respect += n
    const now = rankIndex(state.respect)
    if (now > was) { const r = RANKS[now]; ui.toast(`⭐ STREET CRED: ${r.title.toUpperCase()}${r.perk ? ` — ${r.perk}` : ''}`, 7000); audio.coin?.() }
  }
  function reward(money: number, respect = 0, quiet = false): void {
    if (!Number.isFinite(money)) money = 0
    addMoney(money)
    addRespect(respect)
    if (quiet) return
    const bits = [money ? `${money > 0 ? '+' : '−'}€${Math.abs(money)}` : '', respect ? `RESPECT ${respect > 0 ? '+' : ''}${respect}` : ''].filter(Boolean)
    if (bits.length) ui.toast(bits.join('  '))
  }

  // ---------------------------------------------------------------- cinema (core/cinema.ts)
  // a blocking dialogue's shot wins over a 'wide' (title cards, the recap); with neither the chase camera is back
  let cineTalk: { mode: 'orbit' | 'two-shot'; target?: XZ } | null = null
  let cineWide = 0
  const cineApply = (): void => {
    (world as GtbWorld & Partial<GtbWorldExtras>).cinema?.(cineTalk?.mode ?? (cineWide > 0 ? 'wide' : 'off'), cineTalk?.target ?? null)
  }
  const wide = async <T>(p: () => Promise<T>): Promise<T> => {
    cineWide++; cineApply()
    try { return await p() } finally { cineWide--; cineApply() }
  }
  /** a temporary figure for a story NPC who talks while their home figure isn't there (removed PARTNER_LINGER_S after
   * the dialogue ends; a new blocking line from them meanwhile reuses it) */
  let partner: { who: string; h: MarkerHandle; at: XZ; until: number } | null = null
  const dropPartner = (): void => { partner?.h.remove(); partner = null }
  const scenePartner = (who: string): XZ => {
    const me = world.pos()
    if (partner && (partner.who !== who || dist(partner.at, me) > CINE_TWO_SHOT_M)) dropPartner()
    if (!partner) {
      const hd = world.heading(), fx = Math.sin(hd), fz = Math.cos(hd)
      const at = { x: me.x + fx * PARTNER_AHEAD_M + fz * PARTNER_RIGHT_M, z: me.z + fz * PARTNER_AHEAD_M - fx * PARTNER_RIGHT_M }
      const h = markers.npc(at, dialogue.look(who))
      h.move(at, Math.atan2(me.x - at.x, me.z - at.z))
      partner = { who, h, at, until: Infinity }
    }
    partner.until = Infinity
    return partner.at
  }
  /** a blocking dialogue with `who`: a two-shot with the companion riding along, their home figure standing near, or a
   * scene partner; an orbit round the rider for JM, the narrator, a stranger or whoever the player rides as */
  const cineDialogue = (who: string | null): void => {
    if (who === null) {
      cineTalk = null
      if (partner) partner.until = world.time() + PARTNER_LINGER_S
    } else {
      // a caller on the phone (core/dialogue.ts sceneOf) is not in the shot
      const phone = who.startsWith('phone:')
      if (phone) who = who.slice(6)
      // JM in ZOÉ's chapters is a person in the scene, like the cast (gtb/avatars.ts LOOKS.jm)
      const n = npcs[who] ?? (who === 'jm' && lead === 'zoe' ? { id: 'jm', home: null } as unknown as NpcDef : undefined)
      const mate = running?.companion()
      const home = n?.home ? resolve(n.home) : null
      let p: XZ | null = null
      if (mate && mate.who === who) p = { x: mate.pos.x, z: mate.pos.z }
      else if (!n || who === lead || phone) p = null
      else if (!running && home && npcMarkers.has(who) && dist(home, world.pos()) <= CINE_TWO_SHOT_M) p = home
      else p = scenePartner(who)
      cineTalk = p ? { mode: 'two-shot', target: p } : { mode: 'orbit' }
    }
    cineApply()
  }

  const dialogue = createDialogue(world, ui, state, npcs, { money: addMoney, rel, cinema: (w) => cineDialogue(w) })
  const ambient = createAmbient(world, ui, markers, state, {
    reward, boost: (f, s) => boost(f, s), rand, money: () => state.money, priceMul: () => perks(state.respect).foodPrice,
    zoeRaces: () => lead === 'jm' && state.done.includes('story3') && !inBreak(),
    energy: () => (world as GtbWorld & Partial<GtbWorldExtras>).energy?.() ?? null,
    eat: (f) => { bump('n_food'); (world as GtbWorld & Partial<GtbWorldExtras>).addEnergy?.(f) },
    chanceBike: (p) => {
      // something worth the risk: faster than the ride now, not a mission prop
      const cur = bikeDef(lead === 'zoe' ? (zoeBike?.id ?? ZOE_BIKE.id) : state.bike).speed
      const good = content.bikes.filter(b => b.rarity > 0 && b.speed > cur && b.id !== state.bike)
      const pool = good.length ? good : content.bikes.filter(b => b.rarity > 0 && b.id !== state.bike)
      const def = pick(pool)
      if (!def) return null
      const id = bikes.spawnTarget(p, def.id)
      if (!id) return null
      const c = { id, claimed: false, loud: false }
      chances.set(id, c)
      return {
        name: def.name, blurb: def.blurb,
        // claimed at L (the swap takes a second or two: the owner coming out meanwhile does not undo it)
        stolen: () => c.claimed,
        remove: () => { if (!c.claimed) { bikes.remove(c.id); chances.delete(c.id) } },
        loud: () => { if (!c.claimed) c.loud = true },
      }
    },
  })

  // quick street gigs (core/gigs.ts, offered by the pacing director) and the style combo (core/style.ts)
  /**
   * ONE GPS PIN, several wanting it: a mission (it uses world directly and wins), a gig, a segment, the free waypoint
   * (a phone call's or the next mission's). Gigs and segments get a world whose setWaypoint takes the pin only when no
   * mission runs, and whose clear only lets go of their own pin, giving back the free one.
   */
  let wpOwner: string | null = null
  // the last pin set by anyone but a gig or segment (a mission's goTo, an open mission's own target)
  let proxied = false, missionWp: { p: XZ; label?: string } | null = null
  {
    const set0 = world.setWaypoint.bind(world)
    world.setWaypoint = (p, label) => { if (!proxied) missionWp = p ? { p, label } : null; set0(p, label) }
  }
  let freeLabel: string | undefined
  const wpProxy = (owner: string): GtbWorld => new Proxy(world, {
    get(t, k) {
      if (k === 'setWaypoint') return (p: XZ | null, label?: string): void => {
        if (p) { if (running && !running.def.open) return; wpOwner = owner; proxied = true; try { world.setWaypoint(p, label) } finally { proxied = false } }
        // let go: the open mission's own pin comes back, else the free one
        else if (wpOwner === owner) { wpOwner = null; proxied = true; try { world.setWaypoint(running ? missionWp?.p ?? null : freeWaypoint, running ? missionWp?.label : freeLabel) } finally { proxied = false } }
      }
      const v = (t as unknown as Record<string | symbol, unknown>)[k]
      return typeof v === 'function' ? (v as (...a: unknown[]) => unknown).bind(t) : v
    },
  })
  /** counters for the new mechanics' achievements (content/achievements.ts), in the save's flags */
  const bump = (k: string, n = 1): void => { state.flags[k] = Number(state.flags[k] ?? 0) + n }
  const gigs = createGigs(wpProxy('gig'), ui, markers, { reward: (m, r) => { bump('n_gigs'); reward(m, r, true) /* the gig's own toast says it */ }, payMul: () => perks(state.respect).gigPay, rand })
  let gigClock = 0, gigNext = GIG_EVERY_MIN_S, systemsWarned = false
  const style = createStyle(world, ui, { reward: (m, r, q) => { state.flags.max_combo = Math.max(Number(state.flags.max_combo ?? 0), style.multiplier - 1) /* the ×N shown is multiplier − 1 */; state.flags.last_combo = style.multiplier - 1; bump('combo_seq'); if (style.multiplier - 1 >= 5) bump('combo5_seq'); reward(Math.round(m * perks(state.respect).stylePay), r, q) } })
  // Strava-style timed segments (core/segments.ts, content/segments.ts): free roam's street races against the clock
  const segments = createSegments(wpProxy('segment'), ui, markers, state, { reward })
  // blend into a crowd to lose the Brigade (core/hide.ts)
  const hide = createHide(world, ui, {
    get stars() { return wanted.stars }, set: (n) => { if (n < wanted.stars) bump('n_blend'); wanted.set(n) },
    cops: () => (wanted as { cops?(): { at: XZ }[] }).cops?.() ?? [],
  }, rand)

  // today's challenges (core/challenges.ts): three a day, by the local date
  const today = (): string => { const d = new Date(); return `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, '0')}-${String(d.getDate()).padStart(2, '0')}` }
  const challenges = createChallenges(state, today, (m, r, text) => {
    reward(m, r, true); ui.toast(text, 6000); audio.coin?.()
    if (challenges.rows().every(x => x.done || x.have >= x.need)) bump('n_challenge_days')
  })
  let challengeT = 0
  /** the street event waiting ahead and a gig's giver, on the map (they spawn out of sight; now they can be found) */
  const STREET_GLYPH: Record<string, string> = { vendor: '🍴', chance: '🔓', tourist: '🧳', busker: '🎻', van: '🚚', velib: '🚲', highfive: '✋', baguette: '🥖', manif: '📢', flashmob: '💃', wedding: '👰' }
  function streetBlips(): Blip[] {
    const out: Blip[] = []
    const a = ambient.at?.(), k = ambient.current()
    if (a && k && STREET_GLYPH[k]) out.push({ id: 'gtb-street', at: a, colour: '#ffd23a', glyph: STREET_GLYPH[k] })
    const g = gigs.giverAt?.()
    if (g) out.push({ id: 'gtb-gig', at: g, colour: '#7dff9a', glyph: '🧰' })
    return out
  }
  const hideHud = (): string | null => { const p = hide.progress(); return p === null ? null : `🫥 blending in ${'▮'.repeat(Math.round(p * 8))}${'▯'.repeat(8 - Math.round(p * 8))}` }

  // ---------------------------------------------------------------- pacing: every line and toast is a beat
  const beats: { t: number; k: string; text: string }[] = []
  let lastBeat = world.time()
  {
    const line0 = ui.line.bind(ui), toast0 = ui.toast.bind(ui)
    const stamp = (k: string, text: string): void => {
      lastBeat = world.time()
      beats.push({ t: +lastBeat.toFixed(1), k, text: text.slice(0, 80) }); if (beats.length > 400) beats.shift()
    }
    ui.line = (l) => { stamp(l.mode ?? 'line', `${l.who?.name ?? ''}: ${l.text}`); return line0(l).finally(() => { lastBeat = world.time() }) }
    ui.toast = (text, ms) => { stamp('toast', text); toast0(text, ms) }
  }

  // ---------------------------------------------------------------- places
  const resolveCache = new Map<string, XZ>()
  const warnedPlaces = new Set<string>()
  const objCache = new WeakMap<object, XZ>()
  function resolve(p: Place): XZ {
    let xz: XZ
    if (typeof p === 'string') {
      const hit = resolveCache.get(p)
      if (hit) return hit
      const pl = PLACES[p]
      if (!pl) { if (!warnedPlaces.has(p)) { warnedPlaces.add(p); console.warn(`gtb: unknown place '${p}'`) } return world.pos() }
      xz = world.toLocal(pl)
      const s = world.snap(xz) ?? xz
      resolveCache.set(p, s)
      return s
    }
    const hit = objCache.get(p)
    if (hit) return hit
    xz = 'lat' in p ? world.toLocal(p) : p
    const s = world.snap(xz) ?? xz
    objCache.set(p, s)   // content places are constant objects; snapping every frame would be costly
    return s
  }
  const placeName = (id: string): string | undefined => PLACES[id]?.name

  // ---------------------------------------------------------------- bikes & boosts
  let boosts: { factor: number; until: number }[] = []
  /** who the player rides as; zoeBike: a bike Zoé stole this chapter (null = her fixie) — never state.bike */
  let lead: 'jm' | 'zoe' = 'jm'
  let zoeBike: BikeDef | null = null
  // JM's tune-ups from Gérard (content/upgrades.ts) go with him onto any bike
  const baseSpeed = (): number => lead === 'zoe' ? (zoeBike?.speed ?? ZOE_BIKE.speed) : bikeDef(state.bike).speed * upgradeMul(state.items)
  const applySpeed = (): void => { world.setSpeedFactor(boosts.reduce((f, b) => f * b.factor, baseSpeed())) }
  function setLead(l: 'jm' | 'zoe'): void {
    const ex = world as GtbWorld & Partial<GtbWorldExtras>
    if (l === lead) return
    lead = l
    zoeBike = null
    // the lead's own body (gtb/avatars.ts LOOKS); a host without `wearRider` only repaints
    if (l === 'zoe') { if (ex.wearRider) ex.wearRider('zoe'); else ex.dressRider?.(ZOE_LOOK); world.setBikeColour(ZOE_BIKE.frame, ZOE_BIKE.accent) }
    else { if (ex.wearRider) ex.wearRider('jm'); else ex.dressRider?.(null); const d = bikeDef(state.bike); world.setBikeColour(d.frame, d.accent) }
    applySpeed()
  }
  // JM is JM from the start, not the base game's random body of the day
  ;(world as GtbWorld & Partial<GtbWorldExtras>).wearRider?.('jm')
  function setBike(id: string): void {
    const d = bikeDef(id)
    state.bike = d.id
    if (lead === 'jm') world.setBikeColour(d.frame, d.accent)   // JM's bike: Zoé's ride keeps its paint
    applySpeed()
  }
  /** character switching (free roam, after story6): who the player roams as; JM during the story8→story9 break */
  const inBreak = (): boolean => state.done.includes('story8') && !state.done.includes('story9')
  const canSwitch = (): boolean => state.done.includes('story6') && !inBreak()
  const roamLead = (): 'jm' | 'zoe' => state.flags.roam_lead === 'zoe' && canSwitch() ? 'zoe' : 'jm'
  function boost(factor: number, seconds: number): void { boosts.push({ factor, until: world.time() + seconds }); applySpeed() }

  const stolen = new Set<string>()
  /** steal chances (core/ambient.ts 'chance') by their parked bike's id: taken before the owner is back (`loud`) = no heat */
  const chances = new Map<string, { id: string; claimed: boolean; loud: boolean }>()
  const quietChance = (id: string): boolean => { const c = chances.get(id); return !!c && !c.loud }
  /** the bike left behind on the last swap (not offered back at once: a double L would swap straight back) */
  let leftBike: { id: string; at: XZ; until: number } | null = null
  /** "Steal the Golden Vélib'", not "Steal the The Golden Vélib'" */
  const theName = (name: string): string => /^(the|le|la|les)\s/i.test(name) || /^l'/i.test(name) ? name : `the ${name}`
  /** a swap playing (world.swapBike): the walk over and the climb on take a second or two; no second steal meanwhile */
  let swapping = false
  function steal(id: string): void {
    if (swapping) return
    const ch = chances.get(id)
    const hush = quietChance(id)
    const p = bikes.steal(id)
    if (!p) return
    if (ch && hush) ch.claimed = true
    setAction(null, null, true)   // the stolen bike's pill must not linger
    const here = world.pos()
    const oldId = lead === 'zoe' ? zoeBike?.id : state.bike
    const took = (): void => {
      if (lead === 'zoe') { zoeBike = p.bike; world.setBikeColour(p.bike.frame, p.bike.accent); applySpeed() }
      else setBike(p.bike.id)
      if (p.target) stolen.add(p.id)
      if (hush) bump('n_chance')
      if (p.bike.heat > 0 && !hush) wanted.add(p.bike.heat)
      chances.delete(p.id)
      state.stats.bikesStolen++
      audio.steal?.()
      ui.toast(`🚲 ${p.bike.name} — ${p.bike.blurb}`, 5000)
      const shout = rand() < SHOUT_CHANCE ? pick(content.stranger) : undefined
      if (shout) void dialogue.radio('stranger', shout).catch(() => {})
    }
    /*
     * THE SWAP, ON SCREEN (owner, 2026-11-29: "show our player getting off their bike and onto the new bike, leaving the
     * old one as unoccupied. lets not do bikejackings like in GTA"): the engine brakes, the player gets off, walks over to
     * the empty bike and rides away on it; the old one stays standing where it was left, a parked bike like any other
     * (Zoé's or JM's, kept out of the offer for a moment so a double L does not swap straight back).
     */
    if (world.swapBike) {
      swapping = true
      const spot = { x: p.at.x, z: p.at.z, heading: p.heading ?? world.heading?.() ?? 0 }
      void world.swapBike(spot, { frame: p.bike.frame, accent: p.bike.accent }).then((left) => {
        swapping = false
        if (left === false) {   // refused: the bike is still there (a chance keeps its window, under the new id)
          if (p.target) {
            const nid = bikes.spawnTarget(p.at, p.bike.id)
            if (ch) { chances.delete(p.id); ch.id = nid; ch.claimed = false; if (nid) chances.set(nid, ch) }
          } else bikes.leave(p.at, p.bike.id)
          return
        }
        if (left && oldId) {
          const lid = bikes.adopt?.(left, oldId) ?? ''
          leftBike = lid ? { id: lid, at: { ...here }, until: world.time() + LEFT_BIKE_S } : null
        } else left?.remove()
        took()
      }, (e) => { swapping = false; console.warn('gtb: swap', e) })   // (a rejected swap must not leave stealing off for good)
      return
    }
    // (no engine swap — the markers demo: the instant swap, the old bike dropped beside)
    if (oldId) {
      const left = (bikes.leave as (p: XZ, b: string) => string | void)({ x: here.x + 1.2, z: here.z + 0.8 }, oldId)
      if (lead !== 'zoe') leftBike = typeof left === 'string' && left ? { id: left, at: { ...here }, until: world.time() + LEFT_BIKE_S } : null
    }
    took()
  }

  // ---------------------------------------------------------------- splashes (serialised)
  let splashQ: Promise<void> = Promise.resolve()
  function splash(kind: Parameters<GtbUi['splash']>[0], title: string, sub?: string): Promise<void> {
    splashQ = splashQ.then(() => {
      if (kind !== 'custom' && (kind as string) !== 'zoe') audio.jingle?.(kind)
      return ui.splash(kind, title, sub)
    }).catch(() => {})
    return splashQ
  }

  // ---------------------------------------------------------------- missions
  const missions = content.missions
  const isAvail = (m: MissionDef): boolean =>
    (!state.done.includes(m.id) || !!m.repeatable) && (m.requires ?? []).every(r => state.done.includes(r)) && (m.available?.(state) ?? true)
  const nextStory = (): MissionDef | undefined => missions.find(m => m.kind === 'story' && isAvail(m))
  const shownMissions = (): MissionDef[] => {
    const s = nextStory()
    // side missions belong to whoever is roaming (by lead, never giver: Zoé's hangouts are JM's dates)
    const who = roamLead()
    return [...(s ? [s] : []), ...missions.filter(m => m.kind === 'side' && (m.lead ?? 'jm') === who && isAvail(m))]
  }
  /** "ZOÉ — Disruption" for a ZOÉ chapter */
  const chapterTitle = (m: MissionDef): string => m.lead === 'zoe' ? `ZOÉ — ${m.title}` : m.title
  const giverColour = (m: MissionDef): string => m.kind === 'story' ? '#ffd23a' : (m.giver !== 'stranger' && npcs[m.giver]?.colour) || SIDE_COLOUR
  const giverGlyph = (m: MissionDef): string => (m.giver === 'stranger' ? '?' : (npcs[m.giver]?.name ?? m.giver).replace(/^(Tonton|Madame|Inspecteur|Mamie|Docteur|Le)\s+/, '')[0] ?? '?').toUpperCase()

  let running: MissionScope | null = null
  // the music score (audio.score): the mission's cue, else 'zoe' in a ZOÉ chapter, the pass cue for a while, the chase at CHASE_CUE_STARS
  let missionCue: string | null = null, lastCue: string | null = null, passCue: string | null = null, passCueUntil = -Infinity
  let scoreNow: string | null | undefined
  function tickScore(): void {
    const cue = missionCue ?? (running && lead === 'zoe' ? 'zoe' : null)
      ?? (state.stars >= CHASE_CUE_STARS ? WANTED_CUE : null) ?? (world.time() < passCueUntil ? passCue : null)
    if (cue !== scoreNow) { scoreNow = cue; audio.score?.(cue) }
  }
  let forcePass: (() => void) | null = null

  /** replay mode: nothing a mission does survives (done/money/flags/rel/items/bike/garage/stats are restored) */
  const SKIP_FARE = 20
  async function startMission(m: MissionDef, replay = false): Promise<void> {
    if (running || switching) return
    const snap: ReplaySnap | null = replay ? structuredClone({ flags: state.flags, rel: state.rel, money: state.money, items: state.items, bike: state.bike, garage: state.garage, stats: state.stats, respect: state.respect, done: state.done }) : null
    replaying = snap ? { snap, keptMoney: 0 } : null
    // a mission that pays its own way (e.g. a branch with its own ctx.reward) sets state.flags.__noReward = true
    // during run(); the runner then skips m.reward on MISSION PASSED. Cleared at every start and end, never saved.
    delete state.flags.__noReward
    const scope = createScope(m, {
      world, ui, state, markers, wanted, bikes, dialogue, resolve, stolen, trail: () => trail, text, reward, rel, rand, placeName, dropLeftBike: () => { if (leftBike) { bikes.remove(leftBike.id); leftBike = null } },
      lead: () => lead, setLead,
      // not over an event the rider is in, nor a dialogue: the mission's street moment waits its turn (it just doesn't happen)
      // (a waiting event the rider never reached gives way to the mission's; one they're in the middle of doesn't)
      street: (k) => (TRAVEL_KINDS as readonly string[]).includes(k) && !ambient.engaged && !ui.busy() && ambient.start(k as AmbientKind) ? ambient.at?.() ?? null : null,
    })
    running = scope
    refreshJm()
    setZoeRide(false)   // a mission has its own Zoé, or none
    gigs.cancel()   // a street gig does not outlive the start of a real mission
    nextObjective = null
    clearStarts()
    if (ui.action) ui.action(null); else world.action(null)
    actionText = null
    actionFn = null
    const giver = m.giver === 'stranger' ? 'A stranger' : (npcs[m.giver]?.name ?? m.giver)
    let passed = false, noReward = false, failed = false
    try {
      setLead(m.lead ?? 'jm')
      const mood = MISSION_MOOD[m.id]
      if (mood) (world as GtbWorld & Partial<GtbWorldExtras>).setTimeOfDay?.(mood)
      const sc = MISSION_SCORE[m.id]
      missionCue = sc && sc.start !== undefined ? sc.start : (lead === 'zoe' ? 'zoe' : null)
      passCueUntil = -Infinity
      await wide(async () => {
        if (lead === 'zoe') await splash('zoe' as Parameters<GtbUi['splash']>[0], 'ZOÉ', m.kind === 'story' ? 'a ZOÉ chapter' : undefined)
        await splash('title', m.title, giver)
      })
      // busted / ÉPUISÉ / a debug fail during the title cards: fail with that reason, never start the script
      if (scope.dead) await scope.aborted
      const forced = new Promise<void>(res => { forcePass = res })
      const run = m.run(scope.ctx)
      run.catch(() => {})
      await Promise.race([run, scope.aborted, forced])
      passed = true
    } catch (e) {
      const msg = e instanceof MissionFailed ? e.message || 'Mission failed.' : 'Something went wrong.'
      const reason = msg.charAt(0).toUpperCase() + msg.slice(1)
      if (!(e instanceof MissionFailed)) console.error('gtb: mission crashed', m.id, e)
      if (!replay) state.stats.missionsFailed++
      scope.abort(reason)
      gigs.cancel()
      failed = true
      void splash('failed', 'MISSION FAILED', reason)
    } finally {
      forcePass = null
      scope.cleanup()
      ;(world as GtbWorld & Partial<GtbWorldExtras>).setTimeOfDay?.(null) // the load-time hour (MISSION_MOOD)
      if (partner && !dialogue.holding()) partner.until = Math.min(partner.until, world.time() + PARTNER_LINGER_S)
      running = null
      noReward = !!state.flags.__noReward
      delete state.flags.__noReward
      // a replay's restore first: roamLead() below reads the restored flags (roam_lead) and done (story6/8/9)
      if (replaying) {
        const r = replayRestore(replaying)
        replaying = null
        for (const k of Object.keys(state.flags)) delete state.flags[k]
        Object.assign(state.flags, r.flags)
        state.rel = r.rel; state.money = r.money; state.items = r.items; state.garage = r.garage
        state.stats = r.stats; state.respect = r.respect; state.done = r.done
        if (state.bike !== r.bike) setBike(r.bike)
      }
      setLead(roamLead())   // back to whoever was roaming (story missions ride as their own lead)
      lastCue = missionCue
      missionCue = null
      shownT = -Infinity
    }
    if (replay) {
      if (passed) void splash('passed', 'REPLAY COMPLETE', 'No reward — the story stays as it was.')
      save()
      pointToNextStory(false)
      return
    }
    if (passed) {
      if (!state.done.includes(m.id)) state.done.push(m.id)
      if (m.id === 'story8') state.flags.roam_lead = 'jm'   // the break: JM again; switch back after story9
      setLead(roamLead())
      if (!noReward) {
        addMoney(m.reward.money)
        addRespect(m.reward.respect)
      }
      const sub = m.passText ?? (noReward ? (pick(content.quips) ?? '') : `€${m.reward.money}  ·  RESPECT +${m.reward.respect}${content.quips.length ? `  —  ${pick(content.quips)}` : ''}`)
      void splash('passed', 'MISSION PASSED', sub)
      // pass: a cue, null = silence, undefined = the start cue plays on; faded out PASS_CUE_S later
      const pc = MISSION_SCORE[m.id]?.pass
      passCue = pc !== undefined ? pc : lastCue
      passCueUntil = world.time() + PASS_CUE_S
    }
    save()
    pointToNextStory(false)
    // the restart beacon can be kilometres back: offer a retry from right here (a story mission's first goTo routes them)
    if (failed && m.kind === 'story' && RETRY_ON_FAIL) {
      await splashQ
      if (running || !isAvail(m)) return
      const i = await holdMenu('MISSION FAILED', [{ label: 'Retry (from here)', detail: chapterTitle(m) }, { label: 'Not now' }])
      if (i === 0 && !running && isAvail(m)) void startMission(m)
    }
  }

  // start beacons (only when no mission runs; meshes only within START_BEACON_M)
  const starts = new Map<string, MarkerHandle>()
  function clearStarts(): void { for (const h of starts.values()) h.remove(); starts.clear() }
  function refreshStarts(shown: MissionDef[]): void {
    const me = world.pos(), keep = new Set<string>()
    for (const m of shown) {
      const p = resolve(m.at)
      if (dist(me, p) > START_BEACON_M) continue
      keep.add(m.id)
      if (!starts.has(m.id)) starts.set(m.id, markers.beacon(p, giverColour(m)))
    }
    for (const [id, h] of starts) if (!keep.has(id)) { h.remove(); starts.delete(id) }
  }

  // free waypoint (welcome / phone call), cleared on arrival
  let freeWaypoint: XZ | null = null
  function setFreeWaypoint(p: XZ | null, label?: string): void {
    freeWaypoint = p; freeLabel = label
    // a gig's or a segment's pin stays until they let it go (then the free one comes back: wpProxy)
    if (!wpOwner) world.setWaypoint(p, label)
  }
  /** between missions: "Next: <title> — <giver> (<place>)" */
  let nextObjective: string | null = null
  function pointToNextStory(announce: boolean): MissionDef | undefined {
    const s = nextStory()
    if (running) return s
    nextObjective = null
    if (s) {
      const p = resolve(s.at)
      setFreeWaypoint(p, chapterTitle(s))
      const giver = s.giver === 'stranger' ? 'a stranger' : (npcs[s.giver]?.name ?? s.giver)
      const place = typeof s.at === 'string' ? (placeName(s.at) ?? world.placeName(p)) : world.placeName(p)
      nextObjective = `Next: {${chapterTitle(s)}} — ${giver} (${place})`
      if (announce) ui.toast(`🎯 ${chapterTitle(s)}`)
    }
    return s
  }

  // ---------------------------------------------------------------- NPCs at home
  const npcMarkers = new Map<string, MarkerHandle>()
  /** in the phone's contacts: anyone who has spoken to the player; Gérard always, Zoé after story 2 */
  const met = (id: string): boolean => !!state.flags[`met_${id}`] || state.done.includes('story1') || id === 'gerard'
    || (id === 'zoe' && state.done.includes('story2'))
  /** between the heist and Critical Mass Zoé is gone from her spot (she's at Benali Cycles; the Mime knows) */
  const npcAway = (id: string): boolean => id === 'zoe' && (inBreak() || lead === 'zoe')   // …or she's the one riding
  function refreshNpcs(): void {
    const me = world.pos()
    for (const n of Object.values(npcs)) {
      const p = resolve(n.home)
      const want = !running && dist(me, p) <= NPC_SPAWN_M && !npcAway(n.id)
      const h = npcMarkers.get(n.id)
      if (want && !h) npcMarkers.set(n.id, markers.npc(p, dialogue.look(n.id)))
      else if (!want && h) { h.remove(); npcMarkers.delete(n.id) }
    }
  }
  async function talkTo(n: NpcDef): Promise<void> {
    state.flags[`met_${n.id}`] = true
    try { await dialogue.talk(n.hub(state), n.id) } catch (e) { console.warn('gtb: hub', e) }
    save()
  }

  // ---------------------------------------------------------------- shops & garage
  const holdMenu = async (title: string, items: MenuItem[], footer?: string): Promise<number> => {
    world.hold(true)
    try { return await ui.menu(title, items, footer) } finally { world.hold(false) }
  }
  async function garage(): Promise<void> {
    const cur = bikeDef(state.bike), starter = state.bike === content.starterBike
    const items: MenuItem[] = [
      { label: `Store the ${cur.name}`, detail: 'ride out on your old faithful', disabled: starter },
      { label: `Sell the ${cur.name}`, detail: 'no questions asked', price: cur.value, disabled: starter },
      ...state.garage.map(id => ({ label: `Take the ${bikeDef(id).name}`, detail: bikeDef(id).blurb })),
      ...UPGRADES.map(u => ({ label: `Tune-up: ${u.name}`, detail: state.items.includes(u.id) ? 'fitted' : u.blurb, price: u.price, disabled: state.items.includes(u.id) })),
    ]
    const i = await holdMenu("Gérard's garage", items, 'Neveu! Every bike has a story. Most of them are stolen.')
    if (i === 0 && !starter) { state.garage.push(cur.id); setBike(content.starterBike); ui.toast(`🔧 ${cur.name} stored`) }
    else if (i === 1 && !starter) { addMoney(cur.value); setBike(content.starterBike); ui.toast(`💶 Sold the ${cur.name} for €${cur.value}`) }
    else if (i >= 2 + state.garage.length) {
      const u = UPGRADES[i - 2 - state.garage.length]
      if (!u || state.items.includes(u.id)) return
      if (state.money < u.price) { ui.toast(`🔧 €${u.price}. Gérard does not do credit. (He does. Not this.)`); return }
      addMoney(-u.price); state.items.push(u.id); applySpeed()
      ui.toast(`🔧 ${u.name} fitted. Every bike you ride is a little quicker now.`, 5000)
    }
    else if (i >= 2) {
      const id = state.garage.splice(i - 2, 1)[0]
      if (!starter) state.garage.push(cur.id)
      setBike(id)
      ui.toast(`🚲 ${bikeDef(id).name}`)
    }
    save()
  }
  async function shop(kind: 'bell' | 'doc'): Promise<void> {
    const list = content.shop.filter(s => s.shop === kind)
    const owned = (s: ShopItem): boolean => kind === 'bell' && state.items.includes(s.id)
    const items: MenuItem[] = list.map(s => ({ label: s.name, detail: owned(s) ? 'owned' : s.blurb, price: s.price, disabled: owned(s) }))
    const title = kind === 'bell' ? 'Bell-Nation' : 'Pharmacie Dopage'
    const i = await holdMenu(title, items, kind === 'doc' ? 'Effects not guaranteed. Side effects guaranteed.' : 'A bike without a bell is anarchy.')
    const s = list[i]
    if (!s || owned(s)) return
    if (state.money < s.price) { ui.toast(`Not enough money (€${s.price})`); return }
    addMoney(-s.price)
    if (kind === 'bell') { state.items.push(s.id); if (/bell/i.test(s.id)) audio.bell?.(); else if (/horn/i.test(s.id)) audio.horn?.() }
    else { const b = DOC_BOOSTS[s.id] ?? DOC_DEFAULT; boost(b.factor, b.seconds); state.items.push(s.id) }
    ui.toast(`🛍️ ${s.name}`)
    save()
  }
  function respray(): void {
    if (state.money < RESPRAY_PRICE) { ui.toast(`A respray is €${RESPRAY_PRICE}.`); return }
    addMoney(-RESPRAY_PRICE)
    wanted.clear()
    const hue = Math.floor(rand() * 360)
    world.setBikeColour(`hsl(${hue},70%,50%)`, `hsl(${(hue + 180) % 360},70%,60%)`)
    ui.toast('🎨 Fresh paint. Nobody recognises you.')
  }
  const paintShops = Object.keys(PLACES).filter(k => k.startsWith('paint'))

  // ---------------------------------------------------------------- busted
  ;(wanted as { onRoadblockHit?: (() => void) | null }).onRoadblockHit = () => boost(0.35, 2)   // a CONTRÔLE VÉLO barrier: heavy slowdown for 2 s
  wanted.onBusted = () => {
    gigs.cancel()
    const stars = Math.max(wanted.stars, state.stars)   // wanted clears before calling; state.stars still holds the last tick's
    const fine = Math.min(state.money, FINE_BASE + FINE_PER_STAR * stars)
    state.money -= fine
    state.stats.timesBusted++
    wanted.clear()
    world.halt()
    if (lead === 'jm' && state.bike !== content.starterBike) setBike(content.starterBike)
    void splash('busted', 'VERBALISÉ', `${pick(content.busted) ?? 'Ticket.'}  −€${fine}`)
    running?.abort('VERBALISÉ.')
    save()
  }
  // ÉPUISÉ, stunt bonuses, the speed joke (core/body.ts; needs world.ts's extras, feature-detected)
  const body = createBody(world, { state, ui, splash, money: addMoney, abort: (r) => { gigs.cancel(); running?.abort(r) }, soft: () => !!running && SOFT_EXHAUST_MISSIONS.includes(running.def.id), clearHeat: () => wanted.clear(), save, rand })

  // properties (safehouses, income) and Easter eggs (core/estate.ts)
  const estate = createEstate(world, {
    ui, state, resolve: ll => resolve(ll), addMoney, save, hold: holdMenu, clearHeat: () => wanted.clear(),
    sms: (from, msg) => { state.texts.push({ from, text: msg, at: world.time() }); ui.toast(`📱 ${from}: ${msg}`, 5000); audio.textPing?.() },
    radio: msg => { void dialogue.radio('jm', msg).catch(() => {}) },
  })

  // ---------------------------------------------------------------- croissants
  const croissantMarkers = new Map<string, MarkerHandle>()
  const croissantTotal = Math.max(content.croissants.length, 1)
  const croissantXZ = new Map<string, XZ>()
  const cXZ = (c: { id: string; lat: number; lon: number }): XZ => {
    let p = croissantXZ.get(c.id)
    if (!p) { p = resolve({ lat: c.lat, lon: c.lon }); croissantXZ.set(c.id, p) }
    return p
  }
  /** spawn/despawn (throttled) or only pick up the spawned ones (every frame) */
  function tickCroissants(me: XZ, pickupOnly: boolean): void {
    for (const c of content.croissants) {
      if (pickupOnly && !croissantMarkers.has(c.id)) continue
      if (state.collected.includes(c.id)) continue
      const p = cXZ(c), d = dist(me, p)
      const h = croissantMarkers.get(c.id)
      if (d <= CROISSANT_RADIUS) {
        h?.remove(); croissantMarkers.delete(c.id)
        state.collected.push(c.id)
        state.stats.croissants++
        const n = content.croissants.filter(x => state.collected.includes(x.id)).length
        addMoney(CROISSANT_MONEY)
        if (replaying) replaying.keptMoney += CROISSANT_MONEY   // state.collected isn't restored: neither is its money
        audio.croissant?.()
        ui.toast(`🥐 Golden croissant ${n}/${content.croissants.length || CROISSANT_COUNT}: ${c.name}`)
        save()
      } else if (pickupOnly) continue
      else if (d <= CROISSANT_SPAWN_M && !h) croissantMarkers.set(c.id, markers.croissant(p))
      else if (d > CROISSANT_SPAWN_M * 1.2 && h) { h.remove(); croissantMarkers.delete(c.id) }
    }
  }

  // ---------------------------------------------------------------- completion
  function completion(): number {
    const story = missions.filter(m => m.kind === 'story'), side = missions.filter(m => m.kind === 'side')
    const frac = (a: MissionDef[]): number => a.length ? a.filter(m => state.done.includes(m.id)).length / a.length : 0
    const cr = content.croissants.filter(c => state.collected.includes(c.id)).length / croissantTotal
    return Math.min(99, Math.floor(frac(story) * 60 + frac(side) * 25 + cr * 15))
  }

  // ---------------------------------------------------------------- radio
  let station = content.radio.length ? 0 : -1
  let radioText: string | null = null
  let nextRadio = 0
  function radioLine(): void {
    const s = content.radio[station]
    const news = s && rand() < 0.25 ? pick(newsLines(state)) : undefined
    radioText = s ? (news ? `📻 🗞 FLASH INFO — ${news.replace(/^Flash Info:\s*/, '')}` : `📻 ${s.name} — ${pick(s.lines) ?? s.genre}`) : null
    nextRadio = world.time() + RADIO_LINE_S
  }
  function cycleRadio(d: number): void {
    const n = content.radio.length + 1   // + OFF (-1)
    station = ((station + 1 + d) % n + n) % n - 1
    const s = content.radio[station]
    audio.radio?.(s ? s.id : null)
    if (s) { radioText = `📻 ${s.name} — ${s.genre}`; nextRadio = world.time() + 4 } else radioText = null
    ui.toast(s ? `📻 ${s.name}` : '📻 OFF', 1500)
  }

  // ---------------------------------------------------------------- phone & cheats
  const cheatFlags: Record<string, unknown> = {}
  const cheatCtx: CheatCtx = {
    state, world, flags: cheatFlags,
    setWanted: n => wanted.set(n), giveMoney: n => addMoney(n), setBike, boost,
  }
  function onCheat(code: string): string {
    const c = content.cheats.find(x => x.code.toLowerCase() === code.trim().toLowerCase())
    if (!c) return 'Nope.'
    state.stats.cheatsUsed++
    try { return c.apply(cheatCtx) } catch (e) { console.warn('gtb: cheat', e); return 'CHEAT ACTIVATED (sort of)' }
  }
  // ---------------------------------------------------------------- pacing director (core/pacing.ts)
  /** what the street events and calls may do now: free roam, a mission's plain ride somewhere, or hands off */
  function ambientMode(): AmbientMode {
    if (state.stars > 0) return 'busy'
    if (!running) return 'free'
    if (running.def.open && running.timer === null) return 'travel'
    return running.travel > 0 && running.timer === null && running.counter === null && !running.companion() ? 'travel' : 'busy'
  }
  /** a call from the pool: ring, the exchange as riding subtitles, then its payout and job */
  async function playCall(c: PhoneCall): Promise<void> {
    audio.ring?.()
    const npc = typeof c.from === 'string' ? c.from : null
    if (npc) state.flags[`met_${npc}`] = true
    for (const [who, text] of c.lines) {
      // a mission, the heat or the phone took over: hang up (and the call can come again)
      if (ambientMode() === 'busy' || ui.phoneOpen() || (running && c.when === 'free')) { if (c.lines.length > 1) ui.toast('📵 Call dropped.', 2000); return }
      if (who === 'jm') await dialogue.radio(c.to === 'zoe' ? 'zoe' : 'jm', text)
      else if (npc) await dialogue.radio(npc, text)
      else await ui.line({ who: c.from as SpeakerLook, text: `📞 ${text}`, mode: 'ride' })
    }
    state.flags[`call_${c.id}`] = true
    if (c.reward) reward(c.reward.money ?? 0, c.reward.respect ?? 0)
    const m = c.offer ? content.missions.find(x => x.id === c.offer) : null
    if (m && !running) {
      const p = resolve(m.at)
      setFreeWaypoint(p, m.title)
      ui.toast(`📍 GPS set: "${m.title}"`, 4000)
    }
  }
  const pacing = createPacing({
    now: () => world.time(),
    mode: ambientMode,
    lastBeat: () => lastBeat,
    lead: () => lead,
    canTalk: () => !ui.busy() && !ui.phoneOpen() && !dialogue.holding() && !world.paused(),
    // the quiet filled by a street event, or now and then in free roam a gig
    ambient: {
      get engaged() { return ambient.engaged || gigs.current() !== null || segments.running !== null },
      kick: () => (ambientMode() === 'free' && !ambient.active && rand() < PACING_GIG_SHARE && gigs.offer()) || ambient.kick(),
    },
    calls: content.calls ?? [],
    done: (id) => state.done.includes(id),
    taken: (id) => state.done.includes(id) || running?.def.id === id,
    made: (id) => !!state.flags[`call_${id}`],
    call: playCall,
    rand,
  })

  function onCall(id: string): void {
    const n = npcs[id]
    if (!n) return
    ui.closePhone()
    audio.ring?.()
    const s = nextStory()
    if (s && s.giver === id && !running) {
      const p = resolve(s.at)
      setFreeWaypoint(p, s.title)
      void dialogue.radio(n.id, `Come to ${typeof s.at === 'string' ? (placeName(s.at) ?? world.placeName(p)) : world.placeName(p)}. I have a job for you: "${s.title}".`).catch(() => {})
    } else {
      const l = pick(n.phoneLines)
      if (l) void dialogue.radio(n.id, l).catch(() => {})
    }
  }
  function statsRows(): [string, string][] {
    const s = state.stats
    return [
      ['Completion', `${completion()}%`], ['Money', `€${state.money}`], ['Respect', String(state.respect)],
      ['Missions passed', String(state.done.length)], ['Missions failed', String(s.missionsFailed)],
      ['Bikes stolen', String(s.bikesStolen)], ['Times verbalisé', String(s.timesBusted)], ['Times épuisé', String(s.timesExhausted)], ['Most stars', '★'.repeat(s.maxStars) || '—'],
      ['Golden croissants', `${s.croissants}/${content.croissants.length || CROISSANT_COUNT}`],
      ['Distance ridden', `${(s.metres / 1000).toFixed(1)} km`], ['Money earned', `€${s.moneyEarned}`], ['Cheats used', String(s.cheatsUsed)],
      ['Bikes in the garage', String(state.garage.length)], ['Current bike', bikeDef(state.bike).name],
      ['Street cred', RANKS[rankIndex(state.respect)]?.title ?? ''], ['Tune-ups fitted', `${UPGRADES.filter(u => state.items.includes(u.id)).length}/${UPGRADES.length}  (×${upgradeMul(state.items).toFixed(2)})`], ['Street gigs done', String(Number(state.flags.n_gigs ?? 0))],
      ['Best style combo', `×${Number(state.flags.max_combo ?? 0)}`],
      ['Segment crowns', `${Object.keys(state.flags).filter(k => k.startsWith('seg_kom_') && state.flags[k]).length}/${SEGMENTS.length}`],
      ['Officers stopped by bell', String(Number(state.flags.n_startle ?? 0))], ['Street food eaten', String(Number(state.flags.n_food ?? 0))],
      ...(met('zoe') || state.rel.zoe ? [['Zoé ♥', `${hearts()}  (${state.rel.zoe ?? 0})`] as [string, string]] : []), ...estate.rows(),
    ]
  }
  /** the phone's stats button: available missions (pick one to set the GPS), or the stats screen */
  async function missionList(): Promise<void> {
    const list = running ? [] : shownMissions()
    const replayable = running ? [] : missions.filter(m => m.kind === 'story' && state.done.includes(m.id))
    const next = running ? undefined : nextStory()
    const items: MenuItem[] = [{ label: '📊 Stats', detail: `${completion()}% complete` }, { label: '🏆 Achievements', detail: `${ACHIEVEMENTS.filter(a => state.flags[`ach_${a.id}`]).length}/${ACHIEVEMENTS.length}` },
      { label: '🎬 Replay a story mission', detail: replayable.length ? `${replayable.length} to choose from` : 'none completed yet' },
      { label: '⏭ Skip to next mission start', detail: next ? `${chapterTitle(next)}  (€${SKIP_FARE} taxi-vélo fare)` : 'no story mission waiting' },
      { label: "🎯 Today's challenges", detail: (() => { const r = challenges.rows(); return `${r.filter(x => x.done).length}/${r.length} done` })() },
      { label: '🧰 Ask around for a street gig', detail: running ? 'not during a mission' : gigs.current() ? 'you have one going' : 'a quick job, somewhere close', disabled: !!running || !!gigs.current() },
      ...list.map(m => ({ label: m.title, detail: `${m.giver === 'stranger' ? 'A stranger' : (npcs[m.giver]?.name ?? m.giver)} — ${m.blurb}  (€${m.reward.money})` }))]
    // GTA-style character switch (after story6; off during the story8→story9 break, when Zoé is away)
    const swTo: 'jm' | 'zoe' = roamLead() === 'zoe' ? 'jm' : 'zoe'
    const swIdx = !running && state.done.includes('story6') ? items.push({ label: `🔄 Switch to ${swTo === 'zoe' ? 'Zoé' : 'JM'}`, detail: inBreak() ? 'Zoé is gone. Nobody knows where. (The Mime knows.)' : swTo === 'zoe' ? 'Zoé, somewhere in Belleville' : 'JM, wherever you left him', disabled: inBreak() }) - 1 : -1
    const mate = lead === 'jm' ? 'Zoé' : 'JM'
    const rideIdx = state.done.includes('story3') && !inBreak()
      ? items.push({ label: zoeRide ? `🚲 Tell ${mate} to go home` : `🚲 Ride with ${mate}`, detail: zoeRide ? (mate === 'Zoé' ? 'she will pretend not to mind' : 'he will mind, visibly') : mate === 'Zoé' ? 'she rides alongside, and talks' : 'he rides alongside, and talks. a lot', disabled: !!running }) - 1 : -1
    const i = await holdMenu('Missions', items, running ? 'Finish the current mission first.' : 'Pick one to set the GPS.')
    if (i < 0) return   // cancelled (and -1 is also rideIdx / swIdx when they aren't offered)
    if (i === 0) void ui.stats('Stats', statsRows())
    else if (i === 1) void ui.stats('Achievements', ACHIEVEMENTS.map(a => [`${state.flags[`ach_${a.id}`] ? '✓' : '✗'} ${a.name}`, a.blurb] as [string, string]))
    else if (i === 2) {
      if (!replayable.length) { ui.toast('Nothing to replay yet.'); return }
      const j = await holdMenu('Replay a story mission', replayable.map(m => ({ label: chapterTitle(m), detail: m.blurb })), 'No reward, no respect — your progress is untouched.')
      if (j >= 0 && !running) { const m = replayable[j]; world.teleport(resolve(m.at)); void startMission(m, true) }
    } else if (i === 3) {
      if (!next || running) { ui.toast('No story mission waiting.'); return }
      if (state.money < SKIP_FARE) { ui.toast(`🚕 Taxi-vélo wants €${SKIP_FARE}. You have lint.`); return }
      addMoney(-SKIP_FARE)
      world.teleport(resolve(next.at))
      ui.toast(`🚕 Taxi-vélo: −€${SKIP_FARE}. "Pourboire? Non? Bon."`)
    } else if (i === 4) {
      void ui.stats("Today's challenges", challenges.rows().map(r => [`${r.done ? '✓' : '○'} ${r.text}`, r.done ? `done  (+€${r.money})` : `${r.have}/${r.need}  ·  €${r.money}`] as [string, string]))
    } else if (i === 5) {
      // a gig on demand (core/gigs.ts): someone close by has a job; the GPS finds them
      if (running || gigs.current()) return
      if (!gigs.offer()) { ui.toast('🧰 Nobody round here needs anything right now. Try another street.'); return }
      const at = gigs.giverAt?.()
      if (at) setFreeWaypoint(at, 'Street gig')
      ui.toast('🧰 Word is someone close by needs a rider. GPS set.', 4000)
    } else if (i === rideIdx) setZoeRide(!zoeRide)
    else if (i === swIdx) void switchLead(swTo)
    else if (i > 5) { setFreeWaypoint(resolve(list[i - 6].at), list[i - 6].title); ui.toast(`🎯 ${list[i - 6].title}`) }
  }
  /** the switch: a wide shot and a whoosh, the other lead where they were (Zoé: her last spot, else zoeSpot /
   * Benali Cycles; JM: his last spot), dressed and on their own bike. Persists as state.flags.roam_lead. */
  let switching = false
  async function switchLead(to: 'jm' | 'zoe'): Promise<boolean> {
    if (running || switching || !canSwitch() || to === roamLead()) return false
    switching = true
    world.hold(true)
    try {
      const me = world.pos(), from = roamLead()
      state.flags[`roam_${from}_x`] = Math.round(me.x); state.flags[`roam_${from}_z`] = Math.round(me.z)
      const sx = state.flags[`roam_${to}_x`], sz = state.flags[`roam_${to}_z`]
      const home: Place = to === 'zoe' ? (PLACES.zoeSpot ? 'zoeSpot' : SWITCH_ZOE_FALLBACK) : me
      const at = typeof sx === 'number' && typeof sz === 'number' ? (world.snap({ x: sx, z: sz }) ?? { x: sx, z: sz }) : resolve(home)
      await wide(async () => {
        ui.toast('💨 …meanwhile, across Paris', 3000)
        world.teleport(at)
        ambient.cancel()   // the other lead's street event (a race, a tourist) stays with them, not across Paris
        state.flags.roam_lead = to
        setLead(to)
        await splash(to === 'zoe' ? 'zoe' as Parameters<GtbUi['splash']>[0] : 'custom', to === 'zoe' ? 'ZOÉ' : 'JM', '…meanwhile, across Paris')
      })
      shownT = -Infinity
      clearStarts()
      setFreeWaypoint(null)
      save()
      pointToNextStory(false)
      return true
    } finally { world.hold(false); switching = false }
  }
  function openPhone(tab?: 'cheats'): void {
    const contacts: (PhoneContact & { hearts?: string })[] = Object.values(npcs).filter(n => met(n.id) && n.id !== lead)
      .map(n => ({ id: n.id, name: n.name, emoji: n.emoji, colour: n.colour, ...(n.id === 'zoe' ? { hearts: hearts() } : {}) }))
    const texts = state.texts.slice().reverse()
    const opts = { contacts, texts, onCall, onCheat, tab, now: () => world.time(), onStats: () => { ui.closePhone(); void missionList() } }
    ui.phone(opts as Parameters<GtbUi['phone']>[0])
    for (const t of state.texts) t.read = true
  }

  // ---------------------------------------------------------------- interaction (the L action)
  let actionFn: (() => void) | null = null
  let actionText: string | null = null
  /** an offered action stays up ACTION_GRACE_S after the rider rolls out of range (couch riders rarely stop dead) */
  const ACTION_GRACE_S = 1.5
  let actionUntil = 0
  function setAction(text: string | null, fn: (() => void) | null, force = false): void {
    if (text) actionUntil = world.time() + ACTION_GRACE_S
    else if (!force && actionFn && world.time() < actionUntil && !busy()) return
    actionFn = fn
    if (text !== actionText) {
      actionText = text
      const tap = text ? () => { interact() } : undefined
      if (ui.action) ui.action(text, tap); else world.action(text, tap)
    }
  }
  let interacting = false
  const busy = (): boolean => interacting || ui.busy() || dialogue.holding()
  function runInteraction(f: () => Promise<void> | void): void {
    interacting = true
    setAction(null, null, true)
    Promise.resolve().then(f).catch(e => console.warn('gtb: interaction', e)).finally(() => { interacting = false })
  }
  let lastBike: { id: string; until: number } | null = null
  const chatted = new Map<string, number>()
  /** shownMissions() refreshed with the throttled upkeep (it filters every mission; findAction runs every frame) */
  let shownList: MissionDef[] = [], shownT = -Infinity
  const shownCached = (): MissionDef[] => {
    const t = world.time()
    if (t - shownT >= BLIP_EVERY_S || t < shownT) { shownT = t; shownList = shownMissions() }
    return shownList
  }
  function findAction(me: XZ): void {
    if (busy() || world.paused()) { setAction(null, null); return }
    // a mission's target bike first, then mission starts, NPCs, garage, shops, paint, any parked bike
    let bike = bikes.nearest(me, STEAL_RADIUS)
    if (bike) lastBike = { id: bike.id, until: world.time() + STEAL_GRACE_S }
    else if (lastBike && world.time() < lastBike.until) {
      const b = bikes.nearest(me, STEAL_GRACE_M)
      if (b && b.id === lastBike.id) bike = b
    }
    if (bike && leftBike && bike.id === leftBike.id) {
      if (world.time() < leftBike.until || dist(me, leftBike.at) < LEFT_BIKE_M) bike = null
      else leftBike = null
    }
    if (bike?.target) return setAction(`L — Steal ${theName(bike.bike.name)}${quietChance(bike.id) ? ' (nobody watching)' : bike.bike.heat ? ` (${'★'.repeat(bike.bike.heat)})` : ''}`, () => steal(bike.id))
    if (!running) {
      // a shop whose keeper stands at it (Gérard's garage, Docteur Dopage): one action — a chat on the first visit
      // in a while, then the menu (the NPC used to pre-empt the shop whenever the rider had stopped)
      const shops: [string, string, () => Promise<void>][] = [
        ['gerardShop', "L — Gérard's garage", garage], ['bellNation', 'L — Shop at Bell-Nation', () => shop('bell')], ['docAlley', 'L — Docteur Dopage', () => shop('doc')],
      ]
      let shopHit: { label: string; run: () => Promise<void> } | null = null
      for (const [place, label, open] of shops) {
        if (!PLACES[place] || dist(me, resolve(place)) > SHOP_RADIUS) continue
        const keeper = Object.values(npcs).find(n => n.home === place && npcMarkers.has(n.id))
        const chat = keeper && world.time() - (chatted.get(keeper.id) ?? -Infinity) > SHOP_CHAT_S
        shopHit = { label, run: async () => { if (chat && keeper) { chatted.set(keeper.id, world.time()); await talkTo(keeper) } await open() } }
        break
      }
      for (const m of shownCached()) {
        if (dist(me, resolve(m.at)) > START_RADIUS) continue
        if (!shopHit) return setAction(`L — Start: ${chapterTitle(m)}`, () => { void startMission(m) })
        // a mission starting at a shop (story 2 at Gérard's): L asks which
        const sh = shopHit
        return setAction(`L — Start: ${chapterTitle(m)} · ${sh.label.replace(/^L — /, '')}`, () => runInteraction(async () => {
          const i = await holdMenu(chapterTitle(m), [{ label: `Start: ${chapterTitle(m)}`, detail: m.blurb }, { label: sh.label.replace(/^L — /, '') }])
          if (i === 0) void startMission(m); else if (i === 1) await sh.run()
        }))
      }
      if (shopHit) { const sh = shopHit; return setAction(sh.label, () => runInteraction(sh.run)) }
      if (world.speed() < NPC_MAX_SPEED) {
        for (const n of Object.values(npcs)) {
          if (npcMarkers.has(n.id) && dist(me, resolve(n.home)) <= NPC_RADIUS) return setAction(`L — Talk to ${n.name}`, () => runInteraction(() => { chatted.set(n.id, world.time()); return talkTo(n) }))
        }
      }
    }
    if (wanted.stars > 0) {
      for (const k of paintShops) if (dist(me, resolve(k)) <= PAINT_RADIUS) return setAction(`L — Respray (€${RESPRAY_PRICE}): lose the heat`, respray)
    }
    const est = running ? null : estate.action(me)
    if (est) return setAction(est.text, () => runInteraction(est.run))
    // street events also on a mission's plain ride (the food stand, the tourist: core/ambient.ts TRAVEL_KINDS)
    const amb = running && ambientMode() !== 'travel' ? null : ambient.action()
    if (amb) return setAction(amb.text, () => runInteraction(amb.run))
    const gig = running ? null : gigs.action()
    if (gig) return setAction(gig.text, () => runInteraction(gig.run))
    // JM outside Gérard's while Zoé roams (refreshJm): slow down by him for a word
    if (jmHub && !running && dist(me, jmHub.at) <= NPC_RADIUS && world.speed() < NPC_MAX_SPEED) return setAction('L — Talk to JM', () => runInteraction(async () => {
      const [a, b] = pick(JM_HUB_LINES)!
      await dialogue.say('jm', a)
      await dialogue.say('zoe', b)
    }))
    if (bike) return setAction(`L — Steal ${bike.bike.name}${bike.bike.heat ? ` (${'★'.repeat(bike.bike.heat)})` : ''}`, () => steal(bike.id))
    setAction(null, null)
  }
  let noBellT = -Infinity
  /**
   * JM IN THE WORLD while the player roams as Zoé (owner, 2026-11-29: "make important npcs like jm … visible when
   * appropriate"): he hangs around outside Gérard's shop, his own body (gtb/avatars.ts LOOKS.jm via markers.npc),
   * and has a word if she stops by. Not during missions, not before story6 (no switching), not in the story8 break.
   */
  let jmHub: { at: XZ; h: MarkerHandle } | null = null
  function refreshJm(): void {
    const want = lead === 'zoe' && !running && canSwitch() && !!PLACES.gerardShop
    if (want && !jmHub) {
      // far enough from the door (SHOP_RADIUS) that his pill, not the garage's, comes up beside him
      const shop = resolve('gerardShop'), at = world.snap({ x: shop.x + 13, z: shop.z + 9 }) ?? { x: shop.x + 13, z: shop.z + 9 }
      jmHub = { at, h: markers.npc(at, dialogue.look('jm')) }
    } else if (!want && jmHub) { jmHub.h.remove(); jmHub = null }
  }

  /**
   * ZOÉ RIDING ALONG in free roam (after story3, JM leading): her own body on her fixie beside him (markers.rider 'zoe',
   * following the trail like a mission companion), a line now and then. Off when a mission starts, when the lead
   * switches, or on asking her to go.
   */
  // (as Zoé, the one riding along is JM: `who` is whoever isn't leading when it started)
  let zoeRide: { who: 'zoe' | 'jm'; h: MarkerHandle; pos: XZ; nextLine: number; together: number } | null = null
  function setZoeRide(on: boolean): void {
    const who: 'zoe' | 'jm' = lead === 'jm' ? 'zoe' : 'jm'
    if (on && state.stars >= 3) { ui.toast(who === 'zoe' ? '🚲 Zoé: "with three stars on you? no."' : '🚲 JM: "Three stars? I have a heart condition. Emotionally."', 3000); return }
    if (on && !zoeRide) {
      const q = trailBehind(trail, world.pos(), world.heading(), COMPANION_BACK_M)
      const pos = { x: q.p.x + Math.cos(q.heading) * COMPANION_SIDE_M, z: q.p.z - Math.sin(q.heading) * COMPANION_SIDE_M }
      zoeRide = { who, h: who === 'zoe' ? markers.rider(pos, COMPANION_ZOE, 'zoe') : markers.rider(pos, dialogue.look('jm').colour, 'jm'), pos, nextLine: world.time() + 20, together: 0 }
      void dialogue.radio(who, pick(who === 'zoe' ? ['fine. but i choose the music.', 'ok. try to keep up.', 'i was going this way anyway.'] : ["Yes! I mean — sure. If you're going that way. I'm going every way.", 'I brought a croissant. For morale. Mine.'])!).catch(() => {})
    } else if (!on && zoeRide) { zoeRide.h.remove(); zoeRide = null }
  }
  function tickZoeRide(dt: number): void {
    if (!zoeRide) return
    if (running || lead === zoeRide.who || state.stars >= 3) {
      if (state.stars >= 3 && !running) void dialogue.radio(zoeRide.who, zoeRide.who === 'zoe' ? 'three stars? i don\'t know you. (she peels off down an alley)' : 'Three stars! I will… create a diversion. Somewhere else. Bye!').catch(() => {})
      setZoeRide(false); return
    }
    const me = world.pos(), q = trailBehind(trail, me, world.heading(), COMPANION_BACK_M)
    const tgt = { x: q.p.x + Math.cos(q.heading) * COMPANION_SIDE_M, z: q.p.z - Math.sin(q.heading) * COMPANION_SIDE_M }
    const gap = dist(zoeRide.pos, tgt)
    if (gap > COMPANION_SNAP_M) { zoeRide.pos = tgt }
    else if (gap > 1e-3) { const k = Math.min(1, Math.max(world.speed() * 1.4, 3) * 0.05 / gap); zoeRide.pos = { x: zoeRide.pos.x + (tgt.x - zoeRide.pos.x) * k, z: zoeRide.pos.z + (tgt.z - zoeRide.pos.z) * k } }
    zoeRide.h.move(zoeRide.pos, q.heading)
    // time together counts (her meter, state.rel.zoe): a heart's worth every ZOE_RIDE_HEART_S of riding side by side
    if (world.speed() > 1) zoeRide.together += dt
    if (zoeRide.together >= ZOE_RIDE_HEART_S) { zoeRide.together = 0; rel('zoe', ZOE_RIDE_HEART); bump('n_zoe_rides'); ui.toast(zoeRide.who === 'zoe' ? '♥ Zoé will remember that ride. (She says she won\'t.)' : '♥ JM hums the Tour theme all the way. Off-key. You don\'t stop him.', 4000) }
    if (world.time() >= zoeRide.nextLine && !ui.busy() && !dialogue.holding() && !gigs.engaged) { zoeRide.nextLine = world.time() + ZOE_RIDE_LINE_S * (0.8 + rand() * 0.4); void dialogue.radio(zoeRide.who, pick(zoeRide.who === 'zoe' ? ZOE_RIDE_LINES : JM_RIDE_LINES)!).catch(() => {}) }
  }

  function interact(): boolean {
    if (!actionFn || busy()) return false
    const f = actionFn
    f()
    return true
  }

  // ---------------------------------------------------------------- blips
  function blips(shown: MissionDef[]): Blip[] {
    const out: Blip[] = []
    if (running) out.push(...running.blips.values())
    else {
      for (const m of shown) out.push({ id: `start:${m.id}`, at: resolve(m.at), colour: giverColour(m), glyph: giverGlyph(m), big: m.kind === 'story' })
      for (const n of Object.values(npcs)) if (!npcAway(n.id)) out.push({ id: `npc:${n.id}`, at: resolve(n.home), colour: n.colour, glyph: n.emoji })
    }
    for (const k of paintShops) out.push({ id: `paint:${k}`, at: resolve(k), colour: '#ff7ad0', glyph: '🎨' })
    if (PLACES.gerardShop) out.push({ id: 'garage', at: resolve('gerardShop'), colour: '#ffd23a', glyph: '🔧' })
    if (PLACES.bellNation) out.push({ id: 'bell', at: resolve('bellNation'), colour: '#4ad0ff', glyph: '🔔' })
    if (PLACES.docAlley) out.push({ id: 'doc', at: resolve('docAlley'), colour: '#5adf6a', glyph: '💊' })
    if (!running) out.push(...estate.blips())
    if (cheatFlags.croissantRadar) for (const c of content.croissants) if (!state.collected.includes(c.id)) out.push({ id: `c:${c.id}`, at: cXZ(c), colour: '#ffd23a', glyph: '🥐' })
    return out
  }

  // ---------------------------------------------------------------- tick
  const trail: XZ[] = []
  let lastTravelled = world.travelled()
  let nextAch = 0
  let blipT = -Infinity, saveT = world.time(), nextText = world.time() + TEXT_MIN_S + rand() * (TEXT_MAX_S - TEXT_MIN_S)
  let welcomed = !deps.fresh, guided = !!deps.fresh
  let startHoldT = 0, startHeldFor: string | null = null
  let siren = false
  let completionNow = completion()

  function welcome(): void {
    welcomed = true
    // a new game begins where story 1 does (the city's origin can be kilometres away from it)
    if (PLACES.start && !state.done.length) world.teleport(resolve('start'))
    // held at the start beacon through the welcome (couch mode would otherwise roll the rider away from it)
    world.hold(true)
    void (async () => {
      try {
        await splash('title', 'GRAND THEFT BICYCLE', 'PARIS')
        await dialogue.radio('jm', 'Paris. Seven years in a Belgian gravel commune and it still smells of butter and diesel. Uncle Gérard says he has "a little job". C\'est la vie.').catch(() => {})
      } finally { world.hold(false) }   // holds are counted: a mission's own holds stay
      pointToNextStory(true)
    })()
  }

  let titleState = 0   // 0 not shown, 1 showing, 2 done
  /** the engine's own cost per frame, ms (an average and the worst of the last ~10 s): `__gtb.perf()` */
  const perf = { avg: 0, max: 0, maxAge: 0 }
  function tick(dt: number): void {
    const p0 = typeof performance !== 'undefined' ? performance.now() : 0
    try { tick0(dt) } finally {
      if (p0) {
        const ms = performance.now() - p0
        perf.avg += (ms - perf.avg) * 0.02
        perf.maxAge += dt
        if (ms > perf.max || perf.maxAge > 10) { perf.max = ms; perf.maxAge = 0 }
      }
    }
  }
  function tick0(dt: number): void {
    if (titleState < 2) {
      if (titleState === 0) { titleState = 1; const has = !!deps.storage?.getItem(SAVE_KEY) || !deps.fresh; void showTitle({ world, hasSave: has }).catch(e => console.warn('gtb: title', e)).finally(() => { titleState = 2 }) }
      return
    }
    if (!welcomed) welcome()
    else if (!guided) {   // a loaded save: GPS to the next story mission too, and "Previously on…"
      guided = true
      if (!running) setLead(roamLead())   // a save that was roaming as Zoé
      if (!running) pointToNextStory(true)
      const recap = recapLines(state.done)
      if (recap.length) void wide(async () => { for (const l of recap) await dialogue.radio('narrator', l).catch(() => {}) })
    }
    const t = world.time(), me = world.pos()

    // stats, trail
    const tr = world.travelled()
    if (tr > lastTravelled) state.stats.metres += tr - lastTravelled
    lastTravelled = tr
    const last = trail[trail.length - 1]
    if (!last || dist(last, me) >= TRAIL_STEP_M) { trail.push({ x: me.x, z: me.z }); if (trail.length > TRAIL_MAX) trail.shift() }

    // systems
    // the Brigade waits politely while a blocking line or a menu holds the rider (no tickets mid-conversation)
    wanted.tick(dialogue.holding() || (ui.busy() && !ui.phoneOpen()) ? 0 : dt)
    bikes.tick(dt)
    markers.tick(dt)
    if (partner && !dialogue.holding() && t >= partner.until) dropPartner()
    state.stars = wanted.stars
    if (state.stars > state.stats.maxStars) state.stats.maxStars = state.stars
    const sir = state.stars > 0
    if (sir !== siren) { siren = sir; audio.siren?.(sir) }

    // boosts
    if (boosts.length && boosts.some(b => b.until <= t)) { boosts = boosts.filter(b => b.until > t); applySpeed() }

    // the mission's polls
    running?.tick(dt)
    // the street systems: one throwing must not take findAction, the HUD and autosave down with it, frame after frame
    try {
      const am = ambientMode()
      const onFoot = (world as GtbWorld & { locomotion?(): string }).locomotion?.() === 'foot'
      // the heat came on mid-gig (a steal, a red light): the gig is off
      if (state.stars > 0 && gigs.current()) gigs.cancel()
      gigs.tick(dt, am)
      if (am === 'free' && !onFoot && !gigs.current() && !ambient.active && segments.running === null && !ui.busy()) {
        gigClock += dt
        if (gigClock >= gigNext) {
          if (gigs.offer()) { gigClock = 0; gigNext = GIG_EVERY_MIN_S + rand() * (GIG_EVERY_MAX_S - GIG_EVERY_MIN_S) }
          else gigNext = gigClock + 5   // nowhere to put one here: look again shortly, not every frame
        }
      } else if (gigs.current()) gigClock = 0
      // a gig in hand: no street event on top of it
      ambient.tick(dt, gigs.engaged ? 'busy' : am)
      // riding skill, so not on foot
      // riding skill counts on any ride, mission or not; not on foot, not while a dialogue holds the bike
      style.tick(dt, onFoot || dialogue.holding() ? 'busy' : 'free')
      segments.tick(dt, gigs.engaged || onFoot ? 'busy' : running?.def.open && state.stars === 0 ? 'free' : am)
      if (!dialogue.holding() && !ui.busy() && !ui.phoneOpen() && !world.paused()) hide.tick(dt)
      tickZoeRide(dt)
      if ((challengeT += dt) >= 1) { challengeT = 0; if (!replaying) challenges.tick() }   // (a replay changes no progress)
      // first sight of a segment gate: what it is (once per save)
      if (!state.flags.tip_segment && am === 'free' && segments.running === null && segments.blips().length && !ui.busy()) {
        state.flags.tip_segment = true
        ui.toast('⏱ A blue gate on the map is a SEGMENT: ride through it heading for its finish and the clock starts. Beat the local legend for a crown.', 8000)
      }
      // the first stars ever: the ways out (once per save)
      if (state.stars > 0 && !state.flags.tip_heat && !ui.busy()) {
        state.flags.tip_heat = true
        ui.toast('🚓 WANTED. Lose the Brigade: ride out of sight and let it fade · stop among a crowd of pedestrians · a paint shop respray · or ring a bell at one.', 8000)
      }
      // first time an officer pulls up alongside: how to shake him (once per save)
      if (state.stars > 0 && !state.flags.tip_alongside) {
        const me = world.pos(), near = ((wanted as { cops?(): { at: XZ }[] }).cops?.() ?? []).some(c => dist(c.at, me) < 5)
        if (near) {
          state.flags.tip_alongside = true
          ui.toast(state.items.some(i => /bell|horn/.test(i)) ? '🚓 An officer alongside! Ring your bell (K) — they can\'t resist inspecting it. Or lose them in a crowd: stop among pedestrians.'
            : '🚓 An officer alongside! Keep moving — slow down next to one and it\'s a ticket. (A bell from Bell-Nation works wonders on the Brigade.)', 7000)
        }
      }
    } catch (e) { if (!systemsWarned) { systemsWarned = true; console.warn('gtb: a street system threw (the rest of the frame carries on)', e) } }
    pacing.tick()

    // throttled world upkeep
    if (t - blipT >= BLIP_EVERY_S || t < blipT) {
      blipT = t
      const shown = running ? [] : shownCached()
      completionNow = completion()
      if (!running) refreshStarts(shown)
      refreshNpcs()
      refreshJm()
      tickCroissants(me, false)
      world.setBlips([...blips(shown), ...(running || state.stars > 0 ? [] : segments.blips().map((b, i) => ({ id: `gtb-seg-${i}`, at: b.at, colour: b.colour, glyph: '⏱' }))), ...streetBlips()])
    }
    if (croissantMarkers.size) tickCroissants(me, true)
    if (freeWaypoint && !running && dist(me, freeWaypoint) <= WAYPOINT_ARRIVE_M) setFreeWaypoint(null)
    // couch riders can't stop: pause them a moment inside the next story beacon so the L pill can be pressed
    const ns = running ? undefined : nextStory()
    const nsd = ns ? dist(me, resolve(ns.at)) : Infinity
    if (ns && nsd <= START_RADIUS && startHeldFor !== ns.id && !startHoldT) { startHeldFor = ns.id; startHoldT = t + START_HOLD_S; world.hold(true) }
    if (startHoldT && (t >= startHoldT || running)) { startHoldT = 0; world.hold(false) }
    if (startHeldFor && nsd > START_RADIUS * 3) startHeldFor = null

    findAction(me)

    // radio, random texts, autosave
    if (station >= 0 && t >= nextRadio) radioLine()
    if (t >= nextAch) { nextAch = t + 2; for (const id of checkAchievements(state)) { const a = ACHIEVEMENTS.find(x => x.id === id)!; ui.toast(`🏆 ACHIEVEMENT UNLOCKED — ${a.name}: ${a.blurb}`, 5000); audio.coin?.() } }
    if (t >= nextText) {
      nextText = t + TEXT_MIN_S + rand() * (TEXT_MAX_S - TEXT_MIN_S)
      const who = pick(Object.values(npcs).filter(n => met(n.id) && n.texts.length && n.id !== lead))
      if (who && !running) {
        // Zoé's texts tell the romance in order (npcs.ts writes them as a sequence); everyone else's are random
        if (who.id === 'zoe') {
          const i = Number(state.flags.zoe_text_i ?? 0)
          if (i < who.texts.length) { text(who.id, who.texts[i]); state.flags.zoe_text_i = i + 1 }
        } else text(who.id, pick(who.texts)!)
      }
    }
    if (t - saveT >= AUTOSAVE_S) { saveT = t; save() }
    body.tick(dt)
    estate.tick(dt)
    if (!running) estate.tickEggs(me)

    tickScore()
    ui.hud({
      money: state.money, stars: state.stars, respect: state.respect, rank: RANKS[rankIndex(state.respect)].title,
      objective: running ? running.objective : nextObjective, police: copReadout(), timer: running?.timer ?? null, counter: running?.counter ?? hideHud() ?? ([gigs.hud?.() ?? null, segments.hud(), style.hud()].filter(Boolean).join('  ·  ') || null),
      completion: completionNow, radio: radioText, lead,
    } as Parameters<GtbUi['hud']>[0])
  }

  /** "🚓 42 m ⬅️": the nearest officer while wanted (they ride behind the forward camera) */
  function copReadout(): string | null {
    if (wanted.stars <= 0) return null
    const cops = (wanted as WantedSystem & { cops?(): { at: XZ }[] }).cops?.() ?? []
    const me = world.pos()
    let best: XZ | null = null, bd = Infinity
    for (const c of cops) { const d = dist(c.at, me); if (d < bd) { bd = d; best = c.at } }
    if (!best) return null
    const h = world.heading()
    const dx = best.x - me.x, dz = best.z - me.z
    const fwd = dx * Math.sin(h) + dz * Math.cos(h), right = dx * Math.cos(h) - dz * Math.sin(h)
    const rel = Math.abs(Math.atan2(right, fwd)) * 180 / Math.PI
    const arrow = rel >= COP_BACK_DEG ? '⬇️' : rel <= COP_AHEAD_DEG ? '⬆️' : right > 0 ? '➡️' : '⬅️'
    return `🚓 ${Math.round(bd)} m ${arrow}`
  }

  function key(e: KeyboardEvent): boolean {
    if (overlayKey(e, titleState < 2 || ui.busy())) return true
    if (ui.key?.(e)) return true
    switch (e.code) {
      case 'Tab':
        if (e.repeat) return true
        if (ui.phoneOpen()) ui.closePhone(); else if (!ui.busy()) openPhone()
        return true
      case 'Backquote':
        if (e.repeat) return true
        if (ui.phoneOpen()) ui.closePhone(); else if (!ui.busy()) openPhone('cheats')
        return true
      case 'KeyL':
        if (e.repeat) return !!actionFn
        return interact()
      case 'KeyK': { // the bell (if you own one) — Lenteur counts these
        if (e.repeat) return true
        // DINGDING (cheat): everything is a bell, and a loud one
        const mania = !!cheatFlags.bellMania
        const bell = state.items.find((i) => /bell|horn/.test(i)) ?? (mania ? 'bell' : undefined)
        if (!bell) { if (world.time() - noBellT > 10) { noBellT = world.time(); ui.toast('🔕 No bell. Lenteur would call this anarchy. Bell-Nation, Rue de Rivoli.') } return true }
        const horn = /horn/.test(bell) && !state.items.some((i) => /bell/.test(i))
        if (horn) audio.horn?.(); else audio.bell?.()
        state.stats.bellsRung++
        // the Brigade's weakness (Lenteur's bell obsession): an officer alongside startles and stops
        const stunned = state.stars > 0 ? (wanted as { startle?(h: boolean, k?: number): number }).startle?.(horn || mania, perks(state.respect).bellStun * (mania ? 2 : 1)) ?? 0 : 0
        if (stunned) { bump('n_startle', stunned); ui.toast(pick(STARTLED)!, 3500) }
        return true
      }
      case 'Comma': cycleRadio(-1); return true
      case 'Period': cycleRadio(1); return true
    }
    return false
  }

  setBike(state.bike)
  audio.radio?.(content.radio[station]?.id ?? null)

  const rt: GtbRuntimeDebug = {
    tick, key, state, interact,
    start(id: string) {
      const m = missions.find(x => x.id === id)
      if (!m) { console.warn('gtb: no mission', id); return Promise.resolve() }
      return startMission(m)
    },
    replay(id: string) {
      const m = missions.find(x => x.id === id)
      return m ? startMission(m, true) : Promise.resolve()
    },
    running: () => running?.def.id ?? null,
    pass() { forcePass?.() },
    fail(reason = 'Debug fail.') { running?.abort(reason) },
    actionText: () => actionText,
    switchLead: (to) => switchLead(to),
    lead: () => lead,
  }
  if (typeof window !== 'undefined') {
    // test probes: the GPS target any mission step set last, and a teleport to any x/z
    let lastWp: { p: XZ; label?: string } | null = null
    const setWp = world.setWaypoint.bind(world)
    world.setWaypoint = (p, label) => { lastWp = p ? { p, label } : null; setWp(p, label) }
    ;(window as unknown as { __gtb: unknown }).__gtb = {
      beats: () => beats, hud: () => ({ objective: running ? running.objective : nextObjective, counter: running?.counter ?? null, timer: running?.timer ?? null }), zoeRide: (on: boolean) => setZoeRide(on), jmAt: () => jmHub?.at ?? null, perf: () => ({ avg: +perf.avg.toFixed(3), max: +perf.max.toFixed(2) }), gigs: { offer: (k?: string) => (gigs.offer as (k?: string) => boolean)(k), current: () => gigs.current(), at: () => gigs.giverAt?.() ?? null, engaged: () => gigs.engaged, cancel: () => gigs.cancel() }, style: () => ({ combo: style.combo, x: style.multiplier, hud: style.hud() }), mate: (who: string | null) => (running?.ctx as { companion?(w: unknown): void } | undefined)?.companion?.(who), pacing: { why: () => ({ why: pacing.why, mode: ambientMode(), busy: ui.busy(), hold: dialogue.holding(), quiet: +(world.time() - lastBeat).toFixed(1), amb: ambient.current() }), eligible: () => pacing.eligible().map(c => c.id), call: (id: string) => { const c = content.calls?.find(x => x.id === id); return c ? playCall(c) : null } },
      target: () => lastWp, tpXZ: (x: number, z: number) => world.teleport({ x, z }),
      ui: () => (document.getElementById('gtb-ui')?.innerText ?? '').replace(/\s+/g, ' '),
      state, start: rt.start, pass: rt.pass, fail: rt.fail, running: rt.running,
      setWanted: (n: number) => wanted.set(n), give: (n: number) => addMoney(n), exhaust: () => body.exhaust(),
      tp: (id: string) => world.teleport(resolve(id)), completion, cheatFlags,
      bikes: () => (bikes as { list?(): unknown }).list?.(), cops: () => (wanted as { cops?(): unknown }).cops?.(),
      action: () => actionText, switchLead: rt.switchLead, lead: rt.lead, key: (code: string) => key(new KeyboardEvent('keydown', { code })),
      roadblocks: () => (wanted as { roadblocks?(): unknown }).roadblocks?.(), ambient: { start: (k: never) => ambient.start(k), current: () => ambient.current(), cancel: () => ambient.cancel() },
    }
  }
  return rt
}
