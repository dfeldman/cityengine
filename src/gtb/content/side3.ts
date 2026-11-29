/**
 * Side missions, volume 3: sixteen jobs, sixteen different RULES (a GTA staple: every side quest plays differently).
 *   photo safari (stop, facing) · no-brakes (speed floor) · slow race (minimum time, never stop) · speed camera
 *   (repeat passes at speed) · smelly stealth (walker proximity meter) · traffic dodge (distance w/o near-misses) ·
 *   film chase (KEEP the heat) · haggling (dialogue economy) · mimed treasure hunt (late waypoints) · step app
 *   (distance anywhere) · laps (beat your own time) · rhythm (fast/slow on cue) · hide-and-seek (hotter/colder) ·
 *   escort (speed ceiling + stay close) · breakfast run (decaying tip) · mixtape (read Zoé's subtext).
 * Every mechanic is built from MissionCtx primitives; every tunable number lives in K.
 */
import type { MissionCtx, MissionDef, Place, Speaker, XZ } from '../api.ts'

const K = {
  mps: 5, slack: 1.4, // assumed ALONG-ROUTE speed incl. lights/traffic (playtested: ~3-5 m/s despite 9-10 m/s bursts at 200 W)
  stillMps: 0.8, // "stopped"
  photoCone: 50, photoHold: 1.5, photoRadius: 35, photoBonus: 25,
  fixieFloor: 3, fixieStrikes: 4, fixieArm: 6,
  slowMps: 3.2, slowStopGrace: 5, slowMaxFactor: 2.4, slowArm: 1.5,
  camMps: 9.5, camRadius: 20, camRearm: 70, camPasses: 3, camSeconds: 300,
  smellRadius: 4.5, smellPerWalker: 4, smellDecay: 10, smellMax: 100, // ride-bot 2026-11-29: 7 m / 6 per s failed in 54 s on the GPS route (9 pavement walkers inside 7 m of the carriageway)
  dodgeMetres: 700, dodgeNear: 2.5, dodgeSeenR: 22, dodgeCarsSeen: 6, dodgeSeconds: 420,
  chaseStars: 2, chaseMinStars: 2, chaseSeconds: 40, chaseSetR: 550, // ride-bot 2026-11-29: 60 s failed both ways (8 m/s lost the cops at 38 s; 4.5 m/s busted at 47 s)
  haggleStart: 320, haggleBudget: 250, haggleRounds: 6, hagglePatience: 3,
  hintDelay: 20, hintBonus: 30, clueRadius: 45,
  stepMetres: 1500, stepSeconds: 300,
  lapR: 95, lapMps: 4, lapSlack: 1.6, lapGive: 2, // a lap may be up to lapGive s slower than the one before
 
  beatCues: 6, beatGap: 8, beatFast: 7.5, beatSlow: 5, beatNeed: 2.5, beatPass: 4, beatPay: 30,
  seekSquares: 5, seekRadius: 480, seekHit: 35, seekSeconds: 360,
  escortMps: 4, escortNear: 35, escortCeiling: 6.5, escortPatience: 25, escortStep: 4,
  escortAhead: 20, // path points (2 m apart) ahead of Odette that still count as 'beside her' (ride-bot 2026-11-29: 10 lost her when riding 0.2 m/s faster than her)
  breakfastTip: 150, breakfastCoolPerSec: 0.45, // °C a second, from 75
  mixDelay: 14,
}

const LL = (lat: number, lon: number) => ({ lat, lon })
const D2R = Math.PI / 180

function d2(a: XZ, b: XZ): number { return Math.hypot(a.x - b.x, a.z - b.z) }
function dist(ctx: MissionCtx, a: Place, b: Place): number {
  const A = ctx.at(a), B = ctx.at(b)
  return ctx.world.routeLength(A, B) ?? d2(A, B) * 1.4
}
function limit(ctx: MissionCtx, a: Place, b: Place, extra = 20, slack = K.slack): number {
  return Math.round(dist(ctx, a, b) / K.mps * slack + extra)
}
function around(ctx: MissionCtx, n: number, r: number): XZ[] {
  const c = ctx.world.pos(), out: XZ[] = []
  for (let i = 0; i < n; i++) {
    const a = (i / n) * Math.PI * 2 + Math.random() * 0.5, d = r * (0.45 + Math.random() * 0.55)
    const q = { x: c.x + Math.cos(a) * d, z: c.z + Math.sin(a) * d }
    out.push(ctx.world.snap(q) ?? q)
  }
  return out
}
function chatter(ctx: MissionCtx, who: Speaker, lines: string[], gap: number): void {
  void (async () => {
    try { for (const l of lines) { await ctx.radio(who, l); await ctx.wait(gap) } } catch { /* mission over */ }
  })()
}
/** sim seconds since the last call (clamped so pauses / hitches don't count big) */
function clock(ctx: MissionCtx): () => number {
  let last = ctx.world.time()
  return () => { const t = ctx.world.time(), dt = Math.min(0.5, Math.max(0, t - last)); last = t; return dt }
}
/** the rider's direction of travel (atan2(dx, dz), x east z north) from consecutive positions, kept while stopped */
function travelDir(ctx: MissionCtx): () => number | null {
  let prev = ctx.world.pos(), dir: number | null = null
  return () => {
    const p = ctx.world.pos()
    if (d2(p, prev) > 1.5) { if (ctx.world.speed() > 1) dir = Math.atan2(p.x - prev.x, p.z - prev.z); prev = p }
    return dir
  }
}
function angleDiff(a: number, b: number): number { let d = Math.abs(a - b) % (2 * Math.PI); if (d > Math.PI) d = 2 * Math.PI - d; return d / D2R }
/** set the objective only when its text changes */
function objective(ctx: MissionCtx): (t: string) => void { let last = ''; return t => { if (t !== last) { last = t; ctx.objective(t) } } }
/** wait until the rider is rolling (dialogue leaves them at 0 m/s); rules arm after this */
async function rolling(ctx: MissionCtx, mps: number): Promise<void> { await ctx.waitFor(() => !ctx.world.paused() && ctx.world.speed() > mps) }
/** a waypoint the mission sets itself, always cleared */
async function withWaypoint<T>(ctx: MissionCtx, fn: () => Promise<T>): Promise<T> { try { return await fn() } finally { ctx.world.setWaypoint(null) } }

