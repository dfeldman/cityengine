/**
 * GRAND THEFT BICYCLE — story missions 6–10 (docs/GTB.md): PAX's pitch, the Mime's clues, the Golden Vélib',
 * Critical Mass and Le Grand Finale. Missions 1–5 live in story1.ts.
 *
 * Flags read: zoe_race_won (story5). Flags set here: pax_flattered, pax_bikes_returned, mime_respect,
 * heist_style ('quiet' | 'style'), cm_zoe_lead, finale_argument, game_complete.
 */
import type { MissionDef, MissionCtx, LatLon } from '../api.ts'
import { MissionFailed } from '../api.ts'

// ------------------------------------------------------------------------------------------------ tunables

/** story6: the three rival bikes in western Paris */
const S6_BIKES: { at: LatLon; bike: string; owner: string }[] = [
  { at: { lat: 48.8630, lon: 2.2860 }, bike: 'carbon-pinarellooo', owner: "a triathlete named Bastien (Trocadéro)" },
  { at: { lat: 48.8555, lon: 2.2700 }, bike: 'brompton', owner: 'a folding-bike accountant (Passy)' },
  { at: { lat: 48.8790, lon: 2.2830 }, bike: 'fixie', owner: 'a DJ with no brakes and no regrets (Porte Maillot)' },
]
const S6_STEAL_TIME = 240
const S6_LOSE_HEAT_TIME = 180

/** story7: the documents and the courier */
const S7_DOCS: LatLon[] = [
  { lat: 48.8867, lon: 2.3431 }, // Sacré-Cœur steps
  { lat: 48.8720, lon: 2.3316 }, // Opéra Garnier
  { lat: 48.8700, lon: 2.3245 }, // La Madeleine
]
const S7_DOC_TIME = 420
/** seconds a stage-direction clue shows before the waypoint appears anyway */
const S7_CLUE_GRACE = 6
const S7_COURIER = { from: { lat: 48.8700, lon: 2.3245 }, to: { lat: 48.8745, lon: 2.2990 }, mps: 6.5, minGap: 15, maxGap: 120 }

/** story8: the Golden Vélib' dock by Concorde */
const S8_DOCK: LatLon = { lat: 48.8668, lon: 2.3230 }
const S8_STEAL_TIME = 300
const S8_ESCAPE_TIME = 300
const S8_DELIVER_TIME = 420

/** story9: the Critical Mass route and how many riders join at each checkpoint */
const S9_ROUTE = ['bastille', 'hotelDeVille', 'louvre', 'concorde', 'champs', 'arc']
const S9_JOIN = [12, 30, 60, 110, 180, 300]
const S9_TIME = 1200

/** story10: the race to the Hôtel de Ville */
const S10_ROUTE: (string | LatLon)[] = ['arc', 'champs', 'concorde', 'louvre', 'hotelDeVille']
const S10_RIVAL_MPS = 6.8
const S10_TIME = 600

const wait = (ctx: MissionCtx, s: number) => ctx.wait(s)

