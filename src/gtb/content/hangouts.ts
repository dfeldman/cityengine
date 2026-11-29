/**
 * Hangouts: the big crime games' "hang out with a friend / go on a date" activities, parodied. All repeatable.
 *   ZOÉ DATES   — she offers three of seven dates (each a different rule); the 5th and 10th are fixed special scenes.
 *   GÉRARD      — the needy-cousin "let's go bowling" call: boulangerie / pétanque / three-hour lunch / Tour on a bar TV.
 *                 Refuse and he texts sadder and sadder.
 *   JOSETTE TEA — an errand ride, then one chapter of her 1968 caper (five in all).
 * Rules, one per activity: sunset deadline · fragile crêpes · race (loser buys) · earbud-cable speed ceiling ·
 *   diagnosis dialogue · picnic scavenger before midnight · BMX stop-start reps · follow her (5th) · never stop (10th) ·
 *   last baguette (decaying stock) · pétanque (stop close from speed) · lunch (stay put) · bar TV (hold the breakaway
 *   pace band) · pills (deadline) · bolt cutters (lose the heat) · wool (collect) · Raymond (follow, don't overtake) ·
 *   lilies (fragile).
 * Chronology: Zoé's mother Nadia was born in 1968, so the caper is Josette's with Yamina Benali, Zoé's GRANDMOTHER —
 * and the baby asleep in the getaway trailer was Nadia. Flags: dates_n, date_last, date5_key, date10_said,
 * gerard_hang_n, gerard_refused, josette_tea_n.
 */
import type { MissionCtx, MissionDef, Place, Speaker, XZ, GtbState } from '../api.ts'
import type { GtbWorldExtras } from '../world.ts'
import { MISSION_MOOD } from './score.ts'

const K = {
  mps: 7, slack: 1.4, stillMps: 0.8,
  // Zoé dates
  dateMoney: 30, dateRespect: 2,
  sunsetSlack: 1.25, sunsetExtra: 25, // deadline to the top of Montmartre
  crepeFragile: 4.2, crepeExtra: 60,
  raceRivalMps: 7.6, raceStake: 25,
  cableMps: 6.5, cableGrace: 1.2, cableYanks: 4, // the shared earbud: over this and it pops out
  picnicExtra: 120, picnicRadius: 380,
  bmxReps: 3, bmxFast: 6, bmxStopWithin: 2.5, bmxHold: 1.5, bmxRepSeconds: 40,
  followMps: 6.2, followGap: 70,
  neverStopGrace: 2.5, neverStopArm: 3,
  // Gérard
  hangMoney: 15, hangRespect: 1,
  baguettesStart: 12, baguetteEvery: 9, // one sells every N seconds
  boulePrime: 7, bouleTimeout: 120, bouleMax: 40, // arm above N m/s, judged where you stop
  lunchSeconds: 45, lunchRadius: 18, lunchTimeout: 240,
  tvCues: 5, tvGap: 9, tvBand: 1.6, tvNeed: 4,
  // Josette
  pillsExtra: 30, cuttersStars: 1, woolBalls: 3, woolRadius: 260, woolExtra: 150,
  raymondMps: 4.5, raymondMax: 70, raymondMin: 6, liliesFragile: 3.6,
  teaMoney: 20, teaRespect: 2,
}

const LL = (lat: number, lon: number) => ({ lat, lon })
function d2(a: XZ, b: XZ): number { return Math.hypot(a.x - b.x, a.z - b.z) }
function dist(ctx: MissionCtx, a: Place, b: Place): number {
  const A = ctx.at(a), B = ctx.at(b)
  return ctx.world.routeLength(A, B) ?? d2(A, B) * 1.4
}
function limit(ctx: MissionCtx, a: Place, b: Place, extra = 20, slack = K.slack): number {
  return Math.round(dist(ctx, a, b) / K.mps * slack + extra)
}
function chatter(ctx: MissionCtx, who: Speaker, lines: string[], gap: number): void {
  void (async () => {
    try { for (const l of lines) { await ctx.radio(who, l); await ctx.wait(gap) } } catch { /* mission over */ }
  })()
}
function clock(ctx: MissionCtx): () => number {
  let last = ctx.world.time()
  return () => { const t = ctx.world.time(), dt = Math.min(0.5, Math.max(0, t - last)); last = t; return dt }
}
function objective(ctx: MissionCtx): (t: string) => void { let last = ''; return t => { if (t !== last) { last = t; ctx.objective(t) } } }
async function rolling(ctx: MissionCtx, mps: number, timeLimit = 90): Promise<void> {
  await ctx.waitFor(() => !ctx.world.paused() && ctx.world.speed() > mps, { timeLimit, failText: 'You never got going. The moment passed.' })
}
async function withWaypoint<T>(ctx: MissionCtx, fn: () => Promise<T>): Promise<T> { try { return await fn() } finally { ctx.world.setWaypoint(null) } }
function pick<T>(a: readonly T[]): T { return a[Math.floor(Math.random() * a.length)] }
function shuffle<T>(a: readonly T[]): T[] { const b = [...a]; for (let i = b.length - 1; i > 0; i--) { const j = Math.floor(Math.random() * (i + 1)); [b[i], b[j]] = [b[j], b[i]] } return b }
const num = (s: GtbState, k: string) => Number(s.flags[k] ?? 0) || 0
const has = (s: GtbState, id: string) => s.done.includes(id)

// ================================================================================================ ZOÉ DATES

/** where the story stands for her: 'early' (just stopped being rivals), 'secret' (the PAX debt, JM half-knows), 'after' */
type Phase = 'early' | 'secret' | 'after'
function phase(s: GtbState): Phase { return has(s, 'story9') ? 'after' : has(s, 'story6') ? 'secret' : 'early' }
function zr(s: GtbState): number { return s.rel.zoe ?? 0 }

/** ride-mode banter that deepens with rel and story: teasing early, real talk later */
function banter(s: GtbState): string[] {
  const r = zr(s), p = phase(s)
  const tease = [
    'zoe: you signal turns. with your ARM. like a dad in a documentary',
    'zoe: nice calves. that\'s not a compliment, it\'s an observation. they\'re very… present',
    'zoe: if you draft me i will brake. i will brake and feel nothing',
    'zoe: ok boomer-on-a-bike, keep up',
  ]
  const warm = [
    'zoe: you know what\'s weird. i don\'t mind the noise you make breathing. i mind everyone\'s noise',
    'zoe: tell me one thing about the tour. not the ban. a good thing',
    'zoe: gérard texted me a heart. a red one. i don\'t know what we are to him. some kind of cheese',
  ]
  const real = p === 'after'
    ? ['zoe: i keep thinking about the shop. mum laughs again. she laughed at a customer yesterday. a REAL one',
      'zoe: you know you never have to ride for anyone. you know that right. …you can ride for me though. if you want. optional',
      'zoe: i lied to you and you came back. i don\'t have a playlist for that. i\'m working on it']
    : p === 'secret'
      ? ['zoe: if i ever did something stupid. hypothetically. like a big one. would you still. you know. ride. never mind',
        'zoe: mum keeps doing the accounts at night. she thinks i don\'t hear the calculator. i hear the calculator',
        'zoe: (she starts to say something three times. on the fourth she just rings her bell at a pigeon)']
      : ['zoe: you rode for other people for twelve years. who\'d you ride for if you got to pick. don\'t answer. i\'m just asking',
        'zoe: mum says i ride like i\'m running away from something. i say i\'m running TO dinner. she doesn\'t buy it']
  const out = [pick(tease)]
  if (r >= 15) out.push(pick(warm))
  if (r >= 40 || p !== 'early') out.push(pick(real))
  return out
}

