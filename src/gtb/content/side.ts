/**
 * Side missions for Grand Theft Bicycle: Kevin's tour, vélo-taxi, vigilante, croissant frenzy, Josette's lessons,
 * Zoé's rush, Gérard's errands, Lenteur's community service, PAX's beta, Doc's trial, the Mime's invisible bike.
 * All numbers in K are tunable.
 */
import type { MissionCtx, MissionDef, XZ, Place } from '../api.ts'

const K = {
  mps: 5.5, // assumed average riding speed for time limits
  slack: 1.5, // time-limit slack multiplier
  minFar: 400, maxFar: 1200,
  frenzyPoints: 8, frenzySeconds: 70, frenzyRadius: 130,
  vigilantePoints: 4,
  slowSpeed: 4, slowSeconds: 30, slowFail: 7, fastLimit: 8, slowZone: 220,
  tipPerSec: 0.25, tipMax: 90,
}

const LL = (lat: number, lon: number) => ({ lat, lon })
const rnd = <T,>(a: T[]): T => a[Math.floor(Math.random() * a.length)]

function randPoint(ctx: MissionCtx, min = K.minFar, max = K.maxFar, near?: XZ): XZ {
  const p = ctx.world.pos()
  return ctx.world.randomStreetPoint(near ?? p, min, max) ?? { x: p.x + min, z: p.z }
}
function limit(ctx: MissionCtx, a: Place, b: Place, extra = 20): number {
  const A = ctx.at(a), B = ctx.at(b)
  const d = ctx.world.routeLength(A, B) ?? Math.hypot(A.x - B.x, A.z - B.z) * 1.4
  return Math.round(d / K.mps * K.slack + extra)
}
/** radial ring of points around the rider */
function around(ctx: MissionCtx, n: number, r: number): XZ[] {
  const c = ctx.world.pos(), out: XZ[] = []
  for (let i = 0; i < n; i++) {
    const a = (i / n) * Math.PI * 2 + Math.random() * 0.5, d = r * (0.4 + Math.random() * 0.6)
    const q = { x: c.x + Math.cos(a) * d, z: c.z + Math.sin(a) * d }
    out.push(ctx.world.snap(q) ?? q)
  }
  return out
}
/** fire-and-forget subtitles that die quietly when the mission ends (a rejected radio/wait would be unhandled) */
function chatter(ctx: MissionCtx, who: Parameters<MissionCtx['radio']>[0], lines: string[], gap: number): void {
  void (async () => {
    try { for (const l of lines) { await ctx.radio(who, who === 'stranger' ? l : l.replace(/^[\p{L} .]{2,12}: /u, '')); await ctx.wait(gap) } } catch { /* mission over */ }
  })()
}
/** total streets distance through a chain of places starting at the rider */
function chainLength(ctx: MissionCtx, pts: XZ[]): number {
  let prev = ctx.world.pos(), d = 0
  for (const q of pts) { d += ctx.world.routeLength(prev, q) ?? Math.hypot(prev.x - q.x, prev.z - q.z) * 1.4; prev = q }
  return d
}
/** wait until the rider has been below `speed` for `secs` of sim time */
async function holdStill(ctx: MissionCtx, secs: number, speed = 0.7): Promise<void> {
  let since = -1
  await ctx.waitFor(() => {
    const t = ctx.world.time()
    if (ctx.world.speed() > speed) { since = -1; return false }
    if (since < 0) since = t
    return t - since >= secs
  })
}

// ---------------------------------------------------------------- Kevin from Ohio
interface KevinSpec {
  slug: string; title: string; requires: string[]; name: string; real: string; place: Place; at: Place
  intro: string[]; phone: string[]; wrongPlace: Place; thanks: string; wrongThanks: string
  reward: number; respect: number; pass: string
}
function kevinMission(k: KevinSpec): MissionDef {
  return {
    id: 'side-' + k.slug, title: k.title, giver: 'kevin', kind: 'side', requires: k.requires, at: k.at,
    blurb: `Kevin wants to see ${k.name}. He is holding the map upside down.`,
    reward: { money: k.reward, respect: k.respect },
    passText: k.pass,
    async run(ctx) {
      for (const l of k.intro) await ctx.say('kevin', l)
      const c = await ctx.choose('jm', 'Kevin looks at you with enormous trust.', [
        `Take him to ${k.real}, properly`,
        `Point him somewhere else, entirely (it is funny)`,
      ])
      const wrong = c === 1
      if (wrong) ctx.state.flags['kevinWrong_' + k.slug] = true
      const dest = wrong ? k.wrongPlace : k.place
      chatter(ctx, 'kevin', k.phone, 4)
      ctx.objective(wrong ? 'Take Kevin "there". Be convincing.' : `Guide Kevin to ${k.real}.`)
      await ctx.goTo(dest, { radius: 40, label: wrong ? 'Totally the right place' : k.real })
      if (wrong) {
        await ctx.say('kevin', k.wrongThanks)
        await ctx.say('jm', 'C\'est la vie.')
        ctx.rel('kevin', 4)
      } else {
        await ctx.say('kevin', k.thanks)
        ctx.reward(0, 1)
        ctx.rel('kevin', 8)
      }
    },
  }
}

