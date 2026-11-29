/**
 * GRAND THEFT BICYCLE — story missions 6–10 (docs/GTB.md, ACTS II–III): Disruption (ZOÉ), The Silent Treatment,
 * The Great Vélib' Heist (the betrayal), Critical Mass (opens as ZOÉ), Le Grand Finale (the tandem).
 * Missions 1–5 live in story1.ts.
 *
 * Flags read (defensive defaults): zoe_race_won, zoe_bench_sincere, jm_kept_her_bike, zoe_night, jm_said_maybe (story1–5); rel.zoe.
 * Flags set here: zoe_almost_told, zoe_pax_defiant, pax_bikes_returned (6) · mime_respect, jm_confronted + jm_confronted_zoe (7) ·
 * heist_style ('quiet' | 'style'), s8_kiss (8; 8–9 read jm_confronted OR the hub's jm_confronted_zoe) · jm_forgave, jm_forgave_now, jm_made_her_earn_it, cm_zoe_lead (9) · finale_argument, jm_rides_for,
 * ending ('benali_pedale' | 'bickering'), game_complete (10).
 */
import type { MissionDef, MissionCtx, LatLon, Place } from '../api.ts'
import { MissionFailed } from '../api.ts'
import { BIKES } from './bikes.ts'

// ------------------------------------------------------------------------------------------------ tunables

/**
 * Time limits are fitted to the real street distance: route metres / FAIR_PACE + FAIR_SLACK. A real rider averages
 * ~8–10 m/s world speed; FAIR_PACE is lower to leave room for traffic, wrong turns and cops.
 */
const FAIR_PACE = 6.5
const FAIR_SLACK = 45
/** when a route can't be measured: straight line × this */
const ROUTE_DETOUR = 1.35

/** Benali Cycles, Zoé's mother's shop (Belleville; not a places.ts id) */
const BENALI_CYCLES: LatLon = { lat: 48.8718, lon: 2.3808 }
/** rel.zoe at or above this: "Benali & Pédale" opens; below: still bickering, still together */
const ENDING_REL = 40

/** story6: the three rival bikes, all within a short ride of La Défense */
const S6_BIKES: { at: LatLon; bike: string; owner: string }[] = [
  { at: { lat: 48.8970, lon: 2.2550 }, bike: 'brompton', owner: 'a folding-bike accountant (Courbevoie)' },
  { at: { lat: 48.8846, lon: 2.2690 }, bike: 'carbon-pinarellooo', owner: 'a Neuilly dentist who calls it "she" (Neuilly)' },
  { at: { lat: 48.8790, lon: 2.2830 }, bike: 'fixie', owner: 'a DJ with no brakes and no regrets (Porte Maillot)' },
]
const S6_LOSE_HEAT_TIME = 180

/** story7: the documents (in clue order), the courier's route and the total time to find all three */
const S7_DOCS: { at: LatLon; found: string }[] = [
  { at: { lat: 48.8867, lon: 2.3431 }, found: "📄 1/3: an invoice. '1 city council, lightly used — €2,000,000.'" },
  { at: { lat: 48.8720, lon: 2.3316 }, found: "📄 2/3: a sticky note. 'vote YES or no free scooter minutes 🙂 — P.'" },
  { at: { lat: 48.8700, lon: 2.3245 }, found: "📄 3/3: the Trottinette.ai payroll. Line 14: 'BENALI, Z. — special projects.' JM reads it four times." },
]
const S7_DOC_TIME = 560
/** seconds a stage-direction clue shows before the plain objective replaces it */
const S7_CLUE_GRACE = 6
const S7_COURIER = { from: 'madeleine', to: 'parcMonceau', mps: 6.5, minGap: 15, maxGap: 120 }
/** metres up the street the courier starts from */
const S7_COURIER_HEAD_START = 45

/** story8: the Golden Vélib' dock by Concorde, the swap at Pont Neuf, then Brigitte's */
const S8_DOCK: LatLon = { lat: 48.8668, lon: 2.3230 }
const S8_SWAP: Place = 'pontNeuf'
const S8_STARS = { quiet: 3, style: 4 }
const S8_STYLE_BONUS = 500
const S8_ESCAPE_TIME = 360
/** the decoy leg (swap → fromagerie) gets this much extra slack: nobody is chasing now, it's just sad */
const S8_DECOY_SLACK = 90

/** story9: the Critical Mass route and how many riders join at each checkpoint (sums to 300) */
const S9_ROUTE = ['bastille', 'hotelDeVille', 'louvre', 'concorde', 'champs', 'etoile']
const S9_JOIN = [12, 30, 48, 60, 70, 80]
/** a parade is slow: the whole route's limit uses this pace */
const S9_PACE = 5
/** follower meshes actually drawn (each is a dozen meshes; the count on screen is narrative) */
const S9_VISIBLE_MAX = 36

/** story10: the race from the top of the Champs to the Hôtel de Ville */
const S10_ROUTE: string[] = ['champs', 'concorde', 'louvre', 'hotelDeVille']
/** PAX's fleet's average m/s along the route for a 1.0-speed bike: a rider at ~8.5 m/s wins by ~15% */
const S10_RIVAL_MPS = 7.4
/** the finale is ridden on Josette's tandem: PAX's pace is scaled by its speed so the margin stays the same */
const S10_BIKE = 'tandem'
const S10_BIKE_SPEED = BIKES.find(b => b.id === S10_BIKE)?.speed ?? 1

const wait = (ctx: MissionCtx, s: number) => ctx.wait(s)
/** the GTA-style chapter card (as story1.ts) */
const chapter = (ctx: MissionCtx, title: string, sub: string): void => ctx.world.banner(title.toUpperCase(), sub, 4000)
/** JM asked her about the payroll: by text in story7, or face to face at her hub (npcs.ts sets jm_confronted_zoe) */
const confrontedHer = (ctx: MissionCtx): boolean => ctx.state.flags.jm_confronted === true || ctx.state.flags.jm_confronted_zoe === true
const relZoe = (ctx: MissionCtx): number => ctx.state.rel.zoe ?? 0
/** a story character rides beside the player (null: alone); optional until the engine's ctx.companion lands */
const companion = (ctx: MissionCtx, who: 'zoe' | null): void =>
  (ctx as MissionCtx & { companion?(w: string | null): void }).companion?.(who)
/** background chatter: a timed sequence of ride-mode lines that dies quietly with the mission */
function chatter(ctx: MissionCtx, seq: [number, Parameters<MissionCtx['radio']>[0], string][]): void {
  void (async () => {
    for (const [after, who, text] of seq) { await wait(ctx, after); await ctx.radio(who, text) }
  })().catch(() => { /* ended */ })
}