/** one real-talk choice per date; the deeper option needs her to trust him a bit already */
async function realTalk(ctx: MissionCtx): Promise<void> {
  const s = ctx.state, p = phase(s), r = zr(s)
  if (p === 'early') {
    const c = await ctx.choose('jm', 'zoe: so why the tour. why ride for a team leader for twelve years. you could\'ve been… insufferable on your own',
      ['"Someone had to fetch the bottles." (shrug)', '"I was good at disappearing for someone else."', '"C\'est la vie."'])
    if (c === 1) { ctx.rel('zoe', 7); await ctx.say('zoe', 'zoe: …yeah. i know that one. i\'m good at it too. (she doesn\'t look at you. she does slow down to your pace)') }
    else if (c === 0) { ctx.rel('zoe', 3); await ctx.say('zoe', 'zoe: a bottle boy. a SMUG bottle boy. ok that\'s actually funny') }
    else { ctx.rel('zoe', -3); await ctx.say('zoe', 'zoe: "c\'est la vie". you say that like a door closing. i can hear the latch') }
  } else if (p === 'secret') {
    const opts = ['"Is it the shop? You can tell me."', '"Whatever it is, I\'m still riding next to you."', 'Say nothing. Ring your bell at the pigeon too.']
    const c = await ctx.choose('jm', 'zoe: mum asked about you. she asked if you\'re "the smug one". i said yes. she said good, smug men don\'t run. …do you run?', opts)
    if (c === 1) { ctx.rel('zoe', r >= 30 ? 10 : 6); await ctx.say('zoe', 'zoe: …ok. ok. don\'t say it like that, i have to ride with this face now') }
    else if (c === 0) { ctx.rel('zoe', -2); await ctx.say('zoe', 'zoe: the shop\'s fine. i\'ve got it. (she\'s got it the way a man on a ledge has got it)') }
    else { ctx.rel('zoe', 4); await ctx.say('zoe', '(two bells. the pigeon leaves, outraged. she laughs — properly, once, like it got out without asking)') }
  } else {
    const c = await ctx.choose('jm', 'zoe: so what do you WANT. not "c\'est la vie". a thing. a stupid real thing',
      ['"A shop with two names on the sign."', '"To ride somewhere I chose. With you."', '"A nap. Then the shop thing."'])
    ctx.rel('zoe', c === 2 ? 5 : 8)
    await ctx.say('zoe', c === 0 ? 'zoe: benali first. alphabetical. that\'s not negotiable, that\'s the alphabet' : c === 1 ? 'zoe: …that\'s the worst thing you\'ve ever said and i\'m keeping it' : 'zoe: honest. gross. correct. nap then shop')
  }
}

interface DateDef { id: string; title: string; pitch: string; run(ctx: MissionCtx): Promise<void> }

const BUTTE = LL(48.8858, 2.3436) // the top of the Montmartre streets (the steps are not rideable)
const MOUFFETARD = LL(48.8430, 2.3497), PONT_DES_ARTS = LL(48.8583, 2.3375)
const QUAI_LEGS = [LL(48.8570, 2.3480), LL(48.8590, 2.3380), LL(48.8603, 2.3270)]
const BENALI = LL(48.8718, 2.3779)
const CHAMP_DE_MARS = LL(48.8556, 2.2986)

const sunset: DateDef = {
  id: 'sunset', title: 'Sunset at Sacré-Cœur', pitch: 'sunset at sacré-cœur. we have to be at the top before it goes. i\'m not watching half a sun',
  async run(ctx) {
    ctx.companion('zoe')
    const dest = ctx.at(BUTTE), t0 = ctx.world.time(), lim = limit(ctx, ctx.world.pos(), BUTTE, K.sunsetExtra, K.sunsetSlack)
    const obj = objective(ctx)
    chatter(ctx, 'zoe', banter(ctx.state), 14)
    ctx.world.setWaypoint(dest, 'Sacré-Cœur (before sunset)')
    let late = false
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const left = lim - (ctx.world.time() - t0)
      if (left <= 0) { late = true; return true }
      obj(`Sunset at Sacré-Cœur — the sun: ${'☀️'.repeat(Math.max(1, Math.ceil(left / lim * 5)))} ${Math.ceil(left)} s`)
      return d2(ctx.world.pos(), dest) <= 35
    }))
    ctx.objective(null)
    if (late) {
      await ctx.say('zoe', 'zoe: (the sun has gone. the city switches its lights on one street at a time, like it\'s nervous) …we missed it')
      await ctx.say('zoe', 'zoe: honestly? this is better. nobody else is looking at THIS. it\'s just ours. don\'t tell anyone i said "ours"')
      ctx.rel('zoe', 2)
    } else {
      await ctx.say('zoe', 'zoe: (the whole of paris goes orange. even the scooters look nice. that\'s how good this is)')
      ctx.reward(10, 1)
    }
    await realTalk(ctx)
  },
}

const crepes: DateDef = {
  id: 'crepes', title: 'Crêpe Run', pitch: 'crêpe run. rue mouffetard, the good place. you carry them. if you brake like a tourist they fold',
  async run(ctx) {
    ctx.companion('zoe')
    chatter(ctx, 'zoe', ['zoe: complète for me. sugar-lemon for you. you look like a sugar-lemon. that\'s not an insult. it\'s a diagnosis', ...banter(ctx.state)], 16)
    await ctx.deliver({ pickup: MOUFFETARD, dropoff: PONT_DES_ARTS, cargo: 'two crêpes (hot, floppy)', fragile: K.crepeFragile,
      timeLimit: limit(ctx, ctx.world.pos(), MOUFFETARD, 0) + limit(ctx, MOUFFETARD, PONT_DES_ARTS, K.crepeExtra) })
    await ctx.say('zoe', 'zoe: (the crêpes are intact. she eats hers in four bites and half of yours in three) tax. for the view')
    const c = await ctx.choose('jm', 'There is lemon on her chin.', ['Tell her.', 'Don\'t tell her. Enjoy this.', 'Wipe it off with your thumb.'])
    if (c === 2) { ctx.rel('zoe', zr(ctx.state) >= 25 ? 8 : -4); await ctx.say('zoe', zr(ctx.state) >= 25 ? 'zoe: …ok. (she is very interested in the river all of a sudden)' : 'zoe: did you just. with your THUMB. we\'re not there. we are on a bridge, not THERE') }
    else if (c === 1) { ctx.rel('zoe', -2); await ctx.say('zoe', 'zoe: (she finds out from a tourist\'s photo four minutes later) you KNEW. you\'re dead to me. pass the napkin') }
    else { ctx.rel('zoe', 3); await ctx.say('zoe', 'zoe: thanks. most people let me walk around like that. people are cowards') }
    await realTalk(ctx)
  },
}

const race: DateDef = {
  id: 'race', title: 'Race to the Eiffel Tower', pitch: 'race you to the eiffel tower. loser buys. i\'m already hungry so i\'m going to win',
  async run(ctx) {
    await ctx.say('zoe', 'zoe: three, two — (she is already gone on "three")')
    const r = await ctx.checkpoints([LL(48.8620, 2.3200), 'eiffel'], { rival: { name: 'Zoé', mps: K.raceRivalMps }, label: 'Race Zoé', timeLimit: limit(ctx, ctx.world.pos(), 'eiffel', 120, 1.8) })
    ctx.companion('zoe')
    if (r.beatRival) {
      ctx.reward(K.raceStake, 1)
      await ctx.say('zoe', 'zoe: you took the quai. you took MY quai. (she buys you a gaufre and stares at you while you eat it) i hope it\'s dry')
      ctx.rel('zoe', 3)
    } else {
      ctx.reward(-K.raceStake, 0)
      await ctx.say('zoe', 'zoe: (sitting on a bench, legs crossed, like she\'s been here since the 1889 World Fair) two gaufres. the big ones. chantilly. you\'re paying, bottle boy')
      ctx.rel('zoe', 2)
    }
    chatter(ctx, 'zoe', banter(ctx.state), 10)
    await ctx.wait(4)
    await realTalk(ctx)
  },
}