// ---------------------------------------------------------------- 1. PHOTO SAFARI — stop in the frame, facing the landmark
const SHOTS: { spot: XZ | { lat: number; lon: number }; target: { lat: number; lon: number }; name: string; caption: string }[] = [
  { spot: LL(48.8672, 2.3339), target: LL(48.8720, 2.3316), name: 'the Opéra Garnier', caption: '"opera but make it ✨ me ✨" #garnier' },
  { spot: LL(48.8712, 2.3022), target: LL(48.8738, 2.2950), name: 'the Arc de Triomphe', caption: '"triomphe era 🏛️" #notsponsored #sponsored' },
  { spot: LL(48.8467, 2.3428), target: LL(48.8462, 2.3464), name: 'the Panthéon', caption: '"dead geniuses, live me" #pantheon #mood' },
]
const photoSafari: MissionDef = {
  id: 'side3-photo-safari', title: 'Content Creator', giver: 'stranger', kind: 'side', requires: ['story2'], at: LL(48.8650, 2.3350),
  blurb: 'An influencer needs three landmark shots from a moving bicycle. Well — a stopped one, facing the right way.',
  reward: { money: 150, respect: 3 }, passText: '1.2 million views. Your calves are in all of them. Uncredited.',
  async run(ctx) {
    await ctx.say('stranger', 'INÈS (influencer, 1.1M followers, ring light on her helmet): Oh my god. A real Parisian cyclist. With the — the face. Perfect.')
    await ctx.say('stranger', 'INÈS: I need "authentic bike POV" content. Three landmarks. You ride, my camera is on your handlebars, you stop dead with the monument straight ahead. Straight. Ahead.')
    const c = await ctx.choose('jm', 'She clamps a phone the size of a tray to your handlebars.', ['How straight is straight?', 'Do I get tagged?'])
    await ctx.say('stranger', c === 0 ? `INÈS: Within ${K.photoCone} degrees. Ride down the avenue AT it, then stop. Sideways is not a vibe.` : 'INÈS: You get tagged as "bike". It\'s a huge opportunity.')
    const obj = objective(ctx), dir = travelDir(ctx)
    let got = 0, bonus = 0
    for (const s of SHOTS) {
      const spot = ctx.at(s.spot), tgt = ctx.at(s.target)
      const b = ctx.beacon(spot, '#ff6bd6')
      ctx.world.setWaypoint(spot, `Photo spot: ${s.name}`)
      const t0 = ctx.world.time(), fair = limit(ctx, ctx.world.pos(), spot, 15, 1)
      let still = -1
      await withWaypoint(ctx, () => ctx.waitFor(() => {
        const p = ctx.world.pos(), hd = dir(), t = ctx.world.time()
        const inFrame = d2(p, spot) <= K.photoRadius
        const facing = hd !== null && angleDiff(hd, Math.atan2(tgt.x - p.x, tgt.z - p.z)) <= K.photoCone
        if (!inFrame) { still = -1; obj(`Photos ${got}/3 — ride to the pink spot and stop facing ${s.name}.`); return false }
        if (!facing) { still = -1; obj(`Photos ${got}/3 — wrong angle! Ride in TOWARDS ${s.name}, then stop.`); return false }
        if (ctx.world.speed() > K.stillMps) { still = -1; obj(`Photos ${got}/3 — ${s.name} in frame. Now STOP.`); return false }
        if (still < 0) still = t
        obj(`Photos ${got}/3 — hold still… ${Math.max(0, K.photoHold - (t - still)).toFixed(1)} s`)
        return t - still >= K.photoHold
      }, { timeLimit: limit(ctx, ctx.world.pos(), spot, 60) }))
      b.remove(); got++
      if (ctx.world.time() - t0 < fair) bonus++
      ctx.world.banner('📸 SNAP', s.caption, 2200)
      await ctx.radio('stranger', `INÈS (phone): ${s.caption}… posted. ${['Okay okay okay.', 'It\'s doing numbers.', 'I\'m literally crying.'][got - 1]}`)
    }
    ctx.objective(null)
    if (bonus) ctx.reward(bonus * K.photoBonus, 0)
    await ctx.say('stranger', 'INÈS (arriving by Uber): Iconic. You are basically a tripod with opinions. I\'ll pay you in exposure — kidding, here, cash. Exposure is for the comments.')
  },
}

// ---------------------------------------------------------------- 2. NO BRAKES — never drop below a speed floor
const noBrakes: MissionDef = {
  id: 'side3-no-brakes', title: 'Brakes Are for Cowards', giver: 'stranger', kind: 'side', requires: ['story1'], at: 'republique',
  blurb: 'A fixie purist dares you to ride to the Opéra without ever slowing down.',
  reward: { money: 120, respect: 5 }, passText: 'Baptiste has added you to his zine. Circulation: 11.',
  async run(ctx) {
    await ctx.say('stranger', 'BAPTISTE (fixie purist, no brakes, no helmet, a moustache with its own Instagram): Brakes are a crutch, man. Brakes are capitalism.')
    await ctx.say('stranger', `BAPTISTE: République to the Opéra. You never drop under ${K.fixieFloor} m/s. Momentum is a promise you keep to the city.`)
    const c = await ctx.choose('jm', 'He track-stands beside you for the entire conversation.', ['And red lights?', 'I rode the Tour. I don\'t brake.'])
    await ctx.say('stranger', c === 0 ? `BAPTISTE: Red is a colour, man. Fine — ${K.fixieStrikes - 1} dabs allowed. Dab number ${K.fixieStrikes} and you're a commuter.` : `BAPTISTE: The Tour is a corporate parade. But okay. Prove it. You get ${K.fixieStrikes - 1} dabs, legend.`)
    const obj = objective(ctx)
    obj(`Get rolling: the no-brakes rule starts at ${K.fixieFloor + 1} m/s.`)
    await rolling(ctx, K.fixieFloor + 1)
    const dest = ctx.at('opera'), tick = clock(ctx)
    let strikes = 0, under = 0, struck = false, armed = 0
    ctx.world.setWaypoint(dest, 'Opéra (no brakes)')
    chatter(ctx, 'stranger', ['BAPTISTE (riding beside you, somehow): Feel that? That\'s freedom. And a pothole.', 'BAPTISTE: A taxi! Flow around it like water, man. Angry water.'], 16)
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const dt = tick(); armed += dt
      if (ctx.world.paused()) return false
      if (armed > K.fixieArm && ctx.world.speed() < K.fixieFloor) {
        under += dt
        if (under > 0.6 && !struck) {
          struck = true; strikes++
          ctx.world.note(`Dab ${strikes}/${K.fixieStrikes}`)
          if (strikes >= K.fixieStrikes) ctx.fail('You braked. Baptiste is disappointed in you, spiritually.')
        }
      } else { under = 0; struck = false }
      obj(`Reach the Opéra, never under ${K.fixieFloor} m/s. Dabs ${strikes}/${K.fixieStrikes - 1} allowed. Now ${ctx.world.speed().toFixed(1)} m/s`)
      return d2(ctx.world.pos(), dest) <= 40
    }, { timeLimit: limit(ctx, 'republique', 'opera', 60) }))
    ctx.objective(null)
    await ctx.say('stranger', strikes ? `BAPTISTE: ${strikes} dab${strikes > 1 ? 's' : ''}. Forgivable. Barely. Welcome to the collective.` : 'BAPTISTE: Zero dabs. ZERO. *removes his cap* I have nothing left to teach you. I never had anything to teach you.')
  },
}

