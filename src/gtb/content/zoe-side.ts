/**
 * Zoé's side missions: free roam as her (after story6, the phone's "🔄 Switch to Zoé"). The engine offers these only
 * while roaming as Zoé (lead 'zoe'), and JM's side missions only as JM. One rule each:
 *   Rush Hour            — 4 chained deliveries; a 5★ courier rating drops for every late drop (tips by rating)
 *   BMX Days             — trick cues: SPRINT (over K.bmxFast in a window) or STOP (dead within a window); land 3 of 5
 *   Benali Cycles        — ride the parts in from the supplier (fragile), then diagnose three regulars' bikes
 *   Maman's Errands      — Nadia's list: three stops around Belleville before the shop shuts, then home
 *   The Rival Courier App — a race against a Trottinette.ai courier on a scooter (must beat him)
 *   Phone Call with JM   — ride the canal while JM calls; her answers move rel.zoe
 *   Old BMX Crew         — follow Momo, her old crew leader, through Belleville (don't lose him)
 * Zoé speaks deadpan lowercase. Nadia, Momo and the regulars are not Speakers: 'stranger'/'narrator' with a name prefix.
 * Flags: zoe_rush_best (best rating).
 */
import type { MissionCtx, MissionDef, Place, XZ, GtbState } from '../api.ts'

const K = {
  mps: 6.5, slack: 1.45, extra: 25,
  // Rush Hour: a drop is "on time" within the route time × onTime; the hard limit is × hard
  rushDrops: 4, rushOnTime: 1.15, rushHard: 2.2, rushTip: 12, rushMoney: 60,
  // BMX Days
  bmxCues: 5, bmxNeed: 3, bmxFast: 6.5, bmxStill: 0.8, bmxWindow: 4, bmxGap: 2.5, bmxRespect: 1,
  // Benali Cycles
  partsFragile: 3.8, fixMoney: 15,
  // Maman's Errands
  errandExtra: 140,
  // rival courier
  rivalMps: 6.0,
  // JM's call
  callRel: 3,
  // Old BMX Crew
  crewMps: 6.2, crewGap: 75,
}

const LL = (lat: number, lon: number) => ({ lat, lon })
const P = {
  benali: LL(48.8718, 2.3808),
  parcBelleville: LL(48.8716, 2.3846),
  couronnes: LL(48.8692, 2.3803),
  oberkampf: LL(48.8650, 2.3770),
  goncourt: LL(48.8700, 2.3710),
  sainteMarthe: LL(48.8730, 2.3720),
  pyrenees: LL(48.8740, 2.3850),
  jourdain: LL(48.8752, 2.3895),
  placeFetes: LL(48.8768, 2.3930),
  buttes: LL(48.8790, 2.3830),
  valmy: LL(48.8722, 2.3633),
  recollets: LL(48.8745, 2.3622),
  stalingrad: LL(48.8840, 2.3680),
  gareEst: LL(48.8766, 2.3592),
  parmentier: LL(48.8655, 2.3745),
  supplier: LL(48.8838, 2.3700), // a wholesale parts depot by the Bassin de la Villette
}

function d2(a: XZ, b: XZ): number { return Math.hypot(a.x - b.x, a.z - b.z) }
function route(ctx: MissionCtx, a: Place, b: Place): number {
  const A = ctx.at(a), B = ctx.at(b)
  return ctx.world.routeLength(A, B) ?? d2(A, B) * 1.4
}
function limit(ctx: MissionCtx, a: Place, b: Place, extra = K.extra, slack = K.slack): number {
  return Math.round(route(ctx, a, b) / K.mps * slack + extra)
}
const pick = <T>(a: T[]): T => a[Math.floor(Math.random() * a.length)]
/** off during the story8→story9 break (Zoé is gone) */
const notAway = (s: GtbState): boolean => !(s.done.includes('story8') && !s.done.includes('story9'))
const base = { giver: 'zoe' as const, kind: 'side' as const, lead: 'zoe' as const, requires: ['story6'], available: notAway }

