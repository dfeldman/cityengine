/**
 * GRAND THEFT BICYCLE — ACT I: RIVALS, story missions 1–5 (docs/GTB.md "The leads" + "The story").
 *
 *   story1  Welcome Back, Neveu       (gerard)   Gare du Nord → Gérard's; a courier steals JM's line (Zoé, unnamed)
 *   story2  Borrowing Is Not Stealing (josette)  steal the bike Josette points at — it's Zoé's; lose 1★ together
 *   story3  The Cheese Run            (brigitte) Époisses to Opéra, Zoé on the same job; the bench by the Seine
 *   story4  Ring My Bell              (lenteur)  Lenteur has Zoé; ride his Sébastopol inspection to spring her
 *   story5  Fork in the Road          (zoe)      the race canal → Bastille, then the night ride along the quays
 *
 * Flags set here (read by later missions / hubs):
 *   gerard_hug        'endured' | 'escaped'          story1
 *   gerard_debt_ask   true when JM asked how much     story1
 *   jm_zoe_first      'line' | 'who'                 story1 (admitted she took his line / pretended not to notice)
 *   jm_said_maybe     true: "maybe" to riding for someone he chose (else "c'est la vie")   story1
 *   josette_biscuit   true when he ate the biscuit    story2
 *   josette_grade     'A' | 'B' | 'C'                story2 (how fast the steal + escape went)
 *   jm_kept_her_bike  true: kept Zoé's fixie "as a loan"; false: gave it back, rides Josette's rusty Peugeot   story2
 *   cheese_first      'jm' | 'zoe'                   story3 (who reached the chef first)
 *   brigitte_terms    'gerard' | 'fee'               story3
 *   gerard_debt_paid  150 (€ off Gérard's debt)      story3, when JM took it off the debt
 *   zoe_pax_asked     true when JM asked who "PAX ✕" was   story3
 *   zoe_bench_sincere true when JM told her the truth on the bench   story3
 *   lenteur_bell      'had' | 'bought' | 'none'      story4
 *   lenteur_poem      true when JM praised a couplet  story4
 *   zoe_coffee        'drank' | 'welcome' | 'worried'   story4 (outside the annex)
 *   zoe_taunt         'calves' | 'cest-la-vie'       story5
 *   zoe_race_won      boolean                        story5
 *   zoe_night         'toi' | 'bell' | 'vie'         story5 (what JM said when she rang his bell)
 *
 * Tunables are the constants just below.
 */
import { MissionFailed } from '../api.ts'
import { BIKES } from './bikes.ts'
import type { MissionCtx, MissionDef, Speaker, XZ } from '../api.ts'

// ------------------------------------------------------------------------------------------------ tunables

/** story1: no hard limit to reach the shop — but a generous one keeps the HUD timer honest (s); 0 = none */
const S1_TIME_LIMIT = 0
/** story1: how long to wait for the player to open the phone before Gérard gives up and calls anyway (s) */
const S1_PHONE_WAIT = 25
/** story1: seconds into the ride when the courier (Zoé) cuts JM off */
const S1_ZOE_AT = 7
/** seconds into the ride when Gérard points out a food stand (after his chatter, whose last line lands at ~137 s) */
const S1_FOOD_AT = 140
/** the first ride's tips: seconds in, flag key, text */
const S1_TIPS: [number, string, string][] = [
  [18, 'effort', '💡 ↑ / ↓ set your effort. Watch the energy bar: run it dry and you bonk.'],
  [95, 'phone', '💡 Tab opens the Pomme Phone: contacts, texts, codes, stats.'],
  [185, 'map', '💡 M opens the big map. Blue gates are timed segments; 🔧 is Gérard\'s garage.'],
  [260, 'getoff', '💡 Q gets you off the bike (and back on). Stuck behind a stopped car? ↓ backs up, ← → edge round.'],
]
/** street events put on the opening ride: seconds in, kind */
const S1_STREET: [number, 'pigeon' | 'tourist'][] = [[70, 'pigeon'], [225, 'tourist']]
/** story1: the freeze-frame card when the courier cuts in (title, subtitle) */
const S1_ZOE_CARD: [string, string] = ['PINK BAR TAPE', 'no brakes · no lock · no apologies']
/** story2: Zoé's fixie stands this far from Mamie Josette's door (world metres, x east / z north) */
const S2_BIKE_OFFSET: XZ = { x: 35, z: -20 }
/** story2: the bike Josette points at — Zoé's courier fixie */
const ZOE_BIKE = 'fixie'
/** story2: seconds to steal it, and to lose the heat */
const S2_STEAL_LIMIT = 120
const S2_HEAT_LIMIT = 180
/** story2: total seconds (steal + escape) for Josette's grades A and B; slower is a C */
const S2_GRADE_A = 60
const S2_GRADE_B = 120
/** story2: when JM gives her bike back, Josette's rusty Peugeot stands this far (straight line, m) from him */
const S2_PEUGEOT_MIN = 10
const S2_PEUGEOT_MAX = 30
/**
 * story3: the cheese's tolerance, world m/s² of deceleration on a speed-1.0 bike (scaled by the bike's speed, since
 * the world speedup scales braking too). Couch mode doubles physical decel: the sim's corner braking is ~4.8, a car
 * ahead up to ~9.6 and the stop-pedalling brake ramps to ~6 (src/sim/ride.ts) — so corners pass, slams and full
 * stops bruise it. Ease off the effort instead of stopping dead.
 */
// (8, was 5.6: the ride's own automatic slowing — the brake 3 + a corner 2.4 + rough ground — stacks past 5.6 m/s² in
// one step, which bruised the cheese in normal riding; only a real jolt, a crash or a sudden stop, should)
const S3_FRAGILE = 8
const S3_SECONDS_PER_KM = 160
/** story3: assumed route when the street graph cannot route it (m) */
const S3_FALLBACK_ROUTE = 2800
/** story3: JM beats Zoé to the chef when he uses less than this share of the time limit */
const S3_FIRST_SHARE = 0.7
/** story3: the bench's arrival radius (m) */
const S3_BENCH_RADIUS = 20
/** story4: the whole inspection (checkpoints + red light): seconds per route km, plus slack for the stop and the bell */
const S4_SECONDS_PER_KM = 140
const S4_SLACK = 30
/** story4: assumed route when the street graph cannot route it (m) */
const S4_FALLBACK_ROUTE = 2900
/** story4: the full stop: below this speed (m/s) for this long (s); the light's patience (s) */
const S4_STOP_SPEED = 0.5
const S4_STOP_SECONDS = 3
const S4_STOP_PATIENCE = 25
/** story4: price of Lenteur's "regulation" bell (€) */
const S4_BELL_PRICE = 40
/** story4: the fail line when the inspection runs out of time */
const S4_LATE = 'Too late. Lenteur wrote the ticket — €135 — stapled a sonnet to it, and kept Zoé for a second reading.'
/** story4: seconds to reach the van parked in the bike lane (soft: missing it only costs a haiku); ring radius (m) */
const S4_VAN_WAIT = 45
const S4_VAN_RADIUS = 14
/** story4: arrival radius at the annex where Zoé waits (m); no time limit */
const S4_ANNEX_RADIUS = 18
/** story5: Zoé's average speed over the race (world m/s). Top world speed is ~15.6; a couch rider averages 8–10, so 8.2 asks
 *  for a clean line through the checkpoints without being a lock (the ~3.4 km route: Zoé ~7 min). Tuned on a speed-1.0
 *  bike: slower bikes (the rusty Peugeot) scale her down so the race stays fair; faster ones do not speed her up. */
const ZOE_MPS = 8.2
/** story5: a hard ceiling so a lost player does not ride forever (s) */
const S5_TIME_LIMIT = 600
/** story5 night ride: Zoé's pace (m/s), how far she may get (m), the assumed route when unroutable (m) */
const S5_NIGHT_MPS = 5.5
const S5_NIGHT_GAP = 50
const S5_NIGHT_FALLBACK = 1800
/** story5 night ride: seconds before the first line; per-line gap clamp (s); assumed seconds a line shows */
const S5_TALK_FIRST = 5
const S5_TALK_GAP_MIN = 3
const S5_TALK_GAP_MAX = 14
const S5_LINE_S = 5
/** story5 night ride: Zoé's real pace for spacing the talk — the core slows follow targets (FOLLOW_SCALE 0.8) */
const S5_NIGHT_TALK_MPS = S5_NIGHT_MPS * 0.8
/** story5: once she stops, how long the conversation may run on before the last scene starts anyway (s) */
const S5_TALK_OVERRUN = 25

