/**
 * Side missions, volume 4: five jobs that read the lifetime counters the style / segment / street-food / blend /
 * startle mechanics write into state.flags (n_gigs, max_combo, seg_kom_<id>, n_blend, n_food, n_startle).
 *   stunt reel (bank a combo) · crowned (take a segment crown) · crowd work (lose stars by blending in) ·
 *   food critic (eat at three stands) · ding dong (startle Brigade officers with a bell).
 * Counters are lifetime: every rule reads the start value and waits for the rise. Tunables live in K.
 */
import type { MissionCtx, MissionDef } from '../api.ts'
import { SEGMENTS } from './segments.ts'

const K = {
  reelCombo: 4, reelSeconds: 180,
  crownSeconds: 540, crownDare: 'grands-augustins',   // (540: the quai is ~3 km from Belleville; five minutes didn't cover the ride there)
  blendStars: 2, blendNeed: 2, blendSeconds: 240,
  foodNeed: 3, foodSeconds: 360, foodStandEvery: 40, // a new stand ahead every N s of sim time until one is eaten at
  bellNeed: 3, bellStars: 2, bellSeconds: 240,
}

const num = (ctx: MissionCtx, k: string): number => Number(ctx.state.flags[k] ?? 0)
const komSnap = (ctx: MissionCtx): string => Object.keys(ctx.state.flags).filter(k => k.startsWith('seg_kom_') && ctx.state.flags[k]).sort().map(k => `${k}=${String(ctx.state.flags[k])}`).join('|')
function objective(ctx: MissionCtx): (t: string) => void { let last = ''; return t => { if (t !== last) { last = t; ctx.objective(t) } } }
/** the stars a mission set are taken back when it fails (a timeout left the player at 2★ in free roam) */
async function coolOnFail<T>(ctx: MissionCtx, f: () => Promise<T>): Promise<T> {
  try { return await f() } catch (e) { try { ctx.setWanted(0) } catch { /* the mission is already over */ } throw e }
}
function clockLeft(ctx: MissionCtx, seconds: number): () => number { const t0 = ctx.world.time(); return () => seconds - (ctx.world.time() - t0) }

// ---------------------------------------------------------------- 1. STUNT REEL — bank a x4 combo
const stuntReel: MissionDef = {
  open: true,
  id: 'side4-stunt-reel', title: 'Stunt Reel', giver: 'kevin', kind: 'side', requires: ['story3'], at: 'kevinSpot',
  blurb: 'Kevin is filming a "bike ninja" reel. Bank a x4 style combo: near misses, close shaves, slipstreams.',
  reward: { money: 150, respect: 4 }, passText: 'Kevin\'s reel has nine views. Eight are his mother, one is a very confused Frenchman.',
  async run(ctx) {
    await ctx.say('kevin', 'Hey buddy! Buddy! You ride like a — like a bike guy! I am making a REEL. For the algorithm. Which is a person, I think.')
    await ctx.say('kevin', `Okay. You do the cool stuff. Zip past cars, squeeze past the pedestrians, draft behind a bus. When your combo hits times ${K.reelCombo}, I get the money shot. You've got ${K.reelSeconds / 60} minutes. Before I lose battery!`)
    const c = await ctx.choose('jm', 'Kevin holds up a selfie stick with a phone on it, a second phone on that, and a third phone in his teeth.', ['Pedestrians mind being shaved?', 'Does the combo have to be pretty?'])
    await ctx.say('kevin', c === 0 ? 'In Ohio we call that "being close to people"! Bank it by riding clean afterwards, buddy. Smooth!' : 'It has to be BIG. Pretty is for Instagram. This is for the, um. Other one.')
    // this run's combos only: the engine counts every banked combo (combo_seq) and keeps the last one's ×N (last_combo)
    const seq0 = num(ctx, 'combo_seq'), left = clockLeft(ctx, K.reelSeconds), obj = objective(ctx)
    let best = 0
    await ctx.waitFor(() => {
      const l = left()
      if (l <= 0) ctx.fail('Kevin\'s battery died. "That was my best footage! Wait, no. I have none."')
      if (num(ctx, 'combo_seq') > seq0) best = Math.max(best, num(ctx, 'last_combo'))
      obj(`Bank a x${K.reelCombo} style combo (best so far x${best}) — ${Math.ceil(l)} s`)
      return best >= K.reelCombo
    })
    ctx.objective(null)
    ctx.world.banner('📹 THE MONEY SHOT', `x${K.reelCombo} banked`, 2200)
    await ctx.radio('kevin', '📞 I got it! I got ALL of it! I am crying, buddy. On the sidewalk. A man gave me a tissue.')
  },
}