/** ridden metres from the rider through `places` in order */
function routeMetres(ctx: MissionCtx, places: Place[]): number {
  let prev = ctx.world.pos(), len = 0
  for (const pl of places) {
    const q = ctx.at(pl)
    len += ctx.world.routeLength(prev, q) ?? Math.hypot(q.x - prev.x, q.z - prev.z) * ROUTE_DETOUR
    prev = q
  }
  return len
}
/** a fair time limit (s) from here through `places` */
const fairTime = (ctx: MissionCtx, places: Place[], pace = FAIR_PACE): number =>
  Math.round(routeMetres(ctx, places) / pace + FAIR_SLACK)

/** run a step; a timeout ('Too slow!' / 'Out of time!') fails with a funnier reason instead */
async function orFail<T>(p: Promise<T>, reason: string): Promise<T> {
  try { return await p } catch (e) {
    if (e instanceof MissionFailed && /too slow|out of time/i.test(e.message)) throw new MissionFailed(reason)
    throw e
  }
}

/** a stage-direction clue: say it, then after a grace period show the plain objective */
async function clue(ctx: MissionCtx, direction: string, plain: string, live: () => boolean = () => true): Promise<void> {
  if (!live()) return
  void ctx.radio('mime', direction)
  ctx.objective('Work out where the Mime means…')
  await wait(ctx, S7_CLUE_GRACE)
  if (live()) ctx.objective(plain)
}

/** ride to `place` (beacon + GPS) while `guard()` holds (it throws to fail) */
async function rideTo(ctx: MissionCtx, place: Place, label: string, guard: () => void, timeLimit?: number, failText?: string): Promise<void> {
  const p = ctx.at(place)
  const b = ctx.beacon(p)
  ctx.world.setWaypoint(p, label)
  try {
    await ctx.waitFor(() => { guard(); return Math.hypot(ctx.world.pos().x - p.x, ctx.world.pos().z - p.z) <= 12 },
      timeLimit ? { timeLimit, failText } : {})
  } finally { b.remove(); ctx.world.setWaypoint(null) }
}

// ------------------------------------------------------------------------------------------------ 6 (ZOÉ)

const story6: MissionDef = {
  id: 'story6',
  title: 'Disruption',
  giver: 'pax',
  kind: 'story',
  requires: ['story5'],
  at: 'paxHQ',
  lead: 'zoe',
  blurb: 'ZOÉ: a tech founder in a quarter-zip hires "the duo". JM handles the cops. Badly. By phone.',
  reward: { money: 900, respect: 20 },
  passText: 'Three bikes stolen. One secret kept. JM still thinks he was helpful.',
  async run(ctx) {
    chapter(ctx, 'Disruption', 'Chapter Six — La Défense · ZOÉ')
    await ctx.say('narrator', 'ZOÉ. The Trottinette.ai Campus. A lobby with a slide, a ball pit and no chairs. JM is "on comms".')
    await ctx.say('pax', "Zoé Benali. La Fourche. Pierre-Alexandre de Valmont — PAX. Don't shake my hand, I've disrupted handshakes.")
    await ctx.say('zoe', 'wasnt going to')
    await ctx.say('pax', "Love that. Low-latency. So: I hired 'the duo'. You ride, your boomer does crowd control. You're a 10x rider, Zoé. He's a… 0.5x. On a good day. With a tailwind.")
    await ctx.say('narrator', '📱 JM, on speaker: "I can hear you."')
    await ctx.say('zoe', ctx.state.flags.zoe_race_won === true
      ? 'the 0.5x beat me in a street race the other day. check ur math'
      : "he's slow. he's MY slow. careful")
    await ctx.say('pax', "Radical transparency, JM! Great culture fit. Okay: three rival bikes, right here in the west. R&D wants to know what makes people love them. So we can make that illegal. I mean — iterate.")
    const c = await ctx.choose('zoe', '(He is standing on a balance board. During a meeting. He is looking at you like a funding round.)', [
      'stop calling me 10x. it sounds like a skin cream',
      'just send the locations, pax',
    ])
    if (c === 0) {
      await ctx.say('pax', "Ha! See, that's founder energy. Come work for me. Equity, a hoodie, a nap pod shaped like a scooter.")
      await ctx.say('zoe', 'i would rather nap in the seine')
    } else {
      await ctx.say('pax', "Straight to deliverables. I'm putting you on a slide. Slide one, actually. JM's on slide forty. Under 'legacy'.")
    }

    void ctx.radio('jm', "Right. I distract the Brigade, you take the bikes. I have a plan. The plan is mostly my calves.")
    const distract: string[] = [
      "Update: I told a Segway cop he looked tired. He agreed. We talked for a while. He's going through a divorce. Ride faster.",
      "Update: I did a trackstand outside the commissariat to draw them off. They're filming it. One of them clapped. He's also calling it in.",
      "Update: the distraction worked too well. They know my name. They know YOUR name. Lenteur has a file. He's waving it. It's very thick.",
    ]
    for (let i = 0; i < S6_BIKES.length; i++) {
      const b = S6_BIKES[i]
      const stealing = orFail(ctx.stealBike({ at: b.at, bike: b.bike, label: `Steal rival bike ${i + 1}/3`, timeLimit: fairTime(ctx, [b.at]) }),
        `The bike's owner came back. ${i === 0 ? 'He folded it and left. Smugly.' : 'With a bigger lock.'}`)
      ctx.objective(`Steal rival bike ${i + 1}/3 — owned by ${b.owner}.`)
      if (i === 1) chatter(ctx, [[20, 'kevin', "Hey! Kevin! I just met your husband by the police station! He's doing a bike trick for the cops! You guys are SO cute!"]])
      await stealing
      // the script owns the heat here: one star per bike (stolen-bike heat would stack to 5★ and JM says "three")
      ctx.setWanted(i + 1)
      void ctx.radio('jm', distract[i])
      if (i === 0) chatter(ctx, [[6, 'pax', "Data point one acquired! I'm literally tearing up. It's the ring light."]])
      if (i === 2) chatter(ctx, [[7, 'lenteur', "La Fourche rides with Pédale's crew — / I've a thick file for him, and a thicker one for you!"]])
    }
    void ctx.radio('jm', 'Three stars. On you. That is… on me. Lose them, Zoé. I believe in you. From a café.')
    ctx.objective(null)
    await ctx.loseHeat({ timeLimit: S6_LOSE_HEAT_TIME })

    await ctx.radio('zoe', "lost them. no thanks to u")
    await ctx.radio('jm', "You're welcome.")
    chatter(ctx, [
      [4, 'josette', "Zoé, ma puce. Three in one afternoon, like me at twenty. Who's it for? ...Oh. Oh, that boy. Be careful, he keeps receipts."],
    ])
    await ctx.goTo('paxHQ', { label: 'the Trottinette.ai Campus' })
    await ctx.say('narrator', 'Two interns in matching vests collect the bikes. They call it "last-mile logistics". JM has hung up to "get a croissant for morale".')

    await ctx.say('pax', "Zoé. Walk with me. Well — scoot with me. Just us. No boomer.")
    await ctx.say('pax', "The Bicycle Prohibition Act. The council signs it at the Hôtel de Ville. Then: scooters. Only scooters. Forever. And your mum's little shop in Belleville? Benali Cycles?")
    await ctx.say('zoe', '…leave her out of it')
    await ctx.say('pax', "I'd love to! But the bridge loan, Zoé. Forty grand at 'friendly' interest, and I'm so friendly. Miss a payment and I own a bike shop. I'd make it a scooter dock. Poetic, right?")
    const d = await ctx.choose('zoe', '(Through the glass wall, the three bikes are being fed into a machine labelled "COMPOST".)', [
      "i'll pay you. every cent. just don't touch the shop",
      "touch that shop and i will put a fork in every wheel you own",
    ])
    ctx.state.flags.zoe_pax_defiant = d === 1
    await ctx.say('pax', d === 0
      ? "That's the spirit! And hey — there might be a way to clear it all at once. One big delivery. I'll be in touch. Don't tell JM, it'll only confuse his calves."
      : "Ooh, threats! Love the passion. Very Series A. There might be a way to clear it all at once, though. One big delivery. Don't tell JM. Seriously. NDA vibes.")
    const r = await ctx.choose('zoe', '(The COMPOST machine is warming up.)', [
      'Liberate the bikes on the way out. (−€400 of the fee.)',
      'Take the money. The shop needs it.',
    ])
    if (r === 0) {
      ctx.state.flags.pax_bikes_returned = true
      ctx.reward(-400, 10)
      await ctx.say('zoe', "these go back to their owners. they love them. disrupt that")
    } else {
      await ctx.say('zoe', '*takes the envelope. counts it twice. it is not enough. it is never enough.*')
    }

    await ctx.say('narrator', '📱 JM calling.')
    await ctx.say('jm', "I got you a croissant. The good kind. How did it go with the quarter-zip?")
    const t = await ctx.choose('zoe', '(You could tell him. Right now. About the loan, the shop, Maman.)', [
      'fine. boring. eat my croissant and i end you',
      'jm… can i tell you something? …never mind. it\'s nothing',
    ])
    if (t === 1) {
      ctx.state.flags.zoe_almost_told = true
      ctx.rel('zoe', 5)
      await ctx.say('jm', "Zoé. It's never nothing when you say 'never mind'. Whenever you want. I'm good at waiting. Seven years in a commune.")
      await ctx.say('zoe', 'ok. thanks. … save me the croissant')
    } else {
      await ctx.say('jm', "Liar. You sound like me. C'est la vie.")
      await ctx.say('zoe', "don't. that's ur line, not mine")
    }
    ctx.text('gerard', 'Neveu! Zoé says you were "adequate" on the phone today. From her that is a sonnet. Also the scooter man wants to ban BICYCLES?? Come to the shop, both of you 😢')
  },
}