// ------------------------------------------------------------------------------------------------ places

/** a restaurant behind Opéra (Boulevard Haussmann side) that orders cheese with a straight face */
const RESTAURANT = { lat: 48.8728, lon: 2.3345 }
/** story3: the bench on the Quai François-Mitterrand, at the Pont des Arts */
const BENCH = { lat: 48.8588, lon: 2.3380 }
/** story4: Boulevard de Sébastopol north from Rivoli, then the red light, then Boulevard de Strasbourg */
const SEBASTO_A = [
  { lat: 48.8600, lon: 2.3490 }, // Sébasto just north of Rivoli
  { lat: 48.8630, lon: 2.3506 }, // Rue Rambuteau crossing
  { lat: 48.8663, lon: 2.3524 }, // Réaumur–Sébastopol
]
const VAN = { lat: 48.8681, lon: 2.3531 } // the delivery van in the bike lane, top of Sébasto
const RED_LIGHT = { lat: 48.8698, lon: 2.3540 } // Strasbourg-Saint-Denis
const SEBASTO_B = [
  { lat: 48.8728, lon: 2.3561 }, // Boulevard de Strasbourg
  { lat: 48.8750, lon: 2.3574 }, // Gare de l'Est
]
/** story4: the Brigade "annex" by Gare de l'Est, where Zoé's file (and Zoé) got moved */
const ANNEX = { lat: 48.8770, lon: 2.3600 }
/** story5: down the canal, round République, the Grands Boulevards to Bastille */
const RACE = [
  { lat: 48.8742, lon: 2.3672 }, // Quai de Jemmapes, north to the locks
  { lat: 48.8722, lon: 2.3641 }, // back down Quai de Valmy
  { lat: 48.8674, lon: 2.3637 }, // République
  { lat: 48.8636, lon: 2.3665 }, // Boulevard du Temple / Filles du Calvaire
  { lat: 48.8598, lon: 2.3678 }, // Boulevard Beaumarchais
  { lat: 48.8562, lon: 2.3688 }, // Beaumarchais, the home straight
  { lat: 48.8532, lon: 2.3692 }, // Bastille
]
/** story5 night ride: Bastille → Boulevard Henri-IV to the river → Quai des Célestins / Hôtel de Ville → Pont d'Arcole */
const NIGHT_A = { lat: 48.8508, lon: 2.3612 }
const NIGHT_B = { lat: 48.8557, lon: 2.3508 }

// ------------------------------------------------------------------------------------------------ helpers

/** the GTA-style chapter card */
function chapter(ctx: MissionCtx, title: string, sub: string): void {
  ctx.world.banner(title.toUpperCase(), sub, 4000)
}

/** a ride-mode line; the optional third item overrides the gap after it (s) */
type Chat = [Speaker, string, number?]

/**
 * Phone chatter while riding: lines one after another with gaps, in the background. Returns stop() and done; call
 * stop() when the step it accompanies ends (pass or fail) so no line plays after it.
 */
function chatterRun(ctx: MissionCtx, lines: Chat[], first = 8, gap = 10): { stop(): void; done: Promise<void> } {
  let live = true
  const done = (async () => {
    try {
      await ctx.wait(first)
      for (const [who, text, after] of lines) {
        if (!live) return
        await ctx.radio(who, text)
        if (!live) return
        await ctx.wait(after ?? gap)
      }
    } catch { /* the mission ended under us */ }
  })()
  return { stop: () => { live = false }, done }
}

/** run a step with chatter alongside it */
async function withChatter<T>(ctx: MissionCtx, lines: Chat[], step: () => Promise<T>, first?: number, gap?: number): Promise<T> {
  const c = chatterRun(ctx, lines, first, gap)
  try { return await step() } finally { c.stop() }
}

/** a soft step: wait for pred, or give up quietly after `seconds` (true if pred came true) */
async function maybe(ctx: MissionCtx, pred: () => boolean, seconds: number): Promise<boolean> {
  // (no timeLimit: that draws the mission's countdown on the HUD and marks the step as timed — a soft wait is neither)
  const t0 = ctx.world.time()
  await ctx.waitFor(() => pred() || ctx.world.time() - t0 >= seconds)
  return pred()
}

const flag = (ctx: MissionCtx, k: string) => ctx.state.flags[k]
const bikeSpeed = (ctx: MissionCtx) => BIKES.find((b) => b.id === ctx.state.bike)?.speed ?? 1
/** time limits stretch for bikes slower than 1.0 (the rusty Peugeot from story2's give-back branch); faster ones do not shrink them */
const slowStretch = (ctx: MissionCtx) => 1 / Math.max(0.5, Math.min(1, bikeSpeed(ctx)))
/** a story character riding beside JM (engine's ctx.companion, optional: it may not have landed yet) */
const companion = (ctx: MissionCtx, who: 'zoe' | null) => (ctx as MissionCtx & { companion?(w: string | null): void }).companion?.(who)
/** any bell from Bell-Nation counts (bell, bell-approval, marseillaise-bell) */
const hasBell = (ctx: MissionCtx) => ctx.state.items.some((i) => /bell/.test(i))
/** JM is (still) riding Zoé's fixie */
const onHerBike = (ctx: MissionCtx) => ctx.state.bike === ZOE_BIKE && flag(ctx, 'jm_kept_her_bike') === true

/** swap the core's generic "Too slow!" / "Out of time!" / "You lost …" for a line in the giver's voice */
async function orFail<T>(p: Promise<T>, reason: string, also?: RegExp): Promise<T> {
  try { return await p } catch (e) {
    if (e instanceof MissionFailed && (/too slow|out of time/i.test(e.message) || also?.test(e.message))) throw new MissionFailed(reason)
    throw e
  }
}

// ------------------------------------------------------------------------------------------------ 1