// ---------------------------------------------------------------- 3. SLOW RACE — arrive LAST, never put a foot down
const CANAL = LL(48.8716, 2.3648), MARCHE = LL(48.8627, 2.3620)
const slowRace: MissionDef = {
  id: 'side3-slow-race', title: 'La Course Lente', giver: 'stranger', kind: 'side', requires: ['story3'], at: CANAL,
  blurb: 'The Canal Saint-Martin slow-bike club: the LAST to arrive wins. Feet down and you\'re out.',
  reward: { money: 90, respect: 4 }, passText: 'You have won a slow race. Your Strava has filed a complaint.',
  async run(ctx) {
    await ctx.say('stranger', 'OSCAR (slow-bike club president, oat flat white, tote bag reading "SPEED IS VIOLENCE"): Bienvenue to La Course Lente. Our sixth annual.')
    const minT = Math.round(dist(ctx, CANAL, MARCHE) / K.slowMps), maxT = Math.round(minT * K.slowMaxFactor)
    await ctx.say('stranger', `OSCAR: To the Marché des Enfants Rouges. Arrive before ${minT} seconds and you have WON, which means you have lost. Stop moving and you are disqualified. Arrive after ${maxT} and the market is closed.`)
    const c = await ctx.choose('jm', 'Eleven men with beards are already moving at the speed of continental drift.', ['Can I ride in circles?', 'This is the dumbest race in Paris.'])
    await ctx.say('stranger', c === 0 ? 'OSCAR: Circles are a lifestyle. Encouraged.' : 'OSCAR: Thank you. We have worked very hard on that.')
    const obj = objective(ctx), dest = ctx.at(MARCHE), tick = clock(ctx)
    obj('Start pedalling — gently.')
    await rolling(ctx, K.slowArm)
    const t0 = ctx.world.time()
    let stopped = 0
    ctx.world.setWaypoint(dest, 'Marché des Enfants Rouges (SLOWLY)')
    chatter(ctx, 'stranger', ['OSCAR (megaphone): Remember: the journey is the destination. Do NOT reach the destination.', 'OSCAR: Bernard has fallen over. Bernard is out. We grieve.', 'OSCAR: You are going a little fast, my friend. It reads as ambition.'], 18)
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const dt = tick(), el = ctx.world.time() - t0
      if (ctx.world.paused()) return false
      if (ctx.world.speed() < 0.5) { stopped += dt; if (stopped > K.slowStopGrace) ctx.fail('Foot down! Disqualified. Oscar sighs into his oat milk.') } else stopped = 0
      const there = d2(ctx.world.pos(), dest) <= 30
      if (there && el < minT) ctx.fail(`You arrived after ${Math.round(el)} s. You WON. That means you LOST.`)
      if (el > maxT) ctx.fail('The market closed. Even the slow club went home.')
      obj(el < minT ? `Slow race: ${Math.ceil(minT - el)} s before you may arrive. Keep moving!` : `You may arrive now! ${Math.ceil(maxT - el)} s until the market shuts.`)
      return there
    }))
    ctx.objective(null)
    await ctx.say('stranger', 'OSCAR: Last! Magnificently last! You are our champion. Your prize is this artisanal sourdough, which took eleven days. And some cash, ironically.')
  },
}

// ---------------------------------------------------------------- 4. SPEED CAMERA — repeat passes over a point above a speed
const SEBASTO = LL(48.8640, 2.3500)
const speedCamera: MissionDef = {
  id: 'side3-speed-camera', title: 'Flash Me, Inspecteur', giver: 'lenteur', kind: 'side', requires: ['story4'], at: 'commissariat',
  blurb: 'Lenteur\'s new bike speed camera has caught nobody. Its budget is at risk. Trigger it. Three times.',
  reward: { money: 170, respect: 3 }, passText: 'The camera\'s budget is renewed. Lenteur has framed your photo. Literally.',
  async run(ctx) {
    await ctx.say('lenteur', 'LENTEUR: Pédale. The Ministry gave me a bicycle speed camera. Boulevard de Sébastopol. In six weeks it has flashed: a pigeon.')
    await ctx.say('lenteur', `LENTEUR: "A camera that catches no one / is a budget soon undone." You will pass it above ${K.camMps} m/s. Three times. For the statistics.`)
    const c = await ctx.choose('jm', 'He polishes a bell. It is not his. It is evidence.', ['And the fines?', 'You want me to commit crimes for you?'])
    await ctx.say('lenteur', c === 0 ? 'LENTEUR: Waived. Mostly. The paperwork will be lost, the way paperwork loves to be.' : 'LENTEUR: I want you to commit STATISTICS for me. It is completely different, and also legal-ish.')
    const cam = ctx.at(SEBASTO), b = ctx.beacon(cam, '#ff3b3b'), obj = objective(ctx)
    let passes = 0, armed = true, peak = 0
    ctx.world.setWaypoint(cam, 'Speed camera (be FAST)')
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const d = d2(ctx.world.pos(), cam), v = ctx.world.speed()
      if (!armed && d > K.camRearm) armed = true
      if (armed && d <= K.camRadius) {
        peak = Math.max(peak, v)
        if (v >= K.camMps) { armed = false; passes++; peak = 0; ctx.world.banner('📸 FLASH!', `${v.toFixed(1)} m/s — ${passes}/${K.camPasses}`, 1800) }
      } else if (armed && d > K.camRadius && peak > 0) { ctx.world.note(`${peak.toFixed(1)} m/s — the camera yawns. Faster!`); peak = 0; armed = false }
      obj(`Speed camera: ${passes}/${K.camPasses} flashes. Pass it above ${K.camMps} m/s, then ride ${K.camRearm} m away and come back.`)
      return passes >= K.camPasses
    }, { timeLimit: K.camSeconds, failText: 'The Ministry audited the camera. Nobody. Budget cut.' }))
    b.remove(); ctx.objective(null)
    await ctx.say('lenteur', '"Three flashes on the boulevard / prove that Lenteur works very hard." Here, your consultant fee. In cash. Do not ask from which drawer.')
  },
}

// ---------------------------------------------------------------- 5. STEALTH — the Époisses must not be smelled
const DINNER = LL(48.8606, 2.3125) // Rue de l'Université, a ministry dinner
const stealthCheese: MissionDef = {
  id: 'side3-stealth-cheese', title: 'Odeur de Sainteté', giver: 'brigitte', kind: 'side', requires: ['story3'], at: 'fromagerie',
  blurb: 'An illegal Époisses for a minister\'s dinner. Anyone who smells it calls the police. Avoid pedestrians.',
  reward: { money: 220, respect: 4 }, passText: 'The minister wept. The ambassador fainted. A triumph.',
  async run(ctx) {
    await ctx.say('brigitte', 'BRIGITTE: Monsieur Pédale. An Époisses, unpasteurised, matured in a cave I do not admit exists. For a minister\'s dinner.')
    await ctx.say('brigitte', `BRIGITTE: Its perfume carries ${K.smellRadius} metres. Every nose that catches it remembers your face. Too many noses, and someone telephones the Brigade. Avoid the crowds — like a good Roquefort avoids the light.`)
    const c = await ctx.choose('jm', 'The box is sealed with wax. It is still, somehow, pulsing.', ['I\'ll take the back streets', 'Can\'t you wrap it in something?'])
    await ctx.say('brigitte', c === 0 ? 'BRIGITTE: Good. The back streets of Paris have smelled worse. Not much worse.' : 'BRIGITTE: I have wrapped it in three layers of Le Figaro. Le Figaro is now also an Époisses.')
    const dest = ctx.at(DINNER), tick = clock(ctx), obj = objective(ctx)
    let sus = 0
    ctx.world.setWaypoint(dest, 'The minister\'s dinner (avoid pedestrians)')
    chatter(ctx, 'stranger', ['A PASSER-BY (somewhere behind you): …is that a dead goat?', 'BRIGITTE (phone): Breathe through your mouth, Monsieur. The cheese can sense fear.'], 20)
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const dt = tick(), p = ctx.world.pos()
      if (ctx.world.paused()) return false
      const noses = ctx.world.walkers().filter(w => d2(w.at, p) <= K.smellRadius).length
      sus = Math.max(0, sus + (noses ? noses * K.smellPerWalker : -K.smellDecay) * dt)
      if (sus >= K.smellMax) { ctx.setWanted(2); ctx.fail('Smelled! Twelve pedestrians and a dog reported a "biohazard on a bicycle".') }
      obj(`Deliver the Époisses unsmelled. Suspicion ${Math.round(sus)}%${noses ? ` — ${noses} nose${noses > 1 ? 's' : ''} nearby!` : ''}`)
      return d2(p, dest) <= 35
    }, { timeLimit: limit(ctx, 'fromagerie', dest, 120, 2) }))
    ctx.objective(null)
    await ctx.say('stranger', 'THE MINISTER\'S BUTLER (gas mask, white gloves): You were not here. The cheese was not here. I am not here. Bon appétit.')
    ctx.rel('brigitte', 4)
  },
}