// ---------------------------------------------------------------- 2. CROWNED — take a segment crown
const crowned: MissionDef = {
  open: true,
  id: 'side4-crowned', title: 'Crowned', giver: 'zoe', kind: 'side', requires: ['story6'], at: 'zoeSpot',
  blurb: 'Zoé dares you to take a segment crown. She suggests the quai. She does not suggest it kindly.',
  reward: { money: 220, respect: 6 }, passText: 'Zoé has screenshotted it. For evidence, she says. Of what, she does not say.',
  async run(ctx) {
    await ctx.say('zoe', 'so there are crowns now. on the segments. little gold ones. the whole city is racing and nobody told the old people')
    await ctx.say('zoe', 'i have the one on the quai. grands-augustins. by the bouquinistes. it is mine. i have had it since march')
    const c = await ctx.choose('jm', 'Zoé examines her nails with great concentration.', ['Any crown will do?', 'I\'ll take yours.'])
    await ctx.say('zoe', c === 0 ? 'any crown. i\'m not a monster. i\'m just saying the quai one is the only one that would impress me' : 'lol. ok. i\'ll be at the bouquinistes. not watching')
    ctx.rel('zoe', 1)
    const before = komSnap(ctx), left = clockLeft(ctx, K.crownSeconds), obj = objective(ctx)
    // the GPS brings you in from behind the gate, then points through it at the finish (a gate only starts heading that way)
    const seg = SEGMENTS.find(x => x.id === K.crownDare)!
    const a = ctx.at(seg.start), b = ctx.at(seg.end), L = Math.hypot(b.x - a.x, b.z - a.z) || 1
    const behind = ctx.at({ x: a.x - (b.x - a.x) / L * 40, z: a.z - (b.z - a.z) / L * 40 })
    let leg: 'in' | 'through' = 'in'
    ctx.world.setWaypoint(behind, `${seg.name} (approach)`)
    try {
      await ctx.waitFor(() => {
        const l = left()
        if (l <= 0) ctx.fail('"nine minutes. i did it in six. in march. in the rain."')
        // through the gate once at the approach point, or near the gate anyway (an approach point off the road can't be reached)
        const me = ctx.world.pos()
        if (leg === 'in' && (Math.hypot(me.x - behind.x, me.z - behind.z) < 15 || Math.hypot(me.x - a.x, me.z - a.z) < 30)) { leg = 'through'; ctx.world.setWaypoint(b, seg.name) }
        obj(`Win a segment crown (the Grands-Augustins one is the dare) — ${Math.ceil(l)} s`)
        return komSnap(ctx) !== before
      })   // (no timeLimit: it draws a second countdown and marks the step as timed; left() fails it)
    } finally { ctx.world.setWaypoint(null) }
    ctx.objective(null)
    await ctx.radio('zoe', '…i saw that. i\'m not saying it was good. i\'m saying i saw it. go away')
  },
}