const story1: MissionDef = {
  id: 'story1',
  title: 'Welcome Back, Neveu',
  giver: 'gerard',
  kind: 'story',
  at: 'start',
  blurb: "Seven years in a Belgian gravel commune. Your uncle has missed you. Your uncle owes people money.",
  reward: { money: 150, respect: 5 },
  passText: 'Family reunited. Debt inherited. Line stolen.',
  async run(ctx) {
    chapter(ctx, 'Welcome Back, Neveu', 'Chapter One — Paris, again')
    await ctx.say('narrator', 'Gare du Nord. One bike. Zero euros. Calves like two loaves of pain de campagne.')
    await ctx.say('jm', 'Nobody came to meet me. Not even the pigeons. They remember the descent.')
    await ctx.radio('gerard', "📞 NEVEU! You're back! My little derailleur! Come to the shop! Bring nothing! Especially not lawyers!")

    ctx.objective('Ride to Gérard Pièces & Rêves, in the Marais.')
    const arrive = ctx.goTo('gerardShop', {
      label: 'Gérard Pièces & Rêves',
      radius: 15,
      ...(S1_TIME_LIMIT > 0 ? { timeLimit: S1_TIME_LIMIT } : {}),
    })
    let arrived = false
    void arrive.then(() => { arrived = true }, () => { /* awaited below */ })
    await maybe(ctx, () => arrived, S1_ZOE_AT)
    {
      // the meet: a freeze-frame, GTA character-intro style — seen, not named (Gérard names her). It plays even
      // if JM somehow reached the shop already (a cheat teleport): Gérard's first question is about her.
      ctx.world.banner(S1_ZOE_CARD[0], S1_ZOE_CARD[1], 4500)
      await ctx.say('narrator', 'Something comes through on the inside at twice your speed — pink bar tape, insulated bag, no brakes — and takes your line through the corner. Your line. The one you were using.')
      await ctx.say('stranger', "📢 the courier, already past: nice line, grandpa. i'll take it.")
      await ctx.say('jm', 'That was my line.')
      await ctx.say('stranger', '📢 the courier, over her shoulder: was.')
      await ctx.say('narrator', "She's gone before your freewheel stops ticking. A pigeon looks at you with something like pity.")
    }
    // first-ride tips, once per save, spaced out (a new player has the controls sheet on H, but nobody reads sheets)
    for (const [at, key, text] of S1_TIPS) {
      if (ctx.state.flags[`tip_${key}`]) continue
      void (async () => {
        if (await maybe(ctx, () => arrived, at)) return
        // not over a dialogue: wait for a clear moment (a tip shown under one is lost)
        if (!(await maybe(ctx, () => arrived || !ctx.ui.busy(), 30)) || arrived) return
        ctx.state.flags[`tip_${key}`] = true
        ctx.ui.toast(text, 6500)
      })().catch(() => { /* the mission ended first */ })
    }
    // the opening ride shows off the street (core/ambient.ts): a pigeon ambush early, a lost tourist late
    for (const [at, kind] of S1_STREET) {
      void (async () => {
        if (await maybe(ctx, () => arrived, at)) return
        ctx.street?.(kind)
      })().catch(() => { /* the mission ended first */ })
    }
    // once Gérard's calls run out, the opening teaches street food: a stand on the way (core/ambient.ts 'vendor')
    void (async () => {
      if (await maybe(ctx, () => arrived, S1_FOOD_AT)) return
      // the stand first: Gérard only mentions one that is really there
      if (!ctx.street?.('vendor')) return
      await ctx.radio('gerard', "📞 Neveu! You sound hungry. Your calves sound hungry. There is a stand on your way — slow down, say Gérard sent you. They will charge double. Out of respect.")
    })().catch(() => { /* the mission ended first */ })
    await withChatter(ctx, [
      ['jm', 'Seven years away. Paris still has the fastest rude people in Europe.'],
      ['gerard', "📞 Neveu, it's me again. Follow the GPS line. It knows Paris better than me. Everyone does."],
      ['jm', 'You called a minute ago.'],
      ['gerard', '📞 I know! I missed you! Also, if a woman asks, you have never heard of cheese.'],
      ['gerard', "📞 Are you close? Don't answer. Pedal. Pedal like the old days, before the… descent incident."],
      ['jm', 'It was a perfectly normal amount of smugness.'],
      ['gerard', '📞 The jury said "historic", neveu. HISTORIC.'],
    ], () => arrive, 4, 14)
    ctx.objective(null)

    const hug = await ctx.choose('gerard', 'NEVEU! *opens his arms like a man who has never once been told no*', [
      'Accept the hug. All of it.',
      'Offer a firm handshake. Professionally.',
    ])
    if (hug === 0) {
      ctx.state.flags.gerard_hug = 'endured'
      ctx.rel('gerard', 10)
      await ctx.say('narrator', 'The hug lasts four seconds. Then nine. A tourist photographs it. At twenty a pigeon lands on it.')
      await ctx.say('jm', 'Tonton. My ribs are carbon, not steel.')
    } else {
      ctx.state.flags.gerard_hug = 'escaped'
      await ctx.say('narrator', 'Gérard hugs the handshake. Then the arm. Then, eventually, the rest of JM. You cannot escape family.')
      await ctx.say('jm', "I tried. C'est la vie.")
    }

    await ctx.talk({
      start: 'shop',
      nodes: [
        { id: 'shop', who: 'gerard', text: 'Welcome to Gérard Pièces & Rêves! Parts and dreams! Mostly dreams. The parts are in a box marked "parts" that I lost.', next: 'seen' },
        {
          id: 'seen', who: 'gerard', text: 'Wait. You have the face. The face of a man whose line was stolen. Pink bar tape? A look like you were a parking fine?',
          choices: [
            { text: 'She took my line through the corner. Clean.', next: 'zoe', set: { jm_zoe_first: 'line' } },
            { text: "Who? I didn't notice anybody.", next: 'zoeWho', set: { jm_zoe_first: 'who' } },
          ],
        },
        { id: 'zoeWho', who: 'gerard', text: 'Your left ear is red. It went red at the 2016 Tour when the podium girl said bonjour. You noticed.', next: 'zoe' },
        { id: 'zoe', who: 'gerard', text: "That was Zoé Benali. La Fourche. Fastest courier in Paris. Don't. She'll eat you.", next: 'ship' },
        { id: 'ship', who: 'gerard', text: '…Unless? No. Don\'t. …UNLESS?? Her mother has a bike shop! I have a bike shop! It\'s practically a merger!', next: 'tonton' },
        { id: 'tonton', who: 'jm', text: 'Tonton.', next: 'phone' },
        { id: 'phone', who: 'gerard', text: 'Fine! Business! Your phone: press Tab. Everyone is in there — me, mostly. I will call. Constantly. It is my love language.', next: 'ask' },
        {
          id: 'ask', who: 'jm', text: 'And the shop is… doing well?',
          choices: [
            { text: 'How much do you owe, Tonton?', next: 'debt', set: { gerard_debt_ask: true } },
            { text: "Don't tell me. I can see the eviction notice.", next: 'notice' },
          ],
        },
        { id: 'debt', who: 'gerard', text: 'Owe? OWE? A small amount. A medium amount. To Madame Fromage. Who sells cheese. And other things. Mainly other things.', next: 'arc' },
        { id: 'notice', who: 'gerard', text: 'That is not an eviction notice, it is a "strongly worded invitation to leave". From Madame Fromage. She is lovely. She is terrifying.', next: 'arc' },
        {
          id: 'arc', who: 'gerard', text: "Twelve years you carried bottles for that Thibault. His rain jackets. His sulks. Up every mountain in France. One day, neveu, you'll ride for someone you CHOSE. And I'll cry. I'm crying now. Pre-emptively.",
          choices: [
            { text: "C'est la vie, Tonton.", next: 'vie', set: { jm_said_maybe: false } },
            { text: '…Maybe.', next: 'maybe', set: { jm_said_maybe: true }, rel: 3 },
          ],
        },
        { id: 'vie', who: 'gerard', text: '"C\'est la vie." Your mother said that too. Then she married a Belgian. Life is not a shrug, my little derailleur.', next: 'end' },
        { id: 'maybe', who: 'gerard', text: 'MAYBE! He said maybe! I am writing it on the wall! *writes MAYBE on the wall, next to the eviction notice*', next: 'end' },
        { id: 'end', who: 'gerard', text: 'But now you are here, and everything will be fine! Probably! Open the phone, show me you know how!', result: 'ok' },
      ],
    }, 'gerard')

    ctx.objective('Open your phone (Tab).')
    const opened = await maybe(ctx, () => ctx.ui.phoneOpen(), S1_PHONE_WAIT)
    ctx.objective(null)
    if (opened) await ctx.say('gerard', 'Look at him! A natural! Your contacts, your texts — and some codes I am not allowed to tell you about. Officially.')
    else await ctx.say('gerard', "Never mind, I'll just shout. I am very good at shouting. Ask the neighbours. Ask the police.")

    await ctx.say('jm', flag(ctx, 'gerard_debt_ask') ? 'A medium amount of cheese debt. Wonderful.' : 'An invitation to leave. From a cheese lady. Wonderful.')
    await ctx.say('gerard', "Here — a little welcome gift. It was going to be the rent. Now it's family! Go see Mamie Josette in Belleville. She'll teach you… a trade.")
    ctx.text('gerard', flag(ctx, 'jm_zoe_first') === 'who'
      ? 'neveu!!! so proud. dinner tonight? you pay? also your ear was SO red xx Tonton'
      : 'neveu!!! so proud. dinner tonight? you pay? also i looked her up. she has 4.9 stars on Deliveroo. just saying xx Tonton')
  },
}

// ------------------------------------------------------------------------------------------------ 2

