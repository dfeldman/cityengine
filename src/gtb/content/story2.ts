/**
 * GRAND THEFT BICYCLE — story missions 6–10 (docs/GTB.md): PAX's pitch, the Mime's clues, the Golden Vélib',
 * Critical Mass and Le Grand Finale. Missions 1–5 live in story1.ts.
 *
 * Flags read: zoe_race_won (story5). Flags set here: pax_flattered, pax_bikes_returned, mime_respect,
 * heist_style ('quiet' | 'style'), cm_zoe_lead, finale_argument, game_complete.
 */
import type { MissionDef, MissionCtx, LatLon, Place } from '../api.ts'
import { MissionFailed } from '../api.ts'

// ------------------------------------------------------------------------------------------------ tunables

/**
 * Time limits are fitted to the real street distance: route metres / FAIR_PACE + FAIR_SLACK. A real rider averages
 * ~8–10 m/s world speed; FAIR_PACE is lower to leave room for traffic, wrong turns and cops.
 */
const FAIR_PACE = 6.5
const FAIR_SLACK = 45
/** when a route can't be measured: straight line × this */
const ROUTE_DETOUR = 1.35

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
  { at: { lat: 48.8700, lon: 2.3245 }, found: '📄 3/3: minutes of a meeting held on scooters. Nobody heard a word. Motion carried.' },
]
const S7_DOC_TIME = 560
/** seconds a stage-direction clue shows before the plain objective replaces it */
const S7_CLUE_GRACE = 6
const S7_COURIER = { from: 'madeleine', to: 'parcMonceau', mps: 6.5, minGap: 15, maxGap: 120 }
/** metres up the street the courier starts from */
const S7_COURIER_HEAD_START = 45

/** story8: the Golden Vélib' dock by Concorde */
const S8_DOCK: LatLon = { lat: 48.8668, lon: 2.3230 }
const S8_STARS = { quiet: 3, style: 4 }
const S8_STYLE_BONUS = 500
const S8_ESCAPE_TIME = 360

/** story9: the Critical Mass route and how many riders join at each checkpoint (sums to 300) */
const S9_ROUTE = ['bastille', 'hotelDeVille', 'louvre', 'concorde', 'champs', 'etoile']
const S9_JOIN = [12, 30, 48, 60, 70, 80]
/** a parade is slow: the whole route's limit uses this pace */
const S9_PACE = 5
/** follower meshes actually drawn (each is a dozen meshes; the count on screen is narrative) */
const S9_VISIBLE_MAX = 36

/** story10: the race from the top of the Champs to the Hôtel de Ville */
const S10_ROUTE: string[] = ['champs', 'concorde', 'louvre', 'hotelDeVille']
/** PAX's fleet's average m/s along the route: a rider at ~8.5 m/s wins by ~15% */
const S10_RIVAL_MPS = 7.4

const wait = (ctx: MissionCtx, s: number) => ctx.wait(s)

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

// ------------------------------------------------------------------------------------------------ 6