const SONGS = [
  { song: '♪ a Rachid Taha bootleg recorded on a phone in a bar, the crowd louder than the band', a: 'zoe: rate it. honestly. out of ten', right: 0, opts: ['Eleven.', 'Six. The crowd is off-key.', 'Who?'] },
  { song: '♪ a French yé-yé song from 1966 about a boy on a Vespa who never calls', a: 'zoe: mum\'s. she sings it at the till. rate it', right: 1, opts: ['Corny.', 'A boy on a Vespa. He should\'ve had a bike.', 'Skip.'] },
  { song: '♪ a song that is entirely a bicycle bell and a woman sighing. it is called "j"', a: 'zoe: that one\'s new. that one\'s not. it\'s nothing. rate it. don\'t rate it', right: 2, opts: ['Three. Too much bell.', 'Is it about Johnny Hallyday?', 'Play it again.'] },
]
const playlist: DateDef = {
  id: 'quays', title: 'The Quays, With Her Playlist', pitch: 'quays. the playlist. the do not open one. one earbud each, so if you ride like a lunatic the cable pops',
  async run(ctx) {
    ctx.companion('zoe')
    const obj = objective(ctx)
    let yanks = 0, right = 0
    for (let i = 0; i < SONGS.length; i++) {
      const s = SONGS[i], dest = ctx.at(QUAI_LEGS[i]), tick = clock(ctx)
      let over = 0, popped = false
      chatter(ctx, 'zoe', [s.song, ...(i === 0 ? banter(ctx.state).slice(0, 1) : [])], 9)
      ctx.world.setWaypoint(dest, `Quai — song ${i + 1}`)
      await withWaypoint(ctx, () => ctx.waitFor(() => {
        const dt = tick()
        if (ctx.world.paused()) return false
        if (ctx.world.speed() > K.cableMps) { over += dt; if (over > K.cableGrace && !popped) { popped = true; yanks++; ctx.world.note(`🎧 Earbud yanked! (${yanks}/${K.cableYanks})`); if (yanks >= K.cableYanks) ctx.fail('zoe: that\'s it. you get your own earbuds. and your own life') } }
        else { over = 0; popped = false }
        obj(`Quays with Zoé — stay under ${K.cableMps} m/s or the earbud pops. ${ctx.world.speed().toFixed(1)} m/s · yanks ${yanks}`)
        return d2(ctx.world.pos(), dest) <= 30
      }, { timeLimit: limit(ctx, ctx.world.pos(), dest, 120, 2.4) }))
      const k = await ctx.choose('jm', s.a, s.opts)
      if (k === s.right) { right++; ctx.rel('zoe', 3) }
      await ctx.say('zoe', k === s.right ? pick(['zoe: …correct answer. annoying', 'zoe: (she turns it up. that\'s the review)', 'zoe: ok. you can stay']) : pick(['zoe: wrong. but bravely', 'zoe: (she takes the earbud back for one song. then gives it back)']))
    }
    ctx.objective(null)
    if (right === SONGS.length) await ctx.say('zoe', 'zoe: three out of three. there\'s a fourth song. it\'s not finished. you\'re not ready. i\'m not ready. it\'s about a bridge')
    await realTalk(ctx)
  },
}

const REPAIRS = [
  { what: 'a courier\'s bike: it clicks once per pedal stroke, only under load, only uphill, only when she\'s watching', opts: ['Bottom bracket. Dry. Grease it.', 'The chain is haunted.', 'Replace the whole bike.'], right: 0 },
  { what: 'a kid\'s BMX: the back wheel rubs on one side, then the other, like it can\'t decide', opts: ['New tyre.', 'True the wheel — a spoke is loose.', 'Tell the kid to pedal more confidently.'], right: 1 },
  { what: 'Gérard\'s tandem (he dropped it off "for a friend"): the brakes squeal like a kettle in love', opts: ['Bleed the hydraulics.', 'Oil on the rims. Clean them. Toe the pads.', 'It\'s Gérard. It\'s emotional.'], right: 1 },
  { what: 'a Trottinette.ai scooter someone dumped in the doorway. it says "PLEASE LOVE ME" on the screen', opts: ['Unplug it gently.', 'Fix it.', 'Put a pot plant on it and make it a bench.'], right: 2 },
]
const fixBikes: DateDef = {
  id: 'fix', title: 'Fix Bikes at Benali Cycles', pitch: 'come to the shop. mum\'s out. three bikes need fixing and i want to see if your hands are as good as your calves think they are',
  async run(ctx) {
    ctx.companion('zoe')
    chatter(ctx, 'zoe', banter(ctx.state), 15)
    await ctx.goTo(BENALI, { radius: 35, label: 'Benali Cycles', timeLimit: limit(ctx, ctx.world.pos(), BENALI, 90, 2) })
    await ctx.say('zoe', 'zoe: (she throws you an apron. it says "NADIA". it\'s her mum\'s. she doesn\'t mention it. you don\'t mention it) three bikes. diagnose. go')
    let ok = 0
    for (const r of shuffle(REPAIRS).slice(0, 3)) {
      const k = await ctx.choose('jm', `Bench: ${r.what}`, r.opts)
      if (k === r.right) { ok++; await ctx.say('zoe', pick(['zoe: …yeah. that\'s it. (she hands you the right spanner before you ask)', 'zoe: correct. mum would\'ve said it in half the words. still correct'])) }
      else await ctx.say('zoe', pick(['zoe: no. (she fixes it in eleven seconds without looking) watch the hands, not the face', 'zoe: wrong. the bike disagrees with you, and the bike is never wrong']))
    }
    ctx.rel('zoe', ok * 3 - 1)
    ctx.reward(ok * 10, ok)
    await ctx.say('zoe', ok === 3 ? 'zoe: three for three. ok. you can come back. you can have a key. (she does not give you a key) (yet)' : ok ? `zoe: ${ok} out of 3. you\'re a domestique of spanners. useful. loud` : 'zoe: zero. impressive. you can sweep. sweeping is also love. i mean. work. sweeping is work')
    await realTalk(ctx)
  },
}

const PICNIC_ITEMS = ['a baguette tradition', 'a suspiciously ripe Brie (Brigitte\'s, "on loan")', 'one candle and a lighter from a tabac']
const picnic: DateDef = {
  id: 'picnic', title: 'Midnight Picnic', pitch: 'midnight picnic on the champ de mars. we need bread, cheese and a candle and we have until the tower stops sparkling',
  async run(ctx) {
    ctx.companion('zoe')
    const me = ctx.world.pos(), spots: XZ[] = []
    for (let i = 0; i < 3; i++) { const p = ctx.world.randomStreetPoint(me, 120, K.picnicRadius); if (p) spots.push(p) }
    const lim = spots.length * 50 + K.picnicExtra
    const t0 = ctx.world.time()
    chatter(ctx, 'zoe', ['zoe: shopping list: bread, cheese, fire. like cavemen. romantic cavemen', ...banter(ctx.state)], 14)
    const got = spots.length ? await ctx.collect(spots, { label: 'Picnic shopping', timeLimit: lim }) : 0
    const left = Math.max(60, limit(ctx, ctx.world.pos(), CHAMP_DE_MARS, 60, 1.6) + Math.max(0, lim - (ctx.world.time() - t0)) * 0.3)
    await ctx.goTo(CHAMP_DE_MARS, { radius: 45, label: 'Champ de Mars (before midnight)', timeLimit: Math.round(left) })
    const have = PICNIC_ITEMS.slice(0, got)
    await ctx.say('zoe', have.length === 3 ? 'zoe: (the tower sparkles. the candle works. the brie is alive in a way brie shouldn\'t be) …this is good. this is actually good'
      : `zoe: we have ${have.join(' and ') || 'nothing'}. ${have.length ? 'it\'s enough. it\'s weirdly enough' : 'we have grass. and each other. i\'m going to be sick, that was so cheesy'}`)
    ctx.rel('zoe', 2 + got)
    await realTalk(ctx)
  },
}