const story2: MissionDef = {
  id: 'story2',
  title: 'Borrowing Is Not Stealing',
  giver: 'josette',
  kind: 'story',
  requires: ['story1'],
  at: 'josetteFlat',
  blurb: 'Mamie Josette, 82, retired. Officially. She has biscuits and a lesson in liberating bicycles.',
  reward: { money: 200, respect: 8 },
  passText: 'It is not stealing if Mamie says so. It is, apparently, a meet-cute.',
  async run(ctx) {
    chapter(ctx, 'Borrowing Is Not Stealing', 'Chapter Two — Belleville')
    await ctx.say('josette', "Jean-Michel! Look at those calves. You've been eating your vegetables. Sit, sit. Biscuit?")
    const biscuit = await ctx.choose('josette', "They're butter biscuits. Only one of them has a lock pick in it.", [
      'Eat one. Live dangerously.',
      "Politely decline. I'm on a diet of pure smugness.",
    ])
    if (biscuit === 0) {
      ctx.state.flags.josette_biscuit = true
      ctx.rel('josette', 8)
      await ctx.say('jm', '*crunch* …this one had the lock pick.')
      await ctx.say('josette', 'Ooh, lucky boy! Keep it. That one opened half of Pigalle in 1964.')
    } else {
      ctx.state.flags.josette_biscuit = false
      await ctx.say('josette', 'Suit yourself, dear. More for me. *eats the one with the lock pick without blinking*')
    }
    await ctx.say('josette', 'Now. See the fixie by the lamppost? Pink bar tape. No brakes. No lock. Nobody leaves a bike unlocked in Belleville unless they think no one alive is fast enough to catch them.')
    await ctx.say('jm', "So we're teaching them a lesson.")
    await ctx.say('josette', "We're BORROWING it. Walk up, press L, and don't look guilty. Guilt is what gets you caught. That, and the Segways.")

    const bikeAt = ctx.at('josetteFlat')
    const target: XZ = { x: bikeAt.x + S2_BIKE_OFFSET.x, z: bikeAt.z + S2_BIKE_OFFSET.z }
    const t0 = ctx.world.time()
    await orFail(ctx.stealBike({ at: target, bike: ZOE_BIKE, label: 'Steal the fixie with the pink bar tape (L next to it)', timeLimit: S2_STEAL_LIMIT }),
      'Too slow. Its owner came back from a delivery, looked at you, and rode it away. Mamie ate every biscuit out of disappointment.')
    const stoleIn = ctx.world.time() - t0
    ctx.setWanted(1)
    void ctx.radio('josette', stoleIn < 20
      ? '📞 Ooh, quick hands! But you looked over your shoulder. Twice. Amateurs look over their shoulder.'
      : "📞 Dear, I aged a year watching that. And I don't have many left. Now — the police. Lose them.")

    ctx.objective('Lose the Brigade Anti-Cycliste.')
    companion(ctx, 'zoe')   // she rides alongside on a Vélib' while they lose the Segway together
    const firstName = flag(ctx, 'jm_zoe_first') === 'line'
    await withChatter(ctx, [
      ['narrator', "A Vélib' comes out of a side street sideways. On it: the courier from the Gare du Nord corner. She looks at the bike. She looks at you.", 1],
      ['zoe', firstName ? "📢 you. corner-line guy. that's MY bike." : "📢 hey. HEY. that's my bike, grandpa.", 1],
      ['jm', "It's a loan.", 1],
      ['zoe', "📢 great. the segway thinks i'm with you now. we're a gang. congrats. left. LEFT.", 6],
      ['zoe', '📢 you ride like a man reading the terms and conditions.', 3],
      ['jm', "You ride like someone's chasing you."],
      ['zoe', "📢 someone IS chasing us. he's on a hoverboard. pedal."],
      ['josette', '📞 Dear, who is that girl shouting at you? …Pink tape. Oh. OH. Is that little Zoé Benali?'],
      ['josette', '📞 Her grandmother fixed every bike I stole in 1968. I may have pointed you at family. Lose the Segway anyway, darling.'],
      ['zoe', "📢 josette?? josette set you on MY bike? she taught me to pick a lock when i was nine. this city is a village."],
    ], () => ctx.loseHeat({ timeLimit: S2_HEAT_LIMIT }), 2, 8)
    ctx.objective(null)

    const total = ctx.world.time() - t0
    const grade = total < S2_GRADE_A ? 'A' : total < S2_GRADE_B ? 'B' : 'C'
    ctx.state.flags.josette_grade = grade

    // she catches up the moment the Segway gives up
    await ctx.say('narrator', "A courtyard off Rue de Belleville. She drops the Vélib' and plants herself in front of her own bike, arms folded.")
    const why = await ctx.choose('zoe', "ok. explain. in under ten words. you're old, so take eleven.", [
      'Mamie Josette said it was an orphan.',
      'I liked the bar tape.',
    ])
    if (why === 0) {
      await ctx.say('zoe', "josette. of course. she stole my first bmx back from the kid who stole it. she's basically my nan. a terrifying nan.")
    } else {
      ctx.rel('zoe', 2)
      await ctx.say('zoe', '…it IS good bar tape. i wrapped it myself. shut up.')
    }
    await ctx.say('zoe', grade === 'C'
      ? 'you lost them though. eventually. like watching a fridge escape.'
      : 'you lost them though. you took the rue des cascades descent like… fine. like a pro. annoying.')
    await ctx.say('jm', 'I was a pro.')
    await ctx.say('zoe', 'were.')
    const give = await ctx.choose('zoe', 'so. you giving me my bike back or what.', [
      "Give it back. It's yours.",
      'Josette says borrowing is not stealing.',
    ])
    if (give === 0) {
      ctx.state.flags.jm_kept_her_bike = false
      ctx.rel('zoe', 6)
      await ctx.say('zoe', '…huh.')
      await ctx.say('narrator', "She takes the handlebars. For a second she doesn't say anything rude. It's unsettling for both of you.")
      await ctx.say('zoe', "josette's rusty peugeot is round the corner. orphan since 2019. take that. it suits you. you're both vintage.")
      const me = ctx.world.pos()
      const p = ctx.world.randomStreetPoint(me, S2_PEUGEOT_MIN, S2_PEUGEOT_MAX) ?? { x: me.x + S2_PEUGEOT_MIN, z: me.z }
      await ctx.stealBike({ at: p, bike: 'rusty-peugeot', label: "Take Josette's rusty Peugeot (L next to it)", leaveOld: false })   // she rides off on her fixie
      ctx.setWanted(0)   // an orphan: nobody reports an orphan
      ctx.objective(null)
      await ctx.radio('jm', "C'est la vie.")
    } else {
      ctx.state.flags.jm_kept_her_bike = true
      ctx.rel('zoe', 2)
      await ctx.say('zoe', 'ok. a loan. with interest. ten percent a day, compounding, payable in respect.')
      await ctx.say('jm', "And you'll ride the Vélib'?")
      await ctx.say('zoe', "it's the city's. i'm a patriot. don't brake on my bike. it doesn't have any. like me.")
    }
    await ctx.say('narrator', "Down the street, a shopfront: BENALI CYCLES — RÉPARATIONS. The shutter is half down. She doesn't look at it. Then she does.")
    companion(ctx, null)
    await ctx.say('zoe', "don't follow me. i ride alone.")

    await ctx.radio('josette', grade === 'A'
      ? '📞 Oh, that was lovely. Like watching my late husband, God rest him, in the Vélodrome de Vincennes car park.'
      : grade === 'B'
        ? "📞 Not bad. A little sweaty. We'll work on the sweat. Sweat is evidence."
        : '📞 Well. You lost them in the end. So did the 1971 Tour lose Poulidor, and nobody remembers that either.')
    await ctx.radio('josette', "📞 Her mother Nadia and I go back. That shutter's been half down a month. Nadia says it's the hinge. It is not the hinge.")
    await ctx.radio('josette', ctx.state.flags.josette_biscuit
      ? "📞 Keep the lock pick, dear. And Brigitte Fromage wants to meet you. She always wants to meet the quick ones. She's met Zoé."
      : "📞 Next time, eat the biscuit. Brigitte Fromage is asking about you. She doesn't ask twice. Well. She asks once, with cheese.")
    if (flag(ctx, 'jm_kept_her_bike') === false) {
      await ctx.radio('gerard', "📞 Neveu! Josette says you're on the rusty Peugeot. Your OWN Peugeot is safe at my shop — swap any time at my garage, L by the door. That rusty thing is a museum piece. The museum doesn't want it either.")
    }
  },
}

// ------------------------------------------------------------------------------------------------ 3