const KEVIN: MissionDef[] = [
  kevinMission({
    slug: 'kevin-eiffel', title: 'Kevin Visits the Eiffel Tour', requires: ['story1'], name: '"the Eiffel Tour"', real: 'the Eiffel Tower',
    at: 'kevinSpot', place: 'eiffel', wrongPlace: 'montparnasse',
    intro: ['Hey buddy!! Quick question! Where is the... the Eiffel Tour? It is a tall metal thing. Very famous. My wife says it is "obvious".',
      'I have been walking toward the tallest thing for forty minutes and it keeps being a crane.', 'Can you ride me there? I will, uh, jog behind. On the phone. Talk to you on the phone.'],
    phone: ['Kevin: Hey, it\'s me, Kevin! I am walking behind your bike! Not physically, spiritually!', 'Kevin: Everyone here is so friendly! A guy said "pardon" to me nine times!', 'Kevin: Is "Eef-ell" how you say it? Because I said "Eye-full" to a waiter.'],
    thanks: 'Oh my GOSH. It is SO tall. Why would they build it so tall?! Thank you, JM! Here, have a Cincinnati chili packet.',
    wrongThanks: 'The Tour Montparnasse! Is it the one? It looks like an air-traffic office! Thank you, buddy! It is so... brown!',
    reward: 120, respect: 2, pass: 'Kevin took forty-one photos of his own thumb.',
  }),
  kevinMission({
    slug: 'kevin-louvre', title: 'Kevin Meets the Lover', requires: ['side-kevin-eiffel'], name: '"the Lover"', real: 'the Louvre',
    at: LL(48.8626, 2.2875), place: 'louvre', wrongPlace: 'orsay',
    intro: ['Okay! Next! I need to go to the Lover. Is it a hotel? My cousin said I could "see the Mona Lisa at the Lover".',
      'My wife says it is spelled with a "u" but my wife is not here and I am.', 'Is it far? Can you do the thing where you ride and I follow on the phone again?'],
    phone: ['Kevin: Hi it is Kevin! There is a glass pyramid, is that the Lover? ...Not yet? OK!', 'Kevin: Do I need a ticket? I have a Costco card.', 'Kevin: The Mona Lisa is small, right? I heard she is small. Like a postcard. Is she a postcard?'],
    thanks: 'The Lover! It is HUGE! There is a pyramid! Why is there an Egyptian pyramid in France?! I love it!',
    wrongThanks: 'The Orsay! A train station that is a museum! This is the best Lover ever! Thank you for showing me the Lover\'s cousin!',
    reward: 140, respect: 2, pass: 'Kevin tried to pay the pyramid.',
  }),
  kevinMission({
    slug: 'kevin-notredam', title: 'Kevin and Notre Dam', requires: ['side-kevin-louvre'], name: '"Notre Dam"', real: 'Notre-Dame',
    at: 'louvre', place: 'notreDame', wrongPlace: 'hotelDeVille',
    intro: ['JM! My guy! Last one! Notre... Dam! Like a beaver thing? Is it a hydroelectric dam? Is it a nice dam?',
      'I want to ring the bell. My buddy said there is a hunchback. I want to meet the hunchback.', 'Take me there. I will cry. I always cry. It is a whole thing.'],
    phone: ['Kevin: Quick question. If it is a dam, where is the water?', 'Kevin: A guy on the bridge said "c\'est par là." I said "thank you, Paris."', 'Kevin: I have been practising "bon-jewer". Is it "bon-jewer"?'],
    thanks: 'It is a CHURCH?! A dam church! That is the most beautiful dam I have ever seen! I am crying! JM, you are my brother!',
    wrongThanks: 'The Hotel of the City! It looks like a very big wedding cake! Is this the dam? It is stunning! I am crying anyway!',
    reward: 160, respect: 3, pass: 'Kevin tipped the pigeon.',
  }),
]