const bmx: DateDef = {
  id: 'bmx', title: 'Teach JM a BMX Trick', pitch: 'i\'m teaching you a trick. the "fourche": sprint, slam to a dead stop, hold it. if you fall i film it',
  async run(ctx) {
    ctx.companion('zoe')
    await ctx.say('zoe', `zoe: rules. get over ${K.bmxFast} m/s. then stop DEAD within ${K.bmxStopWithin} seconds. then hold still for ${K.bmxHold}. that's a fourche. do ${K.bmxReps}`)
    const obj = objective(ctx)
    let clean = 0
    for (let rep = 1; rep <= K.bmxReps; rep++) {
      let state = 'fast' as 'fast' | 'stop' | 'hold' | 'done' | 'miss', tFast = 0, tStill = 0
      await ctx.waitFor(() => {
        if (ctx.world.paused()) return false
        const v = ctx.world.speed(), t = ctx.world.time()
        if (state === 'fast') { obj(`Fourche ${rep}/${K.bmxReps}: sprint over ${K.bmxFast} m/s (${v.toFixed(1)})`); if (v > K.bmxFast) { state = 'stop'; tFast = t } }
        else if (state === 'stop') {
          const left = K.bmxStopWithin - (t - tFast)
          if (v > K.bmxFast) tFast = t // still sprinting: the window starts when you lift off
          obj(`Fourche ${rep}/${K.bmxReps}: STOP! ${Math.max(0, left).toFixed(1)} s`)
          if (v < K.stillMps) { state = 'hold'; tStill = t } else if (left < 0) state = 'miss'
        } else if (state === 'hold') {
          if (v >= K.stillMps) state = 'miss'
          else { obj(`Fourche ${rep}/${K.bmxReps}: hold it… ${Math.max(0, K.bmxHold - (t - tStill)).toFixed(1)} s`); if (t - tStill >= K.bmxHold) state = 'done' }
        }
        return state === 'done' || state === 'miss'
      }, { timeLimit: K.bmxRepSeconds, failText: 'zoe: ok you\'re just riding around now. lesson over. you\'re very bad. i had fun' })
      if ((state as string) === 'done') { clean++; ctx.world.banner('🚲 FOURCHE!', ['clean', 'cleaner', 'disgustingly clean'][clean - 1] ?? 'clean', 1500) }
      else ctx.world.note('Wobble. Zoé is filming.')
      await ctx.radio('zoe', (state as string) === 'done' ? pick(['zoe: …that was clean. don\'t look at me like that', 'zoe: ok wow. ok. do it again so i know it wasn\'t luck']) : pick(['zoe: you stopped like a fridge falling down stairs', 'zoe: (she is laughing too hard to film. she films anyway)']))
    }
    ctx.objective(null)
    ctx.rel('zoe', clean + 1)
    await ctx.say('zoe', clean === K.bmxReps ? 'zoe: three clean fourches. you\'re officially less embarrassing to be seen with. 12% less' : `zoe: ${clean}/${K.bmxReps}. the video is going in the group chat. there is no group chat. it\'s me. i\'m watching it alone. a lot`)
    await realTalk(ctx)
  },
}

const DATES: DateDef[] = [sunset, crepes, race, playlist, fixBikes, picnic, bmx]

/** the 5th date: she rides ahead to a place she won't name — keep up */
async function fifthDate(ctx: MissionCtx): Promise<void> {
  await ctx.say('zoe', 'zoe: no menu today. follow me. don\'t ask where. if you ask where i\'ll go faster')
  await ctx.follow({ from: ctx.world.pos(), to: BENALI, mps: K.followMps, label: 'Zoé (follow her)', maxGap: K.followGap })
  ctx.companion('zoe')
  await ctx.say('zoe', 'zoe: (a ladder behind Benali Cycles. a flat roof. a ramp made of a door, faded paint, a child\'s height mark: "Z, 9 ans, champion")')
  await ctx.say('zoe', 'zoe: this is where i learned. mum built the ramp out of the old front door. i fell off it four hundred times. she counted. she has a notebook')
  const c = await ctx.choose('jm', 'She sits on the edge, legs dangling over Belleville.', ['Sit next to her. Say nothing.', '"Show me. One jump. For the notebook."', '"Why are you showing me this?"'])
  if (c === 0) { ctx.rel('zoe', 8); await ctx.say('zoe', 'zoe: (after a long minute she leans on your shoulder. a centimetre of lean. it\'s an enormous centimetre)') }
  else if (c === 1) { ctx.rel('zoe', 6); await ctx.say('zoe', 'zoe: (she does it. perfectly. lands, turns, bows.) four hundred and one. write it down, smug. no — remember it') }
  else { ctx.rel('zoe', zr(ctx.state) >= 30 ? 5 : 1); await ctx.say('zoe', 'zoe: because nobody else has been up here. and i wanted. somebody. you. don\'t make it a whole thing. it\'s a roof') }
  await ctx.say('zoe', 'zoe: (she presses a key into your hand. it\'s on a keyring shaped like a spanner) back door. for emergencies. bikes only. probably')
  ctx.state.flags.date5_key = true
}

/** the 10th date: a ride she won't let him stop on — then she says the thing */
async function tenthDate(ctx: MissionCtx): Promise<void> {
  const p = phase(ctx.state)
  await ctx.say('zoe', 'zoe: one ride. pont neuf, then wherever. one rule: we don\'t stop. if we stop i\'ll lose my nerve and talk about gaufres')
  ctx.companion('zoe')
  const obj = objective(ctx), tick = clock(ctx), dest = ctx.at('pontNeuf')
  await rolling(ctx, 2)
  let still = 0, armed = 0
  chatter(ctx, 'zoe', ['zoe: ok. ok ok ok. keep going', 'zoe: ten dates. gérard has a spreadsheet. he showed me. it has a column called "grandchildren?"', 'zoe: almost there. don\'t you dare stop'], 12)
  ctx.world.setWaypoint(dest, 'Pont Neuf (don\'t stop)')
  await withWaypoint(ctx, () => ctx.waitFor(() => {
    const dt = tick(); armed += dt
    if (ctx.world.paused()) return false
    if (armed > K.neverStopArm && ctx.world.speed() < K.stillMps) { still += dt; if (still > K.neverStopGrace) ctx.fail('zoe: you stopped. i lost my nerve. we talked about gaufres. (try again)') } else still = 0
    obj('Ride with Zoé to the Pont Neuf. Do NOT stop.')
    return d2(ctx.world.pos(), dest) <= 35
  }, { timeLimit: limit(ctx, ctx.world.pos(), dest, 120, 2) }))
  ctx.objective(null)
  await ctx.say('zoe', p === 'after'
    ? 'zoe: i messed up and you came back. so here it is. out loud. like an idiot. i love you. that\'s it. that\'s the whole song. the one called "j"'
    : p === 'secret'
      ? 'zoe: there\'s a thing i can\'t tell you yet. but here\'s a thing i can. i\'d choose you. on any team. in any race. even the ones i\'d lose'
      : 'zoe: i don\'t do this. i don\'t ride WITH people. and i\'ve done it ten times with you. so. that\'s a sentence. i\'m done with it')
  const c = await ctx.choose('jm', 'The river does the thing rivers do in films.', ['"Me too. No — not c\'est la vie. Me too."', 'Kiss her.', '"C\'est la vie." (and smile, so she knows it\'s a joke)'])
  if (c === 0) { ctx.rel('zoe', 10); await ctx.say('zoe', 'zoe: …ok. good. great. (she rings her bell. twice. that\'s the whole reply. it\'s plenty)') }
  else if (c === 1) { ctx.rel('zoe', zr(ctx.state) >= 30 ? 10 : 4); await ctx.say('narrator', 'A bateau-mouche passes underneath. Two hundred tourists applaud. Zoé gives them the finger without looking. She is smiling.') }
  else { ctx.rel('zoe', zr(ctx.state) >= 50 ? 6 : -3); await ctx.say('zoe', zr(ctx.state) >= 50 ? 'zoe: (she laughs.) you know what, it sounds different now. it sounds like yes' : 'zoe: …wow. ok. i\'ll put that in the song. as the bad verse') }
  ctx.state.flags.date10_said = true
  ctx.text('gerard', 'NEVEU. Josette saw you on the Pont Neuf. JOSETTE. She is 82 and she CRIED. I am updating the spreadsheet. 💍💍💍')
}