// ---------------------------------------------------------------- 6. TRAFFIC DODGE — distance among cars with no near-miss
const trafficDodge: MissionDef = {
  id: 'side3-traffic-dodge', title: 'Data Point', giver: 'pax', kind: 'side', requires: ['story6'], at: 'paxHQ',
  blurb: 'PAX is "collecting data" that bikes are dangerous. Ride 800 m through traffic without a single close call.',
  reward: { money: 300, respect: 6 }, passText: 'PAX\'s dataset now proves bikes are safe. He has deleted it.',
  async run(ctx) {
    await ctx.say('pax', 'PAX: JM! Love the energy. Quick favour, very low-stakes, very high-impact: a city study. We put a sensor on your bike, you ride in real traffic, we measure the near-misses.')
    await ctx.say('pax', `PAX: Every car inside ${K.dodgeNear} metres is a data point that bikes are unsafe and scooters are the future. I am paying you either way. I am mostly paying you to fail.`)
    const c = await ctx.choose('jm', 'He clips a sensor shaped like his own logo to your handlebars.', ['So the cleaner I ride, the more you lose?', 'Fine. Show me the money.'])
    await ctx.say('pax', c === 0 ? 'PAX: I never lose, I pivot. Ride.' : 'PAX: Money is a story we tell ourselves. Here\'s a story: three hundred euros.')
    const obj = objective(ctx), seen = new Set<number>()
    let clean = 0, last = ctx.world.travelled(), misses = 0
    obj('Ride 800 m in traffic. A car inside 3 m resets the count.')
    await ctx.waitFor(() => {
      const p = ctx.world.pos(), tr = ctx.world.travelled(), dm = Math.max(0, Math.min(30, tr - last)); last = tr
      if (ctx.world.paused()) return false
      let near = false
      for (const car of ctx.world.cars()) {
        const d = d2(car.at, p)
        if (d <= K.dodgeSeenR) seen.add(car.id)
        if (d <= K.dodgeNear) near = true
      }
      if (near) {
        if (clean > 40) { misses++; ctx.world.note(`⚠ NEAR-MISS logged. Count reset (${misses}).`); void ctx.radio('pax', ['PAX (phone): DATA. Beautiful data.', 'PAX: Ooh. That one goes in the deck.', 'PAX: Every near-miss is a scooter sold, JM.'][misses % 3]) }
        clean = 0
      } else clean += dm
      const traffic = Math.min(seen.size, K.dodgeCarsSeen)
      obj(`Clean metres ${Math.round(clean)}/${K.dodgeMetres} · cars passed ${traffic}/${K.dodgeCarsSeen} (it must be real traffic)`)
      return clean >= K.dodgeMetres && seen.size >= K.dodgeCarsSeen
    }, { timeLimit: K.dodgeSeconds, failText: 'The study ran out of funding. PAX calls that a success.' })
    ctx.objective(null)
    await ctx.say('pax', `PAX: ${misses} near-misses and then eight hundred clean metres. That's… statistically inconvenient. Ha! Data is just vibes with decimals. Here. Don't tell my board.`)
    ctx.text('zoe', 'you did a study for pax?? lol. did you at least ruin it')
  },
}

// ---------------------------------------------------------------- 7. FILM CHASE — KEEP the heat for a minute
const filmChase: MissionDef = {
  id: 'side3-film-chase', title: 'Action! (Not That Kind)', giver: 'stranger', kind: 'side', requires: ['story8'], at: 'pontNeuf',
  blurb: 'A director needs a real police chase on camera. Keep the heat on (two stars) for a minute — and stay in shot.',
  reward: { money: 380, respect: 6 }, passText: 'The film is called "Pédale". It is four hours long. It wins at Cannes.',
  async run(ctx) {
    await ctx.say('stranger', 'JEAN-LUC (auteur, scarf, cigarette he does not light "for the metaphor"): You. The man the Brigade chases. I make a film. I need a chase. A REAL chase.')
    await ctx.say('stranger', `JEAN-LUC: I insult the police for you — they come. You keep them on you for ${K.chaseSeconds} seconds. Lose them, and it is not cinema. Get caught, and it is a documentary. Leave my lens — ${K.chaseSetR} metres — and it is radio.`)
    const c = await ctx.choose('jm', 'A crew of four holds a boom mic, a croissant, a reflector and a grudge.', ['What\'s my motivation?', 'Roll camera.'])
    await ctx.say('stranger', c === 0 ? 'JEAN-LUC: Your motivation is that they are actually chasing you. Method acting, but compulsory.' : 'JEAN-LUC: He says "roll camera". He thinks he is the director. I love him. Ça tourne!')
    ctx.setWanted(K.chaseStars)
    await ctx.radio('stranger', 'JEAN-LUC (megaphone, at the Brigade): Inspecteur Lenteur rhymes like a parking ticket!')
    const set = ctx.at('pontNeuf'), b = ctx.beacon(set, '#ffffff'), t0 = ctx.world.time(), obj = objective(ctx)
    let out = 0
    const tick = clock(ctx)
    chatter(ctx, 'stranger', ['JEAN-LUC: Yes! Fear! Panic! Calves!', 'JEAN-LUC: Look over your shoulder — no, the OTHER shoulder, the good one.', 'JEAN-LUC: The Segway in the light — magnifique. Like a sad horse.'], 12)
    await ctx.waitFor(() => {
      const dt = tick(), left = K.chaseSeconds - (ctx.world.time() - t0)
      if (ctx.world.paused()) return false
      if (ctx.state.stars < K.chaseMinStars) ctx.fail('You lost the police. "Coupez! No tension! No film!"')
      const far = d2(ctx.world.pos(), set) > K.chaseSetR
      out = far ? out + dt : 0
      if (out > 8) ctx.fail('You rode out of shot. Jean-Luc has recast you with a pigeon.')
      obj(far ? `OUT OF SHOT — back towards the Pont Neuf! (${Math.ceil(8 - out)} s)` : `Keep the Brigade on you (${K.chaseMinStars}★+), near the Pont Neuf: ${Math.ceil(left)} s to "Coupez!"`)
      return left <= 0
    })
    b.remove()
    ctx.world.banner('🎬 COUPEZ!', 'That\'s a wrap. (The police did not get the memo.)', 2500)
    ctx.objective('The wrap party is cancelled. Lose the Brigade.')
    await ctx.loseHeat({ timeLimit: 300 })
    ctx.objective(null)
    await ctx.radio('stranger', 'JEAN-LUC (phone): Rushes are sublime. You are a monster of cinema. Your cheque is in the post — no, in your hand. I am in a bush.')
  },
}

