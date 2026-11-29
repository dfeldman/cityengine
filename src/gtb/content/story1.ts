/**
 * GRAND THEFT BICYCLE — story missions 1–5 (docs/GTB.md "The story").
 *
 *   story1  Welcome Back, Neveu      (gerard)   ride to the shop; the phone; the debt
 *   story2  Borrowing Is Not Stealing (josette) steal a rusty Peugeot, lose one star
 *   story3  The Cheese Run           (brigitte) fragile Époisses across town to Opéra
 *   story4  Ring My Bell             (lenteur)  bell inspection, bike-lane checkpoints, a red light
 *   story5  Fork in the Road         (zoe)      race Zoé Canal Saint-Martin → République → Bastille
 *
 * Flags set here (read by later missions / hubs):
 *   gerard_hug       'endured' | 'escaped'       story1
 *   gerard_debt_ask  true when JM asked how much  story1
 *   josette_biscuit  true when he ate the biscuit story2
 *   josette_grade    'A' | 'B' | 'C'             story2 (how fast the steal + escape went)
 *   brigitte_terms   'gerard' | 'fee'            story3
 *   gerard_debt_paid 150 (€ off Gérard's debt)   story3, when JM took it off the debt
 *   lenteur_bell     'had' | 'bought' | 'none'   story4
 *   lenteur_poem     true when JM praised a couplet story4
 *   zoe_taunt        'calves' | 'cest-la-vie'    story5
 *   zoe_race_won     boolean                     story5
 *
 * Tunables are the constants just below.
 */
import type { MissionCtx, MissionDef, Speaker, XZ } from '../api.ts'

// ------------------------------------------------------------------------------------------------ tunables

/** story1: no hard limit to reach the shop — but a generous one keeps the HUD timer honest (s); 0 = none */
const S1_TIME_LIMIT = 0
/** story1: how long to wait for the player to open the phone before Gérard gives up and calls anyway (s) */
const S1_PHONE_WAIT = 25
/** story2: the rusty Peugeot stands this far from Mamie Josette's door (world metres, x east / z north) */
const S2_BIKE_OFFSET: XZ = { x: 35, z: -20 }
/** story2: seconds to steal it, and to lose the heat */
const S2_STEAL_LIMIT = 120
const S2_HEAT_LIMIT = 180
/** story2: total seconds (steal + escape) for Josette's grades A and B; slower is a C */
const S2_GRADE_A = 60
const S2_GRADE_B = 120
/** story3: the cheese's tolerance (m/s² deceleration) and seconds per route km */
const S3_FRAGILE = 3.5
const S3_SECONDS_PER_KM = 160
/** story3: assumed route when the street graph cannot route it (m) */
const S3_FALLBACK_ROUTE = 2800
/** story4: the whole inspection (checkpoints + red light), seconds */
const S4_TIME_LIMIT = 330
/** story4: the full stop: below this speed (m/s) for this long (s); the light's patience (s) */
const S4_STOP_SPEED = 0.5
const S4_STOP_SECONDS = 3
const S4_STOP_PATIENCE = 25
/** story4: price of Lenteur's "regulation" bell (€) */
const S4_BELL_PRICE = 40
/** story4: seconds to ring at the car parked in the bike lane (only with a bell) */
const S4_RING_WAIT = 10
/** story5: Zoé's average speed over the race (world m/s). Top world speed is ~15.6; ~8.5 beats a careless rider. */
const ZOE_MPS = 8.5
/** story5: a hard ceiling so a lost player does not ride forever (s) */
const S5_TIME_LIMIT = 600

// ------------------------------------------------------------------------------------------------ places

/** a restaurant behind Opéra that orders cheese with a straight face */
const RESTAURANT = { lat: 48.8708, lon: 2.3338 }
/** story4: Boulevard de Sébastopol north from Châtelet, then the red light, then Boulevard de Strasbourg */
const SEBASTO_A = [
  { lat: 48.8592, lon: 2.3478 }, // Châtelet end of Sébasto
  { lat: 48.8628, lon: 2.3496 }, // Rue Rambuteau crossing
  { lat: 48.8663, lon: 2.3513 }, // Réaumur–Sébastopol
]
const RED_LIGHT = { lat: 48.8697, lon: 2.3532 } // Strasbourg-Saint-Denis
const SEBASTO_B = [
  { lat: 48.8728, lon: 2.3553 }, // Boulevard de Strasbourg
  { lat: 48.8757, lon: 2.3575 }, // Gare de l'Est
]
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