let datePass = ''
const zoeDate: MissionDef = {
  id: 'hangout-zoe-date', title: 'Date with Zoé', giver: 'zoe', kind: 'side', requires: ['story5'], at: 'zoeSpot', repeatable: true,
  available: s => !(has(s, 'story8') && !has(s, 'story9')),
  blurb: 'Zoé has three ideas and opinions about all of them. It is not a date. It is a date.',
  reward: { money: K.dateMoney, respect: K.dateRespect },
  get passText() { return datePass },
  async run(ctx) {
    const s = ctx.state, n = num(s, 'dates_n') + 1
    datePass = ''
    if (n === 5) { await fifthDate(ctx); datePass = 'DATE 5 — she gave you a key. You have checked it is still in your pocket nine times.' }
    else if (n === 10) { await tenthDate(ctx); datePass = 'DATE 10 — she said the thing. Gérard has started knitting something small.' }
    else {
      const last = String(s.flags.date_last ?? '')
      const offer = shuffle(DATES.filter(d => d.id !== last)).slice(0, 3)
      const opener = n === 1 ? 'zoe: this is not a date. it\'s an activity. pick one. fast, before i change my mind'
        : zr(s) >= 40 ? 'zoe: hi. (she was waiting. she pretends she wasn\'t) i made a list. obviously. pick'
          : 'zoe: you again. fine. options:'
      const k = await ctx.choose('zoe', `${opener}\n${offer.map((d, i) => `${i + 1}. ${d.pitch}`).join('\n')}`, [...offer.map(d => d.title), 'You pick.'])
      const d = k < offer.length ? offer[k] : pick(offer)
      if (k === offer.length) await ctx.say('zoe', `zoe: a man who lets me choose. suspicious. ${d.title.toLowerCase()}. obviously`)
      ;(ctx.world as Partial<GtbWorldExtras>).setTimeOfDay?.(MISSION_MOOD[`date:${d.id}`] ?? null) // the engine restores the hour at the end
      await d.run(ctx)
      s.flags.date_last = d.id
      datePass = pick(['Gérard has asked how it went. Four times. In one text.', 'She texted you a single bicycle emoji. You have analysed it for an hour.', 'Not a date. Definitely a date.'])
    }
    s.flags.dates_n = n
    ctx.objective(null)
    await ctx.say('zoe', n === 1 ? 'zoe: ok. that was fine. it was fine. go home. (she watches you ride off. you see her in the mirror. she sees you see her)' : pick([
      'zoe: same time next week. or don\'t. (do)', 'zoe: you were 40% less annoying today. that\'s a record. don\'t break it', 'zoe: (she bumps your front wheel with hers. that\'s goodbye. it\'s a nice goodbye)']))
  },
}

// ================================================================================================ GÉRARD HANGOUTS

const BOULANGERIE = LL(48.8590, 2.3570), PETANQUE = LL(48.8556, 2.3660), BRASSERIE = LL(48.8540, 2.3555), BAR_TABAC = LL(48.8620, 2.3640)

const GERARD_RAMBLE = [
  'GÉRARD (riding beside you, his helmet on backwards): Neveu, did I ever tell you about the 1987 Paris–Brest? I didn\'t ride it. I watched it. From a café. It changed me.',
  'GÉRARD: Your aunt used to say I pedal like a man apologising. I said, "Chérie, I\'m not apologising. I\'m explaining." She left me for a triathlete. Anyway!',
  'GÉRARD: How\'s Zoé? Not that I\'m asking. I\'m not asking. Is she well? Does she eat? Is she… mentioning me?',
  'GÉRARD: I have a business idea. Bicycles. But — listen — with TWO wheels. No? Already done? Merde.',
  'GÉRARD: You know what I love about you, neveu? You COME. Nobody comes. The pigeons come. You and the pigeons.',
]

const SAD_TEXTS = [
  'Neveu! No problem!! Another time!! The boulangerie will still be there!! Probably!!',
  'Ah. Ok. I ate both pains au chocolat. It\'s fine. It\'s actually more chocolate. 🙂',
  'Neveu, I went bowling alone. They gave me a lane for children. I bowled a 40. The children clapped. Pity claps.',
  'I told the pigeons about my day. They left. Even the pigeons have plans.',
  'I bought a cardboard cut-out of you from a Tour de France fan shop. It\'s 2011 you. We had a lovely lunch. He didn\'t say much. Like you. 🙂🙂',
  'Neveu. I am on the roof. NOT LIKE THAT. I am fixing the gutter. Alone. While singing your name. The neighbours have complained.',
  'Day 7 without a hangout. I have started a podcast. It is called "Tonton Gérard Is Fine". Episode 1 is me crying at a croissant. 4 listeners. All Josette.',
]

interface Hang { id: string; ask: string; run(ctx: MissionCtx): Promise<number> /* 0..3 */ }

const boulangerie: Hang = {
  id: 'boulangerie', ask: 'Neveu!!! Let\'s go to the BOULANGERIE! The one on Rue de Rivoli! They have the last baguettes tradition of the day and the woman SMILED at me in 2019!',
  async run(ctx) {
    const dest = ctx.at(BOULANGERIE), t0 = ctx.world.time(), obj = objective(ctx)
    chatter(ctx, 'gerard', GERARD_RAMBLE.slice(0, 2), 10)
    ctx.world.setWaypoint(dest, 'The boulangerie (before the baguettes go)')
    let left = K.baguettesStart
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      left = Math.max(0, K.baguettesStart - Math.floor((ctx.world.time() - t0) / K.baguetteEvery))
      obj(`To the boulangerie! 🥖 baguettes tradition left: ${left}`)
      return d2(ctx.world.pos(), dest) <= 30 || left === 0
    }))
    ctx.objective(null)
    if (left === 0) { await ctx.say('gerard', 'GÉRARD: (the window is empty. the last baguette leaves under the arm of a man in a beret) …We have each other, neveu. And a tired croissant. The best day of my life.'); return 1 }
    const c = await ctx.choose('gerard', `GÉRARD: ${left} left! We made it! What do we get?!`, ['Two traditions.', 'A Paris-Brest, for his 1987 story.', 'Whatever the woman recommends.'])
    await ctx.say('gerard', ['GÉRARD: TWO. One each. Like brothers. Like a nephew and an uncle. Exactly like that, actually.', 'GÉRARD: (eyes wet) You LISTENED. Nobody listens to the 1987 story. Not even me.', 'GÉRARD: She recommended the éclair. She LOOKED at me while recommending. Neveu, I think this is how it starts.'][c])
    return left > K.baguettesStart / 2 ? 3 : 2
  },
}