// ---------------------------------------------------------------- Vélo-taxi
const FARES = [
  { name: 'INFLUENCER', tag: '@chloe.globetrotter', lines: ['OK guys we are in a bike taxi!! Smash that like!!', 'Say hi to the camera, driver! No, the other camera.', 'Wait, can you do the corner again but slower? For the aesthetic?'], tip: 'Five stars! #sponsored #velotaxi #blessed' },
  { name: 'PHILOSOPHER', tag: 'a man in a scarf', lines: ['Is the destination the point, or the pedalling?', 'We never arrive; the street arrives for us.', 'I notice that you are sweating. Is it existential?'], tip: 'Your sweat was the most honest thing I felt today. Take this.' },
  { name: 'LOST BELGIAN', tag: 'Marc, from Charleroi', lines: ['In Belgium this would be flatter.', 'We have better fries. I will say no more.', 'Ah, a cobble. Hello, old friend.'], tip: 'Not bad, for French. Here, Belgian francs. They are still good somewhere.' },
  { name: 'BAGUETTE MAN', tag: 'a man holding a baguette', lines: ['Baguette.', 'Baguette?', 'Baguette!'], tip: 'Baguette. (He hands you the baguette. It is warm.)' },
]
const taxi: MissionDef = {
  id: 'side-velo-taxi', title: 'Vélo-Taxi', giver: 'stranger', kind: 'side', repeatable: true, at: 'champs',
  blurb: 'Carry a chatty tourist across town. Tips for speed.',
  reward: { money: 60, respect: 1 }, passText: 'Please rate your driver. Or do not.',
  async run(ctx) {
    const f = rnd(FARES)
    const pick = randPoint(ctx, 300, 800), drop = randPoint(ctx, 500, 1200, pick)
    ctx.beacon(pick, '#ffd23f')
    await ctx.say('stranger', `${f.name.split(' ')[0]} (${f.tag}): Taxi! You are a taxi, yes? You have a seat. Sort of.`)
    ctx.objective('Find your fare.')
    await ctx.goTo(pick, { radius: 25, label: 'Fare' })
    const tl = limit(ctx, pick, drop, 25)
    chatter(ctx, 'stranger', f.lines.map(l => `${f.name}: ${l}`), 7)
    const t0 = ctx.world.time()
    await ctx.deliver({ pickup: pick, dropoff: drop, cargo: f.name.toLowerCase(), timeLimit: tl })
    const left = Math.max(0, tl - (ctx.world.time() - t0))
    const tip = Math.min(K.tipMax, Math.round(left * K.tipPerSec))
    await ctx.say('stranger', `${f.name}: ${f.tip}`)
    if (tip > 0) ctx.reward(tip, 0)
  },
}

// ---------------------------------------------------------------- Vigilante
const vigilante: MissionDef = {
  id: 'side-bike-lane-vigilante', title: 'Bike-Lane Vigilante', giver: 'lenteur', kind: 'side', repeatable: true,
  requires: ['story4'], available: s => s.items.includes('bell'), at: 'commissariat',
  blurb: 'Needs a bell (buy one at Bell-Nation). Ring it at cars parked in the bike lane.',
  reward: { money: 90, respect: 2 }, passText: 'Justice has been rung.',
  async run(ctx) {
    await ctx.say('lenteur', 'A bell! Finally, a citizen. Four cars are parked in the bike lane. Ride past and ring. It is not a crime. It is poetry.')
    await ctx.say('lenteur', 'Roses are red, / violets are blue, / the car is on the lane, / and the bell is for you.')
    if (ctx.state.items.includes('bell') === false) ctx.fail('No bell. Bell-Nation is on Rue de Rivoli.')
    const pts: XZ[] = []
    for (let i = 0; i < K.vigilantePoints; i++) pts.push(randPoint(ctx, 150, 450, pts[i - 1]))
    ctx.objective('Ring your bell at the parked cars (ride past).')
    const n = await ctx.collect(pts, { label: 'Car in the bike lane', all: true, timeLimit: Math.round(chainLength(ctx, pts) / K.mps * K.slack + 30) })
    await ctx.say('lenteur', `${n} cars bell-ed. The Republic thanks you. I will take the credit.`)
  },
}