// ------------------------------------------------------------------------------------------------ 7

const story7: MissionDef = {
  id: 'story7',
  title: 'The Silent Treatment',
  giver: 'mime',
  kind: 'story',
  requires: ['story6'],
  at: 'mimeCorner',
  blurb: 'The Mime knows something. The Mime will not say what. The Mime will act it out.',
  reward: { money: 700, respect: 20 },
  passText: 'Proof of bribery! Obtained without a single word. And one name JM wishes he hadn\'t read.',
  async run(ctx) {
    chapter(ctx, 'The Silent Treatment', 'Chapter Seven — Montmartre')
    await ctx.say('mime', '*is trapped in an invisible box. Notices JM. Points urgently at the box\'s invisible label: "INFORMATION".*')
    await ctx.say('jm', 'Bonjour to you too.')
    await ctx.say('mime', '*mimes a man in a quarter-zip handing over a fat envelope. Mimes counting money. Mimes a scooter. Mimes a sad bicycle.*')
    await ctx.say('jm', 'PAX bribed the council.')
    await ctx.say('mime', '*nods so hard his beret falls off. Then mimes a girl on a bike. Mimes a fork. Mimes… a question mark. Looks away.*')
    await ctx.say('jm', '…Zoé? What about Zoé?')
    await ctx.say('mime', '*mimes a zipper on his lips. Mimes it being a very sad zipper.*')
    const c = await ctx.choose('jm', '(The Mime waits, eyebrows high.)', [
      'Try to mime back. Badly.',
      'Just tell me where the papers are, man.',
    ])
    if (c === 0) {
      ctx.state.flags.mime_respect = true
      ctx.rel('mime', 15)
      await ctx.say('jm', '*mimes a box. It is a triangle.*')
      await ctx.say('mime', '*wipes away a single tear. Applauds without sound. Mimes "you are a natural."*')
    } else {
      ctx.rel('mime', -5)
      await ctx.say('mime', '*mimes being deeply offended. Mimes writing a strongly worded letter. Mimes not sending it.*')
    }
    await ctx.say('mime', '*holds up three fingers. Mimes three pieces of paper blowing away across the city.*')
    await ctx.say('jm', 'Three documents. Across Paris. Against the clock. C\'est la vie.')

    // three clues, three documents, one shared clock
    const clues: [string, string][] = [
      ['*climbs an enormous invisible staircase. Gasps at the top. Mimes a big white meringue.*', 'Document 1: the steps of Sacré-Cœur.'],
      ['*pirouettes. Pulls on invisible ballet slippers. Points up at a golden roof full of phantoms.*', 'Document 2: the Opéra Garnier.'],
      ['*becomes a Greek temple. Columns everywhere. Mimes buying a very expensive macaron.*', 'Document 3: La Madeleine.'],
    ]
    const deadline = ctx.world.time() + S7_DOC_TIME
    for (let i = 0; i < S7_DOCS.length; i++) {
      let hunting = true
      const going = orFail(ctx.goTo(S7_DOCS[i].at, { label: `Document ${i + 1}/3`, timeLimit: Math.max(1, deadline - ctx.world.time()) }),
        'The documents blew into the Seine. A duck is now very well informed.')
      void clue(ctx, clues[i][0], clues[i][1], () => hunting).catch(() => { /* ended */ })
      if (i === 0) chatter(ctx, [[8, 'kevin', "Hey buddy! Kevin! Is the big white church 'Sacker Core'? Also where's your wife? The fast one? With the fork? Tell her Kevin says hi!"]])
      if (i === 1) chatter(ctx, [
        [6, 'zoe', "heard u r doing a scavenger hunt for a mime. thats the most millennial thing ive ever heard"],
        [4, 'zoe', "also. tonight. quays. if ur not busy being old"],
        [3, 'jm', 'I am always busy being old. I will make time.'],
      ])
      try { await going } finally { hunting = false }
      ctx.world.note(S7_DOCS[i].found)
    }
    ctx.objective(null)
    await ctx.say('jm', '*reads it again.* "BENALI, Z. — special projects." …There are a lot of Benalis in Paris. There is one who rides like that.')
    await ctx.goTo(S7_COURIER.from, { label: 'La Madeleine', radius: 25 })

    await ctx.say('mime', '*appears from behind a lamppost. Points down the street: a man on a Trottinette.ai scooter, a briefcase marked "NOT BRIBES".*')
    await ctx.say('mime', '*mimes following. Mimes being invisible. Mimes NOT being too close. Mimes NOT being too far. Mimes sweating.*')
    await ctx.say('jm', 'Not too close, not too far. Like family. Like… whatever we are.')
    chatter(ctx, [
      [15, 'josette', "Tailing someone, chéri? Never in his mirror. Pretend you're looking at pigeons. Nobody suspects a man looking at pigeons."],
      [30, 'gerard', 'Neveu! The Mime phoned me. Well. He breathed heavily. I think he says you are doing great! And that you look sad? Are you sad? Come for soup.'],
    ])
    // the courier sets off a little way up the street, so the tail starts inside the safe band
    const cFrom = ctx.at(S7_COURIER.from), cTo = ctx.at(S7_COURIER.to)
    const cPath = ctx.world.routePath(cFrom, cTo, 2)
    const headStart = cPath?.[Math.min(cPath.length - 1, Math.round(S7_COURIER_HEAD_START / 2))] ?? cFrom
    const tailing = ctx.follow({ ...S7_COURIER, from: headStart, label: 'the PAX courier' })
    ctx.objective(`Tail the PAX courier: stay ${S7_COURIER.minGap}–${S7_COURIER.maxGap} m behind.`)
    await tailing

    await ctx.say('narrator', 'Parc Monceau. The courier hands the briefcase to a councillor wearing a Trottinette.ai lanyard. Everyone pretends this is normal.')
    await ctx.say('mime', '*mimes taking a photo. Mimes it being the best photo ever taken. Mimes framing it. Then points at JM\'s pocket — at the payroll page. Raises an eyebrow.*')
    const t = await ctx.choose('jm', '(Your phone. Her name at the top of your texts. A heart emoji she sent "ironically".)', [
      'Text her: "saw ur name on PAX\'s payroll. want to tell me something?"',
      'Say nothing. Fold the page. Trust her.',
    ])
    ctx.state.flags.jm_confronted = t === 0
    ctx.state.flags.jm_confronted_zoe = t === 0
    if (t === 0) {
      ctx.rel('zoe', 5)
      await ctx.say('narrator', '…typing… stops. …typing… stops. …typing…')
      ctx.text('zoe', "its not what u think. i'll tell u everything after the heist. please. just ride with me one more time")
      await ctx.say('jm', '"One more time." She writes like a getaway driver. C\'est la vie.')
    } else {
      await ctx.say('jm', "Seven years in a commune taught me one thing: everyone has a page they don't want read. I'll wait.")
      await ctx.say('mime', '*mimes a man putting a heavy stone in his pocket. Mimes it getting heavier with every step.*')
      ctx.text('zoe', 'still on for the quays tonight? dont make it weird. (it will be nice)')
    }
    ctx.text('brigitte', 'Monsieur Pédale. A little mouse tells me you are at war with a scooter. Come to the fromagerie. Bring La Fourche. Bring an appetite and no questions.')
  },
}