// ---------------------------------------------------------------- 8. HAGGLE — a dialogue economy with a brocanteur
const BROC = LL(48.8627, 2.3618)
const haggle: MissionDef = {
  id: 'side3-haggle', title: 'Le Dérailleur Sacré', giver: 'gerard', kind: 'side', requires: ['story1'], at: 'gerardShop',
  blurb: 'Gérard\'s budget for a 1972 Campagnolo derailleur is €250. The brocanteur wants €320. Keep the change.',
  reward: { money: 40, respect: 2 }, passText: 'Gérard has put the derailleur in the window. It is not for sale. Nothing is.',
  async run(ctx) {
    await ctx.say('gerard', 'GÉRARD: Neveu! A brocanteur at the Enfants Rouges has a Campagnolo Nuovo Record. 1972! The year your father fell off the Tourmalet!')
    await ctx.say('gerard', `GÉRARD: Here is €${K.haggleBudget}. All of it. Most of it is a loan from the boulangerie. Whatever you save, you keep, my little derailleur.`)
    ctx.reward(K.haggleBudget, 0)
    ctx.objective('Ride to the brocanteur at the Marché des Enfants Rouges.')
    await ctx.goTo(BROC, { radius: 30, label: 'The brocanteur', timeLimit: limit(ctx, 'gerardShop', BROC, 60) })
    ctx.objective(null)
    await ctx.say('stranger', `MARCEL (brocanteur, 40 years, every object "belonged to a duke"): Ah, the Campagnolo. It belonged to a duke. Three hundred and twenty euros. For you — three hundred and twenty euros.`)
    let price = K.haggleStart, patience = K.hagglePatience, walked = false, flaws = 0
    const flawLines = ['The jockey wheel is cracked.', 'This is a 1973 — the serial number.', 'There is a sticker. "Made in Taiwan".']
    for (let round = 0; round < K.haggleRounds; round++) {
      const mood = patience >= 3 ? 'He is enjoying this.' : patience === 2 ? 'He polishes the derailleur more aggressively.' : patience === 1 ? 'He is muttering about dukes.' : 'He is about to put it away.'
      const opts = [
        `Offer €${Math.round(price * 0.6)}`,
        flaws < flawLines.length ? `"${flawLines[flaws]}"` : 'Admire his moustache',
        walked ? 'Admire his moustache' : 'Walk away',
        `Pay €${price}`,
      ]
      const c = await ctx.choose('jm', `Price: €${price}. ${mood}`, opts)
      if (c === 3) break
      if (c === 0) {
        patience -= 2
        if (patience <= 0) { price += 40; patience = 1; await ctx.say('stranger', `MARCEL: An insult! To the duke! Now it is €${price}. Final. Finalissime.`) }
        else { price -= 25; await ctx.say('stranger', `MARCEL: Ha! Comedian. …€${price}, because you made me laugh.`) }
      } else if (c === 1 && opts[1].startsWith('"')) {
        price -= 30; patience -= 1; flaws++
        await ctx.say('stranger', ['MARCEL: That crack is patina. Patina is expensive… but fine. €' + price + '.', 'MARCEL: The duke was a year behind on everything. …€' + price + '.', 'MARCEL: The duke loved Taiwan. Do not mention it again. €' + price + '.'][flaws - 1])
      } else if (c === 2 && !walked) {
        walked = true
        if (patience >= 1) { price -= 45; await ctx.say('stranger', `MARCEL (shouting after you): Monsieur! MONSIEUR! €${price}! For the memory of the duke!`) }
        else { await ctx.say('stranger', 'MARCEL: Go! Go! …No, come back. Same price. I am lonely.') }
      } else {
        patience = Math.min(4, patience + 1)
        await ctx.say('stranger', 'MARCEL: The duke had this moustache. I inherited it with the shop. …You have good taste. The price stays, but I like you more.')
      }
      if (round === K.haggleRounds - 1) await ctx.say('stranger', `MARCEL: Enough theatre. €${price}, or I sell it to the German.`)
    }
    if (ctx.state.money < price) ctx.fail('You cannot afford it. Marcel sells it to the German. Gérard will never know peace.')
    ctx.reward(-price, 0)
    const saved = K.haggleBudget - price
    await ctx.say('stranger', `MARCEL: Sold. Tell no one what you paid. Especially the duke.`)
    ctx.objective('Bring the derailleur to Gérard.')
    await ctx.goTo('gerardShop', { radius: 30, label: 'Gérard', timeLimit: limit(ctx, BROC, 'gerardShop', 90) })
    await ctx.say('gerard', saved > 0 ? `GÉRARD: You saved €${saved}?! Keep it! Keep it! No — buy croissants with it. For us. Let's go to the boulangerie!` : 'GÉRARD: You paid MORE than the budget? With your own money? For me? *weeps onto the derailleur* It is the most beautiful rip-off of my life.')
    if (saved > 0) ctx.reward(0, Math.min(4, Math.round(saved / 30)))
    ctx.rel('gerard', 3)
  },
}

// ---------------------------------------------------------------- 9. MIMED TREASURE HUNT — clues first, waypoints late
const CLUES: { place: Place; label: string; mime: string; answer: string }[] = [
  { place: 'pontNeuf', label: 'the Pont Neuf', mime: '*mimes riding a horse, very regally; then mimes being a bridge; then mimes being NEW, which is hard, and old, which is easy*', answer: 'Henri IV, on the Pont Neuf. The newest bridge is the oldest.' },
  { place: 'pompidou', label: 'the Centre Pompidou', mime: '*turns his jacket inside out, pulls out imaginary pipes, paints them blue, red and green, and looks offended by them*', answer: 'A building inside out: Beaubourg.' },
  { place: 'opera', label: 'the Opéra Garnier', mime: '*puts on half a mask, sings without sound, drops an invisible chandelier, bows to applause no one gives*', answer: 'The Phantom\'s house: the Opéra.' },
]
const treasureHunt: MissionDef = {
  id: 'side3-treasure-hunt', title: 'Le Jeu de Piste Muet', giver: 'mime', kind: 'side', requires: ['story7'], at: 'mimeCorner',
  blurb: 'The Mime\'s treasure hunt: each clue is mimed. The map only helps after 20 seconds.',
  reward: { money: 200, respect: 5 }, passText: 'The treasure was an invisible box. It was full. Of meaning.',
  async run(ctx) {
    await ctx.say('mime', '*draws a treasure chest in the air, locks it, swallows the key, points at you, points at Paris*')
    const c = await ctx.choose('jm', 'He holds up three fingers. Then, slowly, a fourth, which he puts away, embarrassed.', ['Three clues. Got it.', 'Can you just… say it?'])
    await ctx.say('mime', c === 0 ? '*thumbs up; mimes a stopwatch; mimes a map you cannot see yet*' : '*mimes being deeply wounded; mimes recovering; mimes NO*')
    const obj = objective(ctx)
    let fast = 0
    for (let i = 0; i < CLUES.length; i++) {
      const k = CLUES[i], p = ctx.at(k.place), t0 = ctx.world.time()
      await ctx.radio('mime', k.mime)
      let hinted = false, b: { remove(): void } | null = null
      await withWaypoint(ctx, () => ctx.waitFor(() => {
        const el = ctx.world.time() - t0
        if (!hinted && el >= K.hintDelay) { hinted = true; b = ctx.beacon(p, '#ffffff'); ctx.world.setWaypoint(p, k.label); ctx.world.note('The Mime sighs and draws you a map.') }
        obj(hinted ? `Clue ${i + 1}/3: ride to ${k.label}.` : `Clue ${i + 1}/3: work out the mime! Map in ${Math.ceil(K.hintDelay - el)} s (solve it first: +€${K.hintBonus}).`)
        return d2(ctx.world.pos(), p) <= K.clueRadius
      }, { timeLimit: limit(ctx, ctx.world.pos(), p, 90, 2) }));
      (b as { remove(): void } | null)?.remove()
      if (!hinted) { fast++; ctx.reward(K.hintBonus, 0) }
      ctx.world.banner(`CLUE ${i + 1} SOLVED`, k.answer, 2400)
    }
    ctx.objective(null)
    await ctx.say('mime', fast === CLUES.length ? '*applauds silently; it is the loudest silence you have ever heard; hands you an invisible box, then a very visible envelope*' : '*taps his temple, then yours, then shrugs kindly; hands you an envelope*')
  },
}