// ---------------------------------------------------------------- Croissant Frenzy
const frenzy: MissionDef = {
  id: 'side-croissant-frenzy', title: 'Croissant Frenzy', giver: 'doc', kind: 'side', repeatable: true, at: 'docAlley',
  blurb: `Collect ${K.frenzyPoints} croissants in ${K.frenzySeconds} s.`, reward: { money: 20, respect: 1 },
  passText: 'The pharmacy is, legally, a bakery now.',
  async run(ctx) {
    await ctx.say('doc', '*whisper* Eight croissants, sixty seconds. They are not drugs. Please do not ask a doctor about that.')
    const pts = around(ctx, K.frenzyPoints, K.frenzyRadius)
    const n = await ctx.collect(pts, { timeLimit: K.frenzySeconds, label: 'Croissants', all: false })
    if (n === 0) ctx.fail('Not one croissant. Doc is hurt.')
    ctx.reward(n * 25, n >= K.frenzyPoints ? 2 : 0)
    await ctx.say('doc', n >= K.frenzyPoints ? 'All of them! Suspicious. Impressive. Mostly suspicious.' : `${n} croissants. The pastry gods are unmoved.`)
  },
}

// ---------------------------------------------------------------- Josette
const longCon: MissionDef = {
  id: 'side-long-con', title: 'The Long Con', giver: 'josette', kind: 'side', requires: ['story2'], at: 'josetteFlat',
  blurb: 'Steal a Brompton. Then return it to its owner. Josette says there is a point.',
  reward: { money: 150, respect: 3 }, passText: 'Wisdom is a bicycle you give back with a sticker on it.',
  async run(ctx) {
    await ctx.say('josette', 'Biscuit, dear? There is a lovely little Brompton parked near the park. Take it, then give it back.')
    await ctx.say('josette', 'The owner will be so relieved that they will pay a reward. At my age we call that "a pension".')
    const c = await ctx.choose('jm', 'Josette smiles sweetly. It is terrifying.', ['Steal it, return it. Fine.', 'Steal it, sell it. Obviously.'])
    const spot = randPoint(ctx, 300, 800)
    await ctx.stealBike({ at: spot, bike: 'brompton', label: 'Brompton', timeLimit: 240 })
    ctx.setWanted(1)
    const owner = randPoint(ctx, 500, 1100, spot)
    if (c === 1) {
      ctx.objective("Fence the Brompton at Gérard's.")
      await ctx.goTo('gerardShop', { radius: 30, label: "Gérard's (the fence)" })
      ctx.setWanted(0)
      await ctx.say('gerard', 'A Brompton! Neveu! I did not ask where it came from. Here is forty euros and no follow-up questions.')
      await ctx.say('josette', '(on the phone) Selling it, dear? Well. It is a living. But a pension is better.')
      ctx.reward(40, -1)
      ctx.rel('josette', -2)
      ctx.state.flags.__noReward = true   // the fence's €40 is the whole pay: the runner skips the €150 reward
      return
    }
    ctx.objective('Return the Brompton to its owner.')
    await ctx.goTo(owner, { radius: 30, label: 'Owner' })
    ctx.setWanted(0)
    await ctx.say('stranger', 'OWNER: My bike! It was stolen an hour ago! And here you are, bringing it back! There are still good people.')
    await ctx.say('jm', '(It is, technically, the best-laundered favour in Paris.)')
    ctx.reward(100, 1)
    ctx.rel('josette', 5)
  },
}

const oldSchool: MissionDef = {
  id: 'side-old-school', title: 'Old School', giver: 'josette', kind: 'side', requires: ['side-long-con'], at: 'josetteFlat',
  blurb: 'Steal a penny-farthing and ride it to a museum.',
  reward: { money: 220, respect: 4 }, passText: 'It is not a bike, it is a pose.',
  async run(ctx) {
    await ctx.say('josette', 'In 1964 I stole a penny-farthing off a duke. Different era. The seat was higher.')
    await ctx.say('josette', 'There is one near the river now. Take it to the Orsay. It is a museum. It will think it has come home.')
    const spot = randPoint(ctx, 300, 900)
    await ctx.stealBike({ at: spot, bike: 'penny-farthing', label: 'Penny-farthing', timeLimit: 300 })
    ctx.objective('Ride the penny-farthing to the Musée d\'Orsay.')
    chatter(ctx, 'josette', ['Josette: Keep your chin up, dear! And your centre of gravity!'], 1)
    await ctx.goTo('orsay', { radius: 40, label: "Musée d'Orsay", timeLimit: 600 })
    ctx.setWanted(0)
    await ctx.say('stranger', 'CURATOR: Is that... a 1871 original? Please come in. Please, sir. Do not park it. Do not.')
    await ctx.say('jm', 'It is a donation. I am a patron of the arts.')
    ctx.rel('josette', 6)
  },
}