const story6: MissionDef = {
  id: 'story6',
  title: 'Disruption',
  giver: 'pax',
  kind: 'story',
  requires: ['story5'],
  at: 'paxHQ',
  blurb: 'A tech founder in a quarter-zip wants three bikes "for research". Totally normal.',
  reward: { money: 900, respect: 20 },
  passText: 'Three bikes stolen. One villain revealed. Zero scooters harmed (yet).',
  async run(ctx) {
    await ctx.say('pax', "JM! Pierre-Alexandre de Valmont. PAX. Founder, Trottinette.ai. Don't shake my hand, I've disrupted handshakes.")
    await ctx.say('jm', 'I came for the money. Not the TED talk.')
    await ctx.say('pax', "Love the energy. So: we're Uber for not-bikes. Mobility-as-a-lifestyle. Subscription freedom, €29.99 a month.")
    const c = await ctx.choose('jm', '(He is standing on a balance board. During a meeting.)', [
      'Nice calves for a scooter guy. Almost as good as mine.',
      'What do you need, PAX.',
    ])
    if (c === 0) {
      ctx.state.flags.pax_flattered = true
      await ctx.say('pax', "Ha! I do calf raises in Zoom calls. Synergy. You get me, JM.")
    } else {
      await ctx.say('pax', "Straight to the deliverables. Respect. I'm putting you on a slide.")
    }
    await ctx.say('pax', 'Three rival bikes, right here in the west. My R&D team wants to know what makes people love them. So we can make that illegal. I mean — iterate.')
    await ctx.say('jm', 'Stealing bikes for a billionaire. C\'est la vie.')
    await ctx.say('pax', "Unicorn, JM. I'm a unicorn. Billionaire is so 2019.")

    let stars = 1
    for (let i = 0; i < S6_BIKES.length; i++) {
      const b = S6_BIKES[i]
      const stealing = orFail(ctx.stealBike({ at: b.at, bike: b.bike, label: `Steal rival bike ${i + 1}/3`, timeLimit: fairTime(ctx, [b.at]) }),
        `The bike's owner came back. ${i === 0 ? 'He folded it and left. Smugly.' : 'With a bigger lock.'}`)
      ctx.objective(`Steal rival bike ${i + 1}/3 — owned by ${b.owner}.`)
      await stealing
      ctx.setWanted(Math.max(stars, ctx.state.stars))
      stars++
      if (i === 0) void ctx.radio('pax', "Data point one acquired! I'm literally tearing up. It's the ring light.")
      if (i === 1) void ctx.radio('gerard', "Neveu! Someone said you're working for the scooter man?! Tell me it's not true. Also, can you lend me €40?")
      if (i === 2) void ctx.radio('lenteur', 'Three bicycles, gone, a crime wave rolls, / Inspecteur Lenteur shall collect the tolls. — Stop, Pédale!')
    }
    void ctx.radio('pax', "Ohhh, three stars. That's a lot of engagement. Lose them, JM. Pivot!")
    ctx.objective(null)
    await ctx.loseHeat({ timeLimit: S6_LOSE_HEAT_TIME })

    void ctx.radio('josette', "Three in one afternoon, mon chéri? I'm proud. Who's it for? ...Oh. Oh, that boy. Bring a biscuit, you'll need one.")
    await ctx.goTo('paxHQ', { label: 'the Trottinette.ai Campus' })
    await ctx.say('narrator', 'Two interns in matching vests collect the other two bikes from wherever JM left them. They call it "last-mile logistics".')

    await ctx.say('pax', "Amazing work. You've helped build the future. Want to see it? Don't answer, it's rhetorical, like my funding rounds.")
    await ctx.say('pax', 'The Bicycle Prohibition Act. Every bike off the streets of Paris. The council signs it at the Hôtel de Ville. Then: scooters. Only scooters. Forever.')
    await ctx.say('jm', '...You used me.')
    await ctx.say('pax', 'I leveraged you. Totally different word, JM. Check the deck.')
    const r = await ctx.choose('jm', '(The three bikes are being fed into a machine labelled "COMPOST".)', [
      'Liberate the bikes on the way out. (−€400 of the fee.)',
      'Take the money. Plot revenge later.',
    ])
    if (r === 0) {
      ctx.state.flags.pax_bikes_returned = true
      ctx.reward(-400, 10)
      await ctx.say('jm', "I'm taking these back. Their owners love them. Disrupt that.")
    } else {
      await ctx.say('jm', 'I take the money. Revenge is a dish best served on two wheels.')
    }
    await ctx.say('pax', "Bye JM! You're on the wrong side of history! It's okay, history is also getting a scooter.")
    ctx.text('gerard', 'Neveu. The scooter man wants to ban BICYCLES?? I sold a bike today. Was it the LAST BIKE EVER?? Come see me 😢')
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
  passText: 'Proof of bribery! Obtained without a single word.',
  async run(ctx) {
    await ctx.say('mime', '*is trapped in an invisible box. Notices JM. Points urgently at the box\'s invisible label: "INFORMATION".*')
    await ctx.say('jm', 'Bonjour to you too.')
    await ctx.say('mime', '*mimes a man in a quarter-zip handing over a fat envelope. Mimes counting money. Mimes a scooter. Mimes a sad bicycle.*')
    await ctx.say('jm', 'PAX bribed the council.')
    await ctx.say('mime', '*nods so hard his beret falls off. Mimes picking it up. Mimes it being a very heavy beret.*')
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
      if (i === 0) void (async () => {
        await wait(ctx, 8)
        await ctx.radio('kevin', "Hey buddy! Kevin! Is the big white church 'Sacker Core'? I gave a street guy twenty bucks for directions and he just did jazz hands at me.")
      })().catch(() => { /* ended */ })
      try { await going } finally { hunting = false }
      ctx.world.note(S7_DOCS[i].found)
    }
    void ctx.radio('zoe', "heard u r doing a scavenger hunt for a mime. thats the most millennial thing ive ever heard. respect tho")
    ctx.objective(null)
    await ctx.goTo(S7_COURIER.from, { label: 'La Madeleine', radius: 25 })

    await ctx.say('mime', '*appears from behind a lamppost. Points down the street: a man on a Trottinette.ai scooter, a briefcase marked "NOT BRIBES".*')
    await ctx.say('mime', '*mimes following. Mimes being invisible. Mimes NOT being too close. Mimes NOT being too far. Mimes sweating.*')
    await ctx.say('jm', 'Not too close, not too far. Like family.')
    void (async () => {
      await wait(ctx, 15)
      await ctx.radio('josette', "Tailing someone, chéri? Never in his mirror. Pretend you're looking at pigeons. Nobody suspects a man looking at pigeons.")
      await wait(ctx, 30)
      await ctx.radio('gerard', 'Neveu! The Mime phoned me. Well. He breathed heavily. I think he says you are doing great!')
    })().catch(() => { /* ended */ })
    // the courier sets off a little way up the street, so the tail starts inside the safe band
    const cFrom = ctx.at(S7_COURIER.from), cTo = ctx.at(S7_COURIER.to)
    const cPath = ctx.world.routePath(cFrom, cTo, 2)
    const headStart = cPath?.[Math.min(cPath.length - 1, Math.round(S7_COURIER_HEAD_START / 2))] ?? cFrom
    const tailing = ctx.follow({ ...S7_COURIER, from: headStart, label: 'the PAX courier' })
    ctx.objective(`Tail the PAX courier: stay ${S7_COURIER.minGap}–${S7_COURIER.maxGap} m behind.`)
    await tailing

    await ctx.say('narrator', 'Parc Monceau. The courier hands the briefcase to a councillor wearing a Trottinette.ai lanyard. Everyone pretends this is normal.')
    await ctx.say('mime', '*mimes taking a photo. Mimes it being the best photo ever taken. Mimes framing it.*')
    await ctx.say('jm', 'We have them. Now we just need an army. Or one very expensive bike.')
    ctx.text('brigitte', 'Monsieur Pédale. A little mouse tells me you are at war with a scooter. Come to the fromagerie. Bring an appetite and no questions.')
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
  blurb: "One golden Vélib'. One 'secure' dock. Two old ladies with opinions.",
  reward: { money: 2000, respect: 30 },
  passText: "The Golden Vélib' is yours. Well. Brigitte's. Well. Yours, for the parade.",
  async run(ctx) {
    await ctx.say('brigitte', 'Monsieur Pédale. Sit. Have a Mimolette. It is twenty-four months old, like my patience.')
    await ctx.say('brigitte', "There is a Vélib' painted in gold leaf, kept in a 'secure' dock by Concorde for the Mayor's photographs. Whoever rides it, Paris follows.")
    await ctx.say('jm', "You want me to steal the Mayor's bicycle.")
    await ctx.say('brigitte', 'I want you to rescue it. A bicycle in a display dock is like a Brie in a fridge: a tragedy.')
    await ctx.say('narrator', '📱 Incoming call: Mamie Josette.')
    await ctx.say('josette', "Brigitte, darling, are you corrupting my boy? Lovely. JM, the dock's lock is a '74 Abus. I opened one with a hairpin at Woodstock. Biscuit?")
    const plan = await ctx.choose('jm', '(Two legends stare at you. One over the phone.)', [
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
    await ctx.say('jm', "Gold bike. Golden calves. It's destiny.")

    void ctx.radio('kevin', "JM! Kevin! I'm at the 'Plaza de la Con-cord'! There's a GOLD bike here! Guarded by like six guys on Segways! Should I take a selfie with it? Taking a selfie.")
    await orFail(ctx.stealBike({ at: S8_DOCK, bike: 'golden-velib', label: "Steal the Golden Vélib' from its dock", timeLimit: fairTime(ctx, [S8_DOCK]) }),
      "The Mayor finished his photo shoot and rode the Golden Vélib' home. Badly.")
    if (quiet) {
      void ctx.radio('josette', "Smooth, chéri. Nobody noticed. Oh. Except that American. He's waving. And shouting your name. Pedal.")
      ctx.setWanted(S8_STARS.quiet)
    } else {
      void ctx.radio('brigitte', 'Fireworks? Monsieur Pédale, you lit fireworks. I adore you. Now: run like a melting Saint-Marcellin.')
      ctx.setWanted(S8_STARS.style)
    }
    void ctx.radio('lenteur', "The golden steed, the Mayor's delight, / stolen by a smug man in Lycra tight! — ALL UNITS!")
    ctx.objective('Escape the Brigade Anti-Cycliste.')
    void (async () => {
      await wait(ctx, 25)
      await ctx.radio('zoe', "ur on the news. 'man in lycra steals sun'. iconic. paint shop in montparnasse, just saying")
      await wait(ctx, 30)
      await ctx.radio('doc', '*whispers* Espresso helps with police chases. Not medically. Spiritually. Side effects include speed and Portuguese.')
    })().catch(() => { /* ended */ })
    // the escape and the ride home only count on the gold bike (swap it for a parked one and it's gone)
    const onGold = (): boolean => {
      if (ctx.state.bike !== 'golden-velib') throw new MissionFailed("You ditched the Golden Vélib'. Brigitte will never forgive you. She will, however, remember.")
      return true
    }
    await ctx.waitFor(() => onGold() && ctx.state.stars <= 0, { timeLimit: S8_ESCAPE_TIME, failText: 'They boxed you in at a red light. Ticket, and a very long form.' })

    void ctx.radio('gerard', "NEVEU! THE GOLDEN VÉLIB'?! I am crying into a croissant. Don't scratch it, I can't afford the paint!")
    const home = ctx.at('fromagerie')
    const beacon = ctx.beacon(home)
    ctx.world.setWaypoint(home, 'Fromagerie Brigitte')
    ctx.objective("Ride the Golden Vélib' to Brigitte's fromagerie.")
    try {
      await ctx.waitFor(() => onGold() && Math.hypot(ctx.world.pos().x - home.x, ctx.world.pos().z - home.z) <= 10,
        { timeLimit: fairTime(ctx, ['fromagerie']), failText: "Too slow. The gold leaf has started to tarnish. Brigitte can smell it." })
    } finally { beacon.remove(); ctx.world.setWaypoint(null) }
    ctx.objective(null)
    if (!quiet) ctx.reward(S8_STYLE_BONUS)

    await ctx.say('brigitte', 'Ahh. It gleams like a well-rinded Reblochon in candlelight.')
    await ctx.say('brigitte', quiet
      ? 'And not a single siren past the bridge. Josette trained you well. I almost feel threatened.'
      : 'Fireworks, sirens, a television helicopter. Vulgar. Perfect. You are a Roquefort, Monsieur: blue, bold, unforgettable.')
    await ctx.say('jm', 'Keep it safe. I need it for a parade.')
    await ctx.say('brigitte', 'A parade. On my Vélib\'. Some men age like Comté, Monsieur Pédale. You may be one of them.')
    ctx.text('gerard', "Neveu! Zoé came to the shop! She says 'critical mass'. I think it's a sickness? Come quick, it's important (it's a ride!!)")
  },
}

// ------------------------------------------------------------------------------------------------ 9

const story9: MissionDef = {
  id: 'story9',
  title: 'Critical Mass',
  giver: 'gerard',
  kind: 'story',
  requires: ['story8'],
  at: 'gerardShop',
  blurb: 'Rally every cyclist in Paris. Bring the gold bike. Gérard has made sandwiches.',
  reward: { money: 1200, respect: 40 },
  passText: 'Three hundred riders at the Arc. Paris remembers it has wheels.',
  async run(ctx) {
    const won = ctx.state.flags.zoe_race_won === true
    await ctx.say('gerard', 'My little derailleur! Look! Zoé made posters! Kevin made… also posters. His say "CRITICAL MASS" with a picture of a church.')
    await ctx.say('zoe', won
      ? "ok so. you beat me in that race. still mad. but if anyone can lead this thing it's u, old man"
      : "hi grandpa. i beat u in a race. that means i'm the captain. u can be vice-captain of vibes")
    await ctx.say('jm', 'I bring the Golden Vélib\'. And the calves.')
    await ctx.say('kevin', "THIS IS SO COOL! We start at the Bastard— the Basteel? — and end at the Ark of Triumphant! I made a playlist!")
    const c = await ctx.choose('jm', '(Zoé holds out a megaphone. Or keeps it. It is your call.)', won
      ? ['Take the megaphone. Lead from the front.', 'Give it to Zoé. She earned it.']
      : ['Ask Zoé to lead. You ride beside her.', 'Insist on leading. The calves demand it.'])
    const zoeLeads = won ? c === 1 : c === 0
    ctx.state.flags.cm_zoe_lead = zoeLeads
    if (zoeLeads) {
      ctx.rel('zoe', 20)
      await ctx.say('zoe', "...ok that's actually kind of nice. don't make it weird. thanks jm")
    } else {
      ctx.rel('zoe', won ? 5 : -5)
      await ctx.say('zoe', won ? 'fine. lead. try not to pull a hamstring' : "wow. ok boomer-on-a-bike. lead. i'll be the one actually knowing the route")
    }
    await ctx.say('gerard', "Go! Go! I'll follow in the cargo bike with the sandwiches! Neveu… your father would be so proud. He'd also ask for a sandwich.")

    ctx.objective('Ride the Critical Mass route: Bastille → Hôtel de Ville → Louvre → Concorde → Champs → Arc.')
    let joined = 0, drawn = 0
    const limitAt = ctx.world.time() + fairTime(ctx, S9_ROUTE, S9_PACE)
    const lines: [Parameters<MissionCtx['radio']>[0], string][] = [
      ['kevin', "Kevin here, LIVE! We're at the Bas-tilly! Twelve bikes! That's like a whole… dozen!"],
      ['gerard', '*sniff* Forty-two riders, neveu. FORTY-TWO. I am crying onto the sandwiches. They are fine. They are wet.'],
      ['kevin', "Passing the Loo-vray! Fun fact: the Mona Lisa is actually in Italy. I think. Don't quote me. Quote me!"],
      ['zoe', zoeLeads ? "concorde. 150 bikes. jm ur not even slowing us down. proud of u (dont screenshot this)" : 'concorde. 150 bikes. ur doing fine. for someone born before wifi'],
      ['kevin', 'The Champs-Uh-Lees!!! Everybody wave! The cops are waving back! Wait, no, they are writing something.'],
      ['gerard', 'THE ARC! Neveu! Three hundred riders! The boulangerie is giving free baguettes! I am weeping into one!'],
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
      if (i === 2) void (async () => {
        await wait(ctx, 10)
        await ctx.radio('lenteur', 'So many bicycles, so many bells — / is that legal? I must check. Oh. It… is. Hell.')
      })().catch(() => { /* ended */ })
    }

    await ctx.say('narrator', 'Three hundred cyclists ring their bells under the Arc de Triomphe. A pigeon faints.')
    await ctx.say('zoe', won
      ? "ok. u won the race AND the city. i hate how much i respect u right now"
      : "i still beat u in that race. but this? this was cool. ur cool. occasionally")
    await ctx.say('gerard', 'My little derailleur… *full sob* …let us go to the boulangerie.')
    await ctx.say('jm', 'After the finale, tonton.')
    ctx.text('pax', "Cute parade, JM. Very analog. Tomorrow 9am the Act gets signed. 200 scooters say you'll be late. 🛴🛴🛴")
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
  blurb: 'PAX, 200 scooters, one signature. Race to the Hôtel de Ville.',
  reward: { money: 2000, respect: 40 },
  passText: 'Paris keeps its bicycles. Completion: 99%. (It was always going to be 99%.)',
  async run(ctx) {
    await ctx.say('pax', "JM! Big day! At nine, the council signs, and Paris goes scooter-first. Scooter-only. I'm doing a keynote about it. On a scooter.")
    await ctx.say('jm', 'I will be there first.')
    await ctx.say('pax', "Against me and two hundred Trottinette.ai units? Battery-powered? Venture-backed? Bold. Let's race. Winner signs history.")
    await ctx.say('zoe', 'ur gonna lose this race pax. hes slow but hes stubborn. like a sentient baguette')
    await ctx.say('jm', 'C\'est la vie. For you.')

    ctx.objective('Beat PAX & 200 Trottinettes to the Hôtel de Ville.')
    void (async () => {
      await wait(ctx, 8)
      await ctx.radio('kevin', "Go JM! I'm at the Concorde with a sign! It says 'GO JAM'! I ran out of letters!")
      await wait(ctx, 25)
      await ctx.radio('josette', 'Chéri, I put a biscuit in every scooter charging port on the Rivoli. Old trick. Pedal.')
      await wait(ctx, 25)
      await ctx.radio('brigitte', 'Monsieur Pédale. If you lose, I will name a cheese after you. A very runny one.')
    })().catch(() => { /* ended */ })
    const lost = 'PAX arrived first and signed the Act with a QR code. Paris is now a subscription.'
    // the clock is PAX's arrival: when it runs out he is already signing
    const paxEta = routeMetres(ctx, S10_ROUTE) / S10_RIVAL_MPS
    const race = await orFail(ctx.checkpoints(S10_ROUTE, {
      timeLimit: Math.ceil(paxEta) + 1,
      rival: { name: 'PAX', mps: S10_RIVAL_MPS },
      label: 'Race to the Hôtel de Ville',
    }), lost)
    if (!race.beatRival) throw new MissionFailed(lost)
    if (paxEta - race.seconds < 20) await ctx.say('zoe', 'ok that was WAY too close. my heart rate is higher than ur age')

    await ctx.say('narrator', 'The Hôtel de Ville. The council at a long table. A pen. A very shiny contract. PAX skids in behind you, scooter beeping.')
    await ctx.say('pax', "Councillors! Bicycles are legacy tech. Scooters are the future. Also, the scooters are why your bonuses arrived early. Disregard that.")
    const a = await ctx.choose('jm', '(The council looks at you. You are sweating, but the calves look incredible.)', [
      'Show them the Mime\'s photo of the briefcase. "NOT BRIBES."',
      'Point outside: three hundred cyclists, ringing their bells.',
      'Ask PAX to name one scooter that ever lasted a winter.',
    ])
    ctx.state.flags.finale_argument = ['photo', 'crowd', 'winter'][a]
    if (a === 0) {
      await ctx.say('jm', 'This briefcase says "NOT BRIBES". Written in Comic Sans. Your lanyard says Trottinette.ai.')
      await ctx.say('pax', "That's… a brand-awareness initiative.")
    } else if (a === 1) {
      await ctx.say('jm', 'Listen. That is Paris. It has bells. Lenteur says a bike without a bell is anarchy. These are three hundred bells.')
      await ctx.say('lenteur', '*from the back* It is true. The bell is law. The bells are… many. I… am moved. In rhyme, later.')
    } else {
      await ctx.say('jm', 'Name one scooter that lived to see December.')
      await ctx.say('pax', "Easy, our Model S— no. Our Model X— in the Seine. Our… let me circle back.")
    }
    const b = await ctx.choose('pax', "Okay JM, but think about synergy. Join me. Chief Calf Officer. Equity. A hoodie.", [
      'No. I already have a hoodie.',
      'My uncle sells bikes. That is my equity.',
    ])
    await ctx.say('jm', b === 0 ? 'No. I already have a hoodie. And principles. Mostly the hoodie.' : 'My uncle sells bikes. Badly. That is my equity.')
    await ctx.say('mime', '*steps out from behind a curtain. The whole room turns. He takes a breath. For the first time in his life, he speaks.*')
    await ctx.say('mime', 'Vélo.')
    await ctx.say('narrator', 'Silence. A councillor drops his pen. Another starts to cry. Somewhere, a bell rings.')
    await ctx.say('narrator', 'Outside, two hundred scooters chime at once: "BATTERY LOW". Then, one by one, they fall asleep in the street.')
    await ctx.say('pax', "No, no, no — it's fine, it's a feature! Scheduled downtime! Mindfulness mode! ...Does anyone have a bike I could borrow?")
    await ctx.say('jm', 'You could steal one. I know a guy.')
    await ctx.say('narrator', 'The Bicycle Prohibition Act is torn up. PAX leaves on foot, pitching the idea of walking to nobody.')

    ctx.state.flags.game_complete = true
    // credits
    await ctx.ui.splash('custom', 'GRAND THEFT BICYCLE', 'a game about not stealing cars')
    const credits = [
      'Starring JEAN-MICHEL "JM" PÉDALE and his calves (as themselves)',
      'Tonton Gérard — Pièces & Rêves (still open, technically)',
      'Madame Brigitte Fromage — cheese consultant, crime',
      'Mamie Josette — lock-picking, biscuits, choreography',
      "Zoé 'La Fourche' — stunt riding, roasting",
      'Inspecteur Hugo Lenteur — poetry (unfortunately)',
      'Kevin from Ohio — navigation (do not)',
      'Docteur Dopage — legal department (legal-ish)',
      'Le Mime — dialogue',
      'PAX — played by a scooter with a hoodie',
      'No bicycles were harmed. Several were borrowed.',
    ]
    for (const line of credits) await ctx.ui.line({ who: { name: 'CREDITS', colour: '#ffd400', emoji: '🎬' }, text: line, mode: 'ride', ms: 2600 })

    ctx.text('gerard', "Neveu!!! You saved the bicycles! Come to the shop, let's go to the boulangerie! I will pay! (Can you lend me €4?)")
    ctx.world.note('Completion: 99%. The last 1% is in another castle. Or a boulangerie.')
    void ctx.radio('narrator', "100% completion requires finding the last golden croissant. There is no last golden croissant. C'est la vie.")
  },
}

export const STORY_2: MissionDef[] = [story6, story7, story8, story9, story10]