// ---------------------------------------------------------------- 10. STEP APP — a distance goal, anywhere
const stepApp: MissionDef = {
  id: 'side3-step-app', title: 'Pas à Pas', giver: 'doc', kind: 'side', requires: ['story2'], at: 'docAlley',
  blurb: 'Docteur Dopage\'s fitness app counts metres as "steps". Do 1,500 of them in five minutes. Anywhere.',
  reward: { money: 110, respect: 2 }, passText: 'The app awards you the badge "Almost a Person". It is the highest badge.',
  async run(ctx) {
    await ctx.say('doc', 'DOC (whispering): Psst. My new app. "DopaSteps". Investors want proof of engagement. You ride, it counts. Every metre is a step. Do not ask how.')
    await ctx.say('doc', `DOC: ${K.stepMetres} steps in ${K.stepSeconds / 60} minutes. Anywhere. Circles, squares, a little heart shape — the app does not judge. The app is legally incapable of judgement.`)
    const c = await ctx.choose('jm', 'Side effects, he reads from a scroll: "mild euphoria, existential dread, sudden fluency in Portuguese".', ['Does it track my location?', 'Start the app.'])
    if (c === 0) await ctx.say('doc', 'DOC: It tracks everything. It sells nothing. Yet.')
    const obj = objective(ctx)
    obj('DopaSteps starts when you start rolling.')
    await rolling(ctx, 1)
    const m0 = ctx.world.travelled()
    await ctx.waitFor(() => {
      const m = Math.round(ctx.world.travelled() - m0)
      obj(`DopaSteps: ${m.toLocaleString('en')} / ${K.stepMetres.toLocaleString('en')} steps — ride anywhere!`)
      return m >= K.stepMetres
    }, { timeLimit: K.stepSeconds, failText: 'DopaSteps: "You have disappointed the algorithm."' })
    ctx.objective(null)
    await ctx.radio('doc', 'DOC (phone): The investors are thrilled. One of them now speaks Portuguese. Your fee is under the third bin, as always.')
  },
}

// ---------------------------------------------------------------- 11. LAPS — every lap faster than the last
const VOSGES = LL(48.8556, 2.3655)
const laps: MissionDef = {
  id: 'side3-laps', title: 'Les Tours de Raymonde', giver: 'stranger', kind: 'side', requires: ['story6'], at: VOSGES,
  blurb: 'A velodrome legend times you round a block. Three laps. Each must beat the one before.',
  reward: { money: 160, respect: 6 }, passText: 'Raymonde says you have "the start of something". She said it to Anquetil.',
  async run(ctx) {
    await ctx.say('stranger', 'RAYMONDE (89, 1956 world track champion, stopwatch older than the Fifth Republic): Pédale. I saw you ride on television. You were smug on a descent.')
    await ctx.say('stranger', 'RAYMONDE: Round the block. Three laps. Every lap faster than the last (give or take a couple of seconds), or you are a tourist with a bicycle.')
    const c = await ctx.choose('jm', 'She clicks the stopwatch twice. It still works. It always will.', ['Faster than the LAST one? Not the first?', 'Easy.'])
    await ctx.say('stranger', c === 0 ? 'RAYMONDE: The last one. Rising. Like a sauce, or a scandal.' : 'RAYMONDE: That is what Poulidor said. Go.')
    const c0 = ctx.at(VOSGES), corners: XZ[] = []
    for (let i = 0; i < 4; i++) { const a = Math.PI / 4 + i * Math.PI / 2, q = { x: c0.x + Math.sin(a) * K.lapR, z: c0.z + Math.cos(a) * K.lapR }; corners.push(ctx.world.snap(q) ?? q) }
    const lap = [corners[1], corners[2], corners[3], corners[0]]
    ctx.objective('Ride to the start line.')
    await ctx.goTo(corners[0], { radius: 25, label: 'Start line', timeLimit: 120 })
    let lapLen = 0, prev = corners[0]
    for (const q of lap) { lapLen += dist(ctx, prev, q); prev = q }
    let best = Math.round(lapLen / K.lapMps * K.lapSlack + 25)
    const times: number[] = []
    for (let n = 1; n <= 3; n++) {
      ctx.objective(n === 1 ? 'Lap 1: set a time.' : `Lap ${n}: beat ${times[n - 2].toFixed(1)} s! (${K.lapGive} s grace)`)
      const r = await ctx.checkpoints(lap, { timeLimit: best, label: `Lap ${n}` })
      times.push(r.seconds); best = Math.max(1, Math.floor(r.seconds * 10) / 10 + K.lapGive)
      await ctx.radio('stranger', `RAYMONDE: ${r.seconds.toFixed(1)}. ${['Acceptable. For a postman.', 'Better. My knees are proud of you.', 'Ah. There it is.'][n - 1]}`)
    }
    ctx.objective(null)
    await ctx.say('stranger', `RAYMONDE: ${times.map(t => t.toFixed(1)).join(', ')}. Rising like a sauce. Here — the prize money from 1956. Adjusted for inflation, by me, generously.`)
  },
}

// ---------------------------------------------------------------- 12. RHYTHM — fast / slow on the DJ's cue
const rhythm: MissionDef = {
  id: 'side3-rhythm', title: 'Le Drop', giver: 'stranger', kind: 'side', requires: ['story4'], at: 'zoeSpot',
  blurb: 'A canal-side DJ syncs his set to your bike. DROP: go fast. BREAK: go slow. Six cues.',
  reward: { money: 80, respect: 4 }, passText: 'The set went viral. You are "the bike drop guy". Forever.',
  async run(ctx) {
    await ctx.say('stranger', 'DJ TEMPÊTE (sunglasses at night, a speaker on a cargo bike): Mon frère. My set is connected to your wheel. Your speed IS the beat.')
    await ctx.say('stranger', `DJ TEMPÊTE: When I shout DROP — go, above ${K.beatFast} m/s. When I shout BREAK — chill, under ${K.beatSlow}. Every ${K.beatGap} seconds. Miss more than two and the canal boos.`)
    const c = await ctx.choose('jm', 'Two hundred people on the quai are holding their phones up at you.', ['What genre is this?', 'Drop it.'])
    await ctx.say('stranger', c === 0 ? 'DJ TEMPÊTE: Vélo-house. I invented it last Tuesday.' : 'DJ TEMPÊTE: He said drop it! Le public est FOU!')
    const obj = objective(ctx)
    obj('Get rolling for the intro…')
    await rolling(ctx, 2)
    let hits = 0
    for (let i = 0; i < K.beatCues; i++) {
      const fast = i % 2 === 0 || (i === 3 && Math.random() < 0.5)
      const tick = clock(ctx), t0 = ctx.world.time()
      let good = 0
      ctx.world.banner(fast ? '🔊 DROP!' : '🎧 BREAK', fast ? `Above ${K.beatFast} m/s` : `Under ${K.beatSlow} m/s`, 1500)
      await ctx.waitFor(() => {
        const dt = tick(), v = ctx.world.speed()
        if ((fast && v > K.beatFast) || (!fast && v < K.beatSlow)) good += dt
        obj(`${fast ? 'DROP — FAST' : 'BREAK — slow'} · on the beat ${good.toFixed(1)}/${K.beatNeed} s · hits ${hits}/${i} · ${Math.ceil(K.beatGap - (ctx.world.time() - t0))}`)
        return ctx.world.time() - t0 >= K.beatGap
      })
      if (good >= K.beatNeed) { hits++; ctx.world.note('✔ On the beat!') } else ctx.world.note('✘ Off the beat. The crowd winces.')
    }
    ctx.objective(null)
    if (hits < K.beatPass) ctx.fail(`${hits}/${K.beatCues} on the beat. The canal boos. A duck boos.`)
    ctx.reward((hits - K.beatPass) * K.beatPay, 0)
    await ctx.say('stranger', `DJ TEMPÊTE: ${hits} sur ${K.beatCues}! Frère! You are the drop! Here — your share of the hat. There is also a button in it. Keep the button.`)
  },
}