// ---------------------------------------------------------------- 3. CROWD WORK — lose the stars by blending in
const crowdWork: MissionDef = {
  id: 'side4-crowd-work', title: 'Crowd Work', giver: 'josette', kind: 'side', requires: ['story4'], at: 'josetteFlat',
  blurb: 'Josette sets the Brigade on you herself. Lose the heat the 1964 way: by standing very still among pedestrians.',
  reward: { money: 180, respect: 5 }, passText: 'Josette: "In 1964 I vanished into a funeral. Same principle. Fewer flowers."',
  async run(ctx) {
    await ctx.say('josette', 'Sit, petit. The Brigade has these little machines now, they look for a bicycle. They do not look for a tourist.')
    await ctx.say('josette', 'I have telephoned a friend. In a moment you will have two stars. Do not run. Run and they follow. Go among the people, stop, look at a pigeon, be a nobody.')
    const c = await ctx.choose('jm', 'Josette hands you a tiny bag of lavender-flavoured biscuits.', ['You arranged the stars?', 'And if they catch me?'])
    await ctx.say('josette', c === 0 ? 'One telephone call. Inspecteur Lenteur owes me for a bicycle he does not know he lost.' : 'Then you are verbalisé and I am disappointed. I have been disappointed before. It was a Tuesday.')
    ctx.setWanted(K.blendStars)
    ctx.world.banner('★★ HEAT', 'Josette made a phone call', 2200)
    const n0 = num(ctx, 'n_blend'), left = clockLeft(ctx, K.blendSeconds), obj = objective(ctx)
    await coolOnFail(ctx, () => ctx.waitFor(() => {
      const l = left(), got = num(ctx, 'n_blend') - n0
      if (ctx.world.paused()) return false
      if (l <= 0) ctx.fail('Josette: "Too slow, petit. The crowd went home."')
      if (ctx.state.stars === 0 && got < K.blendNeed) ctx.fail('You lost them by running. "That is not blending, petit. That is cardio."')
      obj(`Lose the stars by BLENDING IN: stop among pedestrians (${got}/${K.blendNeed}) — ${Math.ceil(l)} s`)
      return got >= K.blendNeed
    }))
    ctx.objective(null)
    await ctx.radio('josette', '📞 Perfect. You looked like an overdressed Belgian. Come for biscuits.')
  },
}

// ---------------------------------------------------------------- 4. FOOD CRITIC — three street stands in six minutes
const foodCritic: MissionDef = {
  open: true,
  id: 'side4-food-critic', title: 'Le Critique', giver: 'gerard', kind: 'side', requires: ['story2'], at: 'gerardShop',
  blurb: 'Gérard has told a magazine you are a food critic. Eat at three street stands in six minutes.',
  reward: { money: 120, respect: 3 }, passText: 'Your review runs on page 94: "Edible. Handlebar-adjacent. Three stars." Gérard frames it.',
  async run(ctx) {
    await ctx.say('gerard', 'Neveu! Little derailleur! Wonderful news — I told "Le Petit Gourmand" you are their new critic. They do not pay, but they send a sandwich.')
    await ctx.say('gerard', `GÉRARD: You must eat at ${K.foodNeed} street stands, quickly, to compare. Crêpe, kebab, a waffle with a view. The editor is waiting in six minutes. Not literally. In the sense of a deadline.`)
    const c = await ctx.choose('jm', 'Gérard presses a notebook into your hand. It has a drawing of a fork on it.', ['I have no taste.', 'Who is the editor?'])
    await ctx.say('gerard', c === 0 ? 'Perfect! Neutral! Like Switzerland!' : 'A lovely man. He has never seen me. This is why it works.')
    const n0 = num(ctx, 'n_food'), left = clockLeft(ctx, K.foodSeconds), obj = objective(ctx)
    // one stand at a time, the GPS on it; the next as soon as one is eaten at (or the last was left behind)
    let placedAt = -Infinity, eaten = 0, nextTry = 0
    const place = (t: number): void => {
      const at = ctx.street?.('vendor')
      if (at) { placedAt = t; ctx.world.setWaypoint(at, 'a food stand') } else nextTry = t + 4
    }
    place(ctx.world.time())
    await ctx.waitFor(() => {
      const l = left(), got = num(ctx, 'n_food') - n0, t = ctx.world.time()
      if (l <= 0) ctx.fail('The deadline passed. "Le Petit Gourmand" ran a review of a different cyclist. He liked the sausages.')
      if (got > eaten) { eaten = got; placedAt = -Infinity }
      if (got < K.foodNeed && t >= nextTry && t - placedAt > (placedAt === -Infinity ? 0 : K.foodStandEvery)) place(t)
      obj(`Eat at street stands ${got}/${K.foodNeed} — ${Math.ceil(l)} s`)
      return got >= K.foodNeed
    })   // (no timeLimit: it draws a second countdown and marks the step as timed; left() fails it)
    ctx.world.setWaypoint(null)
    ctx.objective(null)
    await ctx.radio('gerard', '📞 They loved you! The editor is "full". I did not ask of what.')
  },
}