const story3: MissionDef = {
  id: 'story3',
  title: 'The Cheese Run',
  giver: 'brigitte',
  kind: 'story',
  requires: ['story2'],
  at: 'fromagerie',
  blurb: 'Madame Fromage needs a very old, very fragile Époisses delivered across town. She has hired two couriers. Brake like a gentleman.',
  reward: { money: 450, respect: 12 },
  passText: 'Two cheeses, unbruised. Two couriers, partners. One bench.',
  async run(ctx) {
    chapter(ctx, 'The Cheese Run', 'Chapter Three — Saint-Germain')
    await ctx.say('brigitte', 'Monsieur Pédale. Your uncle speaks of you constantly. Usually while explaining why he cannot pay me.')
    await ctx.say('jm', 'He does that.')
    await ctx.say('brigitte', 'This is an Époisses. It is older than your career. It has outlived three of my associates. It is also, how do you say, extremely fragile.')
    await ctx.say('brigitte', "A chef behind the Opéra is waiting. Brake hard and you bruise it. Bruise it and I shall be… disappointed. Some men age like Comté, Monsieur. Others like milk.")
    await ctx.say('brigitte', 'I should mention: an identical Époisses left ten minutes ago with Mademoiselle Benali. I always hire two. Only one wheel in the cave becomes Grand Cru.')
    await ctx.say('jm', onHerBike(ctx) ? "Does she know I'm on her bike?" : 'She hates me.')
    await ctx.say('brigitte', 'She knows everything that happens on two wheels in this city. Except, I suspect, what to do about you.')
    const terms = await ctx.choose('brigitte', 'You will do this for me, of course.', [
      "Take it off my uncle's debt.",
      "My fee is two hundred. My calves don't work for free.",
    ])
    if (terms === 0) {
      ctx.state.flags.brigitte_terms = 'gerard'
      ctx.state.flags.gerard_debt_paid = 150
      ctx.rel('brigitte', 5)
      ctx.rel('gerard', 5)
      await ctx.say('brigitte', "Loyalty. How rare. Like a good Mont d'Or in July. Very well — a small slice off Gérard's account.")
    } else {
      ctx.state.flags.brigitte_terms = 'fee'
      ctx.rel('brigitte', -3)
      await ctx.say('brigitte', 'He negotiates. How… fresh. Fresh cheese, Monsieur, is also called "curd". Nobody fears curd. Fine. Your fee.')
    }

    const from = ctx.at('fromagerie')
    const to = ctx.at(RESTAURANT)
    const route = ctx.world.routeLength(from, to) ?? S3_FALLBACK_ROUTE
    const limit = Math.round((route / 1000) * S3_SECONDS_PER_KM * slowStretch(ctx))
    void ctx.radio('brigitte', '📞 The clock is on your little screen, Monsieur. The chef has a soufflé he cannot hold forever. Nor can I hold my temper.')   // the core stretches limits (TIME_SLACK), so no number here

    ctx.objective('Deliver the Époisses behind the Opéra. Do NOT brake hard.')
    const t0 = ctx.world.time()
    await withChatter(ctx, [
      ['zoe', "📱 voice note: heard you got the cheese job. same. brigitte does this. it's the hunger games but it smells of feet."],
      ['jm', "Shouldn't you be concentrating?"],
      ['zoe', "📱 voice note: i AM concentrating. on how slow you are. i can hear your freewheel ticking from here. it sounds lonely."],
      ['jm', "It's not lonely. It's confident."],
      ['zoe', "📱 voice note: that's what lonely people say."],
      ['brigitte', '📞 Monsieur Pédale. I can hear you braking from here. The cheese can hear it too.'],
      ['jm', "It's fine. It's cheese. It's been through worse."],
      ['brigitte', '📞 It has survived two Republics and a rail strike, Monsieur. It will not be through you.'],
      ['zoe', onHerBike(ctx)
        ? '📱 voice note: if you bruise that cheese on my bike, i will know. the bike will tell me. we talk.'
        : '📱 voice note: how is the peugeot. does it creak when you lie. it creaked when josette lied and she lies constantly.'],
      ['gerard', "📞 NEVEU! Brigitte says you're racing the Benali girl! For cheese! This is how your grandparents met! Except it was a herring!"],
      ['zoe', "📱 voice note: your uncle just called me to ask my intentions. i have no intentions. i have a cheese."],
      ['brigitte', ctx.state.flags.brigitte_terms === 'gerard'
        ? '📞 Your uncle called to thank me. Twice. Then asked for a loan. The rind of that man.'
        : '📞 Two hundred euros, Monsieur. For that price I expect the cheese to arrive happier than it left.'],
      ['jm', 'The cheese has never been happy. I can smell it.'],
    ], () => orFail(ctx.deliver({ pickup: 'fromagerie', dropoff: RESTAURANT, cargo: 'Époisses (very old)', fragile: S3_FRAGILE * bikeSpeed(ctx), timeLimit: limit }),
      'The soufflé fell. Zoé got there first, got paid, and sent you a photo of the chef hugging her. Madame Fromage has opened a file on you. It smells.'), 10, 12)
    ctx.objective(null)

    const jmFirst = ctx.world.time() - t0 < limit * S3_FIRST_SHARE
    ctx.state.flags.cheese_first = jmFirst ? 'jm' : 'zoe'
    await ctx.say('narrator', 'The chef opens the box. His eyes water. A waiter faints. "Magnifique," he whispers.')
    if (jmFirst) {
      await ctx.say('narrator', 'Forty seconds later Zoé skids in, sees you, and makes a noise like a kettle.')
      await ctx.say('zoe', 'you took rue de richelieu. NOBODY takes rue de richelieu. that is a psychopath move. …respect.')
    } else {
      await ctx.say('narrator', "Zoé is already on the restaurant's step, eating a crêpe she bought with her own time margin.")
      await ctx.say('zoe', "oh hi. i've been here so long i made a friend. the waiter. didier. he's sad. he's fainted now, but he was sad before.")
    }
    await ctx.say('brigitte', '📞 Two cheeses, unbruised. How tiresome. I shall pay you both — and from now on, you work together.')
    await ctx.say('zoe', 'together. like, together together. like a duo.')
    await ctx.say('brigitte', '📞 Like a duo, Mademoiselle. Some things, like Roquefort, need a cave and patience. I have both. Do try to have one.')
    await ctx.say('jm', 'Nobody said anything about—')
    await ctx.say('brigitte', '📞 Nobody needed to, Monsieur. Also: a Brigade inspector is asking about cyclists without bells. Do try not to be one.')

    // the bench by the Seine
    await ctx.say('zoe', "ok, partner. i need to sit somewhere that doesn't smell of époisses. which is nowhere. the river, then. try to keep up.")
    ctx.objective('Ride to the Seine with Zoé (Pont des Arts).')
    companion(ctx, 'zoe')
    await withChatter(ctx, [
      ['zoe', jmFirst ? "📱 voice note: don't get cocky. richelieu was a fluke. a psychopath fluke." : '📱 voice note: race you. not really. too full of crêpe.'],
      ['gerard', '📞 PARTNERS?! Neveu! I have made you a playlist! It is called "Partners"! It is four hours long!'],
      ['jm', "Tonton, we deliver cheese."],
      ['gerard', '📞 So did your grandparents! The herring, neveu! THE HERRING!'],
    ], () => ctx.goTo(BENCH, { radius: S3_BENCH_RADIUS, label: 'A bench by the Seine' }), 6, 10)
    ctx.objective(null)

    await ctx.talk({
      start: 'b0',
      nodes: [
        { id: 'b0', who: 'narrator', text: 'A bench on the quay. The Pont des Arts in front, the Louvre behind, two bikes against the parapet. Two couriers who smell of cheese. Paris pretends not to notice.', next: 'b1' },
        { id: 'b1', who: 'zoe', text: "brigitte thinks we're a cheese. like a two-cheese situation. a fondue.", next: 'b2' },
        {
          id: 'b2', who: 'narrator', text: 'Her phone buzzes on the bench between you. The screen says: PAX ✕. She turns it face down without looking at it.',
          choices: [
            { text: "Who's PAX?", next: 'b3ask', set: { zoe_pax_asked: true }, rel: -2 },
            { text: 'Say nothing. Look at the river.', next: 'b3quiet', set: { zoe_pax_asked: false }, rel: 3 },
          ],
        },
        { id: 'b3ask', who: 'zoe', text: 'nobody. a guy. a scooter guy. he likes my "metrics". drop it.', next: 'b4' },
        { id: 'b3quiet', who: 'zoe', text: '…thanks.', next: 'b3quiet2' },
        { id: 'b3quiet2', who: 'zoe', text: "that wasn't a thanks. that was a cough. a grateful cough.", next: 'b4' },
        {
          id: 'b4', who: 'zoe', text: "so why'd you stop. racing. and don't say smugness. everyone's smug on a descent. it's a descent.",
          choices: [
            { text: 'It was a historic amount of smugness.', next: 'joke', set: { zoe_bench_sincere: false } },
            { text: "I didn't stop. I just never won anything that was mine.", next: 'real', set: { zoe_bench_sincere: true }, rel: 8 },
          ],
        },
        { id: 'joke', who: 'zoe', text: "c'est la vie, right? you do that. you make a joke and then you close a little door. click.", next: 'joke2' },
        { id: 'joke2', who: 'jm', text: "C'est la vie.", next: 'joke3' },
        { id: 'joke3', who: 'zoe', text: 'click.', next: 'boat' },
        { id: 'real', who: 'jm', text: 'Twelve years carrying bottles for Thibault Vasseur. Every mountain. Every rain jacket. He has a statue in Roubaix. I have his old shoe covers.', next: 'real2' },
        { id: 'real2', who: 'zoe', text: '…yeah. i know that one.', next: 'real3' },
        {
          id: 'real3', who: 'zoe', text: "my mum's shop. benali cycles. i've been holding it up with one hand for two years. nobody's said thank you. not that i — whatever. forget it.",
          choices: [
            { text: "Your mum's lucky.", next: 'lucky', rel: 4 },
            { text: "I won't tell anyone.", next: 'secret', rel: 2 },
          ],
        },
        { id: 'lucky', who: 'zoe', text: "don't. ok. ok, you can say that once. that was the once.", next: 'boat' },
        { id: 'secret', who: 'zoe', text: "good. because if you do i'll tell everyone about the shoe covers.", next: 'boat' },
        { id: 'boat', who: 'narrator', text: 'A bateau-mouche slides by. Forty tourists photograph you. One waves. Zoé waves back with one finger. Not that one. Mostly.', next: 'b8' },
        {
          id: 'b8', who: 'zoe', text: "don't get attached, pédale. i ride alone.",
          choices: [
            { text: 'Me too.', next: 'alone' },
            { text: "Shame. You'd draft well behind me.", next: 'draft', rel: 2 },
          ],
        },
        { id: 'alone', who: 'zoe', text: "cool. so we're two people who ride alone. next to each other. on a bench. great system.", result: 'ok' },
        { id: 'draft', who: 'zoe', text: 'behind you? BEHIND you? ok. we are racing. not today. i smell of feet. but soon.', result: 'ok' },
      ],
    }, 'zoe')
    companion(ctx, null)
    ctx.text('zoe', flag(ctx, 'zoe_bench_sincere')
      ? 'the shoe covers thing stays between us. so does the other thing. deal'
      : 'click')
  },
}