// ---------------------------------------------------------------- 13. HIDE AND SEEK — hotter / colder
const hideSeek: MissionDef = {
  id: 'side3-hide-seek', title: 'Where\'s Brayden?', giver: 'kevin', kind: 'side', requires: ['story2'], at: 'kevinSpot',
  blurb: 'Kevin\'s son is "winning" hide-and-seek in one of five squares. Wrong guesses get hotter or colder.',
  reward: { money: 130, respect: 3 }, passText: 'Brayden has asked to live in Paris. Kevin has asked to live in Ohio.',
  async run(ctx) {
    await ctx.say('kevin', 'KEVIN: Buddy! BUDDY. Me and Brayden are playing hide-and-go-seek and he is SO good at it. It has been forty minutes. Is that normal for France?')
    await ctx.say('kevin', 'KEVIN: He\'s in one of the little parky squares. He\'s got a walkie-talkie. He only says "warmer" or "colder". He takes the rules super serious.')
    const c = await ctx.choose('jm', 'Kevin is holding the other walkie-talkie upside down.', ['I\'ll find him', 'Have you tried calling his name?'])
    await ctx.say('kevin', c === 0 ? 'KEVIN: My man. My French man.' : 'KEVIN: I did! A guy named Brayden from Lyon came. Nice guy. Not mine.')
    const sq = around(ctx, K.seekSquares, K.seekRadius), hidden = Math.floor(Math.random() * sq.length)
    const beacons = sq.map(p => ctx.beacon(p, '#4dabf7')), checked = new Set<number>(), obj = objective(ctx)
    let prevD = Infinity
    ctx.world.setWaypoint(sq[0], ctx.world.placeName(sq[0]))
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const p = ctx.world.pos()
      for (let i = 0; i < sq.length; i++) {
        if (checked.has(i) || d2(p, sq[i]) > K.seekHit) continue
        if (i === hidden) return true
        checked.add(i); beacons[i].remove()
        const d = d2(sq[i], sq[hidden])
        const word = d < prevD ? (d < 300 ? 'HOT. Like, really hot.' : 'warmer') : 'colder. Brr.'
        prevD = d
        void ctx.radio('kevin', `BRAYDEN (walkie-talkie): ${ctx.world.placeName(sq[i])}? ${word}`)
        // the waypoint helps the player to the nearest unchecked square (not the right one)
        let best = -1, bd = Infinity
        for (let j = 0; j < sq.length; j++) if (!checked.has(j) && d2(p, sq[j]) < bd) { bd = d2(p, sq[j]); best = j }
        if (best >= 0) ctx.world.setWaypoint(sq[best], ctx.world.placeName(sq[best]))
      }
      obj(`Find Brayden: ${sq.length - checked.size} squares left. Listen for warmer / colder.`)
      return false
    }, { timeLimit: K.seekSeconds, failText: 'Brayden got bored and went home. To Ohio.' }))
    beacons.forEach(b => b.remove())
    ctx.objective(null)
    const bonus = Math.max(0, 3 - checked.size) * 30
    if (bonus) ctx.reward(bonus, 0)
    await ctx.say('stranger', 'BRAYDEN (9, inside a hedge, eating a crêpe): You found me. You\'re worse than my dad at this but better than him at everything else.')
    ctx.text('kevin', 'BUDDY you found him!! he says you are "mid". that is good. i think')
  },
}

// ---------------------------------------------------------------- 14. ESCORT — never too fast, never too far
const escort: MissionDef = {
  id: 'side3-escort', title: 'Odette Rides Again', giver: 'josette', kind: 'side', requires: ['story3'], at: 'placeVosges',
  blurb: 'Josette\'s friend Odette is riding for the first time in 40 years. Stay beside her. Do NOT go fast.',
  reward: { money: 100, respect: 5 }, passText: 'Odette has bought a bike. And a leather jacket. Josette is furious.',
  async run(ctx) {
    await ctx.say('josette', 'JOSETTE: Mon chéri. My friend Odette has not ridden since 1985. Since the… incident. With the Gendarmerie and the swan.')
    await ctx.say('josette', `JOSETTE: Ride beside her to the Bastille. She stops when you leave her — ${K.escortNear} metres and she feels abandoned. And if you go above ${K.escortCeiling} m/s she will try to keep up, and then we will need another ambulance.`)
    const c = await ctx.choose('jm', 'Odette is wearing a helmet, knee pads and the expression of a woman about to rob a bank.', ['Bonjour, Odette.', 'What incident with the swan?'])
    await ctx.say('stranger', c === 0 ? 'ODETTE (79): Bonjour, jeune homme. Josette says you are a thief. Good. Thieves ride carefully.' : 'ODETTE: The swan knows what it did.')
    const from = ctx.at('placeVosges'), to = ctx.at('bastille')
    const path = ctx.world.routePath(from, to, 2) ?? [from, to]
    const tick = clock(ctx), obj = objective(ctx)
    let s = 0, patience = K.escortPatience, fastFor = 0, at = path[0], shown = at
    await ctx.goTo(from, { radius: 25, label: 'Odette', timeLimit: limit(ctx, ctx.world.pos(), from, 90) })
    let b = ctx.beacon(at, '#ff9ff3')
    ctx.world.setWaypoint(at, 'Odette')
    const total = path.length - 1
    chatter(ctx, 'stranger', ['ODETTE: Oh! Oh! It comes back! Like the cha-cha!', 'ODETTE: In 1985 there were fewer scooters and more men in moustaches. Better times.', 'ODETTE: Josette, in 1962, stole a bishop\'s bicycle during mass. You did not hear this from me.'], 16)
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const dt = tick(), me = ctx.world.pos()
      if (ctx.world.paused()) return false
      let near = d2(me, at) <= K.escortNear
      for (let j = Math.floor(s); !near && j <= Math.min(total, Math.floor(s) + K.escortAhead); j++) near = d2(me, path[j]) <= K.escortNear
      if (near) { s = Math.min(total, s + K.escortMps * dt / 2); patience = Math.min(K.escortPatience, patience + dt * 0.5) } else patience -= dt
      if (patience <= 0) ctx.fail('You left Odette behind. She has gone home on the bus, crying, and also to buy cigarettes.')
      if (ctx.world.speed() > K.escortCeiling) { fastFor += dt; if (fastFor > 3) ctx.fail('Odette tried to keep up. Odette is now in a bush. She is fine. You are not.') } else fastFor = 0
      const i = Math.floor(s), f = s - i, a = path[i], q = path[Math.min(total, i + 1)]
      at = { x: a.x + (q.x - a.x) * f, z: a.z + (q.z - a.z) * f }
      if (d2(at, shown) > K.escortStep) { b.remove(); b = ctx.beacon(at, '#ff9ff3'); shown = at; ctx.world.setWaypoint(at, 'Odette') }
      obj(near ? `Ride with Odette (≤ ${K.escortCeiling} m/s): ${Math.round(100 * s / Math.max(1, total))}% of the way to the Bastille.` : `Odette has stopped! Go back to her (${Math.ceil(patience)} s of patience left).`)
      return s >= total
    }))
    b.remove(); ctx.objective(null)
    await ctx.say('stranger', 'ODETTE: The Bastille! I stormed it! On a bicycle! *rings an imaginary bell, then a real one, then yours* Tell Josette I am coming to her bridge night on two wheels.')
    ctx.rel('josette', 4)
  },
}