// ---------------------------------------------------------------- Zoé
const REVIEWS = [
  ['★★★★★ "fast. did not make eye contact. perfect."', '★★ "bag was warm. i wanted cold. also you are old."'],
  ['★★★★ "arrived. the soup did too. mostly."', '★ "wrong building. he kept riding. respect."'],
  ['★★★★★ "he bowed. i do not know why. 10/10."', '★★★ "good food, weird calves."'],
]
const rush: MissionDef = {
  id: 'side-delivery-rush', title: "Zoé's Delivery Rush", giver: 'zoe', kind: 'side', repeatable: true, requires: ['story5'], at: 'zoeSpot',
  blurb: 'Three chained food deliveries, each timed. Customers will review you.',
  reward: { money: 100, respect: 2 }, passText: 'average rating: 3.7. it is fine. ok.',
  async run(ctx) {
    await ctx.say('zoe', 'three orders. back to back. dont be late. or do. ill just watch.')
    let here = ctx.world.pos()
    for (let i = 0; i < 3; i++) {
      const pu = randPoint(ctx, 250, 700, here), dr = randPoint(ctx, 300, 800, pu)
      const food = ['pad thai', 'ramen', 'crêpes', 'a suspicious quiche'][Math.floor(Math.random() * 4)]
      ctx.objective(`Order ${i + 1}/3: pick up ${food}.`)
      await ctx.deliver({ pickup: pu, dropoff: dr, cargo: food, timeLimit: limit(ctx, ctx.world.pos(), pu, 0) + limit(ctx, pu, dr, 15) })
      await ctx.radio('stranger', 'CUSTOMER: ' + rnd(REVIEWS[i]))
      ctx.reward(25, 0)
      here = dr
    }
    await ctx.say('zoe', 'not terrible. dont let it go to your calves.')
    ctx.rel('zoe', 4)
  },
}

// ---------------------------------------------------------------- Gérard
const baguette: MissionDef = {
  id: 'side-baguette-run', title: 'Before It Goes Stale', giver: 'gerard', kind: 'side', requires: ['story1'], at: 'gerardShop',
  blurb: 'Fetch a baguette from the boulangerie and bring it back, fast.',
  reward: { money: 60, respect: 1 }, passText: 'The baguette was still, technically, a baguette.',
  async run(ctx) {
    await ctx.say('gerard', 'Neveu! Baguette! Boulangerie on Rue de Bretagne! Back in four minutes or it goes stale. I have a client.')
    const c = await ctx.choose('jm', 'Gérard looks hopeful.', ['A client?', 'Which boulangerie?'])
    await ctx.say('gerard', c === 0 ? 'A... person. Who may buy a bike. In the abstract.' : 'The good one! The one that still lets me pay on Thursday!')
    const shop = LL(48.8636, 2.3615)
    await ctx.goTo(shop, { radius: 25, label: 'Boulangerie', timeLimit: limit(ctx, ctx.world.pos(), shop) })
    await ctx.say('stranger', 'BAKER: Gérard\'s nephew? He owes us fourteen baguettes. Take this one. And tell him it is the last.')
    ctx.objective('Back to Gérard before it goes stale!')
    await ctx.goTo('gerardShop', { radius: 30, label: 'Gérard', timeLimit: limit(ctx, shop, 'gerardShop', 5) })
    await ctx.say('gerard', 'Perfect! Crunchy! The client... has left. But we eat well tonight!')
  },
}