// ------------------------------------------------------------------------------------------------ 8

const story8: MissionDef = {
  id: 'story8',
  title: "The Great Vélib' Heist",
  giver: 'brigitte',
  kind: 'story',
  requires: ['story7'],
  at: 'fromagerie',
  blurb: "One golden Vélib'. One 'secure' dock. Two old ladies with opinions. Two riders with secrets.",
  reward: { money: 2000, respect: 30 },
  passText: 'The heist worked. That was the problem.',
  async run(ctx) {
    const confronted = confrontedHer(ctx)
    chapter(ctx, "The Great Vélib' Heist", 'Chapter Eight — Concorde')
    await ctx.say('brigitte', 'Monsieur Pédale. Mademoiselle Benali. Sit. Have a Mimolette. It is twenty-four months old, like my patience.')
    await ctx.say('brigitte', "There is a Vélib' painted in gold leaf, kept in a 'secure' dock by Concorde for the Mayor's photographs. Whoever rides it, Paris follows.")
    await ctx.say('zoe', 'and whoever sells it never has to work again')
    await ctx.say('brigitte', 'Nobody is selling anything, child. A bicycle in a display dock is like a Brie in a fridge: a tragedy. We rescue it.')
    await ctx.say('narrator', '📱 Incoming call: Mamie Josette.')
    await ctx.say('josette', "Brigitte, darling, are you corrupting my children? Lovely. JM, the dock's lock is a '74 Abus. I opened one with a hairpin at Woodstock. Zoé, ma puce, you'll be the second bike. Biscuit?")
    if (confronted) await ctx.say('zoe', '*quietly, not looking at you* after tonight. i promise. everything')
    const plan = await ctx.choose('jm', '(Two legends stare at you. One over the phone. Zoé is staring at the Mimolette.)', [
      "Josette's way: quiet. In at dusk, out before anyone notices.",
      "Brigitte's way: with style. Bright lights, big exit, maximum legend.",
    ])
    const quiet = plan === 0
    ctx.state.flags.heist_style = quiet ? 'quiet' : 'style'
    if (quiet) {
      ctx.rel('josette', 10)
      await ctx.say('josette', "Good boy. Quiet like a cat in slippers. And if it goes wrong — it won't — say you're from the gas company.")
      await ctx.say('brigitte', 'Quiet. How… Emmental. Full of holes, but it will do.')
    } else {
      ctx.rel('brigitte', 10)
      await ctx.say('brigitte', 'Magnifique. A heist without style is a raclette without cheese: a sad potato.')
      await ctx.say('josette', 'Style gets you four stars, chéri. In 1968 I had five, and a tambourine. Do be careful.')
      await ctx.say('brigitte', `Do it beautifully and there is €${S8_STYLE_BONUS} more. Call it a cheese course.`)
    }
    await ctx.say('zoe', "plan: u grab it, i ride ur peugeot as second bike. we lose the cops together, then pont neuf: we swap, u lead whatever's left of the brigade away, i bring the gold to brigitte. decoy 101")
    await ctx.say('jm', 'Gold bike. Golden calves. It\'s destiny.')
    await ctx.say('brigitte', '*watching the two of you* Hm. Love, like Roquefort, needs a cave and patience. Go, before it gets warm.')

    companion(ctx, 'zoe')
    void ctx.radio('kevin', "JM! Kevin! I'm at the 'Plaza de la Con-cord'! There's a GOLD bike here! Is this your anniversary present for your wife? Taking a selfie with it.")
    await orFail(ctx.stealBike({ at: S8_DOCK, bike: 'golden-velib', label: "Steal the Golden Vélib' from its dock", timeLimit: fairTime(ctx, [S8_DOCK]) }),
      "The Mayor finished his photo shoot and rode the Golden Vélib' home. Badly.")
    if (quiet) {
      void ctx.radio('josette', "Smooth, chéri. Nobody noticed. Oh. Except that American. He's waving. And shouting your name. Pedal.")
      ctx.setWanted(S8_STARS.quiet)
    } else {
      void ctx.radio('brigitte', 'Fireworks? Monsieur Pédale, you lit fireworks. I adore you. Now: run like a melting Saint-Marcellin.')
      ctx.setWanted(S8_STARS.style)
    }
    chatter(ctx, [
      [3, 'lenteur', "The golden steed, the Mayor's delight, / stolen by a smug man in Lycra tight! — ALL UNITS!"],
      [12, 'zoe', "ur on the news. 'man in lycra steals sun'. iconic. paint shop in montparnasse, just saying"],
      [10, 'zoe', "jm. whatever happens tonight. the quays were real. ok? that part was real"],
      [4, 'jm', 'Why does that sound like a goodbye?'],
      [3, 'zoe', 'ride, old man'],
    ])
    ctx.objective("Lose the Brigade Anti-Cycliste — stay on the Golden Vélib'.")
    // the escape and the ride to the swap only count on the gold bike (swap it for a parked one and it's gone)
    const onGold = (): void => {
      if (ctx.state.bike !== 'golden-velib') throw new MissionFailed("You ditched the Golden Vélib'. Brigitte will never forgive you. She will, however, remember.")
    }
    await ctx.waitFor(() => { onGold(); return ctx.state.stars <= 0 }, { timeLimit: S8_ESCAPE_TIME, failText: 'They boxed you in at a red light. Ticket, and a very long form.' })

    void ctx.radio('gerard', "NEVEU! THE GOLDEN VÉLIB'?! I am crying into a croissant. Don't scratch it, I can't afford the paint!")
    ctx.objective("Ride the Golden Vélib' to Pont Neuf for the swap.")
    await rideTo(ctx, S8_SWAP, 'Pont Neuf — the swap', onGold, fairTime(ctx, [S8_SWAP]), "Too slow. The Brigade regrouped on the Pont Neuf. Zoé shrugged, peeled off, and so did the plan.")
    ctx.objective(null)

    await ctx.say('narrator', "Pont Neuf, under a lamp. Zoé pulls up beside you on JM's old Peugeot. She polished it before the job. She never polishes anything.")
    await ctx.say('zoe', ctx.state.flags.jm_kept_her_bike === true
      ? "brought ur peugeot. figured i owed u a bike, since u kept mine"
      : "brought ur peugeot. it smells like regret and chain oil. like u")
    await ctx.say('jm', 'You polished it.')
    await ctx.say('zoe', "don't")
    const k = await ctx.choose('jm', '(The Seine. The lamp. The gold bike ticking as it cools. She is very close.)', [
      'Kiss her. (It is a heist. It is also… yes.)',
      'A fist bump. Professional. You are professionals.',
    ])
    ctx.state.flags.s8_kiss = k === 0
    if (k === 0) {
      ctx.rel('zoe', 10)
      await ctx.say('narrator', 'She kisses back. For a second, nobody in Paris is stealing anything.')
      await ctx.say('zoe', '…ok. ok. go. before i say something stupid')
    } else {
      await ctx.say('zoe', '*bumps your fist. holds it a beat too long.* professionals. sure')
    }
    await ctx.say('zoe', "swap. take ur peugeot, i take the gold. see u at brigitte's")
    companion(ctx, null)

    ctx.objective(null)
    await ctx.stealBike({ at: S8_SWAP, bike: 'jm-peugeot', label: 'Take back your old Peugeot (the swap)', leaveOld: false })   // she rides off on the gold
    await ctx.say('narrator', "She's already on the gold bike. She looks back once. Then she's gone, the wrong way, west.")
    await ctx.say('jm', '…Brigitte is south.')

    // the decoy leg: the gold bike is hers now; taking it back breaks the plan (and leaves it far behind to fade)
    const onDecoy = (): void => {
      if (ctx.state.bike === 'golden-velib') throw new MissionFailed("You grabbed the gold bike back. Zoé's plan is ruined — and you'll never know what it was.")
    }
    ctx.objective("Ride to Brigitte's fromagerie.")
    await rideTo(ctx, 'fromagerie', 'Fromagerie Brigitte', onDecoy, fairTime(ctx, ['fromagerie']) + S8_DECOY_SLACK,
      'Brigitte closed for the night. The cheese, like hope, does not wait.')
    ctx.objective(null)

    await ctx.say('brigitte', 'Monsieur Pédale. You are alone.')
    await ctx.say('narrator', 'They wait. A Camembert ripens audibly. Nobody comes.')
    ctx.text('pax', "Delivery received, 10x! 🛴✨ Debt: cleared. Golden Vélib': mascot. JM: thanks for the logistics, buddy 👍")
    ctx.text('zoe', "im sorry. i had to. its my mums shop. im so sorry jm")
    await ctx.say('narrator', '📱 Two texts. One with a photo: PAX, his teeth, and the Golden Vélib\'. Zoé is not in the photo. Zoé is never in the photo.')
    await ctx.say('jm', confronted
      ? '"After tonight." She did tell me. I just didn\'t want to read it.'
      : 'I saw her name on that payroll. And I said nothing. I wanted to be the one person who didn\'t ask.')
    await ctx.say('jm', "C'est la vie.")
    await ctx.say('brigitte', 'No, Monsieur. It is not. "C\'est la vie" is what men say instead of crying. Sit. Eat something old and strong.')
    await ctx.say('brigitte', 'Some cheeses you cannot rush and cannot keep. And some… come back to you, a little bitter, much better. I am paying you anyway. Heartbreak is expensive.')
    if (!quiet) ctx.reward(S8_STYLE_BONUS)

    ctx.objective('Ride home to Gérard\'s.')
    chatter(ctx, [
      [8, 'narrator', '📱 Tonton Gérard calling.'],
      [1, 'gerard', 'Neveu. Brigitte phoned. I heard.'],
      [4, 'gerard', "I'm not going to ask you for anything. Not money. Not the boulangerie. Nothing."],
      [5, 'gerard', '…I left the light on. There is soup. It is bad soup. Come home, my little derailleur.'],
      [20, 'narrator', 'The radio plays something slow. Nobody rings a bell. Paris, for once, lets JM ride in peace.'],
    ])
    await ctx.goTo('gerardShop', { label: "Gérard's shop" })
    ctx.objective(null)
    await ctx.say('narrator', 'Gérard Pièces & Rêves. The light is on. The soup is, as promised, bad. Gérard says nothing at all, which is the kindest thing he has ever said.')
  },
}