const petanque: Hang = {
  id: 'petanque', ask: 'Neveu! PÉTANQUE! Place des Vosges! The old men said I can play if I bring "the young one with the legs". That\'s you! You\'re the boule!',
  async run(ctx) {
    await ctx.goTo(PETANQUE, { radius: 60, label: 'Pétanque (Place des Vosges)', timeLimit: limit(ctx, ctx.world.pos(), PETANQUE, 90, 2) })
    await ctx.say('gerard', `GÉRARD: The rules! You are the boule. That beacon is the cochonnet. Get up over ${K.boulePrime} m/s, then coast and STOP as close to it as you can. No touching the brakes is the tradition. (There is no such tradition.)`)
    const jack = ctx.world.randomStreetPoint(ctx.world.pos(), 60, 140) ?? ctx.at(PETANQUE)
    const b = ctx.beacon(jack, '#ff6bd6')
    const best: number[] = []
    for (let throwN = 1; throwN <= 2; throwN++) {
      ctx.objective(`Boule ${throwN}/2: get over ${K.boulePrime} m/s, then stop by the pink cochonnet.`)
      await ctx.waitFor(() => !ctx.world.paused() && ctx.world.speed() > K.boulePrime, { timeLimit: K.bouleTimeout, failText: 'GÉRARD: The old men have gone home for dinner. They said you have "no boule". I defended you.' })
      ctx.objective(`Boule ${throwN}/2: rolling… stop by the cochonnet!`)
      await ctx.waitFor(() => !ctx.world.paused() && ctx.world.speed() < K.stillMps, { timeLimit: K.bouleTimeout })
      const m = d2(ctx.world.pos(), jack)
      best.push(m)
      ctx.world.banner('🟤 BOULE', m < 4 ? `${m.toFixed(1)} m — CARREAU!` : `${m.toFixed(1)} m`, 1800)
      await ctx.radio('gerard', m < 4 ? 'GÉRARD: CARREAU!!! The old men are standing! One of them has dropped his pastis! NEVEU!' : m < 15 ? 'GÉRARD: Not bad! Old Marcel says "pas mal". From Marcel that\'s a marriage proposal.' : m < K.bouleMax ? 'GÉRARD: You\'re in the same arrondissement! That counts!' : 'GÉRARD: Neveu you are in a different postcode. Marcel is laughing so hard he\'s using an inhaler.')
    }
    b.remove(); ctx.objective(null)
    const m = Math.min(...best)
    await ctx.say('gerard', `GÉRARD: Best boule ${m.toFixed(1)} metres! Marcel says we can come back next week! Next WEEK, neveu! We have PLANS!`)
    return m < 4 ? 3 : m < 15 ? 2 : 1
  },
}

const lunch: Hang = {
  id: 'lunch', ask: 'Neveu, a LUNCH. A proper one. Three hours. The brasserie on Rue Saint-Antoine. They know me. They pretend not to, it\'s a game we play.',
  async run(ctx) {
    await ctx.goTo(BRASSERIE, { radius: 40, label: 'The brasserie', timeLimit: limit(ctx, ctx.world.pos(), BRASSERIE, 90, 2) })
    await ctx.say('gerard', `GÉRARD: Sit. Stay. A French lunch is endurance. Don't ride off — not even to "check on a thing". ${K.lunchSeconds} seconds of lunch is three hours in uncle time.`)
    const table = ctx.world.pos(), obj = objective(ctx), tick = clock(ctx)
    let sat = 0, walked = 0
    chatter(ctx, 'gerard', ['GÉRARD: The entrée. Leeks. Leeks are just onions that went to university.', 'GÉRARD: The plat. Your aunt\'s favourite. I order it so she\'s here. She\'s not here. She\'s in Annecy with Thierry.', 'GÉRARD: Cheese course. I asked for Brigitte\'s Comté. The waiter went pale.', 'GÉRARD: Dessert. Then coffee. Then a second coffee about the first coffee.'], 9)
    await ctx.waitFor(() => {
      const dt = tick()
      if (ctx.world.paused()) return false
      if (d2(ctx.world.pos(), table) > K.lunchRadius) { if (sat > 0) { walked++; ctx.world.note('Gérard: "Where are you going?! The cheese!"') } sat = 0 }
      else sat += dt
      obj(`Lunch with Gérard: stay at the table ${Math.max(0, K.lunchSeconds - sat).toFixed(0)} s more 🍷`)
      return sat >= K.lunchSeconds
    }, { timeLimit: K.lunchTimeout, failText: 'GÉRARD (paying alone): He had a thing. Young people have things. (he eats your tarte tatin slowly, in mourning)' })
    ctx.objective(null)
    await ctx.say('gerard', walked ? 'GÉRARD: You wandered. Twice. But you came BACK. Like a boomerang. A boomerang that loves its uncle.' : 'GÉRARD: Three hours! You didn\'t check your phone once! I checked mine. Zoé hasn\'t texted me back. She never does. It\'s our thing.')
    return walked ? 2 : 3
  },
}

const TV_CUES = [
  { line: 'TV: "…and the breakaway is CRUISING, 38 km/h, they\'re chatting, eating little cakes…"', mps: 5 },
  { line: 'TV: "ATTACK! ATTACK from the Belgian! The peloton is on the limit!"', mps: 9 },
  { line: 'TV: "…a calmer moment. The camera is on a castle. Lovely castle."', mps: 4 },
  { line: 'TV: "The sprint is launching! Elbows! Grimaces! A man in a devil costume!"', mps: 10 },
  { line: 'TV: "…they\'re soft-pedalling into the feed zone, musettes, bananas, gossip"', mps: 6 },
]
const tour: Hang = {
  id: 'tour', ask: 'Neveu! The TOUR is on the bar TV at Le Rallye! Come! We ride along on the home trainer in the back! They have one! It\'s mine! I left it there in 2014!',
  async run(ctx) {
    await ctx.goTo(BAR_TABAC, { radius: 40, label: 'Le Rallye (bar-tabac)', timeLimit: limit(ctx, ctx.world.pos(), BAR_TABAC, 90, 2) })
    await ctx.say('gerard', `GÉRARD: The game! When the TV says "attack", you attack. When it says "castle", you castle. Match their pace within ${K.tvBand} m/s for ${K.tvNeed} seconds. On the street, the trainer\'s broken.`)
    const obj = objective(ctx)
    let hit = 0
    for (const cue of shuffle(TV_CUES).slice(0, K.tvCues)) {
      await ctx.radio('narrator', cue.line)
      const tick = clock(ctx), t0 = ctx.world.time()
      let inBand = 0
      await ctx.waitFor(() => {
        const dt = tick()
        if (ctx.world.paused()) return false
        const v = ctx.world.speed()
        if (Math.abs(v - cue.mps) <= K.tvBand) inBand += dt
        obj(`Ride with the TV: ${cue.mps} m/s ±${K.tvBand} · you ${v.toFixed(1)} · ${'▮'.repeat(Math.min(K.tvNeed, Math.floor(inBand)))}${'▯'.repeat(Math.max(0, K.tvNeed - Math.floor(inBand)))}`)
        return inBand >= K.tvNeed || ctx.world.time() - t0 > K.tvGap + K.tvNeed
      })
      if (inBand >= K.tvNeed) { hit++; ctx.world.note('Gérard: "IN THE WHEEL! IN THE WHEEL!"') } else ctx.world.note('Gérard: "Dropped! Like your aunt dropped me!"')
    }
    ctx.objective(null)
    const c = await ctx.choose('gerard', 'GÉRARD: The stage is over. The Belgian won. Gérard has tears in his moustache. Who\'s your rider for the GC?', ['"Whoever\'s riding for someone they love."', '"The domestique. Always the domestique."', '"You, Tonton."'])
    await ctx.say('gerard', ['GÉRARD: …Neveu. NEVEU. That\'s the Zoé talking. I\'m calling her. (he is not calling her) (he is texting her eleven emojis)', 'GÉRARD: The domestique. Of course. You know they always tell me, "Gérard, nobody remembers the domestique". I remember. I remember you.', 'GÉRARD: (he cannot speak. he buys the whole bar a round of diabolo menthe)'][c])
    return hit >= 4 ? 3 : hit >= 2 ? 2 : 1
  },
}