/** a stage-direction clue: say it, then after a grace period show the plain objective + waypoint */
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
    await ctx.say('pax', 'Three rival bikes, western Paris. My R&D team wants to know what makes people love them. So we can make that illegal. I mean — iterate.')
    await ctx.say('jm', 'Stealing bikes for a billionaire. C\'est la vie.')
    await ctx.say('pax', "Unicorn, JM. I'm a unicorn. Billionaire is so 2019.")

    let stars = 1
    for (let i = 0; i < S6_BIKES.length; i++) {
      const b = S6_BIKES[i]
      ctx.objective(`Steal bike ${i + 1}/3 — owned by ${b.owner}.`)
      await ctx.stealBike({ at: b.at, bike: b.bike, label: `Rival bike ${i + 1}/3`, timeLimit: S6_STEAL_TIME })
      ctx.setWanted(stars)
      stars++
      if (i === 0) void ctx.radio('pax', "Data point one acquired! I'm literally tearing up. It's the ring light.")
      if (i === 1) void ctx.radio('gerard', "Neveu! Someone said you're working for the scooter man?! Tell me it's not true. Also, can you lend me €40?")
      if (i === 2) void ctx.radio('lenteur', 'Three bicycles, gone, a crime wave rolls, / Inspecteur Lenteur shall collect the tolls. — Stop, Pédale!')
    }
    void ctx.radio('pax', "Ohhh, three stars. That's a lot of engagement. Lose them, JM. Pivot!")
    ctx.objective('Lose the Brigade Anti-Cycliste.')
    await ctx.loseHeat({ timeLimit: S6_LOSE_HEAT_TIME })

    ctx.objective('Bring the bikes back to the Trottinette.ai Campus.')
    void ctx.radio('josette', "Three in one afternoon, mon chéri? I'm proud. Who's it for? ...Oh. Oh, that boy. Bring a biscuit, you'll need one.")
    await ctx.goTo('paxHQ', { label: 'Trottinette.ai Campus' })

    await ctx.say('pax', "Amazing work. You've helped build the future. Want to see it? Don't answer, it's rhetorical, like my funding rounds.")
    await ctx.say('pax', 'The Bicycle Prohibition Act. Every bike off the streets of Paris. The council signs it at the Hôtel de Ville. Then: scooters. Only scooters. Forever.')
    await ctx.say('jm', '...You used me.')
    await ctx.say('pax', 'I leveraged you. Totally different word, JM. Check the deck.')
    const r = await ctx.choose('jm', '(The three bikes are being fed into a machine labelled "COMPOST".)', [
      'Liberate the bikes on the way out. (Lose the fee.)',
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
    ctx.text('gerard', 'Neveu. The scooter man wants to ban BICYCLES?? I sold a bike today. The last one?? Come see me 😢')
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

    ctx.objective('Find the three documents.')
    void clue(ctx, '*climbs an enormous invisible staircase. Gasps at the top. Mimes a big white meringue.*', 'Document 1: the steps of Sacré-Cœur. (Then Opéra, then Madeleine.)')
    await wait(ctx, 3)
    void ctx.radio('kevin', "Hey buddy! Kevin! Is the big white church 'Sacker Core'? I gave a street guy twenty bucks for directions and he just did a jazz-hands at me.")
    // the docs are collected in any order; clues for the next two play while riding
    let hunting = true
    const live = () => hunting
    const collecting = ctx.collect(S7_DOCS, { timeLimit: S7_DOC_TIME, label: 'Document', all: true })
    void (async () => {
      await wait(ctx, 40)
      await clue(ctx, '*pirouettes. Pulls on invisible ballet slippers. Points up at a golden roof full of phantoms.*', 'Document 2: the Opéra Garnier.', live)
      await wait(ctx, 40)
      await clue(ctx, '*becomes a Greek temple. Columns everywhere. Mimes buying a very expensive macaron.*', 'Document 3: La Madeleine.', live)
    })().catch(() => { /* the mission ended; the clues just stop */ })
    try { await collecting } finally { hunting = false }
    void ctx.radio('zoe', "heard u r doing a scavenger hunt for a mime. thats the most millennial thing ive ever heard. respect tho")

    await ctx.say('mime', '*appears from behind a lamppost. Points down the street: a man on a Trottinette.ai scooter, a briefcase marked "NOT BRIBES".*')
    await ctx.say('mime', '*mimes following. Mimes being invisible. Mimes NOT being too close. Mimes NOT being too far. Mimes sweating.*')
    ctx.objective(`Tail the PAX courier — keep between ${S7_COURIER.minGap} and ${S7_COURIER.maxGap} m.`)
    void (async () => {
      await wait(ctx, 15)
      await ctx.radio('josette', "Tailing someone, chéri? Never in his mirror. Pretend you're looking at pigeons. Nobody suspects a man looking at pigeons.")
      await wait(ctx, 30)
      await ctx.radio('gerard', 'Neveu! The Mime phoned me. Well. He breathed heavily. I think he says you are doing great!')
    })().catch(() => { /* ended */ })
    await ctx.follow({ ...S7_COURIER, label: 'PAX courier' })

    await ctx.say('narrator', 'The courier hands the briefcase to a councillor wearing a Trottinette.ai lanyard. Everyone pretends this is normal.')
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
    }
    await ctx.say('jm', "Gold bike. Golden calves. It's destiny.")

    ctx.objective("Steal the Golden Vélib' from the dock by Concorde.")
    void ctx.radio('kevin', "JM! Kevin! I'm at the 'Plaza de la Con-cord'! There's a GOLD bike here! Guarded by like six guys on Segways! Should I take a selfie with it? Taking a selfie.")
    await ctx.stealBike({ at: S8_DOCK, bike: 'golden-velib', label: "Golden Vélib'", timeLimit: S8_STEAL_TIME })
    if (quiet) {
      void ctx.radio('josette', "Smooth, chéri. Nobody noticed. Oh. Except that American. He's waving. Pedal.")
      ctx.setWanted(4)
    } else {
      void ctx.radio('brigitte', 'Fireworks? Monsieur Pédale, you lit fireworks. I adore you. Now: run like a melting Saint-Marcellin.')
      ctx.setWanted(5)
    }
    void ctx.radio('lenteur', "The golden steed, the Mayor's delight, / stolen by a smug man in Lycra tight! — ALL UNITS!")
    ctx.objective('Escape the Brigade Anti-Cycliste.')
    void (async () => {
      await wait(ctx, 25)
      await ctx.radio('zoe', "ur on the news. 'man in lycra steals sun'. iconic. paint shop in montparnasse, just saying")
      await wait(ctx, 30)
      await ctx.radio('doc', '*whispers* Espresso helps with police chases. Not medically. Spiritually. Side effects include speed and Portuguese.')
    })().catch(() => { /* ended */ })
    await ctx.loseHeat({ timeLimit: S8_ESCAPE_TIME })

    ctx.objective("Bring the Golden Vélib' to the fromagerie.")
    void ctx.radio('gerard', "NEVEU! THE GOLDEN VÉLIB'?! I am crying into a croissant. Don't scratch it, I can't afford the paint!")
    await ctx.deliver({ pickup: ctx.world.pos(), dropoff: 'fromagerie', cargo: "the Golden Vélib'", timeLimit: S8_DELIVER_TIME })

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
    let joined = 0
    const lines: [Parameters<MissionCtx['radio']>[0], string][] = [
      ['kevin', "Kevin here, LIVE! We're at the Bas-tilly! Twelve bikes! That's like a whole… dozen!"],
      ['gerard', '*sniff* Forty-two riders, neveu. FORTY-TWO. I am crying onto the sandwiches. They are fine. They are wet.'],
      ['kevin', "Passing the Loo-vray! Fun fact: the Mona Lisa is actually in Italy. I think. Don't quote me. Quote me!"],
      ['zoe', zoeLeads ? "concorde. 200 bikes. jm ur not even slowing us down. proud of u (dont screenshot this)" : 'concorde. 200 bikes. ur doing fine. for someone born before wifi'],
      ['kevin', 'The Champs-Uh-Lees!!! Everybody wave! The cops are waving back! Wait, no, they are writing something.'],
      ['gerard', 'THE ARC! Neveu! Three hundred riders! The boulangerie is giving free baguettes! I am weeping into one!'],
    ]
    for (let i = 0; i < S9_ROUTE.length; i++) {
      await ctx.checkpoints([S9_ROUTE[i]], { timeLimit: S9_TIME, label: `Critical Mass ${i + 1}/${S9_ROUTE.length}` })
      joined += S9_JOIN[i]
      ctx.followers(joined)
      ctx.world.note(`+${S9_JOIN[i]} riders join the parade (${joined})`)
      void ctx.radio(lines[i][0], lines[i][1])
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
  at: 'arc',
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
    const race = await ctx.checkpoints(S10_ROUTE, {
      timeLimit: S10_TIME,
      rival: { name: 'PAX & 200 Trottinettes', mps: S10_RIVAL_MPS },
      label: 'Race to the Hôtel de Ville',
    })
    if (!race.beatRival) {
      throw new MissionFailed('PAX arrived first and signed the Act with a QR code. Paris is now a subscription.')
    }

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

    ctx.state.flags.game_complete = true
    ctx.text('gerard', "Neveu!!! You saved the bicycles! Come to the shop, let's go to the boulangerie! I will pay! (Can you lend me €4?)")
    ctx.world.note('Completion: 99%. The last 1% is in another castle. Or a boulangerie.')
    void ctx.radio('narrator', "100% completion requires finding the last golden croissant. There is no last golden croissant. C'est la vie.")
  },
}

export const STORY_2: MissionDef[] = [story6, story7, story8, story9, story10]