// ------------------------------------------------------------------------------------------------ 9 (ZOÉ → JM)

const story9: MissionDef = {
  id: 'story9',
  title: 'Critical Mass',
  giver: 'zoe',
  kind: 'story',
  requires: ['story8'],
  at: 'republique',
  lead: 'zoe',
  blurb: "ZOÉ: the debt is cleared. So why does it feel like this? Then: every cyclist in Paris.",
  reward: { money: 1200, respect: 40 },
  passText: 'Three hundred riders at the Arc. Two at the front. Paris remembers it has wheels.',
  async run(ctx) {
    const confronted = confrontedHer(ctx)
    chapter(ctx, 'Critical Mass', 'Chapter Nine — République · ZOÉ')
    const kissed = ctx.state.flags.s8_kiss === true
    await ctx.say('narrator', 'ZOÉ. République, the morning after. PAX glides up on a scooter shaped like a swan.')
    await ctx.say('pax', "La Fourche! My 10x! Debt: cleared, as promised. Quick update on the shop, though. Nothing personal — just strategy.")
    await ctx.say('pax', "The lease on Benali Cycles was part of the collateral, and the Act passes tomorrow, so… scooter dock! Forty bays! And the Golden Vélib' leads the signing parade. Mascot of the Bicycle Prohibition Act. Wearing a sash.")
    await ctx.say('zoe', 'you said if i brought it you\'d leave the shop alone')
    await ctx.say('pax', "I said I'd clear the DEBT. Read the T&Cs. They're in a QR code. On the scooter. Which you'd need to rent.")
    const c = await ctx.choose('zoe', '(He is waiting for you to cry. He has a ring light ready.)', [
      '(say nothing. ride.)',
      "you're a 0.5x human, pax",
    ])
    if (c === 1) await ctx.say('pax', "Ouch. I'll put that on a slide. 'Learnings.'")
    else await ctx.say('narrator', 'She rides. PAX keeps pitching to the space where she was.')

    ctx.objective('Ride to Benali Cycles, Belleville.')
    chatter(ctx, [
      [4, 'narrator', "▶ Playlist: do not open. Track 1: a voice memo, 2009. Maman: 'Zoé, the chain is tight. You can ride now. Go on. I've got you.'"],
      [14, 'narrator', '▶ Track 2: 34 seconds of JM humming the Tour de France theme on the quays. Off-key. She never deleted it.'],
      [14, 'narrator', '▶ Track 3: silence. She skips it. It keeps playing anyway.'],
    ])
    await ctx.goTo(BENALI_CYCLES, { label: 'Benali Cycles', radius: 20 })
    ctx.objective(null)
    await ctx.say('narrator', 'Benali Cycles. The shutter is down. A Trottinette.ai sticker on it: "COMING SOON: FREEDOM (€29.99/MONTH)".')
    await ctx.say('narrator', "A note taped under it, in Maman's handwriting: 'Zoé — at tante Leïla's. Not your fault. Never was. The key is where it always is. ♥'")
    await ctx.say('zoe', 'i did it alone. i always do it alone. and look. *types* i messed up. *deletes it* *types it again* *sends*')

    // the hand-over: the rest of the chapter is JM's
    ctx.setLead?.('jm')
    ctx.world.teleport(ctx.at('gerardShop'))
    ctx.text('zoe', 'i messed up')
    ctx.world.banner('MEANWHILE — JM', "Gérard's shop. The bad soup, day two.", 3500)
    await ctx.say('gerard', "Neveu. Your phone buzzed. I didn't look. …I looked. It's her. And she's outside. She's been outside for twenty minutes. On foot. Holding a croissant.")
    const f = await ctx.choose('jm', '(Through the window: Zoé, by the door, not knocking. The croissant is the good kind.)', [
      'Forgive her. Open the door now.',
      'Make her earn it. Let her say it all, first.',
    ])
    ctx.state.flags.jm_forgave = f === 0
    ctx.state.flags.jm_forgave_now = f === 0
    ctx.state.flags.jm_made_her_earn_it = f === 1
    if (f === 0) {
      ctx.rel('zoe', 15)
      await ctx.say('jm', "Get in. You're letting the soup out.")
      await ctx.say('zoe', "…u don't even want to know why")
      await ctx.say('jm', "I want to know. I just don't need to, to open a door.")
      if (ctx.state.flags.zoe_night === 'vie') await ctx.say('zoe', "told u i'd walk through that little door one day. didn't think u'd hold it open")
    } else {
      ctx.rel('zoe', -5)
      await ctx.say('jm', 'Say it. All of it. Then we see.')
    }
    await ctx.say('zoe', "pax lent maman forty grand to keep the shop open. i signed. then the payments. then the 'one big delivery'. i thought if i cleared it she'd be safe. he's shutting it anyway")
    if (!confronted) {
      await ctx.say('jm', 'I saw your name on his payroll. Before the heist.')
      await ctx.say('zoe', "…u knew? and u still rode with me? u still came to the quays?")
      await ctx.say('jm', 'I was a domestique for twelve years. I know what it is to work for someone you hate.')
      ctx.rel('zoe', 10)
    } else {
      await ctx.say('zoe', 'u gave me the chance to tell u. i didn\'t take it. i\'m bad at this. at people. at u')
    }
    await ctx.say('zoe', kissed ? "and the bridge wasn't part of the plan. that was just. me. that part was real" : "the quays were real. i keep saying that because it's the only thing i'm sure of")
    if (ctx.state.flags.zoe_bench_sincere === true) await ctx.say('jm', 'On that bench by the Seine you told me one true thing. I knew there were more. I just had to wait for the right bench.')
    if (f === 1) {
      await ctx.say('zoe', "so here's me earning it: his signing parade is tomorrow. so today we don't steal the gold back. we take the street back. critical mass. every bike in paris. you and me at the front")
      ctx.rel('zoe', 10)
      await ctx.say('jm', "…That is a good plan. I hate how good that plan is. Okay. Ride beside me.")
    } else {
      await ctx.say('zoe', "ok. so. critical mass. every bike in paris. you and me at the front. we take the street back")
    }
    ctx.state.flags.cm_zoe_lead = true
    companion(ctx, 'zoe')
    // the comic relief rides along instead of holding up the start
    chatter(ctx, [
      [3, 'gerard', '*was behind a rack of inner tubes the whole time* I MADE POSTERS, neveu. *full sob* I made them yesterday. I knew. I always know.'],
      [6, 'kevin', "GUYS! Kevin! You had a FIGHT? My parents fight! Forty years married! THIS IS SO COOL! Meet you at the Bastard— the Basteel?"],
      [2, 'jm', 'Kevin, we are not married.'],
      [2, 'kevin', "That's exactly what my dad says!"],
    ])
    ctx.objective('Lead Critical Mass with Zoé: Bastille → Hôtel de Ville → Louvre → Concorde → Champs → Arc.')
    let joined = 0, drawn = 0
    const limitAt = ctx.world.time() + fairTime(ctx, S9_ROUTE, S9_PACE)
    const lines: [Parameters<MissionCtx['radio']>[0], string][] = [
      ['zoe', "bastille. twelve bikes. half of them are kevin's cousins. it counts"],
      ['gerard', '*sniff* Forty-two riders, neveu. FORTY-TWO. And the two of you at the front. I am crying onto the sandwiches. They are fine. They are wet.'],
      ['kevin', "Passing the Loo-vray! Fun fact: the Mona Lisa is actually in Italy. Also fun fact: JM and Zoé are holding hands at a red light! LIVE!"],
      ['zoe', relZoe(ctx) >= ENDING_REL ? "concorde. 150 bikes. jm. thank u. for the door. (dont screenshot this)" : "concorde. 150 bikes. ur doing fine. for someone born before wifi"],
      ['brigitte', 'The Champs, Monsieur, Mademoiselle. A fondue: everything melting together, and it only works if nobody lets go.'],
      ['gerard', 'THE ARC! Three hundred riders! The boulangerie is giving free baguettes! I am weeping into one!'],
    ]
    for (let i = 0; i < S9_ROUTE.length; i++) {
      await orFail(ctx.checkpoints([S9_ROUTE[i]], { timeLimit: Math.max(1, limitAt - ctx.world.time()), label: `Critical Mass ${i + 1}/${S9_ROUTE.length}` }),
        'The parade got bored and went for apéro. Critical Mass became Critical Apéro.')
      joined += S9_JOIN[i]
      const add = Math.min(S9_VISIBLE_MAX - drawn, Math.ceil(S9_JOIN[i] * S9_VISIBLE_MAX / 300))
      if (add > 0) { ctx.followers(add); drawn += add }
      ctx.world.note(`+${S9_JOIN[i]} riders join the parade (${joined})`)
      const said = ctx.radio(lines[i][0], lines[i][1])
      if (i === S9_ROUTE.length - 1) await said   // the arrival line plays out before the Arc scene
      if (i === 2) chatter(ctx, [[10, 'lenteur', 'So many bicycles, so many bells — / is that legal? I must check. Oh. It… is. Hell.']])
    }

    await ctx.say('narrator', 'Three hundred cyclists ring their bells under the Arc de Triomphe. A pigeon faints.')
    await ctx.say('zoe', ctx.state.flags.zoe_race_won === false
      ? "i still beat u in that race. u still owe me crêpes. but this? i didn't do this alone. first time ever. weird. good weird"
      : "u beat me in that race and now u won the city. i still owe u crêpes. i hate how much i like u right now. no. i just like u")
    await ctx.say('jm', 'Tomorrow, the Hôtel de Ville. PAX. The Act.')
    await ctx.say('zoe', 'together')
    await ctx.say('jm', 'Together. …I have never said that word on a bike before.')
    companion(ctx, null)
    ctx.text('pax', "Cute parade, guys. Very analog. Tomorrow 9am the Act gets signed. 200 scooters say you'll be late. Zoé, offer's still open 🛴🛴🛴")
    ctx.text('josette', "Come by the Arc at dawn, my darlings. I have something built for two. No, not that. A bicycle. Honestly.")
  },
}