const date: MissionDef = {
  id: 'side-tontons-date', title: "Tonton's Date", giver: 'gerard', kind: 'side', requires: ['side-baguette-run'], at: 'gerardShop',
  blurb: "Follow Gérard's crush on a bike, from a distance, to see if she likes cycling.",
  reward: { money: 130, respect: 2 }, passText: 'She likes cycling. This is a dangerous amount of information.',
  async run(ctx) {
    await ctx.say('gerard', 'Neveu. Her name is Colette. She buys inner tubes. Inner tubes, JM!')
    await ctx.say('gerard', 'Follow her. Not creepily. Cyclistically. See if she likes bike rides. Take notes.')
    const c = await ctx.choose('jm', 'This is a bad idea.', ['Do it, discreetly', 'Do it, with binoculars (no)'])
    if (c === 1) await ctx.say('gerard', 'No binoculars! Just your eyes! And your devotion!')
    ctx.objective('Find Colette at Place des Vosges.')
    await ctx.goTo('placeVosges', { radius: 40, label: 'Colette (Place des Vosges)', timeLimit: limit(ctx, ctx.world.pos(), 'placeVosges', 30) })
    await ctx.follow({ from: 'placeVosges', to: 'luxembourg', mps: 5.5, label: 'Colette', maxGap: 90, minGap: 8 })
    await ctx.say('jm', '(Colette stops, laughs, pets a dog, buys a croissant, and pedals off. She seems to like cycling.)')
    ctx.text('gerard', 'Well?? Does she?? Tell me everything! Also lend me twenty euros!')
    ctx.rel('gerard', 5)
  },
}

// ---------------------------------------------------------------- Lenteur / PAX / Doc / Mime
const community: MissionDef = {
  id: 'side-community-service', title: 'Community Service', giver: 'lenteur', kind: 'side', requires: ['story4'], at: 'commissariat',
  blurb: 'Ride slowly through a pedestrian zone: under 4 m/s for 30 s. Do not scare the strollers.',
  reward: { money: 110, respect: 3 }, passText: 'Slow is smooth, smooth is lawful.',
  async run(ctx) {
    await ctx.say('lenteur', 'Your bike lane violations are sentenced to Community Service. Ride slowly through the Champs. Gently. Like a swan, if swans had a Highway Code.')
    ctx.objective('Ride to the Champs-Élysées.')
    await ctx.goTo('champs', { radius: 60, label: 'Pedestrian zone' })
    ctx.objective(`Ride slowly! Under ${K.slowSpeed} m/s for ${K.slowSeconds} s.`)
    let slow = 0, fast = 0, last = ctx.world.time()
    const zone = ctx.at('champs')
    await ctx.waitFor(() => {
      const t = ctx.world.time(), dt = Math.min(t - last, 0.5); last = t
      const p = ctx.world.pos()
      if (Math.hypot(p.x - zone.x, p.z - zone.z) > K.slowZone) return false // stay in the zone to count
      if (ctx.world.speed() > K.fastLimit) fast += dt
      else if (ctx.world.speed() < K.slowSpeed) slow += dt
      if (fast > K.slowFail) return true
      ctx.objective(`Slow does it: ${Math.floor(slow)}/${K.slowSeconds} s`)
      return slow >= K.slowSeconds
    }, { timeLimit: 240, failText: 'You never got your swan on.' })
    if (fast > K.slowFail) ctx.fail('Too fast! A grandmother filed a complaint.')
    await ctx.say('lenteur', 'Poetry: "The bell is ringing / The wheel is slowly turning / My heart is also slow." I am so moved. You are free.')
  },
}

const beta: MissionDef = {
  id: 'side-beta-test', title: 'Beta Test', giver: 'pax', kind: 'side', requires: ['story6'], at: 'paxHQ',
  blurb: 'Ride a Vélib to PAX\'s campus. He live-tweets. Yes, he pays you.',
  reward: { money: 150, respect: 1 }, passText: 'Your journey has been disrupted.',
  async run(ctx) {
    await ctx.say('pax', 'JM! Disrupt your commute! I need a human to ride a Vélib from the Hôtel de Ville to my campus. For research. And for engagement.')
    const c = await ctx.choose('jm', 'He is holding a phone on a selfie stick.', ['Fine, but I am keeping the tweet money', 'I will ride it. I will hate it.'])
    await ctx.stealBike({ at: 'hotelDeVille', bike: 'velib', label: 'Vélib at the Hôtel de Ville', timeLimit: limit(ctx, ctx.world.pos(), 'hotelDeVille', 60) })
    chatter(ctx, 'pax', ['PAX: Live-tweeting: a man is riding a heavy bicycle. It is 2025. Why. #mobilityaslifestyle', 'PAX: Update: he is sweating. Our scooters do not sweat. #synergy', 'PAX: 4.2M impressions. Thank you, JM, for your content.'], 10)
    ctx.objective('Ride the Vélib to the Trottinette.ai Campus.')
    await ctx.goTo('paxHQ', { radius: 50, label: 'Campus', timeLimit: limit(ctx, 'hotelDeVille', 'paxHQ', 120) })
    ctx.setWanted(0)
    await ctx.say('pax', c === 0 ? 'Your equity is a share of a tweet. Congratulations!' : 'Thank you. The feedback is: you suffered. We will reflect that in the pricing.')
    ctx.rel('pax', -2)
  },
}