const rushHour: MissionDef = {
  ...base, id: 'zoe_rush', title: 'Rush Hour', at: P.valmy, repeatable: true,
  blurb: 'A courier shift: four drops back to back. Late drops cost stars; stars are tips.',
  reward: { money: K.rushMoney, respect: 3 },
  async run(ctx) {
    await ctx.say('zoe', 'app says "surge pricing". app means "you, specifically, will suffer". four drops. let\'s go')
    const stops: Place[] = [P.valmy, P.goncourt, P.pyrenees, P.oberkampf, P.recollets]
    const cargo = ['a poke bowl (extra edamame, extra attitude)', 'six croissants for a start-up "offsite"', 'one (1) oat latte, across a hill', 'a birthday cake shaped like a cat']
    let stars = 5
    for (let i = 0; i < K.rushDrops; i++) {
      const fair = route(ctx, stops[i], stops[i + 1]) / K.mps
      ctx.objective(`Drop ${i + 1}/${K.rushDrops} · rating ${'★'.repeat(stars)}${'☆'.repeat(5 - stars)}`)
      const t0 = ctx.world.time()
      await ctx.deliver({ pickup: stops[i], dropoff: stops[i + 1], cargo: cargo[i], timeLimit: Math.round(fair * K.rushHard + K.extra) })
      const took = ctx.world.time() - t0
      if (took > fair * K.rushOnTime + K.extra) {
        stars = Math.max(1, stars - 1)
        await ctx.radio('zoe', pick(['late. the customer gave me one star and the comment "bike". just "bike"', 'late. the app sent me a sad emoji. i sent one back. we\'re both sad now']))
      } else await ctx.radio('zoe', pick(['on time. the customer didn\'t look up. perfect relationship', 'on time. tipped in exposure. i\'ll frame it']))
    }
    ctx.objective(null)
    const best = Number(ctx.state.flags.zoe_rush_best ?? 0)
    if (stars > best) ctx.state.flags.zoe_rush_best = stars
    ctx.reward(stars * K.rushTip, stars >= 4 ? 2 : 0)
    await ctx.say('zoe', stars === 5 ? 'five stars. the algorithm loves me. i don\'t love it back. that\'s the trick' : `${stars} stars. rent is due in ${stars} days. coincidence. probably`)
  },
}

const bmxDays: MissionDef = {
  ...base, id: 'zoe_bmx', title: 'BMX Days', at: P.parcBelleville, repeatable: true,
  blurb: 'The old park, the old ramp. Sprint and stop on cue. Land three of five.',
  reward: { money: 40, respect: 6 },
  async run(ctx) {
    await ctx.say('zoe', 'junior champion, 2011. the trophy is a door wedge now. let\'s see if the legs remember')
    await ctx.say('narrator', `On each cue: SPRINT means get over ${K.bmxFast} m/s; STOP means stop dead. ${K.bmxWindow} seconds per cue. Land ${K.bmxNeed} of ${K.bmxCues}.`)
    let landed = 0
    for (let c = 1; c <= K.bmxCues; c++) {
      const cue: 'SPRINT' | 'STOP' = ctx.world.speed() > K.bmxFast * 0.7 ? 'STOP' : 'SPRINT'
      ctx.world.banner(`🚲 ${cue}!`, `${c}/${K.bmxCues}`, 1200)
      const t0 = ctx.world.time()
      let hit = false
      await ctx.waitFor(() => {
        if (ctx.world.paused()) return false
        const v = ctx.world.speed(), left = K.bmxWindow - (ctx.world.time() - t0)
        ctx.objective(`${cue}! ${Math.max(0, left).toFixed(1)} s · landed ${landed}/${K.bmxNeed}`)
        hit = cue === 'SPRINT' ? v > K.bmxFast : v < K.bmxStill
        return hit || left <= 0
      }, { timeLimit: K.bmxWindow + 30 })
      if (hit) { landed++; ctx.world.note(pick(['clean.', 'cleaner.', 'the kids are filming.'])) }
      else ctx.world.note('Miss. A ten-year-old says "ok grandma".')
      await ctx.wait(K.bmxGap)
      if (landed >= K.bmxNeed) break
      if (landed + (K.bmxCues - c) < K.bmxNeed) break
    }
    ctx.objective(null)
    if (landed < K.bmxNeed) ctx.fail('the legs did not remember. the door wedge stays a door wedge')
    ctx.reward(0, landed * K.bmxRespect)
    await ctx.say('zoe', 'still got it. don\'t tell jm. he\'ll want lessons. he\'ll want a "fourche". everyone wants a fourche')
  },
}