// ------------------------------------------------------------------------------------------------ 10

const story10: MissionDef = {
  id: 'story10',
  title: 'Le Grand Finale',
  giver: 'pax',
  kind: 'story',
  requires: ['story9'],
  at: 'etoile',
  blurb: "PAX, 200 scooters, one signature. One tandem, two riders. Race to the Hôtel de Ville.",
  reward: { money: 2000, respect: 40 },
  passText: 'Paris keeps its bicycles. Completion: 99%. (It was always going to be 99%.)',
  async run(ctx) {
    chapter(ctx, 'Le Grand Finale', 'Chapter Ten — Étoile')
    await ctx.say('josette', "My darlings. Île Saint-Louis, 1968: a minister's golden tandem, me, and a girl called Yamina Benali. The gold went to Pigalle. I kept the frame.")
    await ctx.say('zoe', "…my grandmother's tandem. you kept it for fifty-eight years?")
    await ctx.say('josette', 'Under a tarpaulin and three husbands. It wants two riders, poussin. It always did.')
    await ctx.say('zoe', 'i steer')
    await ctx.say('jm', 'Darling, I always steer.')
    await ctx.say('zoe', 'not anymore')
    await ctx.say('josette', "*sits down on a bollard, rather suddenly* …That's what she said. Word for word.")
    await ctx.say('jm', "Then I'm the engine. I was an engine my whole career. First time I got to pick the rider.")
    await ctx.say('zoe', "don't make me cry before a race. get on")
    ctx.objective(null)
    await ctx.stealBike({ at: 'etoile', bike: S10_BIKE, label: "Borrow Josette's tandem" })
    ctx.setWanted(0)
    await ctx.say('josette', "Not stolen if I'm standing here, chéri. Bring her back with both of you on it. The tandem too.")

    await ctx.say('pax', "JM! Zoé! Big day! At nine, the council signs, and Paris goes scooter-only. I'm doing a keynote about it. On a scooter. Zoé — last call. Come back. 10x. Equity. A hoodie with your name on it.")
    await ctx.say('zoe', "he's a 0.5x. i'm a 10x. together that's 5x. still more than u, pax. do the math")
    await ctx.say('pax', "That's… not how multipliers wor— okay, let's race. Me and two hundred venture-backed units. Winner signs history.")
    await ctx.say('jm', "C'est la vie. For you.")

    ctx.objective('Beat PAX & 200 Trottinettes to the Hôtel de Ville — on the tandem.')
    chatter(ctx, [
      [8, 'kevin', "Go JM and Zoé! I'm at the Concorde with a sign! It says 'JUST MARRIED'! It's the only sign the shop had left!"],
      [12, 'zoe', 'left here. LEFT. ok. i steered, u pedalled, it worked. teamwork. never repeat that'],
      [14, 'josette', 'Chéri, I put a biscuit in every scooter charging port on the Rivoli. Old trick. Pedal.'],
      [20, 'brigitte', 'Monsieur, Mademoiselle. If you lose, I will name a cheese after you both. A very runny one. For two.'],
    ])
    const lost = 'PAX arrived first and signed the Act with a QR code. Paris is now a subscription.'
    // the clock is PAX's arrival: when it runs out he is already signing. His pace scales with the tandem's speed.
    const rivalMps = S10_RIVAL_MPS * S10_BIKE_SPEED
    const paxEta = routeMetres(ctx, S10_ROUTE) / rivalMps
    const race = await orFail(ctx.checkpoints(S10_ROUTE, {
      timeLimit: Math.ceil(paxEta) + 1,
      rival: { name: 'PAX', mps: rivalMps },
      label: 'Race to the Hôtel de Ville',
    }), lost)
    if (!race.beatRival) throw new MissionFailed(lost)
    if (paxEta - race.seconds < 20) await ctx.say('zoe', 'ok that was WAY too close. my heart rate is higher than ur age')

    await ctx.say('narrator', "The Hôtel de Ville. The council at a long table. A pen. A very shiny contract. On a plinth, the Golden Vélib', wearing a sash: MASCOT. PAX skids in behind you, scooter beeping.")
    await ctx.say('pax', "Councillors! Bicycles are legacy tech. Scooters are the future. Also, the scooters are why your bonuses arrived early. Disregard that.")
    const a = await ctx.choose('jm', '(The council looks at you both. You are sweating. Zoé squeezes your hand once, under the table.)', [
      'Show them the Mime\'s photo of the briefcase. "NOT BRIBES."',
      'Point outside: three hundred cyclists, ringing their bells.',
      'Let Zoé tell them about Benali Cycles.',
    ])
    ctx.state.flags.finale_argument = ['photo', 'crowd', 'shop'][a]
    if (a === 0) {
      await ctx.say('jm', 'This briefcase says "NOT BRIBES". Written in Comic Sans. Your lanyard says Trottinette.ai.')
      await ctx.say('pax', "That's… a brand-awareness initiative.")
    } else if (a === 1) {
      await ctx.say('jm', 'Listen. That is Paris. It has bells. Lenteur says a bike without a bell is anarchy. These are three hundred bells.')
      await ctx.say('lenteur', '*from the back* It is true. The bell is law. The bells are… many. And La Fourche, whose file is so thick — / I now close. Mostly. It was all a bit quick.')
    } else {
      ctx.rel('zoe', 5)
      await ctx.say('zoe', "my mum fixed bikes in belleville for thirty years. kids learned to ride outside her door. he lent her money so he could take the door. that's the future he's selling. no thanks")
      await ctx.say('pax', "That's a very… human use case. Hard to scale.")
    }
    const b = await ctx.choose('pax', "JM. Buddy. Think about synergy. Join me. Chief Calf Officer. Equity. And I'll keep her mum's shop open. All you have to do is ride for me.", [
      "I rode for other people my whole life. Today I choose. I ride for her.",
      "I ride for Paris. (Zoé is part of Paris. The best part. Don't tell her.)",
    ])
    ctx.state.flags.jm_rides_for = b === 0 ? 'zoe' : 'paris'
    ctx.rel('zoe', b === 0 ? 15 : 10)
    await ctx.say('jm', b === 0
      ? 'Twelve years a domestique. Every watt for someone else\'s yellow jersey. Not once did I choose who. I choose now. Her.'
      : 'I ride for Paris. For Gérard\'s shop, for Josette, for the kid outside Benali Cycles who hasn\'t learned yet. …And her. Mostly her.')
    await ctx.say('zoe', b === 0 ? '…ok. ok. i heard u. don\'t make me cry in a government building' : 'i heard that "don\'t tell her" bit. u said it out loud. idiot. …mine, though')
    await ctx.say('mime', '*steps out from behind a curtain. The whole room turns. He takes a breath. For the first time in his life, he speaks.*')
    await ctx.say('mime', 'Vélo.')
    await ctx.say('narrator', 'Silence. A councillor drops his pen. Outside, two hundred scooters chime at once — "BATTERY LOW" — and fall asleep in the street, one by one.')
    await ctx.say('pax', "No, no, no — it's fine, it's a feature! Scheduled downtime! Mindfulness mode! ...Does anyone have a bike I could borrow?")
    await ctx.say('jm', 'You could steal one. I know a girl.')
    await ctx.say('narrator', "The Bicycle Prohibition Act is torn up. Every Trottinette.ai contract is voided for bribery — including one 'bridge loan' on a bike shop in Belleville. PAX leaves on foot, pitching the idea of walking to nobody.")
    await ctx.say('brigitte', "*collecting the Golden Vélib' from its plinth* A Comté takes eighteen months, Monsieur. You two took ten missions. Both worth it.")

    const ending = relZoe(ctx) >= ENDING_REL ? 'benali_pedale' : 'bickering'
    ctx.state.flags.ending = ending
    if (ending === 'benali_pedale') {
      await ctx.say('narrator', 'Three weeks later. Belleville. The shutter goes up on a new sign, painted by Josette (badly) and Kevin (worse): BENALI & PÉDALE — CYCLES.')
      await ctx.say('zoe', "my name's first. it's alphabetical. and i'm faster")
      if (ctx.state.flags.zoe_night === 'toi') {
        await ctx.say('jm', "C'est… toi.")
        await ctx.say('zoe', "u said it again. on the quay i said sometime. ok. this is sometime. come here, old man")
      } else {
        await ctx.say('jm', "C'est la vie.")
        await ctx.say('zoe', "…yeah. it is. come here, old man")
      }
    } else {
      await ctx.say('narrator', 'Three weeks later. The quays at dusk. Two riders, side by side, arguing about the line through the next corner.')
      await ctx.say('zoe', "u took that corner like a wardrobe on wheels")
      await ctx.say('jm', 'You took it like a fork in a toaster. C\'est la vie.')
      await ctx.say('zoe', "…yeah. it is. same time tomorrow?")
      await ctx.say('jm', 'Same time tomorrow.')
    }

    ctx.state.flags.game_complete = true
    // credits
    await ctx.ui.splash('custom', 'GRAND THEFT BICYCLE', 'a love story about not stealing cars')
    const credits = [
      'Starring JEAN-MICHEL "JM" PÉDALE and his calves (as themselves)',
      "and ZOÉ 'LA FOURCHE' BENALI — stunt riding, roasting, the heart of it",
      'Tonton Gérard — Pièces & Rêves (still open, technically); soup (do not)',
      'Madame Brigitte Fromage — cheese consultant, crime, romance',
      'Mamie Josette — lock-picking, biscuits, one golden tandem (stripped, 1968; lent, today)',
      'Inspecteur Hugo Lenteur — poetry (unfortunately)',
      'Kevin from Ohio — navigation (do not), officiant (unlicensed)',
      'Docteur Dopage — legal department (legal-ish)',
      'Le Mime — dialogue',
      'PAX — played by a scooter with a hoodie',
      'Benali Cycles, Belleville — still open',
      'No bicycles were harmed. Several were borrowed. Two people were found.',
    ]
    for (const line of credits) await ctx.ui.line({ who: { name: 'CREDITS', colour: '#ffd400', emoji: '🎬' }, text: line, mode: 'ride', ms: 2600 })

    if (ctx.state.flags.jm_said_maybe === true && ctx.state.flags.jm_rides_for === 'zoe') ctx.text('gerard', 'Neveu. The first day you said MAYBE. Today you said HER. In front of the council! I have bought a second hat.')
    ctx.text('gerard', "Neveu!!! Zoé!!! BOTH OF YOU. Boulangerie. Now. I am paying! (Zoé, can you lend me €4? Neveu never has €4.)")
    ctx.world.note('Completion: 99%. The last 1% is in another castle. Or a boulangerie.')
    void ctx.radio('narrator', "100% completion requires finding the last golden croissant. There is no last golden croissant. C'est la vie.")
  },
}

export const STORY_2: MissionDef[] = [story6, story7, story8, story9, story10]