// ------------------------------------------------------------------------------------------------ helpers

/** the GTA-style chapter card */
function chapter(ctx: MissionCtx, title: string, sub: string): void {
  ctx.world.banner(title.toUpperCase(), sub, 4000)
}

/**
 * Phone chatter while riding: lines one after another with gaps, in the background. Returns stop(); call it when
 * the step it accompanies ends (pass or fail) so no line plays after it.
 */
function chatter(ctx: MissionCtx, lines: [Speaker, string][], first = 8, gap = 10): () => void {
  let live = true
  void (async () => {
    try {
      await ctx.wait(first)
      for (const [who, text] of lines) {
        if (!live) return
        await ctx.radio(who, text)
        if (!live) return
        await ctx.wait(gap)
      }
    } catch { /* the mission ended under us */ }
  })()
  return () => { live = false }
}

/** run a step with chatter alongside it */
async function withChatter<T>(ctx: MissionCtx, lines: [Speaker, string][], step: () => Promise<T>, first?: number, gap?: number): Promise<T> {
  const stop = chatter(ctx, lines, first, gap)
  try { return await step() } finally { stop() }
}

/** a soft step: a waitFor whose timeout is not a failure */
async function maybe(ctx: MissionCtx, pred: () => boolean, seconds: number): Promise<boolean> {
  try { await ctx.waitFor(pred, { timeLimit: seconds }); return true } catch { return false }
}

const flag = (ctx: MissionCtx, k: string) => ctx.state.flags[k]

// ------------------------------------------------------------------------------------------------ 1