// ------------------------------------------------------------------------------------------------ 4

const story4: MissionDef = {
  id: 'story4',
  title: 'Ring My Bell',
  giver: 'lenteur',
  kind: 'story',
  requires: ['story3'],
  at: 'commissariat',
  blurb: 'Inspecteur Lenteur has arrested Zoé. Her file is "this thick". He will trade her for a bike-lane inspection. And your ears.',
  reward: { money: 300, respect: 10 },
  passText: 'Bike lanes inspected. Partner sprung. Poetry endured.',
  async run(ctx) {
    chapter(ctx, 'Ring My Bell', 'Chapter Four — Île de la Cité')
    await ctx.say('lenteur', 'HALT, cyclist. Inspecteur Hugo Lenteur, Brigade Anti-Cycliste. I have detained your… associate.')
    await ctx.say('narrator', "Through the window: Zoé, in a plastic chair, feet on the desk, eating the Inspecteur's madeleines.")
    await ctx.say('lenteur', 'Zoé Benali. Pavement riding. Wrong-way riding. Riding "with attitude". Her file is THIS thick. *holds his hands apart like a man describing a fish*')
    await ctx.say('lenteur', '"Benali, Benali, the pavement\'s her lane / her file is so thick that it needs its own crane." …I have been working on that one for three years.')
    await ctx.say('jm', 'What do you want?')
    await ctx.say('lenteur', 'First. Show me your bell.')
    const hadBell = hasBell(ctx)
    if (!hadBell) {
      await ctx.say('jm', "I don't have a bell.")
      await ctx.say('lenteur', 'No bell. NO BELL. "A bike without a bell / is anarchy as well." I wrote that. Just now. Article R313-33.')
      const buy = await ctx.choose('lenteur', 'I can offer you a regulation bell. Forty euros. It is not a bribe. It is a "bell".', [
        `Buy the "regulation" bell (€${S4_BELL_PRICE})`,
        "I'll take my chances with anarchy.",
      ])
      if (buy === 0 && ctx.state.money >= S4_BELL_PRICE) {
        ctx.reward(-S4_BELL_PRICE, 0)
        ctx.state.items.push('bell')
        ctx.state.flags.lenteur_bell = 'bought'
        ctx.rel('lenteur', 5)
        await ctx.say('lenteur', 'Excellent. It goes "ding". Not "dong". A "dong" would be a separate infraction.')
      } else {
        ctx.state.flags.lenteur_bell = 'none'
        ctx.rel('lenteur', -5)
        await ctx.say('lenteur', buy === 0 ? 'You cannot afford a bell. Poverty AND anarchy. My notebook trembles.' : 'Anarchy. In MY arrondissement.')
      }
    } else {
      ctx.state.flags.lenteur_bell = 'had'
      await ctx.say('jm', '*ding*')
      await ctx.say('lenteur', '…You have a bell. *visibly deflates* I had a whole speech.')
      await ctx.say('lenteur', '"A bell, a bell, the man has a bell / and so my speech is… cancelled." It does not rhyme. I am rattled.')
    }
    const poem = await ctx.choose('lenteur', 'Here is the deal. You ride my bike-lane inspection on Sébastopol. Five points. I release Mademoiselle Benali. Also, I am a poet.', [
      'Your couplet was… actually moving.',
      'Can I just pay her fine?',
    ])
    ctx.state.flags.lenteur_poem = poem === 0
    if (poem === 0) {
      ctx.rel('lenteur', 10)
      await ctx.say('lenteur', '*dabs eye with a parking ticket* No one has ever said that. I shall recite more. Over the phone. While you ride.')
      await ctx.say('jm', 'I regret this already.')
    } else {
      await ctx.say('lenteur', 'Her fine is the GDP of a small Alpine nation and a reading of my collected works. Or. You. Ride.')
    }
    void ctx.radio('zoe', "📞 one phone call. i used it on you. don't make it weird.")

    // the limit follows the real street route (about 2.9 km), so a couch rider at ~7 m/s makes it with the stop
    let route = 0, prev = ctx.world.pos()
    for (const q of [...SEBASTO_A, VAN, RED_LIGHT, ...SEBASTO_B].map((p) => ctx.at(p))) {
      route += ctx.world.routeLength(prev, q) ?? Math.hypot(q.x - prev.x, q.z - prev.z) * 1.3
      prev = q
    }
    if (!(route > 0)) route = S4_FALLBACK_ROUTE
    const deadline = ctx.world.time() + Math.round((route / 1000) * S4_SECONDS_PER_KM * slowStretch(ctx)) + S4_SLACK
    const left = () => Math.max(1, deadline - ctx.world.time())

    ctx.objective('Bike-lane inspection: Boulevard de Sébastopol.')
    await withChatter(ctx, [
      ['lenteur', '📞 "The lane is green, the lane is wide / park in it and I\'ll tan your hide." …Metaphorically. Tickets only.'],
      ['jm', "That doesn't even scan."],
      ['jm', 'You had one phone call and you used it on me? Not your mum?'],
      ['zoe', "📞 and tell her i got arrested for riding with attitude? she'd ask why only attitude."],
      ['zoe', '📞 is he doing the poems. he did the poems at me for an hour. i confessed to things i didn\'t do. i confessed to the louvre pyramid.'],
      ['lenteur', '📞 "Signal left and signal right / or face my pen by day and night."'],
    ], () => orFail(ctx.checkpoints(SEBASTO_A, { timeLimit: left(), label: 'Inspection point' }), S4_LATE), 4, 9)

    // the van: ride up to it and JM rings (riding close is the ring)
    const belled = hasBell(ctx)
    void ctx.radio('lenteur', belled
      ? '📞 A delivery van, parked in the lane! Ride up and RING AT IT, Pédale. Ring with the fury of the Republic.'
      : '📞 A delivery van, parked in the lane! Ride up to it and… say "ding". With your mouth. You have no bell. Shameful.')
    ctx.objective(belled ? 'Ring at the van parked in the bike lane.' : 'Say "ding" at the van parked in the bike lane.')
    const van = ctx.at(VAN)
    const vanMark = ctx.beacon(VAN, '#ff4a3a')
    ctx.world.setWaypoint(van, 'Van in the bike lane 🚚')
    const rang = await maybe(ctx, () => Math.hypot(ctx.world.pos().x - van.x, ctx.world.pos().z - van.z) <= S4_VAN_RADIUS, Math.min(S4_VAN_WAIT, left()))
    vanMark.remove()
    ctx.world.setWaypoint(null)
    if (rang && belled) ctx.state.stats.bellsRung++
    void ctx.radio('lenteur', !rang
      ? '📞 You rode past the van. I am writing a haiku about your cowardice. It has seventeen syllables of disappointment.'
      : belled
        ? '📞 *ding* Glorious. The van did not move, but it FELT something.'
        : '📞 "Ding." …The driver laughed at you. I laughed at you. Mademoiselle Benali laughed so hard she choked on a madeleine.')

    ctx.objective('Red light at Strasbourg-Saint-Denis.')
    await orFail(ctx.goTo(RED_LIGHT, { radius: 18, timeLimit: left(), label: 'Red light 🔴' }), S4_LATE)
    void ctx.radio('lenteur', '📞 STOP. Even cyclists. ESPECIALLY cyclists. A full stop. Feet down. Three seconds. I am counting.')
    ctx.objective('Come to a FULL stop (↓, stop pedalling). 3 seconds.')
    let stillSince = -1
    await ctx.waitFor(() => {
      const t = ctx.world.time()
      if (ctx.world.speed() >= S4_STOP_SPEED) { stillSince = -1; return false }
      if (stillSince < 0) stillSince = t
      return t - stillSince >= S4_STOP_SECONDS
    }, { timeLimit: Math.min(S4_STOP_PATIENCE, left()), failText: 'You never stopped at the red light. Lenteur weeps into his notebook and keeps Zoé "for company".' })
    void ctx.radio('lenteur', '📞 …one… two… three. Green. *sniff* That was the most beautiful stop I have ever witnessed.')

    ctx.objective('Finish the inspection: Boulevard de Strasbourg.')
    await withChatter(ctx, [
      ['lenteur', ctx.state.flags.lenteur_poem
        ? '📞 For my greatest fan: "O helmet, O lane, O law so sweet / I\'d fine my mother on this street."'
        : '📞 You did not like my couplet. I have written another, specifically to punish you. It rhymes "Vélib\'" with "fine-elib".'],
      ['jm', 'Is that legal?'],
      ['gerard', "📞 NEVEU! They arrested your girlfriend? I've told the whole boulangerie! They've started a collection!"],
      ['jm', "She's not my—"],
      ['gerard', '📞 The collection is for a hat, neveu! For the wedding!'],
    ], () => orFail(ctx.checkpoints(SEBASTO_B, { timeLimit: left(), label: 'Inspection point' }), S4_LATE), 3, 6)
    ctx.objective(null)

    await ctx.radio('lenteur', '📞 Inspection complete. I shall file it under "favours owed". You owe me now, Pédale. That is how favours work.')
    await ctx.radio('jm', "That's not how favours work. Where's Zoé?")
    await ctx.radio('lenteur', "📞 Her file was too thick for the Île de la Cité. It has been moved to our annex at Gare de l'Est. So has she. Collect them both.")

    ctx.objective("Pick up Zoé at the Brigade annex.")
    await ctx.goTo(ANNEX, { radius: S4_ANNEX_RADIUS, label: "Brigade annex (Gare de l'Est)" })
    ctx.objective(null)

    await ctx.say('narrator', 'She is sitting on the annex steps. Two coffees beside her. One is very cold.')
    await ctx.say('zoe', "oh. you. i was about to leave. i was leaving. i've been leaving for forty minutes.")
    if (flag(ctx, 'zoe_bench_sincere')) {
      await ctx.say('zoe', 'you didn\'t tell anyone. about the shop. i checked. i asked josette. she said "tell what, dear" and gave me a biscuit with a lock pick in it.')
    } else if (flag(ctx, 'zoe_pax_asked')) {
      await ctx.say('zoe', "and before you ask, no, i didn't call the scooter guy. i called you. which is a downgrade. for the record.")
    }
    const coffee = await ctx.choose('zoe', "this one's yours. it's cold. i didn't wait. it just got cold near me.", [
      'Drink the cold coffee. All of it.',
      "You're welcome, by the way.",
      'Were you worried?',
    ])
    if (coffee === 0) {
      ctx.state.flags.zoe_coffee = 'drank'
      ctx.rel('zoe', 5)
      await ctx.say('narrator', 'It tastes like a Brigade annex. JM finishes it. Every drop. Without a single smug word.')
      await ctx.say('zoe', "…you didn't have to drink it. that was horrible. that was a nice thing to do. stop it.")
    } else if (coffee === 1) {
      ctx.state.flags.zoe_coffee = 'welcome'
      ctx.rel('zoe', -1)
      await ctx.say('zoe', 'welcome for what. i had a plan. it involved crying at lenteur until he wrote me a poem about it.')
    } else {
      ctx.state.flags.zoe_coffee = 'worried'
      ctx.rel('zoe', 3)
      await ctx.say('zoe', 'about you? no. about the inspection? no. about the madeleines running out? deeply.')
      await ctx.say('narrator', 'She looks at the street for a long second.')
      await ctx.say('zoe', 'a little.')
    }
    await ctx.say('zoe', 'ok. you rescued me. technically. on paper. that makes us uneven. i hate uneven.')
    await ctx.say('zoe', 'canal saint-martin. tomorrow. a real race, you and me. fork in the road, pédale. bring the calves.')
    void ctx.radio('lenteur', ctx.state.flags.lenteur_bell === 'none'
      ? '📞 And buy a bell. I will be watching. Slowly. My name means slowness. It is a warning.'
      : '📞 Ding, Pédale. Ding.')
  },
}