const trial: MissionDef = {
  id: 'side-clinical-trial', title: 'Clinical Trial', giver: 'doc', kind: 'side', requires: ['story3'], at: 'docAlley',
  blurb: 'Drink an espresso boost and hit the checkpoints fast. Side effects: comedy.',
  reward: { money: 200, respect: 3 }, passText: 'No medical claims were made.',
  async run(ctx) {
    await ctx.say('doc', '*whisper* Take this espresso. It is legal-ish. The side effects include speed, optimism and a sudden fear of pigeons.')
    await ctx.say('doc', 'Signing here means you waive everything. The page is very long. It is in Latin. And it is on fire. Metaphorically.')
    const c = await ctx.choose('jm', 'He offers a tiny cup.', ['Drink it', 'Drink it and ask what the fire is'])
    if (c === 1) await ctx.say('doc', 'Metaphorical. Mostly.')
    ctx.world.banner('ESPRESSO', 'Bzzzzz.', 1800)
    const pts = [randPoint(ctx, 250, 500)]
    pts.push(randPoint(ctx, 250, 500, pts[0]), randPoint(ctx, 250, 500, pts[1]), randPoint(ctx, 250, 500, pts[2]))
    ctx.objective('Hit the checkpoints!')
    chatter(ctx, 'doc', ['Doc: Side effect one: you can hear colours. Side effect two: they are all beige.'], 1)
    const total = pts.reduce((s, p, i) => s + (ctx.world.routeLength(i ? pts[i - 1] : ctx.world.pos(), p) ?? 400), 0)
    const r = await ctx.checkpoints(pts, { timeLimit: Math.round(total / 6 + 30), label: 'Trial' })
    await ctx.say('doc', `${Math.round(r.seconds)} seconds! *whisper* Wonderful. Terrifying. Please come back for the follow-up.`)
    ctx.rel('doc', 5)
  },
}

const invisible: MissionDef = {
  id: 'side-invisible-bike', title: 'Invisible Bike', giver: 'mime', kind: 'side', requires: ['story7'], at: 'mimeCorner',
  blurb: 'The Mime has an invisible bike. You will ride it. There is no discussion.',
  reward: { money: 80, respect: 5 }, passText: '*bows to nobody in particular*',
  async run(ctx) {
    await ctx.say('mime', '*pretends to unlock an invisible bike. It takes a long time.*')
    await ctx.say('mime', '*hands you the invisible key. It is heavy. You can tell it is heavy.*')
    const c = await ctx.choose('jm', 'You are standing beside nothing.', ['Take the key', 'Take the key and say "bonjour, bike"'])
    if (c === 1) await ctx.say('mime', '*the bike says nothing, politely.*')
    ctx.objective('Stand still and mount the invisible bike (hold still 5 s).')
    await holdStill(ctx, 5)
    await ctx.say('mime', '*applauds. The applause is silent. The pigeons look up.*')
    ctx.objective('Ride the invisible bike in a box: Sacré-Cœur, then back.')
    await ctx.goTo('sacreCoeur', { radius: 40, label: 'Sacré-Cœur', timeLimit: 400 })
    await ctx.say('mime', '*pretends to hit an invisible wall. You do too. It is oddly moving.*')
    ctx.objective('Return the invisible bike.')
    await ctx.goTo('mimeCorner', { radius: 30, label: 'Mime', timeLimit: 400 })
    await holdStill(ctx, 3)
    await ctx.say('mime', '*refunds your deposit. There is no deposit. You feel it anyway.*')
    ctx.rel('mime', 6)
  },
}

export const SIDE: MissionDef[] = [...KEVIN, taxi, vigilante, frenzy, longCon, oldSchool, rush, baguette, date, community, beta, trial, invisible]