const HANGS: Hang[] = [boulangerie, petanque, lunch, tour]
const BEST_DAY = ['THE BEST DAY OF MY LIFE.', 'The best day of my life. Again! Two best days! Is that allowed?!', 'Neveu — and I mean this — the best day of my life. I\'m writing it in the diary. The diary only has these days in it.', 'Best. Day. Of. My. Life. (He has said this {n} times. He has meant it {n} times.)']

let hangPass = ''
const gerardHangout: MissionDef = {
  id: 'hangout-gerard', title: 'Tonton Wants to Hang Out', giver: 'gerard', kind: 'side', requires: ['story1'], at: 'gerardShop', repeatable: true,
  blurb: '"Neveu! Let\'s go to the boulangerie!" Or pétanque. Or a three-hour lunch. He has been waiting by the phone.',
  reward: { money: K.hangMoney, respect: K.hangRespect },
  get passText() { return hangPass },
  async run(ctx) {
    const s = ctx.state, h = pick(HANGS), refused = num(s, 'gerard_refused')
    hangPass = ''
    await ctx.say('gerard', refused >= 3 ? `GÉRARD (very casually, having clearly rehearsed): Oh! Neveu! What a coincidence! I was just — ${h.ask.replace(/^Neveu!*,? */, '')}` : `GÉRARD: ${h.ask}`)
    const c = await ctx.choose('jm', 'Gérard is already holding two helmets.', ['"Allez, Tonton. Let\'s go."', '"Not today, Tonton."'])
    if (c === 1) {
      s.flags.gerard_refused = refused + 1
      s.flags.__noReward = true
      ctx.rel('gerard', -2)
      await ctx.say('gerard', refused >= 2 ? 'GÉRARD: (he puts one helmet down very, very gently, like a baby bird) Of course. Of course. You are busy. With your life. That\'s good! That\'s healthy!' : 'GÉRARD: No problem! No problem at all! Another time! I\'ll just… be here. Holding a helmet.')
      ctx.text('gerard', SAD_TEXTS[Math.min(refused, SAD_TEXTS.length - 1)])
      hangPass = `YOU DECLINED. Gérard has rated today "the best day of my life" anyway, out of defiance. (refusals: ${refused + 1})`
      return
    }
    if (refused >= 2) await ctx.say('gerard', 'GÉRARD: (he makes a noise only dogs and Belgians can hear) YES! I KNEW IT! I told the cardboard cut-out you\'d come!')
    s.flags.gerard_refused = 0
    ctx.companion('gerard')
    chatter(ctx, 'gerard', GERARD_RAMBLE.slice(2).concat(GERARD_RAMBLE.slice(0, 1)), 18)
    const score = await h.run(ctx)
    const n = num(s, 'gerard_hang_n') + 1
    s.flags.gerard_hang_n = n
    ctx.rel('gerard', 3 + score * 2)
    if (score >= 3) ctx.reward(10, 1)
    const best = BEST_DAY[Math.min(n - 1, BEST_DAY.length - 1)].replace(/\{n\}/g, String(n))
    await ctx.say('gerard', `GÉRARD: ${best}`)
    if (n % 3 === 0) ctx.text('gerard', 'Neveu I told Zoé about our day. She replied "k". K!!! She\'s warming to me!!!')
    hangPass = `Hangout #${n} with Tonton Gérard — "${best}"`
  },
}

// ================================================================================================ JOSETTE TEA

interface Errand { id: string; title: string; ask: string; run(ctx: MissionCtx): Promise<void> }
const MADELEINE_FLEURS = LL(48.8697, 2.3253)

const pills: Errand = {
  id: 'pills', title: 'Her pills', ask: 'Poussin, my heart pills, from the pharmacy in Pigalle. Before tea goes cold. I have timed the tea. I have always timed things.',
  async run(ctx) {
    await ctx.goTo('docAlley', { radius: 35, label: 'The pharmacy (Pigalle)', timeLimit: limit(ctx, ctx.world.pos(), 'docAlley', K.pillsExtra, 1.5) })
    await ctx.say('doc', 'DOCTEUR DOPAGE (whispering): Madame Josette\'s "heart pills". *hands over a tin of violet sweets* Do not take with heists. Or do. She does.')
    await ctx.goTo('josetteFlat', { radius: 35, label: "Josette's (tea's getting cold)", timeLimit: limit(ctx, 'docAlley', 'josetteFlat', K.pillsExtra, 1.5) })
  },
}
const cutters: Errand = {
  id: 'cutters', title: 'Her bolt cutters', ask: 'My bolt cutters are at the "repair shop" — your uncle\'s. For the garden, dear. The garden is very securely locked. Mind the Brigade, they know the cutters.',
  async run(ctx) {
    await ctx.goTo('gerardShop', { radius: 35, label: "Gérard's (the bolt cutters)", timeLimit: limit(ctx, ctx.world.pos(), 'gerardShop', 120, 2) })
    await ctx.say('gerard', 'GÉRARD: Her "garden cutters". They\'re older than me and sharper than me. A policeman saw me holding them in 1994 and saluted.')
    ctx.setWanted(K.cuttersStars)
    ctx.world.banner('★ SUSPICIOUS CUTTERS', 'Lose the Brigade, then take them home', 2200)
    await ctx.loseHeat({ timeLimit: 300 })
    await ctx.goTo('josetteFlat', { radius: 35, label: "Josette's", timeLimit: limit(ctx, ctx.world.pos(), 'josetteFlat', 150, 2) })
  },
}
const wool: Errand = {
  id: 'wool', title: 'Her wool', ask: 'I dropped my knitting off the balcony, poussin. Three balls of wool. They rolled. Wool rolls further than you\'d think. It is downhill, Belleville.',
  async run(ctx) {
    const home = ctx.at('josetteFlat'), pts: XZ[] = []
    for (let i = 0; i < K.woolBalls; i++) { const p = ctx.world.randomStreetPoint(home, 60, K.woolRadius); if (p) pts.push(p) }
    if (pts.length) await ctx.collect(pts, { label: 'Wool', timeLimit: K.woolExtra + pts.length * 40 })
    await ctx.goTo('josetteFlat', { radius: 35, label: "Josette's (with the wool)", timeLimit: limit(ctx, ctx.world.pos(), 'josetteFlat', 120, 2) })
  },
}
const raymond: Errand = {
  id: 'raymond', title: 'Raymond', ask: 'Raymond is coming to tea. He was my getaway driver. He is 88 and rides a mobility tricycle. Escort him from République — behind him, dear. He hates being overtaken. It reminds him of 1971.',
  async run(ctx) {
    await ctx.goTo('republique', { radius: 40, label: 'République (Raymond)', timeLimit: limit(ctx, ctx.world.pos(), 'republique', 120, 2) })
    await ctx.say('stranger', 'RAYMOND (88, tricycle with a flag, a Gauloise unlit since 1990): Ah, the boy. Behind me, son. Nobody passes Raymond. Not Interpol, not you.')
    await ctx.follow({ from: 'republique', to: 'josetteFlat', mps: K.raymondMps, label: 'Raymond (stay behind him)', maxGap: K.raymondMax, minGap: K.raymondMin })
  },
}
const lilies: Errand = {
  id: 'lilies', title: 'The lilies', ask: 'White lilies from the Madeleine market, poussin. For a grave. Not a sad one — a friend\'s. Carry them like they\'re made of 1968.',
  async run(ctx) {
    await ctx.deliver({ pickup: MADELEINE_FLEURS, dropoff: 'josetteFlat', cargo: 'white lilies', fragile: K.liliesFragile,
      timeLimit: limit(ctx, ctx.world.pos(), MADELEINE_FLEURS, 0, 2) + limit(ctx, MADELEINE_FLEURS, 'josetteFlat', 150, 2) })
  },
}
const ERRANDS: Errand[] = [pills, cutters, wool, raymond, lilies]