// ------------------------------------------------------------------------------------------------ 5

/** the night ride's conversation, in order (ride-mode lines) */
function nightLines(ctx: MissionCtx): Chat[] {
  const asked = flag(ctx, 'zoe_pax_asked') === true
  return [
    ['zoe', 'ok. cool-down pace. this is me going slow. savour it.'],
    ['jm', 'You never go slow.'],
    ['zoe', 'going slow is when stuff catches up with you.'],
    ['narrator', 'Her phone lights up in her jersey pocket. PAX ✕. She lets it ring out against her ribs.'],
    asked ? ['jm', 'The scooter guy again?'] : ['jm', "You're not getting that?"],
    asked ? ['zoe', 'the scooter guy again. ride, pédale.'] : ['zoe', "it's nobody. nobody calls a lot."],
    ['zoe', "why'd you come back. to paris. for real."],
    ['jm', "Tonton needed someone. I'm good at being somebody's somebody. Twelve years of practice."],
    ['zoe', 'did you ever want to win. like, you. for you.'],
    ['jm', 'Nobody ever asked.'],
    ['zoe', "i'm asking."],
    ['jm', "C'est la v—", 1],
    ['zoe', "don't. don't you dare c'est-la-vie me on a quay at sunset."],
    ['jm', '…Yes. Once. I wanted to win something that was mine.'],
    flag(ctx, 'zoe_bench_sincere')
      ? ['zoe', "you said that on the bench. i've been thinking about it. not a lot. a normal amount. a lot."]
      : ['zoe', "huh. first true thing you've said since gare du nord."],
    ['zoe', "the shutter at mum's shop is half down. a month now. she says half down is still half up."],
    ['jm', 'Your mother sounds right.'],
    ['zoe', "she is. it's unbearable. you'd like her. she'd hate you. then like you. that's the order it goes."],
    ['narrator', "Across the water, the bells of Notre-Dame start up. Neither of you says anything for a while. It isn't awkward. That's the strange part."],
  ]
}