const story1: MissionDef = {
  id: 'story1',
  title: 'Welcome Back, Neveu',
  giver: 'gerard',
  kind: 'story',
  at: 'start',
  blurb: "Seven years in a Belgian gravel commune. Your uncle has missed you. Your uncle owes people money.",
  reward: { money: 150, respect: 5 },
  passText: 'Family reunited. Debt inherited.',
  async run(ctx) {
    chapter(ctx, 'Welcome Back, Neveu', 'Chapter One — Paris, again')
    await ctx.say('narrator', 'Gare du Nord. One bike. Zero euros. Calves like two loaves of pain de campagne.')
    await ctx.say('jm', 'Paris. You never call. You never write. C\'est la vie.')
    await ctx.radio('gerard', '📞 NEVEU! You\'re back! My little derailleur! Come to the shop! Bring nothing! Especially not lawyers!')

    ctx.objective('Ride to Gérard Pièces & Rêves, in the Marais.')
    await withChatter(ctx, [
      ['gerard', '📞 Neveu, it\'s me again. Follow the GPS line. It knows Paris better than me. Everyone does.'],
      ['jm', 'You called eleven seconds ago.'],
      ['gerard', '📞 I know! I missed you! Also, if a woman asks, you have never heard of cheese.'],
      ['gerard', '📞 Are you close? Don\'t answer. Pedal. Pedal like the old days, before the… descent incident.'],
      ['jm', 'It was a perfectly normal amount of smugness.'],
      ['gerard', '📞 The jury said "historic", neveu. HISTORIC.'],
    ], () => ctx.goTo('gerardShop', {
      label: 'Gérard Pièces & Rêves',
      radius: 15,
      ...(S1_TIME_LIMIT > 0 ? { timeLimit: S1_TIME_LIMIT } : {}),
    }), 10, 14)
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
      await ctx.say('jm', 'I tried. C\'est la vie.')
    }

    const r = await ctx.talk({
      start: 'shop',
      nodes: [
        { id: 'shop', who: 'gerard', text: 'Welcome to Gérard Pièces & Rêves! Parts and dreams! Mostly dreams. The parts are in a box marked "parts" that I lost.', next: 'phone' },
        { id: 'phone', who: 'gerard', text: 'First: your phone. Press Tab. Everyone is in there — me, mostly. I will call. Constantly. It is my love language.', next: 'ask' },
        {
          id: 'ask', who: 'jm', text: 'And the shop is… doing well?',
          choices: [
            { text: 'How much do you owe, Tonton?', next: 'debt', set: { gerard_debt_ask: true } },
            { text: 'Don\'t tell me. I can see the eviction notice.', next: 'notice' },
          ],
        },
        { id: 'debt', who: 'gerard', text: 'Owe? OWE? A small amount. A medium amount. To Madame Fromage. Who sells cheese. And other things. Mainly other things.', next: 'end' },
        { id: 'notice', who: 'gerard', text: 'That is not an eviction notice, it is a "strongly worded invitation to leave". From Madame Fromage. She is lovely. She is terrifying.', next: 'end' },
        { id: 'end', who: 'gerard', text: 'But now you are here, my little derailleur, and everything will be fine! Probably! Open the phone, show me you know how!', result: 'ok' },
      ],
    }, 'gerard')
    void r

    ctx.objective('Open your phone (Tab).')
    const opened = await maybe(ctx, () => ctx.ui.phoneOpen(), S1_PHONE_WAIT)
    ctx.objective(null)
    if (opened) await ctx.say('gerard', 'Look at him! A natural! Your contacts, your texts — and some codes I am not allowed to tell you about. Officially.')
    else await ctx.say('gerard', 'Never mind, I\'ll just shout. I am very good at shouting. Ask the neighbours. Ask the police.')

    await ctx.say('jm', flag(ctx, 'gerard_debt_ask') ? 'A medium amount of cheese debt. Wonderful.' : 'An invitation to leave. From a cheese lady. Wonderful.')
    await ctx.say('gerard', 'Here — a little welcome gift. It was going to be the rent. Now it\'s family! Go see Mamie Josette in Belleville. She\'ll teach you… a trade.')
    ctx.text('gerard', 'neveu!!! so proud. dinner tonight? you pay? xx Tonton')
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
  passText: 'It is not stealing if Mamie says so.',
  async run(ctx) {
    chapter(ctx, 'Borrowing Is Not Stealing', 'Chapter Two — Belleville')
    await ctx.say('josette', 'Jean-Michel! Look at those calves. You\'ve been eating your vegetables. Sit, sit. Biscuit?')
    const biscuit = await ctx.choose('josette', 'They\'re butter biscuits. Only one of them has a lock pick in it.', [
      'Eat one. Live dangerously.',
      'Politely decline. I\'m on a diet of pure smugness.',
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
    await ctx.say('josette', 'Now. See the rusty Peugeot by the lamppost? Its owner left it there in 2019 and moved to Lyon. It\'s practically an orphan.')
    await ctx.say('jm', 'So we\'re adopting it.')
    await ctx.say('josette', 'We\'re BORROWING it, forever. Walk up, press L, and don\'t look guilty. Guilt is what gets you caught. That, and the Segways.')

    const bikeAt = ctx.at('josetteFlat')
    const target: XZ = { x: bikeAt.x + S2_BIKE_OFFSET.x, z: bikeAt.z + S2_BIKE_OFFSET.z }
    const t0 = ctx.world.time()
    ctx.objective('Steal the rusty Peugeot (L next to it).')
    await ctx.stealBike({ at: target, bike: 'rusty-peugeot', label: 'Rusty Peugeot', timeLimit: S2_STEAL_LIMIT })
    const stoleIn = ctx.world.time() - t0
    ctx.setWanted(1)
    void ctx.radio('josette', stoleIn < 20
      ? '📞 Ooh, quick hands! But you looked over your shoulder. Twice. Amateurs look over their shoulder.'
      : '📞 Dear, I aged a year watching that. And I don\'t have many left. Now — the police. Lose them.')

    ctx.objective('Lose the Brigade Anti-Cycliste.')
    await withChatter(ctx, [
      ['josette', '📞 One star, dear. In my day that was a gendarme on a horse. Now they have little scooters. Embarrassing for everyone.'],
      ['josette', '📞 Get out of sight. Side streets. A Segway can\'t take a corner with dignity.'],
      ['jm', 'Mamie, I\'m a professional. Ex-professional. Banned professional.'],
      ['josette', '📞 And yet here you are, being chased by a man on a hoverboard. Pedal, darling.'],
    ], () => ctx.loseHeat({ timeLimit: S2_HEAT_LIMIT }), 6, 12)
    ctx.objective(null)

    const total = ctx.world.time() - t0
    const grade = total < S2_GRADE_A ? 'A' : total < S2_GRADE_B ? 'B' : 'C'
    ctx.state.flags.josette_grade = grade
    await ctx.radio('josette', grade === 'A'
      ? '📞 Oh, that was lovely. Like watching my late husband, God rest him, in the Vélodrome de Vincennes car park.'
      : grade === 'B'
        ? '📞 Not bad. A little sweaty. We\'ll work on the sweat. Sweat is evidence.'
        : '📞 Well. You lost them in the end. So did the 1971 Tour lose Poulidor, and nobody remembers that either.')
    await ctx.radio('jm', 'C\'est la vie, Mamie.')
    await ctx.radio('josette', ctx.state.flags.josette_biscuit
      ? '📞 Keep the lock pick, dear. And tell Brigitte Fromage I said hello. She\'ll want to meet you. She always wants to meet the quick ones.'
      : '📞 Next time, eat the biscuit. Brigitte Fromage is asking about you. She doesn\'t ask twice. Well. She asks once, with cheese.')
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
  blurb: 'Madame Fromage needs a very old, very fragile Époisses delivered across town. Brake like a gentleman.',
  reward: { money: 450, respect: 12 },
  passText: 'The Époisses arrived intact. The restaurant had to be evacuated (the smell; this is normal).',
  async run(ctx) {
    chapter(ctx, 'The Cheese Run', 'Chapter Three — Saint-Germain')
    await ctx.say('brigitte', 'Monsieur Pédale. Your uncle speaks of you constantly. Usually while explaining why he cannot pay me.')
    await ctx.say('jm', 'He does that.')
    await ctx.say('brigitte', 'This is an Époisses. It is older than your career. It has outlived three of my associates. It is also, how do you say, extremely fragile.')
    await ctx.say('brigitte', 'A chef behind the Opéra is waiting. Brake hard and you bruise it. Bruise it and I shall be… disappointed. Some men age like Comté, Monsieur. Others like milk.')
    const terms = await ctx.choose('brigitte', 'You will do this for me, of course.', [
      'Take it off my uncle\'s debt.',
      'My fee is two hundred. My calves don\'t work for free.',
    ])
    if (terms === 0) {
      ctx.state.flags.brigitte_terms = 'gerard'
      ctx.state.flags.gerard_debt_paid = 150
      ctx.rel('brigitte', 5)
      ctx.rel('gerard', 5)
      await ctx.say('brigitte', 'Loyalty. How rare. Like a good Mont d\'Or in July. Very well — a small slice off Gérard\'s account.')
    } else {
      ctx.state.flags.brigitte_terms = 'fee'
      ctx.rel('brigitte', -3)
      await ctx.say('brigitte', 'He negotiates. How… fresh. Fresh cheese, Monsieur, is also called "curd". Nobody fears curd. Fine. Your fee.')
    }

    const from = ctx.at('fromagerie')
    const to = ctx.at(RESTAURANT)
    const route = ctx.world.routeLength(from, to) ?? S3_FALLBACK_ROUTE
    const limit = Math.round((route / 1000) * S3_SECONDS_PER_KM)
    void ctx.radio('brigitte', `📞 You have ${Math.floor(limit / 60)} minutes and ${limit % 60} seconds. The chef has a soufflé he cannot hold forever. Nor can I hold my temper.`)

    ctx.objective('Deliver the Époisses behind the Opéra. Do NOT brake hard.')
    await withChatter(ctx, [
      ['brigitte', '📞 Monsieur Pédale. I can hear you braking from here. The cheese can hear it too.'],
      ['jm', 'It\'s fine. It\'s cheese. It\'s been through worse.'],
      ['brigitte', '📞 It has survived two Republics and a rail strike, Monsieur. It will not be through you.'],
      ['brigitte', '📞 A man once dropped my Roquefort on the Pont des Arts. He now delivers in Lille. In winter. Forever.'],
      ['brigitte', ctx.state.flags.brigitte_terms === 'gerard'
        ? '📞 Your uncle called to thank me. Twice. Then asked for a loan. The rind of that man.'
        : '📞 Two hundred euros, Monsieur. For that price I expect the cheese to arrive happier than it left.'],
      ['jm', 'The cheese has never been happy. I can smell it.'],
    ], () => ctx.deliver({ pickup: 'fromagerie', dropoff: RESTAURANT, cargo: 'Époisses (very old)', fragile: S3_FRAGILE, timeLimit: limit }), 12, 14)
    ctx.objective(null)

    await ctx.say('stranger', 'The chef opens the box. His eyes water. A waiter faints. "Magnifique," he whispers.')
    await ctx.radio('brigitte', '📞 Unbruised. You surprise me, Monsieur Pédale. Rather like a Camembert that turns out to be ripe.')
    await ctx.radio('jm', 'Is that a compliment?')
    await ctx.radio('brigitte', '📞 It is the closest you will get. A Brigade inspector has been asking about cyclists without bells. Do try not to be one.')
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
  blurb: 'Inspecteur Lenteur of the Brigade Anti-Cycliste has questions about your bell. And a "favour".',
  reward: { money: 300, respect: 10 },
  passText: 'Bike lanes inspected. Ticket avoided. Poetry endured.',
  async run(ctx) {
    chapter(ctx, 'Ring My Bell', 'Chapter Four — Île de la Cité')
    await ctx.say('lenteur', 'HALT, cyclist. Inspecteur Hugo Lenteur, Brigade Anti-Cycliste. Show me your bell.')
    const hadBell = ctx.state.items.includes('bell')
    if (!hadBell) {
      await ctx.say('jm', 'I don\'t have a bell.')
      await ctx.say('lenteur', 'No bell. NO BELL. "A bike without a bell / is anarchy as well." I wrote that. Just now. Article R313-33.')
      const buy = await ctx.choose('lenteur', 'I can offer you a regulation bell. Forty euros. It is not a bribe. It is a "bell".', [
        `Buy the "regulation" bell (€${S4_BELL_PRICE})`,
        'I\'ll take my chances with anarchy.',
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
      await ctx.say('lenteur', 'Your reflectors, however. They lack ambition. They reflect, yes. But do they ASPIRE?')
      await ctx.say('jm', 'They\'re reflectors.')
    }
    const poem = await ctx.choose('lenteur', 'Here is the deal. You ride my bike-lane inspection on Sébastopol. Five points. I forget the ticket. Also, I am a poet.', [
      'Your couplet was… actually moving.',
      'Can I just have the ticket?',
    ])
    ctx.state.flags.lenteur_poem = poem === 0
    if (poem === 0) {
      ctx.rel('lenteur', 10)
      await ctx.say('lenteur', '*dabs eye with a parking ticket* No one has ever said that. I shall recite more. Over the phone. While you ride.')
      await ctx.say('jm', 'I regret this already.')
    } else {
      await ctx.say('lenteur', 'The ticket is €135 and a reading of my collected works. Or. You. Ride.')
    }

    const deadline = ctx.world.time() + S4_TIME_LIMIT
    const left = () => Math.max(1, deadline - ctx.world.time())

    ctx.objective('Bike-lane inspection: Boulevard de Sébastopol.')
    await withChatter(ctx, [
      ['lenteur', '📞 "The lane is green, the lane is wide / park in it and I\'ll tan your hide." …Metaphorically. Tickets only.'],
      ['jm', 'That doesn\'t even scan.'],
      ['lenteur', '📞 "Signal left and signal right / or face my pen by day and night."'],
    ], () => ctx.checkpoints(SEBASTO_A, { timeLimit: left(), label: 'Inspection point' }), 4, 10)

    if (ctx.state.items.includes('bell')) {
      const bells0 = ctx.state.stats.bellsRung
      void ctx.radio('lenteur', '📞 A delivery van, parked in the lane! RING AT IT, Pédale. Ring with the fury of the Republic.')
      const rang = await maybe(ctx, () => ctx.state.stats.bellsRung > bells0, S4_RING_WAIT)
      void ctx.radio('lenteur', rang ? '📞 *ding* Glorious. The van did not move, but it FELT something.' : '📞 You did not ring. I am writing a haiku about your cowardice. It has seventeen syllables of disappointment.')
    }

    ctx.objective('Red light at Strasbourg-Saint-Denis.')
    await ctx.goTo(RED_LIGHT, { radius: 18, timeLimit: left(), label: 'Red light 🔴' })
    void ctx.radio('lenteur', '📞 STOP. Even cyclists. ESPECIALLY cyclists. A full stop. Feet down. Three seconds. I am counting.')
    ctx.objective('Come to a FULL stop. 3 seconds.')
    let stillSince = -1
    await ctx.waitFor(() => {
      const t = ctx.world.time()
      if (ctx.world.speed() >= S4_STOP_SPEED) { stillSince = -1; return false }
      if (stillSince < 0) stillSince = t
      return t - stillSince >= S4_STOP_SECONDS
    }, { timeLimit: Math.min(S4_STOP_PATIENCE, left()), failText: 'You never stopped at the red light. Lenteur weeps into his notebook.' })
    void ctx.radio('lenteur', '📞 …one… two… three. Green. *sniff* That was the most beautiful stop I have ever witnessed.')

    ctx.objective('Finish the inspection: Boulevard de Strasbourg.')
    await withChatter(ctx, [
      ['lenteur', ctx.state.flags.lenteur_poem
        ? '📞 For my greatest fan: "O helmet, O lane, O law so sweet / I\'d fine my mother on this street."'
        : '📞 You did not like my couplet. I have written another, specifically to punish you. It rhymes "Vélib\'" with "fine-elib".'],
      ['jm', 'Is that legal?'],
    ], () => ctx.checkpoints(SEBASTO_B, { timeLimit: left(), label: 'Inspection point' }), 3, 10)
    ctx.objective(null)

    await ctx.radio('lenteur', '📞 Inspection complete. I shall file it under "favours owed". You owe me now, Pédale. That is how favours work.')
    await ctx.radio('jm', 'That\'s not how favours work.')
    await ctx.radio('lenteur', ctx.state.flags.lenteur_bell === 'none'
      ? '📞 And buy a bell. I will be watching. Slowly. My name means slowness. It is a warning.'
      : '📞 Ding, Pédale. Ding.')
  },
}

// ------------------------------------------------------------------------------------------------ 5

const story5: MissionDef = {
  id: 'story5',
  title: 'Fork in the Road',
  giver: 'zoe',
  kind: 'story',
  requires: ['story4'],
  at: 'zoeSpot',
  blurb: 'A courier called "La Fourche" thinks you\'re slow. Race her from the canal to Bastille.',
  reward: { money: 400, respect: 15 },
  passText: 'Raced La Fourche. Your calves will be talked about. Mostly by you.',
  async run(ctx) {
    chapter(ctx, 'Fork in the Road', 'Chapter Five — Canal Saint-Martin')
    await ctx.say('zoe', 'oh. it\'s the guy. the "banned for smugness" guy. my dad had your poster. he\'s old now. like you.')
    await ctx.say('jm', 'I\'m thirty-four.')
    await ctx.say('zoe', 'that\'s what i said. ok boomer-on-a-bike. race me. canal, république, bastille. loser carries the other one\'s bag for a week.')
    const taunt = await ctx.choose('zoe', 'unless you need a nap first.', [
      'These calves have climbed the Galibier. Twice. Smugly.',
      'C\'est la vie. Let\'s ride.',
    ])
    if (taunt === 0) {
      ctx.state.flags.zoe_taunt = 'calves'
      await ctx.say('zoe', 'ok so you talk about your calves unprompted. noted. that\'s going in the group chat.')
    } else {
      ctx.state.flags.zoe_taunt = 'cest-la-vie'
      ctx.rel('zoe', 3)
      await ctx.say('zoe', 'ok that was kind of hard. don\'t tell anyone i said that.')
    }
    await ctx.say('narrator', '3… 2… 1…')

    ctx.objective('Race Zoé to Bastille!')
    const res = await withChatter(ctx, [
      ['zoe', '📱 voice note: lol are you pedalling or doing a podcast'],
      ['zoe', '📱 voice note: i\'ve delivered three ramens since you started. one was to your uncle. he tipped in coupons.'],
      ['jm', 'Stop sending voice notes while racing.'],
      ['zoe', '📱 voice note: i\'m literally riding no-hands rn'],
      ['zoe', ctx.state.flags.zoe_taunt === 'calves'
        ? '📱 voice note: how are the calves. are they "smug" yet'
        : '📱 voice note: république roundabout is a vibe check. don\'t fail it'],
    ], () => ctx.checkpoints(RACE, { rival: { name: 'Zoé', mps: ZOE_MPS }, timeLimit: S5_TIME_LIMIT, label: 'Race' }), 8, 12)
    ctx.objective(null)

    const won = res.beatRival
    ctx.state.flags.zoe_race_won = won
    if (won) {
      ctx.rel('zoe', 15)
      ctx.reward(100, 5)
      await ctx.say('zoe', '…ok. ok. that was actually fast. are you on something. is it docteur dopage. it\'s fine if it is.')
      await ctx.say('jm', 'Pure calf.')
      await ctx.say('zoe', 'never say "pure calf" again. respect though. fr.')
    } else {
      ctx.rel('zoe', 5)
      await ctx.say('zoe', `${Math.round(res.seconds)} seconds. i\'ve seen faster at a pigeon funeral. you can carry my bag starting now.`)
      await ctx.say('jm', 'C\'est la vie.')
      await ctx.say('zoe', 'ok you\'re not totally washed. like 80% washed. i\'ll allow it.')
    }
    ctx.text('zoe', won
      ? 'gg old man. some scooter guy in a hoodie is paying couriers to "disrupt" bikes. vibes are off. watch out'
      : 'my bag is at the canal, pick it up at 8. also some scooter tech bro keeps asking about you. weird energy. be careful boomer')
  },
}

export const STORY_1: MissionDef[] = [story1, story2, story3, story4, story5]