const SHOP_BIKES = [
  { who: 'MONSIEUR HADDAD (every Tuesday since 1994)', what: 'the gears jump from third to fifth "when it feels like it"', opts: ['Cable stretched. Re-index the derailleur.', 'Gears have moods. Respect them.', 'New bike, monsieur.'], right: 0 },
  { who: 'LUCIE, 8', what: 'a pink bike: the front brake squeaks, the back brake does nothing', opts: ['New brakes, all of them.', 'Back cable is unhooked. Hook it, tighten it.', 'Teach her to stop with her feet.'], right: 1 },
  { who: 'A DELIVERY GUY (no name, three phones)', what: 'the chain falls off every big pothole', opts: ['Chain\'s too long. Take out two links.', 'Avoid potholes.', 'Lube it.'], right: 0 },
  { who: 'MADAME OKAFOR', what: 'a wobble at speed, only downhill, only with shopping', opts: ['Headset is loose. Tighten it.', 'Less shopping.', 'Pump the tyres.'], right: 0 },
]
const benaliCycles: MissionDef = {
  ...base, id: 'zoe_shop', title: 'Benali Cycles', at: P.benali,
  blurb: 'Maman\'s out. Fetch the parts from La Villette without shaking them, then fix three regulars\' bikes.',
  reward: { money: 120, respect: 6 },
  async run(ctx) {
    await ctx.say('stranger', 'NADIA (a note on the till): Zoé — parts at Depot Villette, paid. Haddad, Lucie and the phone boy are coming. Don\'t let them leave with anything squeaking. ♥ M.')
    await ctx.say('zoe', 'she draws a heart on every note. even the angry ones. especially the angry ones')
    ctx.objective('Ride to the parts depot by the Bassin de la Villette.')
    await ctx.goTo(P.supplier, { radius: 30, label: 'Depot Villette', timeLimit: limit(ctx, ctx.world.pos(), P.supplier, 60) })
    await ctx.say('stranger', 'DEPOT GUY: Benali? Box of cables, a headset, brake pads, a jar of grease older than you. Fragile. Like your mother\'s patience.')
    await ctx.deliver({ pickup: P.supplier, dropoff: P.benali, cargo: 'a box of bike parts (rattles)', fragile: K.partsFragile, timeLimit: limit(ctx, P.supplier, P.benali, 60, 1.8) })
    ctx.objective(null)
    let ok = 0
    const regulars = [...SHOP_BIKES].sort(() => Math.random() - 0.5).slice(0, 3)
    for (const r of regulars) {
      await ctx.say('stranger', `${r.who}: ${r.what}.`)
      const k = await ctx.choose('zoe', '(the bench. the bike. the face of someone who wants it fixed for free)', r.opts)
      if (k === r.right) { ok++; await ctx.say('zoe', pick(['fixed. eleven seconds. maman does it in nine', 'done. no charge. ok, five euros. ok, a coffee'])) }
      else await ctx.say('zoe', pick(['…that was wrong. i fixed it anyway, quietly. don\'t tell anyone', 'wrong call. the bike looked at me with disappointment. like maman']))
    }
    ctx.reward(ok * K.fixMoney, ok)
    await ctx.say('zoe', ok === 3 ? 'three for three. the shop smells like grease and like being nine. good day' : `${ok} of 3. maman will check my work tonight. she always checks. she says she doesn\'t`)
  },
}

const mamanErrands: MissionDef = {
  ...base, id: 'zoe_errands', title: 'Maman\'s Errands', at: P.benali,
  blurb: 'Nadia\'s list, in Nadia\'s handwriting: three stops round Belleville before the shops shut.',
  reward: { money: 80, respect: 4 },
  async run(ctx) {
    await ctx.say('stranger', 'NADIA (a list on a paper bag): 1. Mint, the good one, from the Couronnes market. 2. Tante Leïla\'s glasses, place des Fêtes. 3. Bread. NOT the industrial bread. Then home. You\'re a good girl. Ride on the pavement and I\'ll know.')
    await ctx.say('zoe', 'she will know. she always knows. she has spies. the spies are other mothers')
    const stops: Place[] = [P.couronnes, P.placeFetes, P.jourdain]
    const lim = Math.round(route(ctx, P.benali, P.couronnes) / K.mps + route(ctx, P.couronnes, P.placeFetes) / K.mps + route(ctx, P.placeFetes, P.jourdain) / K.mps) + K.errandExtra
    const got = await ctx.collect(stops, { label: 'errands on the list', timeLimit: lim, all: true })
    await ctx.radio('zoe', got === 3 ? 'mint. glasses. bread. the holy trinity' : 'close enough. she\'ll say it\'s fine. it won\'t be fine')
    await ctx.goTo(P.benali, { radius: 25, label: 'Home (Benali Cycles)', timeLimit: limit(ctx, ctx.world.pos(), P.benali, 60) })
    await ctx.say('stranger', 'NADIA: The good mint! …You rode on the pavement on rue de Belleville. Madame Cohen called. Sit. Eat.')
    await ctx.say('zoe', 'spies. told you')
  },
}