const story5: MissionDef = {
  id: 'story5',
  title: 'Fork in the Road',
  giver: 'zoe',
  kind: 'story',
  requires: ['story4'],
  at: 'zoeSpot',
  blurb: 'La Fourche has challenged you. Canal to Bastille, then — apparently — a cool-down lap along the quays.',
  reward: { money: 400, respect: 15 },
  passText: 'Raced La Fourche. Rode beside her. Said something that was not "c\'est la vie".',
  async run(ctx) {
    chapter(ctx, 'Fork in the Road', 'Chapter Five — Canal Saint-Martin')
    await ctx.say('zoe', flag(ctx, 'zoe_coffee') === 'drank'
      ? "you came. i thought you'd still be in a toilet after that coffee."
      : 'you came. i had a bet with myself. i lost. i owe myself a crêpe.')
    if (onHerBike(ctx)) await ctx.say('zoe', "and you're racing me on MY bike. that's psychological warfare. i respect it. i hate it.")
    else if (ctx.state.bike === 'rusty-peugeot') await ctx.say('zoe', "on the rusty peugeot? brave. it's like racing a shopping trolley with a past.")
    await ctx.say('zoe', 'canal, république, bastille. loser buys the crêpes for a week. ok boomer-on-a-bike?')
    const taunt = await ctx.choose('zoe', 'unless you need a nap first.', [
      'These calves have climbed the Galibier. Twice. Smugly.',
      "C'est la vie. Let's ride.",
    ])
    if (taunt === 0) {
      ctx.state.flags.zoe_taunt = 'calves'
      await ctx.say('zoe', "ok so you talk about your calves unprompted. noted. that's going in the group chat.")
    } else {
      ctx.state.flags.zoe_taunt = 'cest-la-vie'
      ctx.rel('zoe', 3)
      await ctx.say('zoe', "there it is. the little door. click. ok that was kind of hard. don't tell anyone i said that.")
    }
    await ctx.say('narrator', '3… 2… 1…')

    ctx.objective('Race Zoé to Bastille!')
    const mps = ZOE_MPS * Math.min(1, bikeSpeed(ctx))
    const res = await withChatter(ctx, [
      ['zoe', '📱 voice note: lol are you pedalling or doing a podcast'],
      ['zoe', "📱 voice note: i've delivered three ramens since you started. one was to your uncle. he tipped in coupons."],
      ['jm', 'Stop sending voice notes while racing.'],
      ['zoe', "📱 voice note: i'm literally riding no-hands rn"],
      ['zoe', ctx.state.flags.zoe_taunt === 'calves'
        ? '📱 voice note: how are the calves. are they "smug" yet'
        : "📱 voice note: république roundabout is a vibe check. don't fail it"],
    ], () => orFail(ctx.checkpoints(RACE, { rival: { name: 'Zoé', mps }, timeLimit: S5_TIME_LIMIT, label: 'Race' }),
      'Zoé finished ages ago, went home, and posted your GPS trace. It looks like spaghetti.'), 8, 12)
    ctx.objective(null)

    const won = res.beatRival
    ctx.state.flags.zoe_race_won = won
    if (won) {
      ctx.rel('zoe', 15)
      ctx.reward(100, 5)
      await ctx.say('zoe', "…ok. ok. that was actually fast. are you on something. is it docteur dopage. it's fine if it is.")
      await ctx.say('jm', 'Pure calf.')
      await ctx.say('zoe', 'never say "pure calf" again. i owe you crêpes. i hate owing. fr though. respect.')
    } else {
      ctx.rel('zoe', 5)
      const sec = Math.round(res.seconds), t = `${Math.floor(sec / 60)}:${String(sec % 60).padStart(2, '0')}`
      await ctx.say('zoe', `${t}. i've seen faster at a pigeon funeral. crêpes. a week. starting now.`)
      await ctx.say('jm', "C'est la vie.")
      await ctx.say('zoe', "ok you're not totally washed. like 80% washed. i'll allow it.")
    }
    await ctx.say('kevin', "OH MY GOSH. Are you the married couple? From the bike thing? My ex-wife and I bickered EXACTLY like that! Kiss for the camera!")
    await ctx.say('zoe', "we're not married.")
    await ctx.say('jm', "We're not married.")
    await ctx.say('zoe', 'stop saying it at the same time as me.')

    // the night ride
    await ctx.say('zoe', "cool-down lap. the quays. slow. don't make it a thing.")
    await ctx.say('narrator', 'The sun drops behind the Louvre. The river turns the colour of a Kir Royale. For once, nobody is racing.')
    ctx.objective('Ride beside Zoé along the quays. Ease off — stay close.')
    const b = ctx.at('bastille'), na = ctx.at(NIGHT_A), nb = ctx.at(NIGHT_B)
    const len = (ctx.world.routeLength(b, na) ?? 0) + (ctx.world.routeLength(na, nb) ?? 0) || S5_NIGHT_FALLBACK
    const lines = nightLines(ctx)
    const gap = Math.min(S5_TALK_GAP_MAX, Math.max(S5_TALK_GAP_MIN, (len / S5_NIGHT_TALK_MPS - S5_TALK_FIRST) / lines.length - S5_LINE_S))
    const talk = chatterRun(ctx, lines, S5_TALK_FIRST, gap)
    const lost = "You drifted off. She rode on alone along the quay — which, she'd tell you, is how she likes it. (She was lying.)"
    try {
      await orFail(ctx.follow({ from: 'bastille', to: NIGHT_A, mps: S5_NIGHT_MPS, label: 'Zoé', maxGap: S5_NIGHT_GAP, minGap: 0 }), lost, /lost|spotted/i)
      await orFail(ctx.follow({ from: NIGHT_A, to: NIGHT_B, mps: S5_NIGHT_MPS, label: 'Zoé', maxGap: S5_NIGHT_GAP, minGap: 0 }), lost, /lost|spotted/i)
      ctx.objective(null)
      await Promise.race([talk.done, ctx.wait(S5_TALK_OVERRUN)])
    } finally { talk.stop() }

    await ctx.say('narrator', "Pont d'Arcole. The lamps come on along the quay one by one, like they rehearsed it.")
    await ctx.say('narrator', hasBell(ctx)
      ? 'Zoé leans across and rings your bell. Ding.'
      : 'You have no bell. Zoé leans across and rings her own, at you. Ding.')
    const said = await ctx.choose('zoe', "that's for — i don't know what that's for. it's a bell. it's for bells.", [
      "C'est… toi.",
      'Ring back. Ding.',
      "C'est la vie.",
    ])
    if (said === 0) {
      ctx.state.flags.zoe_night = 'toi'
      ctx.rel('zoe', 10)
      await ctx.say('narrator', 'For once in her life, La Fourche has no comeback. She looks at the river like it said something.')
      await ctx.say('zoe', "that was the worst line i've ever heard. say it again sometime. not now. sometime.")
    } else if (said === 1) {
      ctx.state.flags.zoe_night = 'bell'
      ctx.rel('zoe', 7)
      await ctx.say('jm', 'Ding.')
      await ctx.say('zoe', 'ding.')
      await ctx.say('zoe', 'ok we sound insane. ding.')
    } else {
      ctx.state.flags.zoe_night = 'vie'
      ctx.rel('zoe', 2)
      await ctx.say('zoe', 'liar.')
      await ctx.say('zoe', "one day i'm going to walk straight through that little door of yours, pédale. and you're going to let me.")
    }
    await ctx.say('zoe', 'same time tomorrow… partner.')
    await ctx.say('narrator', 'She says "partner" like she\'s trying it on. It fits. Neither of you mentions it.')

    ctx.text('gerard', flag(ctx, 'jm_said_maybe')
      ? 'NEVEU. a lady from the boulangerie saw you on the quay WITH ZOÉ. you said MAYBE to me. MAYBE IS HAPPENING. i have bought a hat'
      : 'NEVEU. a lady from the boulangerie saw you on the quay WITH ZOÉ. i have told the boulangerie. i have bought a hat. two hats')
    ctx.text('zoe', said === 0
      ? 'home. dont text back.  (text back)  also the scooter guy wants to meet "the duo". says he has a job. vibes are off'
      : said === 1
        ? 'ding  ...also the scooter guy wants to meet "the duo". both of us. says he has a job. vibes are off'
        : 'click. (still a liar)  also the scooter guy wants to meet "the duo". says he has a job. vibes are off')
  },
}

export const STORY_1: MissionDef[] = [story1, story2, story3, story4, story5]