// ---------------------------------------------------------------- 5. DING DONG — startle three officers with a bell
const dingDong: MissionDef = {
  id: 'side4-ding-dong', title: 'Ding Dong', giver: 'mime', kind: 'side', requires: ['story7'], at: 'mimeCorner',
  blurb: 'Le Mime (silent) wants three Brigade officers stopped by bell alone, at two stars. He mimes the rules.',
  reward: { money: 250, respect: 8 }, passText: '*The Mime bows, and so, rather confusingly, do three officers.*',
  async run(ctx) {
    await ctx.say('mime', '*Le Mime holds up three fingers, then a finger-and-thumb ring, then flaps an invisible bell.*')
    if (!ctx.state.items.includes('bell')) {
      await ctx.say('mime', '*He looks at your handlebars. He looks sad. He reaches into his sleeve and, after a lot of sleeve, produces a bell.*')
      ctx.state.items.push('bell')
      ctx.world.note('🔔 Le Mime gave you a bell')
    }
    await ctx.say('mime', `*Mime: two stars (he holds up the hand of an officer, then wiggles two fingers over a pretend badge). Ring at officers. ${K.bellNeed} of them. They stop, startled. He shows a surprised Segway. Do not lose the stars first; do not be caught; do not be subtle.*`)
    const c = await ctx.choose('jm', 'The Mime mimes a bell. It is, unfortunately, the best part of this.', ['Is this about Lenteur?', 'Ding.'])
    await ctx.say('mime', c === 0 ? '*Mime: a pompous walk, a rhyming mouth that makes no sound, a very loud silent sigh.*' : '*The Mime, delighted, rings his own invisible bell back at you.*')
    ctx.setWanted(K.bellStars)
    const n0 = num(ctx, 'n_startle'), left = clockLeft(ctx, K.bellSeconds), obj = objective(ctx)
    await coolOnFail(ctx, () => ctx.waitFor(() => {
      const l = left(), got = num(ctx, 'n_startle') - n0
      if (ctx.world.paused()) return false
      if (l <= 0) ctx.fail('*The Mime checks a wrist with no watch, shakes his head, and walks into an invisible wall.*')
      if (got < K.bellNeed && ctx.state.stars < K.bellStars) ctx.fail('You lost the heat before the third officer. *The Mime mimes a very disappointed balloon.*')
      obj(`Ring at the Brigade (K) to startle officers ${got}/${K.bellNeed}, keep ${K.bellStars}★ — ${Math.ceil(l)} s`)
      return got >= K.bellNeed
    }))
    ctx.objective(null)
    ctx.objective('Three officers stopped. Lose the Brigade.')
    await ctx.loseHeat({ timeLimit: 300 })
    ctx.objective(null)
    await ctx.say('mime', '*The Mime does a long slow clap that makes no sound and is somehow audible.*')
  },
}

export const SIDE_4: MissionDef[] = [stuntReel, crowned, crowdWork, foodCritic, dingDong]