// ---------------------------------------------------------------- 15. BREAKFAST RUN — the tip is the temperature
const BOULANGERIE = LL(48.8601, 2.3632), CAFE_BRETAGNE = LL(48.8634, 2.3612)
const breakfast: MissionDef = {
  id: 'side3-breakfast-run', title: 'Petit Déjeuner', giver: 'gerard', kind: 'side', requires: ['story5'], at: 'gerardShop',
  blurb: 'Gérard has decided you will take Zoé breakfast. Two croissants, two cafés. The colder they arrive, the worse it goes.',
  reward: { money: 60, respect: 3 }, passText: 'Gérard has started planning the wedding. He has not told anyone. He has told everyone.',
  async run(ctx) {
    await ctx.say('gerard', 'GÉRARD: Neveu. Sit. No, stand, you\'re leaving. You are taking Zoé breakfast. At the canal. Now.')
    await ctx.say('gerard', 'GÉRARD: Two croissants from Maison Rousseau, two cafés from the corner — crème for her, she pretends she takes it black, she does not. And they must arrive HOT. A cold café is a breakup in a cup.')
    const c = await ctx.choose('jm', 'He has already written "J ♥ Z" on the paper bag.', ['We\'re not… it\'s not like that.', 'Crème. Noted.'])
    await ctx.say('gerard', c === 0 ? 'GÉRARD: Of course not! *winks with his entire face*' : 'GÉRARD: You LISTEN to me! Nobody listens to me! Go, go!')
    ctx.objective('Croissants first.')
    await ctx.goTo(BOULANGERIE, { radius: 25, label: 'Maison Rousseau', timeLimit: limit(ctx, 'gerardShop', BOULANGERIE, 60) })
    ctx.world.banner('🥐 ×2', 'Still warm', 1500)
    await ctx.goTo(CAFE_BRETAGNE, { radius: 25, label: 'The café', timeLimit: limit(ctx, BOULANGERIE, CAFE_BRETAGNE, 60) })
    ctx.world.banner('☕ ×2', '75 °C — the clock is ticking', 1800)
    const dest = ctx.at('zoeSpot'), t0 = ctx.world.time(), obj = objective(ctx)
    ctx.world.setWaypoint(dest, 'Zoé (canal)')
    let temp = 75
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      temp = Math.max(20, 75 - (ctx.world.time() - t0) * K.breakfastCoolPerSec)
      obj(`Breakfast to Zoé: café ${Math.round(temp)} °C ${temp > 60 ? '🔥' : temp > 45 ? '☕' : '🧊'}`)
      return d2(ctx.world.pos(), dest) <= 30
    }, { timeLimit: 900 }))
    ctx.objective(null)
    const q = Math.max(0, Math.min(1, (temp - 20) / 55)), tip = Math.round(K.breakfastTip * q)
    if (temp > 60) {
      await ctx.say('zoe', 'zoe: …is this crème. who told you i take crème. (she takes a sip and closes her eyes for exactly one second longer than necessary)')
      await ctx.say('zoe', 'ok. it\'s hot. that\'s. ok fine. sit down boomer. you\'re blocking my sun')
      ctx.rel('zoe', 6)
    } else if (temp > 45) {
      await ctx.say('zoe', 'lukewarm. like your descents. …thanks though. the croissant\'s good. don\'t make it weird')
      ctx.rel('zoe', 3)
    } else {
      await ctx.say('zoe', 'this café is colder than me and that\'s an achievement. did you ride via belgium?')
      await ctx.say('zoe', '…i\'ll microwave it. it\'s the thought. apparently. don\'t tell gérard i said that')
      ctx.rel('zoe', 1)
    }
    if (tip) ctx.reward(tip, 0)
    ctx.text('gerard', temp > 60 ? 'Neveu!!! She texted me a thumbs up!!! A THUMB!!! 👍💍' : 'Neveu. Next time take the shortcut by the Rue Charlot. Love is a matter of routing.')
  },
}

// ---------------------------------------------------------------- 16. MIXTAPE — read what she doesn't say
const BELLEVILLE = LL(48.8722, 2.3770)
const TRACKS: { song: string; tell: string; opts: string[]; right: number; yes: string; no: string }[] = [
  {
    song: '♪ track 1: a 2009 French ska-punk band, recorded in someone\'s garage, the drummer audibly sneezing',
    tell: 'zoe: this is so embarrassing. i don\'t even like it. (she knows every word, including the sneeze)',
    opts: ['It\'s terrible.', 'You know every word. Even the sneeze.', 'Is this the sneeze band?'], right: 1,
    yes: 'zoe: …the sneeze is the best part. shut up', no: 'zoe: wow ok. rude. accurate. rude',
  },
  {
    song: '♪ track 2: a slow Kabyle song, crackly, recorded off a radio — a woman laughs at the end',
    tell: 'zoe: skip it. no — don\'t. it\'s my mum\'s. that\'s her laughing. she recorded it off the radio in the shop',
    opts: ['Play it again.', 'Should I skip it?', 'Your mum sounds like trouble.'], right: 0,
    yes: 'zoe: (she plays it again. she doesn\'t say anything for a whole street. it\'s the good kind of silence)', no: 'zoe: …yeah. skip it. (she doesn\'t skip it)',
  },
  {
    song: '♪ track 3: an absurdly cheesy 1980s French love song — the synth sounds like a bicycle bell',
    tell: 'zoe: this one is a JOKE. it\'s ironic. i put it on as a joke. (she has put it on repeat)',
    opts: ['Ironic. Totally.', 'You put it on for me.', 'I hate this.'], right: 1,
    yes: 'zoe: i did not. (pause) i did. don\'t look at me. look at the road, boomer', no: 'zoe: yeah. a joke. ha ha. (she turns it off a bit too fast)',
  },
]
const mixtape: MissionDef = {
  id: 'side3-mixtape', title: 'do not open', giver: 'zoe', kind: 'side', requires: ['story6'], at: 'zoeSpot',
  blurb: 'Zoé lets you hear her "do not open" playlist on the ride to Belleville. Listen to what she means, not what she says.',
  reward: { money: 40, respect: 4 }, passText: 'The playlist is now called "do not open (j)". She has not mentioned it.',
  async run(ctx) {
    await ctx.say('zoe', 'riding to belleville. mum\'s shop. you can come. if you want. whatever')
    await ctx.say('zoe', 'one rule. i\'m putting on the playlist. the one. don\'t make a face. don\'t make ANY face')
    const c = await ctx.choose('jm', 'She holds out one earbud without looking at you.', ['Take the earbud.', '"do not open"? I\'m honoured.'])
    await ctx.say('zoe', c === 0 ? '(she doesn\'t say anything. she does start the playlist.)' : 'you\'re not honoured. you\'re convenient. take the earbud')
    ctx.objective('Ride to Belleville with Zoé. Listen.')
    const legs: Place[] = [LL(48.8695, 2.3700), LL(48.8712, 2.3745), BELLEVILLE]
    let read = 0
    for (let i = 0; i < TRACKS.length; i++) {
      const t = TRACKS[i]
      chatter(ctx, 'zoe', [t.song, t.tell], K.mixDelay / 3)
      await ctx.goTo(legs[i], { radius: 35, label: i === TRACKS.length - 1 ? 'Benali Cycles' : `Track ${i + 1}`, timeLimit: limit(ctx, ctx.world.pos(), legs[i], 90, 2) })
      const k = await ctx.choose('jm', `Track ${i + 1}. Zoé is very carefully not looking at you.`, t.opts)
      if (k === t.right) { read++; ctx.rel('zoe', 3) }
      await ctx.say('zoe', k === t.right ? t.yes : t.no)
    }
    ctx.objective(null)
    await ctx.say('zoe', read === TRACKS.length ? 'ok. you\'re allowed to know about the playlist. nobody\'s allowed to know about the playlist. you\'re… allowed' : read ? 'you got some of it. that\'s more than anyone. don\'t get cocky' : 'you\'re hopeless. …that\'s weirdly relaxing actually')
    ctx.state.flags.mixtape = read
  },
}

export const SIDE_3: MissionDef[] = [
  photoSafari, noBrakes, slowRace, speedCamera, stealthCheese, trafficDodge, filmChase, haggle,
  treasureHunt, stepApp, laps, rhythm, hideSeek, escort, breakfast, mixtape,
]