const rivalApp: MissionDef = {
  ...base, id: 'zoe_rival', title: 'The Rival Courier App', at: 'republique', repeatable: true,
  blurb: 'A Trottinette.ai courier on a scooter says scooters are faster. Out-deliver him to Stalingrad.',
  reward: { money: 100, respect: 8 },
  async run(ctx) {
    await ctx.say('stranger', 'TROTTINETTE.AI COURIER (helmet with a logo, scooter with a logo, soul with a logo): Bikes are legacy hardware. Same order, République to Stalingrad. Loser uninstalls.')
    await ctx.say('zoe', 'ok. no tricks. no sabotage. just legs. i\'m going to destroy you, politely')
    const r = await ctx.checkpoints([P.parmentier, P.goncourt, P.valmy, P.recollets, P.stalingrad], { rival: { name: 'Trottinette.ai courier', mps: K.rivalMps }, label: 'Out-deliver the scooter' })
    if (!r.beatRival) ctx.fail('the scooter won. he says "gg". nobody under thirty should say "gg" out loud')
    await ctx.say('stranger', 'TROTTINETTE.AI COURIER: …My battery was at 12%. That\'s a hardware issue. I\'m filing a ticket.')
    await ctx.say('zoe', `${Math.round(r.seconds)} seconds. legacy hardware. uninstall yourself`)
  },
}

const phoneJm: MissionDef = {
  ...base, id: 'zoe_call', title: 'Phone Call with JM', at: 'zoeSpot',
  blurb: 'Ride the canal up to Stalingrad. JM calls. He always calls. Pick up.',
  reward: { money: 30, respect: 2 },
  async run(ctx) {
    ctx.objective('Ride up the canal to Stalingrad. (The phone is ringing.)')
    const ride = ctx.goTo(P.stalingrad, { radius: 40, label: 'Stalingrad', timeLimit: limit(ctx, ctx.world.pos(), P.stalingrad, 120, 2) })
    ride.catch(() => {})
    await ctx.radio('jm', 'Zoé! It\'s me. JM. Jean-Michel. Pédale. From the — you have my number saved, don\'t you.')
    const a = await ctx.choose('zoe', '(he sounds like he\'s riding. badly. into wind)', ['"saved as \'do not answer\'. i answered. think about that"', '"who is this"', '"hi jm." (just that. let it sit)'])
    ctx.rel('zoe', [K.callRel, -1, K.callRel - 1][a])
    await ctx.radio('jm', a === 1 ? 'Ha. Ha. …It\'s JM. You know it\'s JM.' : 'I was going to ask if you wanted to — no. I was calling about Gérard. No. I was calling. That\'s all. I was calling.')
    const b = await ctx.choose('zoe', '(the canal. the locks. a man fishing for nothing)', ['"you can just call, you know. you don\'t need a reason"', '"you have three seconds to make this interesting"', '"i\'m working. talk fast. or don\'t. either"'])
    ctx.rel('zoe', [K.callRel + 1, 0, 1][b])
    await ctx.radio('jm', b === 0 ? '…Oh. Okay. Okay! Then I\'ll — I\'ll call. With no reason. Like a lunatic.' : 'Right. Interesting. A pigeon just looked at me like it knew things. That\'s all I\'ve got.')
    const c = await ctx.choose('zoe', '(he\'s waiting. he\'s terrible at waiting)', ['"crêpes. thursday. you\'re paying"', '"bye jm"', '"…it was nice. the calling. don\'t make it weird"'])
    ctx.rel('zoe', [K.callRel, -1, K.callRel][c])
    await ctx.radio('jm', c === 1 ? 'Bye. …She hung up. Did she hang up? She hung up.' : 'Thursday. Paying. Not weird. Not weird at all. I\'m going to ride into a bollard now. Bye!')
    await ride
    await ctx.say('zoe', c === 1 ? 'the canal is very quiet. that\'s fine. that\'s what i wanted' : 'i\'m smiling at a lock. a canal lock. this is what he does to people')
  },
}

const oldCrew: MissionDef = {
  ...base, id: 'zoe_crew', title: 'Old BMX Crew', at: P.parcBelleville,
  blurb: 'Momo, who ran the crew in 2011, wants to see if La Fourche can still keep up. Follow him through Belleville.',
  reward: { money: 70, respect: 8 },
  async run(ctx) {
    await ctx.say('stranger', 'MOMO (same cap as 2011, more grey under it): La Fourche. You went courier. You went soft. Prove me wrong — the old line, the Buttes, don\'t lose me.')
    await ctx.say('zoe', 'momo taught me to bunny hop. also to lie to my mother. one of those stuck')
    await ctx.follow({ from: P.parcBelleville, to: P.buttes, mps: K.crewMps, label: 'Momo (keep up)', maxGap: K.crewGap })
    await ctx.say('stranger', 'MOMO: …You didn\'t go soft. You went fast and you went quiet. That\'s worse. Come Sunday. The kids need someone to be scared of.')
    await ctx.say('zoe', 'sunday. ok. i\'ll bring jm. they can be scared of him too. for different reasons')
  },
}

export const ZOE_SIDE: MissionDef[] = [rushHour, bmxDays, benaliCycles, mamanErrands, rivalApp, phoneJm, oldCrew]