/** the five chapters of the 1968 caper with Yamina Benali (Zoé's grandmother); the last one is about Zoé's mother */
const CHAPTERS: { title: string; lines: string[]; ask: string; opts: string[]; rel: number[] }[] = [
  {
    title: 'I. The girl with the spanner',
    lines: [
      'JOSETTE: (biscuits: the hard kind, sugar on top, from a tin that used to hold something illegal) May 1968, poussin. Students throwing cobbles, police throwing students, and me — 24, stealing bicycles from both sides. Equality.',
      'JOSETTE: There was a girl in Belleville who fixed the bikes I stole. Faster than I stole them. She\'d hand them back with the brakes working and say "you\'re welcome". Yamina Benali. Hands like a surgeon. A tongue like a cheese knife.',
      'JOSETTE: Zoé is her granddaughter. When she cut you off on the Rue La Fayette I nearly dropped my handbag. Same line through the corner. Same smirk.',
    ],
    ask: 'JOSETTE: Another biscuit?', opts: ['"Tell me more about Yamina."', '"Did you two ever get caught?"'], rel: [2, 1],
  },
  {
    title: 'II. The Minister\'s tandem',
    lines: [
      'JOSETTE: The job: a minister — never mind which, he has a street now — kept a gold-plated tandem in his courtyard on the Île Saint-Louis. A gift from a Shah. Nobody rode it. A crime in itself.',
      'JOSETTE: A tandem needs two. I asked Yamina. She said no four times. On the fifth she said, "I steer." I said, "Darling, I always steer." She said, "Not anymore." I married her in my heart on the spot. In a heist way.',
      'JOSETTE: That\'s the secret, poussin. The good partner isn\'t the one who agrees. It\'s the one who takes the front seat and you let her.',
    ],
    ask: 'JOSETTE: Do you let her steer? Zoé?', opts: ['"She doesn\'t ask. She just goes."', '"I\'m learning."', '"I ALWAYS steer."'], rel: [2, 4, -2],
  },
  {
    title: 'III. The night of the cobbles',
    lines: [
      'JOSETTE: We went in on the night of the barricades. Every policeman in Paris was in the Latin Quarter. Yamina had greased the courtyard gate with butter. Salted. She was very specific.',
      'JOSETTE: We rode the tandem out down the Quai d\'Anjou at four in the morning, two girls on a golden bicycle, singing. A gendarme waved at us. He thought we were a parade.',
      'JOSETTE: Then the chain snapped on the Pont Marie. And Yamina fixed it — at a gallop, in the dark, with a hairpin — while I stood in front of a police van and talked about the weather for nine minutes. I am very good at weather.',
    ],
    ask: 'JOSETTE: Do you know why I\'m telling you this?', opts: ['"Because you miss her."', '"Because it\'s a good story."', '"Because Zoé fixes everything alone."'], rel: [3, 1, 5],
  },
  {
    title: 'IV. What Yamina wanted',
    lines: [
      'JOSETTE: We sold the gold plating to a man in Pigalle — Docteur Dopage\'s grandfather; it\'s a family business, whispering. I wanted Monaco, a yacht, a second husband. Yamina wanted a shop.',
      'JOSETTE: A shop! With a counter and a bell over the door and a little stool for children to watch. "Benali Cycles". She painted the sign herself, crooked. It\'s still crooked. Look next time.',
      'JOSETTE: I said "you could have ANYTHING". She said "this is anything". I didn\'t understand until I was sixty. It took me thirty-five more years than her. She was always faster.',
    ],
    ask: 'JOSETTE: That shop is drowning now, poussin. Did you know?', opts: ['"I\'ll help. Whatever it costs."', '"Zoé says it\'s fine."', '"Why are you telling ME?"'], rel: [5, -1, 2],
  },
  {
    title: 'V. The baby in the trailer',
    lines: [
      'JOSETTE: The last thing. I have never told anyone. Not Raymond, not the police, not my confessor, who was also a fence.',
      'JOSETTE: There were three of us on the getaway. Yamina, me — and in a little wooden trailer behind the tandem, wrapped in a stolen tricolour, asleep through the whole thing, a baby. Six weeks old. Nadia.',
      'JOSETTE: Zoé\'s mother was born into a heist, poussin. She slept through the Pont Marie. That shop was bought with a golden tandem so that baby would have a counter to grow up behind. Now that girl is trying to save it alone, the way her grandmother did everything — fast, proud, without asking.',
      'JOSETTE: (she pushes the biscuit tin toward you, the way someone hands over a map) Don\'t let her ride it alone. That\'s not advice. That\'s the job.',
    ],
    ask: 'Josette is waiting for an answer.', opts: ['"I won\'t."', '"She might not let me."', '"Does Zoé know?"'], rel: [6, 3, 4],
  },
]

const AFTER_TEA = [
  'JOSETTE: That\'s all of it, poussin. Now you know more than Interpol. Biscuit? I\'ve started hiding files in them again, for the sport.',
  'JOSETTE: Love is like a bike lock, dear: the expensive ones still open with the right tool and patience. I\'m the tool. You\'re the patience.',
  'JOSETTE: Bring Zoé next time. I\'ll show her the photo. Her grandmother is laughing in it. It\'s blurry — we were moving very fast.',
]

let teaPass = ''
const josetteTea: MissionDef = {
  id: 'hangout-josette-tea', title: 'Tea with Mamie Josette', giver: 'josette', kind: 'side', requires: ['story2'], at: 'josetteFlat', repeatable: true,
  blurb: 'An errand first (never ask what for), then biscuits and another chapter of her 1968 caper with a girl called Yamina Benali.',
  reward: { money: K.teaMoney, respect: K.teaRespect },
  get passText() { return teaPass },
  async run(ctx) {
    const s = ctx.state, ch = num(s, 'josette_tea_n')
    const e = ch < CHAPTERS.length ? ERRANDS[ch] : pick(ERRANDS)
    teaPass = ''
    await ctx.say('josette', ch === 0 ? 'JOSETTE: Come in, poussin. Tea? First an errand. Nothing in this life is free, least of all my biscuits.' : 'JOSETTE: Poussin! The kettle\'s on. And I need a tiny favour first. Tiny. Legal-ish.')
    await ctx.say('josette', `JOSETTE: ${e.ask}`)
    ctx.objective(e.title)
    await e.run(ctx)
    ctx.objective(null)
    if (ch < CHAPTERS.length) {
      const c = CHAPTERS[ch]
      ctx.world.banner('☕ TEA WITH JOSETTE', c.title, 2400)
      for (const l of c.lines) await ctx.say('josette', l)
      const k = await ctx.choose('jm', c.ask, c.opts)
      ctx.rel('josette', 3)
      if (c.rel[k]) ctx.rel('zoe', c.rel[k])
      if (ch === 4) {
        await ctx.say('josette', k === 2 ? 'JOSETTE: She knows there was a tandem. She doesn\'t know about the trailer. Tell her when she\'s ready. You\'ll know. You\'ll be on a bridge.' : k === 0 ? 'JOSETTE: Good boy. (she pats your hand with a hand that has opened four hundred locks)' : 'JOSETTE: She won\'t. Ride beside her anyway. That\'s how Yamina got me.')
        s.flags.josette_caper_told = true
      }
      s.flags.josette_tea_n = ch + 1
      teaPass = `CHAPTER ${ch + 1}/5 — ${c.title}`
    } else {
      await ctx.say('josette', pick(AFTER_TEA))
      ctx.rel('josette', 2)
      teaPass = 'Tea taken. Biscuit count: classified.'
    }
  },
}

export const HANGOUTS: MissionDef[] = [zoeDate, gerardHangout, josetteTea]
