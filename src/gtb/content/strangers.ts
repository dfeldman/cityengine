/**
 * Strangers and Freaks: five recurring oddballs, each a three-part chain (part1 → part2 → part3) that escalates
 * absurdly. Every part plays by a different rule:
 *   HERVÉ the Pigeon Truther   — stakeout (stop facing a nest) · tail a drone-pigeon (distance band) · bell lure (ring at 5 spots, in time)
 *   MARGAUX the Influencer     — the scenic take (never stop) · the Trocadéro Skid (speed, then a dead stop facing the tower) · escape the fans (no walkers near)
 *   LE FANTÔME DU TOUR         — pace him (5–25 m behind, never ahead) · the "Alpe d'Huez" (climb to Sacré-Cœur in time) · the sprint (>11 m/s for 200 m on the Champs)
 *   MAÎTRE RAYON, cyclist lawyer — evidence (collect 4 of 6) · the deposition (pick the objection) · serve PAX (reach La Défense at 2★, unbusted)
 *   ABBÉ DÉRAILLEUR, exorcist  — the circle (ride a full loop round Saint-Sulpice) · the demon in the bus (draft cars) · the straight and narrow (400 m, no turning)
 * Built from MissionCtx primitives; every tunable number lives in K. Flags: none (chains use `requires`).
 */
import type { MissionCtx, MissionDef, Place, Speaker, XZ } from '../api.ts'

const K = {
  mps: 5, slack: 1.4, // assumed along-route speed incl. lights (as side3)
  stillMps: 0.8,
  // Hervé
  nestCone: 55, nestRadius: 35, nestHold: 2,
  pigeonMps: 5, pigeonNear: 15, pigeonFar: 70, pigeonPatience: 14, pigeonStep: 4,
  lureSpots: 5, lureRadius: 420, lureHit: 30, lureRings: 3, lureExtra: 60,
  // Margaux
  takeFloor: 2.5, takeGrace: 2.5, takeCuts: 3, takeArm: 3.5,
  skidFast: 7.5, skidWithin: 2.5, skidRadius: 60, skidCone: 60, skidTries: 6, skidSeconds: 240, skidTryBonus: 20,
  fanR: 15, fanAllow: 2, fanSeconds: 45, fanTimeout: 300, // Paris crowds are dense (crowd.density 2): 40 m from everyone is near-impossible off the quays; ride-bot 2026-11-29 at 25 m / 1 allowed: median 10 walkers inside 25 m round Les Halles, 23/60 s clear in 300 s
  // Fantôme
  ghostMps: 7, ghostMin: 5, ghostMax: 25, ghostPatience: 25, ghostSlow: 0.3, ghostWindow: 40, pacerGrace: 4,
  alpeMps: 3.8, alpeSlack: 1.5, alpeExtra: 40, alpeBeat: 60,
  sprintMps: 9.5, sprintMetres: 200, sprintLane: 70, sprintSeconds: 360, // ride-bot 2026-11-29: 11 was out of reach — the Champs is cobbled (SURFACE_TOP 0.6) and 700 W held 10.8 there
  // Rayon
  evidenceNeed: 4, evidenceExtra: 60, depoNeed: 3, serveStars: 2, serveExtra: 120,
  // Abbé
  circleR: 260, circleInner: 40, circleSeconds: 300, draftNear: 12, draftMps: 3, draftSeconds: 30, draftTimeout: 300,
  straightMetres: 400, straightCone: 28, straightGrace: 1.5, straightSeconds: 360,
}

const LL = (lat: number, lon: number) => ({ lat, lon })
const D2R = Math.PI / 180
const TAU = Math.PI * 2

function d2(a: XZ, b: XZ): number { return Math.hypot(a.x - b.x, a.z - b.z) }
function dist(ctx: MissionCtx, a: Place, b: Place): number {
  const A = ctx.at(a), B = ctx.at(b)
  return ctx.world.routeLength(A, B) ?? d2(A, B) * 1.4
}
function limit(ctx: MissionCtx, a: Place, b: Place, extra = 20, slack = K.slack, mps = K.mps): number {
  return Math.round(dist(ctx, a, b) / mps * slack + extra)
}
function around(ctx: MissionCtx, n: number, r: number): XZ[] {
  const c = ctx.world.pos(), out: XZ[] = []
  for (let i = 0; i < n; i++) {
    const a = (i / n) * TAU + Math.random() * 0.5, d = r * (0.45 + Math.random() * 0.55)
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
function clock(ctx: MissionCtx): () => number {
  let last = ctx.world.time()
  return () => { const t = ctx.world.time(), dt = Math.min(0.5, Math.max(0, t - last)); last = t; return dt }
}
function travelDir(ctx: MissionCtx): () => number | null {
  let prev = ctx.world.pos(), dir: number | null = null
  return () => {
    const p = ctx.world.pos()
    if (d2(p, prev) > 1.5) { if (ctx.world.speed() > 1) dir = Math.atan2(p.x - prev.x, p.z - prev.z); prev = p }
    return dir
  }
}
function angleDiff(a: number, b: number): number { let d = Math.abs(a - b) % TAU; if (d > Math.PI) d = TAU - d; return d / D2R }
function objective(ctx: MissionCtx): (t: string) => void { let last = ''; return t => { if (t !== last) { last = t; ctx.objective(t) } } }
async function rolling(ctx: MissionCtx, mps: number): Promise<void> { await ctx.waitFor(() => !ctx.world.paused() && ctx.world.speed() > mps) }
async function withWaypoint<T>(ctx: MissionCtx, fn: () => Promise<T>): Promise<T> { try { return await fn() } finally { ctx.world.setWaypoint(null) } }
function segDist(p: XZ, a: XZ, b: XZ): number {
  const vx = b.x - a.x, vz = b.z - a.z, L = vx * vx + vz * vz || 1
  const t = Math.max(0, Math.min(1, ((p.x - a.x) * vx + (p.z - a.z) * vz) / L))
  return Math.hypot(p.x - (a.x + vx * t), p.z - (a.z + vz * t))
}
/** a short nearest-neighbour tour from the rider through pts */
function tour(ctx: MissionCtx, pts: XZ[]): XZ[] {
  const left = [...pts], out: XZ[] = []
  let at = ctx.world.pos()
  while (left.length) {
    let bi = 0
    for (let i = 1; i < left.length; i++) if (d2(at, left[i]) < d2(at, left[bi])) bi = i
    at = left.splice(bi, 1)[0]; out.push(at)
  }
  return out
}

/**
 * A beacon that moves along the streets from `from` to `to` at `mps`; the rider must keep inside a distance band.
 * `behind`: overtaking counts as too close. Out-of-band time drains `patience`; rejoining refills it slowly.
 * When the rider is too far the pacer eases to `slowWhenFar` × speed (rubber band, keeps it fair).
 */
async function pacer(ctx: MissionCtx, o: {
  from: Place; to: Place; mps: number; min: number; max: number; patience: number; colour: string; label: string
  behind?: boolean; slowWhenFar?: number; status: (gap: number, pct: number) => string
  closeText: string; farText: string; failClose: string; failFar: string
}): Promise<void> {
  const from = ctx.at(o.from), to = ctx.at(o.to)
  const path = ctx.world.routePath(from, to, 2) ?? [from, to]
  const total = path.length - 1, tick = clock(ctx), obj = objective(ctx)
  const tStart = ctx.world.time()
  let s = 0, patience = o.patience, at = path[0], shown = at, b = ctx.beacon(at, o.colour)
  ctx.world.setWaypoint(at, o.label)
  try {
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const dt = tick(), me = ctx.world.pos()
      if (ctx.world.paused()) return false
      const gap = d2(me, at), i = Math.floor(s)
      let ahead = false
      if (o.behind && gap < o.max * 2) {
        let bj = i, bd = Infinity
        for (let j = Math.max(0, i - K.ghostWindow); j <= Math.min(total, i + K.ghostWindow); j++) { const dd = d2(me, path[j]); if (dd < bd) { bd = dd; bj = j } }
        ahead = bj > i + 1
      }
      const close = gap < o.min || ahead, far = gap > o.max
      if ((close || far) && ctx.world.time() - tStart > K.pacerGrace) patience -= dt; else patience = Math.min(o.patience, patience + dt * 0.5)
      if (patience <= 0) ctx.fail(close ? o.failClose : o.failFar)
      s = Math.min(total, s + o.mps * (far && o.slowWhenFar ? o.slowWhenFar : 1) * dt / 2)
      const j = Math.floor(s), f = s - j, a = path[j], q = path[Math.min(total, j + 1)]
      at = { x: a.x + (q.x - a.x) * f, z: a.z + (q.z - a.z) * f }
      if (d2(at, shown) > K.pigeonStep) { b.remove(); b = ctx.beacon(at, o.colour); shown = at; ctx.world.setWaypoint(at, o.label) }
      const pct = Math.round(100 * s / Math.max(1, total))
      obj(close ? `${o.closeText} (${Math.ceil(patience)} s)` : far ? `${o.farText} (${Math.ceil(patience)} s)` : o.status(gap, pct))
      return s >= total
    }))
  } finally { b.remove(); ctx.objective(null) }
}

// ================================================================= HERVÉ THE PIGEON TRUTHER
const HERVE_AT = LL(48.8606, 2.3510) // Fontaine Stravinsky, by the Pompidou: "the pigeons' mission control"
const NESTS: { spot: { lat: number; lon: number }; target: { lat: number; lon: number }; name: string; finding: string }[] = [
  { spot: LL(48.8583, 2.3458), target: LL(48.8580, 2.3488), name: 'the Tour Saint-Jacques', finding: 'Antenna confirmed. (It is a lightning rod.)' },
  { spot: LL(48.8575, 2.3560), target: LL(48.8565, 2.3518), name: 'the Hôtel de Ville', finding: 'Seventeen pigeons, all facing the mayor. Coordinated.' },
  { spot: LL(48.8625, 2.3495), target: LL(48.8606, 2.3522), name: 'the Centre Pompidou', finding: 'The building is all pipes. Obviously a charging station.' },
]

const herve1: MissionDef = {
  id: 'stranger-herve-1', title: 'They Are Not Birds', giver: 'stranger', kind: 'side', requires: ['story1'], at: HERVE_AT,
  blurb: 'A man in a tinfoil beret needs photos of three pigeon "nests". Stop, face the nest, hold still.',
  reward: { money: 80, respect: 2 }, passText: 'Hervé has printed your photos and pinned them to a wall with red string. The wall is his ex-wife\'s.',
  async run(ctx) {
    await ctx.say('stranger', 'HERVÉ (tinfoil beret, binoculars, a lanyard reading "NOT A SPY"): Psst. You. Bicycle man. Do pigeons ever look at you? Directly? With the little head?')
    await ctx.say('stranger', 'HERVÉ: They are not birds. They were never birds. Since 1974 every pigeon in Paris is a government drone. The real ones were moved to Belgium. Like you, I hear.')
    const c = await ctx.choose('jm', 'He presses a disposable camera into your hand. It is also wrapped in tinfoil.', ['How do you know?', 'Pay me and I\'ll believe anything.'])
    await ctx.say('stranger', c === 0 ? 'HERVÉ: Have you ever seen a baby pigeon? No. NOBODY has. Because they come out of a FACTORY.' : 'HERVÉ: A mercenary. Good. Mercenaries cannot be reprogrammed by birdsong.')
    await ctx.say('stranger', `HERVÉ: Three nests. Ride at each one, stop dead facing it, hold still ${K.nestHold} seconds. If you wobble, they know.`)
    const obj = objective(ctx), dir = travelDir(ctx)
    let got = 0
    for (const n of NESTS) {
      const spot = ctx.at(n.spot), tgt = ctx.at(n.target), b = ctx.beacon(spot, '#9aa7b0')
      ctx.world.setWaypoint(spot, `Nest: ${n.name}`)
      let still = -1
      await withWaypoint(ctx, () => ctx.waitFor(() => {
        const p = ctx.world.pos(), hd = dir(), t = ctx.world.time()
        if (d2(p, spot) > K.nestRadius) { still = -1; obj(`Nests ${got}/3 — ride to the grey beacon and stop facing ${n.name}.`); return false }
        if (hd === null || angleDiff(hd, Math.atan2(tgt.x - p.x, tgt.z - p.z)) > K.nestCone) { still = -1; obj(`Nests ${got}/3 — wrong way! Ride in TOWARDS ${n.name}, then stop.`); return false }
        if (ctx.world.speed() > K.stillMps) { still = -1; obj(`Nests ${got}/3 — ${n.name} in sight. STOP.`); return false }
        if (still < 0) still = t
        obj(`Nests ${got}/3 — hold still… ${Math.max(0, K.nestHold - (t - still)).toFixed(1)} s`)
        return t - still >= K.nestHold
      }, { timeLimit: limit(ctx, ctx.world.pos(), spot, 70), failText: 'Too slow. The pigeons have moved the nest. Hervé blames you, and also the Freemasons.' }))
      b.remove(); got++
      ctx.world.banner('📸 CLICK', n.finding, 2400)
    }
    ctx.objective(null)
    await ctx.say('stranger', 'HERVÉ (examining the camera, which has not been developed): Yes. YES. Look at this one. You can see the USB port. Under the wing.')
    await ctx.say('stranger', 'HERVÉ: You have seen too much. Which means you are on the team now. Do not eat any bread they have looked at.')
  },
}

const herve2: MissionDef = {
  id: 'stranger-herve-2', title: 'Pigeon Zero', giver: 'stranger', kind: 'side', requires: ['stranger-herve-1'], at: HERVE_AT,
  blurb: 'Hervé has identified the drone flock\'s "leader". Tail it. Not too close — it has a rear camera.',
  reward: { money: 140, respect: 3 }, passText: 'The pigeon landed on a ministry window ledge. Hervé is "drafting a strongly worded leaflet".',
  async run(ctx) {
    await ctx.say('stranger', 'HERVÉ (whispering through a rolled-up newspaper): That one. With the limp. The limp is a COVER. That is Pigeon Zero. It reports straight to the ministry.')
    await ctx.say('stranger', `HERVÉ: Follow it. Stay between ${K.pigeonNear} and ${K.pigeonFar} metres. Closer, it scans you. Further, it reboots somewhere else and we lose it for a decade.`)
    const c = await ctx.choose('jm', 'The pigeon looks at you. You could swear it blinks sideways.', ['It\'s… just a pigeon, Hervé.', 'Quietly. Like a domestique.'])
    await ctx.say('stranger', c === 0 ? 'HERVÉ: That is EXACTLY what it wants you to say. Go, go!' : 'HERVÉ: Good. Be the wheel nobody notices. Go!')
    await pacer(ctx, {
      from: ctx.world.pos(), to: 'louvre', mps: K.pigeonMps, min: K.pigeonNear, max: K.pigeonFar, patience: K.pigeonPatience,
      colour: '#8f9aa3', label: 'Pigeon Zero', slowWhenFar: 0.8,
      status: (g, pct) => `Tail Pigeon Zero: ${Math.round(g)} m (keep ${K.pigeonNear}–${K.pigeonFar} m) · ${pct}% to wherever it's going`,
      closeText: 'TOO CLOSE — it\'s scanning you! Back off', farText: 'Losing it! Close up',
      failClose: 'Pigeon Zero scanned your face. You are now on a list. A bird list.',
      failFar: 'Pigeon Zero has rebooted somewhere over Lille. Hervé is inconsolable.',
    })
    await ctx.radio('stranger', 'HERVÉ (phone): It landed? On the LOUVRE? Of course. The pyramid. It\'s a router. It has always been a router.')
    await ctx.say('stranger', 'HERVÉ (arriving, out of breath, with a bigger beret): Now we know where they charge. Phase three. Bring a bell.')
  },
}

const herve3: MissionDef = {
  id: 'stranger-herve-3', title: 'Operation Ding', giver: 'stranger', kind: 'side', requires: ['stranger-herve-2'], at: HERVE_AT,
  blurb: 'The drone flock is homing on Paris. Ring your bell at five spots before it lands. Science.',
  reward: { money: 260, respect: 5 }, passText: 'The pigeons have left. They have come back. Hervé calls it "a ceasefire". You have a tinnitus.',
  async run(ctx) {
    await ctx.say('stranger', 'HERVÉ (standing on a bin): It is happening. The whole flock — all eight hundred thousand — is syncing tonight. Firmware update.')
    await ctx.say('stranger', `HERVÉ: But bells! A bicycle bell is exactly 4 kHz. It scrambles them. Ring ${K.lureRings} times at each of ${K.lureSpots} relay points and they will follow the ding out of the city.`)
    const hasBell = ctx.state.items.some(i => /bell|horn/.test(i))
    const c = await ctx.choose('jm', hasBell ? 'He eyes your bell with professional respect.' : 'He looks at your handlebars with horror. "No BELL?"', ['Press K to ring. Got it.', 'Is any of this real?'])
    if (!hasBell) {
      ctx.state.items.push('bell')
      await ctx.say('stranger', 'HERVÉ: Take mine. *bolts a tinfoil-wrapped bell to your bars* It was my father\'s. He was also right about everything.')
    }
    await ctx.say('stranger', c === 0 ? 'HERVÉ: K. Of course K. K for KILL SWITCH. Go!' : 'HERVÉ: Is the moon real? Don\'t answer. They listen. GO.')
    const spots = tour(ctx, around(ctx, K.lureSpots, K.lureRadius))
    let est = 0, prev = ctx.world.pos()
    for (const p of spots) { est += dist(ctx, prev, p); prev = p }
    const total = Math.round(est / K.mps * K.slack + K.lureExtra + spots.length * 8)
    const t0 = ctx.world.time(), obj = objective(ctx)
    chatter(ctx, 'stranger', ['HERVÉ (phone): The ones on Rivoli are buffering. Keep ringing!', 'HERVÉ: A woman just asked me if I was okay. A PLANT. Ignore her.', 'HERVÉ: I can hear the ding from here. It is beautiful. I am crying a little.'], 18)
    let done = 0
    for (const p of spots) {
      const b = ctx.beacon(p, '#c9d1d9')
      ctx.world.setWaypoint(p, `Relay point ${done + 1}`)
      let base = -1
      await withWaypoint(ctx, () => ctx.waitFor(() => {
        const left = total - (ctx.world.time() - t0)
        if (left <= 0) ctx.fail('The flock synced. Every pigeon in Paris now has your face as its wallpaper.')
        const near = d2(ctx.world.pos(), p) <= K.lureHit
        if (!near) { base = -1; obj(`Relay points ${done}/${spots.length} — ride to the beacon · ⏱ ${Math.ceil(left)} s`); return false }
        if (base < 0) base = ctx.state.stats.bellsRung
        const rung = ctx.state.stats.bellsRung - base
        obj(`RING! (K) ${Math.min(rung, K.lureRings)}/${K.lureRings} 🔔 · relay ${done + 1}/${spots.length} · ⏱ ${Math.ceil(left)} s`)
        return rung >= K.lureRings
      }))
      b.remove(); done++
      ctx.world.banner('🔔 DING DING DING', `${done}/${spots.length} — the pigeons look confused (they always do)`, 1600)
    }
    ctx.objective(null)
    await ctx.say('stranger', 'HERVÉ: They\'re leaving. Look. LOOK. *a single pigeon flaps off a statue and lands on another statue* …Heading for Belgium.')
    await ctx.say('stranger', 'HERVÉ: You saved Paris, bicycle man. Nobody will ever know. That is the deal. *shakes your hand; his is also wrapped in tinfoil*')
  },
}

// ================================================================= MARGAUX THE INFLUENCER
const MARGAUX_AT = LL(48.8575, 2.3405) // Pont Neuf, the Square du Vert-Galant end
const SCENIC = [LL(48.8590, 2.3390), LL(48.8603, 2.3330), LL(48.8615, 2.3270), LL(48.8638, 2.3215)] // Quai du Louvre → Tuileries → Concorde

const margaux1: MissionDef = {
  id: 'stranger-margaux-1', title: 'Golden Hour', giver: 'stranger', kind: 'side', requires: ['story3'], at: MARGAUX_AT,
  blurb: 'Margaux (2.4M followers, 0 friends) is filming you along the quays. One take. Do NOT stop.',
  reward: { money: 110, respect: 3 }, passText: '"Golden Hour In Paris With A Random Man 🚲✨" — 3.1M views. Comments are mostly about the man.',
  async run(ctx) {
    await ctx.say('stranger', 'MARGAUX (2.4 million followers, ring light, a gimbal, the confidence of a hostage negotiator): Oh my god you\'re SO "older French cyclist". Don\'t talk. You\'ll ruin it.')
    await ctx.say('stranger', `MARGAUX: Quays, Pont Neuf to Concorde, golden hour, one take. I'm filming from the e-scooter beside you. If you go under ${K.takeFloor} m/s it reads as "tired", and tired is not a brand. ${K.takeCuts} cuts and I re-shoot you with a model.`)
    const c = await ctx.choose('jm', 'She sprays something on your calves. "Gloss."', ['What\'s my character?', 'Do I get paid in money?'])
    await ctx.say('stranger', c === 0 ? 'MARGAUX: Your character is "authentic". Be authentic harder.' : 'MARGAUX: In money AND in reach. Mostly reach.')
    const obj = objective(ctx), tick = clock(ctx)
    obj(`Get rolling — the take starts at ${K.takeArm} m/s.`)
    await rolling(ctx, K.takeArm)
    ctx.world.banner('🎥 ACTION', 'One take. Be authentic harder.', 1500)
    chatter(ctx, 'stranger', ['MARGAUX: Yes, the river, the river, look at the river like it owes you money.', 'MARGAUX: Smile — no. Not like that. Like you just found a euro.', 'MARGAUX: The light is hitting your helmet. This is the thumbnail. THIS is the thumbnail.'], 14)
    let cuts = 0, slow = 0, immune = 0, i = 0
    const pts = SCENIC.map(p => ctx.at(p))
    let b = ctx.beacon(pts[0], '#ff6bd6')
    ctx.world.setWaypoint(pts[0], 'The shot')
    const lim = Math.round(pts.reduce((a, p, k) => a + dist(ctx, k ? pts[k - 1] : ctx.world.pos(), p), 0) / K.mps * K.slack + 60), t0 = ctx.world.time()
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const dt = tick()
      if (ctx.world.paused()) return false
      if (ctx.world.time() - t0 > lim) ctx.fail('The golden hour is over. It\'s just "hour" now. Margaux has unfollowed you in person.')
      immune = Math.max(0, immune - dt)
      if (ctx.world.speed() < K.takeFloor && immune <= 0) {
        slow += dt
        if (slow > K.takeGrace) {
          slow = 0; immune = 3; cuts++
          ctx.world.banner('✂️ CUT!', `"You looked TIRED." Cut ${cuts}/${K.takeCuts}`, 1600)
          if (cuts >= K.takeCuts) ctx.fail('Three cuts. Margaux has replaced you with a model named Thibault. He can\'t ride. It doesn\'t matter.')
        }
      } else slow = 0
      if (d2(ctx.world.pos(), pts[i]) <= 30) {
        i++; b.remove()
        if (i >= pts.length) return true
        b = ctx.beacon(pts[i], '#ff6bd6'); ctx.world.setWaypoint(pts[i], 'The shot')
      }
      obj(`🎥 Rolling — never under ${K.takeFloor} m/s · shot ${i + 1}/${pts.length} · cuts ${cuts}/${K.takeCuts}${slow > 0 ? ' · SPEED UP!' : ''}`)
      return false
    }))
    b.remove(); ctx.objective(null)
    await ctx.say('stranger', 'MARGAUX (not looking up from her phone): It\'s doing numbers. You\'re doing numbers. Don\'t let it change you. Actually do, I need a part two.')
  },
}

const margaux2: MissionDef = {
  id: 'stranger-margaux-2', title: 'The Trocadéro Skid', giver: 'stranger', kind: 'side', requires: ['stranger-margaux-1'], at: 'kevinSpot',
  blurb: 'Recreate a viral stunt: full speed at the Trocadéro, then a dead stop with the Eiffel Tower dead ahead.',
  reward: { money: 180, respect: 5 }, passText: '#TrocaSkidChallenge is trending. Four Belgians have broken their wrists. You are, legally, not responsible.',
  async run(ctx) {
    await ctx.say('stranger', 'MARGAUX (now with a second ring light, for the first ring light): Okay so there\'s this viral thing. A guy in Ohio did it. "The Skid." Everyone\'s doing it. I need it done BETTER, by someone OLDER, in PARIS.')
    await ctx.say('stranger', `MARGAUX: You go full send — ${K.skidFast} m/s at least — then stop DEAD in under ${K.skidWithin} seconds, with the Eiffel Tower straight ahead in my shot. Like you saw an ex.`)
    const c = await ctx.choose('jm', 'A crowd of teenagers is already filming you filming her.', ['Who was the guy in Ohio?', 'I did this on the Tourmalet. Downhill. In the rain.'])
    await ctx.say('stranger', c === 0 ? 'MARGAUX: His name is Kevin. He\'s in Paris somewhere. He doesn\'t know he\'s famous. Don\'t tell him.' : 'MARGAUX: Nobody filmed it, so it didn\'t happen. Go.')
    const spot = ctx.at('kevinSpot'), tower = ctx.at('eiffel'), dir = travelDir(ctx), obj = objective(ctx), t0 = ctx.world.time()
    const b = ctx.beacon(spot, '#ff6bd6')
    let fastAt = -Infinity, tries = 0, lastTry = -Infinity
    await ctx.waitFor(() => {
      const t = ctx.world.time(), v = ctx.world.speed(), p = ctx.world.pos(), hd = dir()
      if (t - t0 > K.skidSeconds) ctx.fail('The trend is dead. Margaux has moved on to "sad soup". You were too slow to be fast.')
      const inZone = d2(p, spot) <= K.skidRadius
      if (v >= K.skidFast) fastAt = t
      const armed = t - fastAt <= K.skidWithin
      if (inZone && v < K.stillMps && t - fastAt <= K.skidWithin + 0.5 && t - lastTry > 3) {
        lastTry = t; tries++
        const facing = hd !== null && angleDiff(hd, Math.atan2(tower.x - p.x, tower.z - p.z)) <= K.skidCone
        if (facing) return true
        ctx.world.banner('❌ NO TOWER', '"I can\'t see the tower. I can see a bin." Ride TOWARDS it.', 1800)
        if (tries >= K.skidTries) ctx.fail('Margaux has used the bin footage. It went viral. You are now "Bin Guy".')
      }
      obj(!inZone ? 'Ride to the Trocadéro (pink beacon) — Eiffel Tower ahead.'
        : armed ? `FAST! Now STOP DEAD (${Math.max(0, K.skidWithin - (t - fastAt)).toFixed(1)} s) — tower straight ahead!`
          : `Get to ${K.skidFast} m/s towards the tower (now ${v.toFixed(1)}) · tries ${tries}/${K.skidTries}`)
      return false
    })
    b.remove(); ctx.objective(null)
    ctx.world.banner('🤳 SKID!', 'Perfect. The tower is in it. Your face is in it. Your soul is briefly in it.', 2400)
    const bonus = Math.max(0, K.skidTries - 1 - tries) * K.skidTryBonus
    if (bonus) ctx.reward(bonus, 0)
    await ctx.say('stranger', 'MARGAUX: Okay. Okay okay okay. That\'s the one. I\'m going to post it with a sad song so it looks deep. You did great, Random Man.')
  },
}

const margaux3: MissionDef = {
  id: 'stranger-margaux-3', title: 'Parasocial', giver: 'stranger', kind: 'side', requires: ['stranger-margaux-2'], at: 'halles',
  blurb: `Margaux tagged your location. Her fans are coming. Keep everyone ${K.fanR} m away for a full minute.`,
  reward: { money: 300, respect: 6 }, passText: 'Margaux\'s new post: "Sometimes the most authentic thing is to disappear." It\'s sponsored by a VPN.',
  async run(ctx) {
    await ctx.say('stranger', 'MARGAUX (from behind a pillar, in a disguise that is just bigger sunglasses): Babe. Small thing. I accidentally tagged your location. Live. To 2.4 million people.')
    await ctx.say('stranger', `MARGAUX: They think you\'re my boyfriend. They\'re coming for selfies. Every person on the street is a potential fan now. Get ${K.fanR} metres from all of them (a couple of stragglers is fine) — and stay clear for ${K.fanSeconds} seconds total. Then they lose interest. They have no attention span. That\'s my whole business model.`)
    const c = await ctx.choose('jm', 'Somewhere, a group of teenagers screams your name. Your wrong name. "THIBAULT!"', ['I am not your boyfriend.', 'How do I lose them?'])
    await ctx.say('stranger', c === 0 ? 'MARGAUX: Nobody\'s anybody\'s boyfriend online. Ride!' : 'MARGAUX: Empty streets. Quays. Courtyards. Anywhere a brand would never go. Ride!')
    if (c === 0) ctx.text('zoe', 'why is a girl with 2 million followers calling you her bf. i don\'t care. just asking. i don\'t care')
    const tick = clock(ctx), obj = objective(ctx), t0 = ctx.world.time()
    let clear = 0
    await ctx.waitFor(() => {
      const dt = tick(), me = ctx.world.pos()
      if (ctx.world.paused()) return false
      if (ctx.world.time() - t0 > K.fanTimeout) ctx.fail('The fans found you. You are in 412 selfies. In all of them you look like a hostage.')
      let near = 0, nearest = Infinity
      for (const w of ctx.world.walkers()) { const d = d2(me, w.at); if (d < K.fanR) near++; if (d < nearest) nearest = d }
      if (near <= K.fanAllow) clear += dt
      obj(near > K.fanAllow ? `👀 ${near} FAN${near > 1 ? 'S' : ''} within ${K.fanR} m (nearest ${Math.round(nearest)} m) — get away! · clear ${Math.floor(clear)}/${K.fanSeconds} s`
        : `🕶️ Nobody near — stay clear: ${Math.floor(clear)}/${K.fanSeconds} s`)
      return clear >= K.fanSeconds
    })
    ctx.objective(null)
    await ctx.radio('stranger', 'MARGAUX (phone): They\'ve gone. They\'re following a dog with a hat now. You\'re free. I\'m a bit jealous of the dog.')
    await ctx.say('stranger', 'MARGAUX (in person, finally without a phone, for four whole seconds): …Thanks. Genuinely. It\'s weird being looked at all the time. You get it. You did the Tour. Anyway. *phone back up* Say "bye" to the chat.')
  },
}

// ================================================================= LE FANTÔME DU TOUR
const fantome1: MissionDef = {
  id: 'stranger-fantome-1', title: 'Étape 1: Bastille', giver: 'stranger', kind: 'side', requires: ['story4'], at: 'bastille',
  blurb: 'An old man in a 1975 Peugeot jersey says the stage is still on. Ride on his wheel. Never pass him.',
  reward: { money: 120, respect: 4 }, passText: 'Le Fantôme has given you his musette. Inside: a 1975 cheese sandwich. Do not.',
  async run(ctx) {
    await ctx.say('stranger', 'LE FANTÔME DU TOUR (a very old man in a wool 1975 Peugeot jersey, a cap, leather hairnet helmet, eyes on a horizon only he can see): Allez, gamin. The peloton left without us. We are in the break.')
    await ctx.say('stranger', `LE FANTÔME: It is the 1975 Tour. Stage twenty-two. Merckx is behind us — I can SMELL him. You ride on my wheel, ${K.ghostMin} to ${K.ghostMax} metres. A domestique never, NEVER passes his leader.`)
    const c = await ctx.choose('jm', 'He has not blinked since you arrived. Something about "domestique" lands.', ['The Tour ended fifty years ago, monsieur.', 'Oui, chef. On your wheel.'])
    await ctx.say('stranger', c === 0 ? 'LE FANTÔME: It ends when I say it ends. Thévenet said that to me. Then he dropped me on the Izoard. On my wheel!' : 'LE FANTÔME: Good boy. You have a domestique\'s legs and a champion\'s smugness. Dangerous combination. On my wheel!')
    chatter(ctx, 'stranger', ['LE FANTÔME: In my day we raced on red wine and spite. Mostly spite.', 'LE FANTÔME: Do you hear the crowd? No? Listen harder. They are cheering for my moustache.', 'LE FANTÔME: Steady… steady… Merckx is gaining. He is always gaining. Even now. Even dead.'], 15)
    await pacer(ctx, {
      from: 'bastille', to: 'hotelDeVille', mps: K.ghostMps, min: K.ghostMin, max: K.ghostMax, patience: K.ghostPatience,
      colour: '#e8e0c0', label: 'Le Fantôme', behind: true, slowWhenFar: K.ghostSlow,
      status: (g, pct) => `On Le Fantôme's wheel: ${Math.round(g)} m (${K.ghostMin}–${K.ghostMax} m, never ahead) · stage ${pct}%`,
      closeText: 'Too close / AHEAD of your leader — drop back!', farText: 'Dropped! Get back on his wheel!',
      failClose: 'You passed your leader. Le Fantôme has filed a complaint with the 1975 race jury. They are all dead. They upheld it.',
      failFar: 'You were dropped. "Like Poulidor," Le Fantôme says, kindly, which is the cruellest thing he could say.',
    })
    await ctx.say('stranger', 'LE FANTÔME (crossing an imaginary line, arms up, to no applause at all): STAGE WIN. Not for you — for me. That is the job. You did it well. Tomorrow: the mountains.')
  },
}

const LEPIC = [LL(48.8840, 2.3330), LL(48.8857, 2.3337), LL(48.8870, 2.3362), LL(48.8868, 2.3395)] // Blanche → Rue Lepic's hairpins → Rue Norvins
const fantome2: MissionDef = {
  id: 'stranger-fantome-2', title: 'Étape 2: L\'Alpe d\'Huez', giver: 'stranger', kind: 'side', requires: ['stranger-fantome-1'], at: 'moulinRouge',
  blurb: 'Le Fantôme has decided Montmartre is the Alpe d\'Huez. Climb Rue Lepic to Sacré-Cœur before the cut.',
  reward: { money: 180, respect: 5 }, passText: 'King of the Mountains: you. Le Fantôme has made you a polka-dot jersey out of a tablecloth from a crêperie. You must wear it.',
  async run(ctx) {
    await ctx.say('stranger', 'LE FANTÔME (by the Moulin Rouge, doing deep knee bends, very slowly): Twenty-one hairpins, gamin. The Alpe d\'Huez. Never mind that they did not climb it in 1975. I climbed it in my heart.')
    await ctx.say('stranger', 'LE FANTÔME: Rue Lepic. Every bend. To the white church at the top — that is the finish, do not argue, it looks like a cake and so does the Alpe. If you miss the time cut, you are eliminated. From life.')
    const c = await ctx.choose('jm', 'He hands you a bidon. It contains, unmistakably, red wine.', ['Is this… wine?', 'I\'ll take the climb. Not the bidon.'])
    await ctx.say('stranger', c === 0 ? 'LE FANTÔME: It is "Tour water". 1975 recipe. Allez!' : 'LE FANTÔME: Modern riders. All water and feelings. Allez!')
    const course: Place[] = [...LEPIC, 'sacreCoeur']
    let est = 0, prev: Place = ctx.world.pos()
    for (const p of course) { est += dist(ctx, prev, p); prev = p }
    const r = await ctx.checkpoints(course, { timeLimit: Math.round(est / K.alpeMps * K.alpeSlack + K.alpeExtra), rival: { name: 'Le Fantôme (1975)', mps: K.alpeMps }, label: 'Hairpin' })
    if (r.beatRival) {
      ctx.reward(K.alpeBeat, 1)
      await ctx.say('stranger', 'LE FANTÔME (arriving 40 seconds later, on foot, pushing): You… dropped… me. On the Alpe. Like I dropped Van Impe. *he is weeping with pride* Mon fils.')
    } else {
      await ctx.say('stranger', 'LE FANTÔME (already at the top, eating a crêpe): Within the time cut. Barely. I passed you on the fourth hairpin. You did not see me. Nobody ever sees me.')
    }
    await ctx.say('stranger', 'LE FANTÔME: Now only the Champs remains. The final sprint. Merckx will be there. He is always there.')
  },
}

const CHAMPS_A = LL(48.8656, 2.3212), CHAMPS_B = LL(48.8738, 2.2950) // Concorde → Étoile
const fantome3: MissionDef = {
  id: 'stranger-fantome-3', title: 'Étape 3: Les Champs', giver: 'stranger', kind: 'side', requires: ['stranger-fantome-2'], at: 'concorde',
  blurb: `The 1975 Tour finishes on the Champs-Élysées. Sprint: over ${K.sprintMps} m/s for ${K.sprintMetres} m. For him.`,
  reward: { money: 450, respect: 8 }, passText: 'Le Fantôme has finally finished the 1975 Tour. He has taken his cap off for the first time in fifty years. Underneath: another cap.',
  async run(ctx) {
    await ctx.say('stranger', 'LE FANTÔME (at Concorde, very still, the cap low): Gamin. Today is the last stage. Fifty years I have been riding it. I was a domestique, like you. I never once won the sprint. I always led someone else out.')
    await ctx.say('stranger', `LE FANTÔME: Today I lead YOU out. On the Champs. Get over ${K.sprintMps} metres a second and hold it ${K.sprintMetres} metres. Win it. Not for me. For both of us. (Bring your fastest machine, and take it DOWN from the Étoile — even Merckx used gravity.)`)
    const c = await ctx.choose('jm', 'For a moment he sounds almost young. You realise he knows exactly what year it is.', ['For both of us.', 'C\'est la vie, monsieur.'])
    await ctx.say('stranger', c === 0 ? 'LE FANTÔME: *a nod you will remember* Then go.' : 'LE FANTÔME: No. "C\'est la vie" is what you say when you lose. Today you say nothing. You SPRINT.')
    const A = ctx.at(CHAMPS_A), B = ctx.at(CHAMPS_B), tick = clock(ctx), obj = objective(ctx), t0 = ctx.world.time()
    ctx.world.setWaypoint(ctx.at('champs'), 'Les Champs-Élysées')
    chatter(ctx, 'stranger', ['LE FANTÔME (somewhere behind): The crowd! Hear them! It is 1975! Giscard is here! He does not care!', 'LE FANTÔME: Now, now, NOW, gamin!'], 20)
    let run = 0, best = 0, prev = ctx.world.pos()
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      tick(); const p = ctx.world.pos(), v = ctx.world.speed(), moved = d2(p, prev); prev = p
      if (ctx.world.paused()) return false
      if (ctx.world.time() - t0 > K.sprintSeconds) ctx.fail('The race is over. The crowd has gone. Le Fantôme rides away down a side street, still in the break, still alone.')
      const onChamps = segDist(p, A, B) <= K.sprintLane
      if (onChamps && v >= K.sprintMps) run += Math.min(moved, 20); else run = 0
      best = Math.max(best, run)
      obj(!onChamps ? 'Get on the Champs-Élysées (Concorde ↔ Étoile).'
        : v >= K.sprintMps ? `🏁 SPRINT! ${Math.round(run)}/${K.sprintMetres} m above ${K.sprintMps} m/s`
          : `Wind it up: ${v.toFixed(1)}/${K.sprintMps} m/s (best ${Math.round(best)} m) — max effort!`)
      return run >= K.sprintMetres
    }))
    ctx.objective(null)
    ctx.world.banner('🏆 VICTOIRE', 'Paris, 1975 — and also 2026', 3000)
    await ctx.say('stranger', 'LE FANTÔME (rolling up beside you, slowly, sitting up, both hands off the bars): You won. A domestique won the Champs. *he laughs; it sounds like a bell* Now I can stop.')
    await ctx.say('stranger', 'LE FANTÔME: One thing, gamin. Ride for someone who rides back. That is the only stage that matters. *he turns down a side street and is, impossibly, gone*')
    ctx.text('zoe', 'some old guy in a 1975 jersey just rode past me and said "he\'s ready" and winked. who is he. is this a you thing')
  },
}

// ================================================================= MAÎTRE RAYON, CYCLIST LAWYER
const RAYON_AT = LL(48.8582, 2.3478) // Châtelet, a billboard with his face on it, and also him
const EVIDENCE = [LL(48.8600, 2.3488), LL(48.8622, 2.3497), LL(48.8644, 2.3508), LL(48.8664, 2.3517), LL(48.8684, 2.3527), LL(48.8698, 2.3535)] // Bd de Sébastopol's bike lane
const TRIBUNAL = LL(48.8972, 2.3162) // Tribunal de Paris, Clichy-Batignolles

const rayon1: MissionDef = {
  id: 'stranger-rayon-1', title: 'Doored? Call Rayon!', giver: 'stranger', kind: 'side', requires: ['story6'], at: RAYON_AT,
  blurb: 'The lawyer from the radio ad needs evidence: car doors opened into the Sébastopol bike lane. Six doors, one clock, four minimum.',
  reward: { money: 130, respect: 3 }, passText: 'Maître Rayon has filed 6 lawsuits, 1 class action and a strongly worded haiku.',
  async run(ctx) {
    await ctx.say('stranger', 'MAÎTRE RAYON (three-piece suit in hi-vis, cycling cleats, a briefcase strapped to a rear rack): Have YOU been doored? Have you been NEARLY doored? Have you SEEN a door? Call Maître Rayon! Zéro-huit-zéro-zéro, RAYON!')
    await ctx.say('stranger', `MAÎTRE RAYON: Ahem. That was the jingle. I do it automatically. I am preparing the case of the century: Les Cyclistes v. Every Door. Ride the Sébastopol bike lane, photograph the open doors. Get as many as you can before the clock runs out — ${K.evidenceNeed} minimum, or the judge laughs at me again.`)
    const c = await ctx.choose('jm', 'He hands you a business card. It is shaped like a bicycle. It cuts your finger.', ['Is this ethical?', 'What\'s my cut?'])
    await ctx.say('stranger', c === 0 ? 'MAÎTRE RAYON: Objection! Leading the witness. Sustained. By me. Go!' : 'MAÎTRE RAYON: Thirty percent of nothing, plus my undying gratitude, which is billable. Go!')
    const pts = EVIDENCE.map(p => ctx.at(p))
    let est = 0, prev = ctx.world.pos()
    for (const p of pts) { est += dist(ctx, prev, p); prev = p }
    const got = await ctx.collect(pts, { label: 'Open door (evidence)', timeLimit: Math.round(est / K.mps * K.slack + K.evidenceExtra) })
    if (got < K.evidenceNeed) ctx.fail(`Only ${got} pieces of evidence. The judge laughed. Maître Rayon laughed too, to fit in. It was humiliating.`)
    await ctx.say('stranger', `MAÎTRE RAYON (leafing through ${got} blurry photos): Exhibit A: a door. Exhibit B: a door, angrier. Exhibit C… is that a door or a Renault Twingo? Doesn't matter. Both are guilty.`)
    await ctx.say('stranger', 'MAÎTRE RAYON: Trottinette.ai has filed a counter-suit. They say bikes are "legacy hardware". There will be a deposition. You are my star witness. Wear something with a collar.')
  },
}

const DEPO: { q: string; options: string[]; right: number; ok: string; bad: string }[] = [
  { q: 'MAÎTRE BÂTONNET (Trottinette.ai Legal, a hologram tie): Monsieur Pédale. Is it not TRUE that bicycles have no app?', options: ['Objection: relevance.', 'Objection: I have an app. It\'s called legs.', 'Your Honour, I\'d like a croissant.'], right: 0, ok: 'JUDGE: Sustained. An app is not a vehicle. Nor, in my opinion, a personality.', bad: 'JUDGE: Overruled. Also, that\'s not an objection, that\'s a confession.' },
  { q: 'BÂTONNET: Is it not true that your bell has been rung — and I quote the stats — far too often?', options: ['Objection: hearsay — the bell can\'t testify.', 'Objection: argumentative.', 'Ding.'], right: 1, ok: 'JUDGE: Sustained. Counsel is arguing with the concept of a bell.', bad: 'JUDGE: The witness will not ring anything in my court. Overruled.' },
  { q: 'BÂTONNET: My client\'s scooters disrupt mobility. Bicycles merely… mobilise. Would the witness agree he is obsolete?', options: ['Objection: compound question.', 'Objection: calls for speculation.', 'Objection: that\'s just mean.'], right: 2, ok: 'JUDGE: …Sustained. It was mean. I\'ll allow the feelings.', bad: 'JUDGE: Overruled. Answer the question. Are you obsolete? (He looks at your calves.) Evidently not.' },
  { q: 'BÂTONNET: Lastly — where were you on the night of the Great Vélib\' Heist?', options: ['Objection: the witness takes the Fifth.', 'Objection: France doesn\'t have a Fifth.', 'Objection: this has nothing to do with doors.'], right: 2, ok: 'JUDGE: Sustained. This is a case about DOORS, Maître Bâtonnet. Sit down.', bad: 'JUDGE: Counsel will rephrase. The witness will sweat less.' },
]
const rayon2: MissionDef = {
  id: 'stranger-rayon-2', title: 'The Deposition', giver: 'stranger', kind: 'side', requires: ['stranger-rayon-1'], at: RAYON_AT,
  blurb: 'Ride to the Tribunal de Paris and survive a deposition by Trottinette.ai\'s lawyer. Choose your objections well.',
  reward: { money: 200, respect: 5 }, passText: 'The judge has ruled that doors are "provisionally rude". A landmark decision. Maître Rayon has framed it.',
  async run(ctx) {
    await ctx.say('stranger', 'MAÎTRE RAYON (in a suit two sizes too confident): The deposition is at the Tribunal. The big glass one at Batignolles — it looks like stacked fridges, very intimidating. Ride. I\'ll coach you on the way.')
    await ctx.goTo(TRIBUNAL, { radius: 40, label: 'Tribunal de Paris', timeLimit: limit(ctx, ctx.world.pos(), TRIBUNAL, 60) })
    await ctx.say('stranger', `MAÎTRE RAYON (whispering): Their lawyer will ask you trick questions. You object. Not like a cyclist — like a LAWYER. ${K.depoNeed} good objections out of ${DEPO.length} and we win.`)
    let score = 0
    for (const d of DEPO) {
      const pick = await ctx.choose('stranger', d.q, d.options)
      if (pick === d.right) { score++; await ctx.say('stranger', d.ok) } else await ctx.say('stranger', d.bad)
    }
    if (score < K.depoNeed) {
      await ctx.say('stranger', 'MAÎTRE RAYON: …We have lost. In a sense. In another sense — no, we have lost.')
      ctx.fail(`${score}/${DEPO.length} objections sustained. Trottinette.ai wins. The court is now carpeted with scooters.`)
    }
    await ctx.say('stranger', `JUDGE: ${score} sustained objections. The witness may go. The court finds the doors… rude. Next case.`)
    await ctx.say('stranger', 'MAÎTRE RAYON (fist-pumping, which loosens his cleat): A landmark! Now, the final step. We must serve PAX himself. In person. At his campus. He will send the Brigade. We will LET him.')
  },
}

const rayon3: MissionDef = {
  id: 'stranger-rayon-3', title: 'You\'ve Been Served', giver: 'stranger', kind: 'side', requires: ['stranger-rayon-2'], at: 'etoile',
  blurb: `Serve PAX the papers at Trottinette.ai, La Défense — with ${K.serveStars}★ on your tail and without getting busted.`,
  reward: { money: 380, respect: 7 }, passText: 'PAX has been served. He has counter-served. Maître Rayon has counter-counter-served. They will be at this until 2031.',
  async run(ctx) {
    await ctx.say('stranger', 'MAÎTRE RAYON (at the Étoile, holding an envelope the size of a door, on purpose): The summons. PAX de Valmont. In person. The law requires a witness — so I have called the police on you. Two stars. For the paper trail.')
    await ctx.say('stranger', `MAÎTRE RAYON: Ride to the Trottinette.ai campus in La Défense with the Brigade behind you — they are our witnesses. If you lose them I will simply call them again. Do NOT get verbalisé, a ticket voids the service. I checked. I made it up, but I checked.`)
    const c = await ctx.choose('jm', 'The envelope says "YOU\'VE BEEN SERVED 🚲" in glitter.', ['Why glitter?', 'Give me the envelope.'])
    await ctx.say('stranger', c === 0 ? 'MAÎTRE RAYON: Glitter is admissible forever. You can never get it out. Like a precedent.' : 'MAÎTRE RAYON: *hands it over with both hands, bowing* Zéro-huit-zéro-zéro, RAYON!')
    ctx.setWanted(K.serveStars)
    const dest = ctx.at('paxHQ'), obj = objective(ctx), t0 = ctx.world.time(), lim = limit(ctx, ctx.world.pos(), dest, K.serveExtra)
    let recalls = 0
    ctx.world.setWaypoint(dest, 'Trottinette.ai — serve PAX')
    await withWaypoint(ctx, () => ctx.waitFor(() => {
      const left = lim - (ctx.world.time() - t0)
      if (left <= 0) ctx.fail('The office closed. PAX has gone to a sound bath. The papers are void. The glitter is not.')
      if (ctx.state.stars < K.serveStars) {
        recalls++; ctx.setWanted(K.serveStars)
        void ctx.radio('stranger', recalls === 1 ? 'MAÎTRE RAYON (phone): You lost them? Amateur. *dials* Allô, police? A cyclist, Avenue de la Grande-Armée, looking smug.' : 'MAÎTRE RAYON (phone): Called them again. They\'re starting to recognise my voice. It\'s nice.')
      }
      obj(`📨 Serve PAX at La Défense — keep ${K.serveStars}★ as witnesses, don't get caught · ${Math.round(d2(ctx.world.pos(), dest))} m · ⏱ ${Math.ceil(left)} s`)
      return d2(ctx.world.pos(), dest) <= 45
    }))
    ctx.objective(null)
    ctx.setWanted(0)
    await ctx.say('pax', 'PAX (at the campus doors, mid-podcast): Is that… glitter? On my Allbirds? Do you know what these are made of? Merino. Ethically sad merino.')
    await ctx.say('stranger', 'MAÎTRE RAYON (bursting from a bush, out of breath): PIERRE-ALEXANDRE DE VALMONT. You\'ve been served. On behalf of every cyclist in Paris. And one very upset door.')
    await ctx.say('pax', 'PAX: My lawyers will disrupt your lawyers. *the Brigade arrives, sees PAX, sees the glitter, and quietly arrests nobody*')
  },
}

// ================================================================= ABBÉ DÉRAILLEUR, EXORCIST OF BICYCLES
const SULPICE = LL(48.8510, 2.3348)
const abbe1: MissionDef = {
  id: 'stranger-abbe-1', title: 'The Circle', giver: 'stranger', kind: 'side', requires: ['story7'], at: SULPICE,
  blurb: 'A priest who blesses bicycles says Saint-Sulpice is haunted by a demon of flat tyres. Ride one full circle round it.',
  reward: { money: 120, respect: 3 }, passText: 'Saint-Sulpice is protected. Every bike locked outside it this week has kept both wheels. A miracle, statistically.',
  async run(ctx) {
    await ctx.say('stranger', 'ABBÉ DÉRAILLEUR (cassock tucked into bicycle clips, a holy-water bidon, a rosary of chain links): Dominus vobiscum, my son. And also with your bicycle. Especially your bicycle.')
    await ctx.say('stranger', 'ABBÉ DÉRAILLEUR: A demon haunts this parish. Asmodeus Crevaison — the demon of punctures. Forty flat tyres this month. One was mine. On a Sunday.')
    const c = await ctx.choose('jm', 'He blesses your front wheel with two fingers and a puncture-repair patch.', ['Demons aren\'t real, mon Père.', 'How do we fight it?'])
    await ctx.say('stranger', c === 0 ? 'ABBÉ DÉRAILLEUR: Neither is a Belgian gravel commune, and yet you lived in one. Faith, my son.' : 'ABBÉ DÉRAILLEUR: Liturgically. With a circle of protection. Ride all the way around the church, unbroken. Demons hate a closed loop. And cyclists.')
    const centre = ctx.world.toLocal(SULPICE), tick = clock(ctx), obj = objective(ctx), t0 = ctx.world.time()
    const b = ctx.beacon(centre, '#ffffff')
    let wind = 0, prevA: number | null = null
    await ctx.waitFor(() => {
      tick(); const p = ctx.world.pos()
      if (ctx.world.time() - t0 > K.circleSeconds) ctx.fail('Vespers have started. The circle is not closed. A tyre somewhere in the 6th goes pssshhh.')
      const r = d2(p, centre), a = Math.atan2(p.x - centre.x, p.z - centre.z)
      if (r > K.circleR) { if (wind !== 0) ctx.world.banner('⛔ CIRCLE BROKEN', 'Too far from the church — start the loop again.', 1600); wind = 0; prevA = null; obj(`Get back within ${K.circleR} m of Saint-Sulpice and ride all the way round it.`); return false }
      if (r < K.circleInner) { prevA = null; obj('Not THROUGH the church, my son. Around it.'); return false }
      if (prevA !== null) { let da = a - prevA; if (da > Math.PI) da -= TAU; if (da < -Math.PI) da += TAU; wind += da }
      prevA = a
      const deg = Math.min(360, Math.abs(wind) / D2R)
      obj(`✝️ Circle of protection round Saint-Sulpice: ${Math.round(deg)}°/360° (stay within ${K.circleR} m) · ⏱ ${Math.ceil(K.circleSeconds - (ctx.world.time() - t0))} s`)
      return deg >= 360
    })
    b.remove(); ctx.objective(null)
    ctx.world.banner('✝️ CIRCULUS CLAUSUS', 'The loop is closed. Somewhere, a demon hisses like a valve.', 2400)
    await ctx.say('stranger', 'ABBÉ DÉRAILLEUR: It is done! It is FLED! …Into a bus, I am afraid. They always flee into public transport. The fares are low and nobody makes eye contact.')
  },
}

const abbe2: MissionDef = {
  id: 'stranger-abbe-2', title: 'The Demon in the Bus', giver: 'stranger', kind: 'side', requires: ['stranger-abbe-1'], at: SULPICE,
  blurb: `The demon is hiding in the traffic. Ride in a vehicle's slipstream (within ${K.draftNear} m) for ${K.draftSeconds} s to sprinkle it.`,
  reward: { money: 190, respect: 5 }, passText: 'Three buses, a taxi and a Twingo have been blessed. The Twingo now runs on prayer. It runs better.',
  async run(ctx) {
    await ctx.say('stranger', 'ABBÉ DÉRAILLEUR (on the phone to someone called "Monseigneur", nodding gravely): Yes. Yes. The traffic. Very well. *hangs up* The bishop agrees. The demon is in the traffic. All of it, possibly.')
    await ctx.say('stranger', `ABBÉ DÉRAILLEUR: Get close behind the cars and buses — within ${K.draftNear} metres, rolling — and I will sprinkle them from your bidon by remote blessing. ${K.draftSeconds} seconds of holy slipstream. Modern problems.`)
    const c = await ctx.choose('jm', 'He fills your bidon from the font. It now says "AQUA BENEDICTA (NOT FOR DRINKING)".', ['Isn\'t drafting dangerous?', 'Bless me too, while you\'re at it.'])
    await ctx.say('stranger', c === 0 ? 'ABBÉ DÉRAILLEUR: Everything worth doing is dangerous. Except bingo. Be careful anyway.' : 'ABBÉ DÉRAILLEUR: *sprinkles you* You are blessed. Your calves particularly. Vanity is a sin, my son, but those are very good calves.')
    const tick = clock(ctx), obj = objective(ctx), t0 = ctx.world.time()
    let held = 0
    await ctx.waitFor(() => {
      const dt = tick(), me = ctx.world.pos()
      if (ctx.world.paused()) return false
      if (ctx.world.time() - t0 > K.draftTimeout) ctx.fail('The demon has escaped onto the périphérique. Nothing can be saved there. Nothing.')
      let near = Infinity
      for (const car of ctx.world.cars()) near = Math.min(near, d2(me, car.at))
      const drafting = near <= K.draftNear && ctx.world.speed() >= K.draftMps
      if (drafting) held += dt
      obj(drafting ? `💧 Sprinkling! ${Math.floor(held)}/${K.draftSeconds} s in the slipstream`
        : `Get behind a car or bus (within ${K.draftNear} m, rolling) — nearest ${Number.isFinite(near) ? Math.round(near) + ' m' : 'none in sight'} · ${Math.floor(held)}/${K.draftSeconds} s`)
      return held >= K.draftSeconds
    })
    ctx.objective(null)
    ctx.world.banner('💧 VADE RETRO', 'The bus shudders. A small grey smudge leaves through its exhaust.', 2400)
    await ctx.say('stranger', 'ABBÉ DÉRAILLEUR (catching up, on a Vélib\', cassock flapping): It has left the bus. It is weakened. It has only one place left to hide: in YOU. In your… bad decisions. Next time we walk the straight and narrow. Well. Ride it.')
  },
}

const abbe3: MissionDef = {
  id: 'stranger-abbe-3', title: 'The Straight and Narrow', giver: 'stranger', kind: 'side', requires: ['stranger-abbe-2'], at: SULPICE,
  blurb: `The last exorcism: ride ${K.straightMetres} m dead straight — no turning, no wavering — and the demon falls off.`,
  reward: { money: 320, respect: 7 }, passText: 'The demon of punctures has been cast out. It now lives in a Trottinette.ai scooter. Their tyres have never been flatter.',
  async run(ctx) {
    await ctx.say('stranger', 'ABBÉ DÉRAILLEUR (very serious, holding a hymn book open at "Hymn 404: Lord of the Inner Tube"): The demon is on you, my son. On your rear rack. I can see it. It is small and looks like a valve cap.')
    await ctx.say('stranger', `ABBÉ DÉRAILLEUR: Demons cannot hold on going straight. Ride ${K.straightMetres} metres without turning — without wavering more than ${K.straightCone} degrees. Rue de Rennes is straight. So is the path of the righteous. Coincidence? Theologically, no.`)
    const c = await ctx.choose('jm', 'You feel, faintly, something sitting on your rear rack. It is probably the bidon.', ['What about junctions?', 'Have you done this before?'])
    await ctx.say('stranger', c === 0 ? 'ABBÉ DÉRAILLEUR: Go straight through them. God is the traffic light now. (Do watch the actual traffic lights.)' : 'ABBÉ DÉRAILLEUR: Once. On a tandem. In Lourdes. We do not speak of the other rider.')
    const dir = travelDir(ctx), tick = clock(ctx), obj = objective(ctx), t0 = ctx.world.time()
    let ref: number | null = null, run = 0, off = 0, prev = ctx.world.pos()
    obj('Get rolling — then ride dead straight.')
    await rolling(ctx, 3)
    chatter(ctx, 'stranger', ['ABBÉ DÉRAILLEUR (phone): Straight! Like a bishop\'s posture!', 'ABBÉ DÉRAILLEUR: It\'s slipping! I can hear it! It sounds like a slow puncture!'], 18)
    await ctx.waitFor(() => {
      const dt = tick(), p = ctx.world.pos(), hd = dir(), moved = d2(p, prev); prev = p
      if (ctx.world.paused()) return false
      if (ctx.world.time() - t0 > K.straightSeconds) ctx.fail('The demon has settled in. You will now get a puncture every Tuesday. Forever. Amen.')
      if (hd === null || ctx.world.speed() < 1) { obj(`Keep riding straight: ${Math.round(run)}/${K.straightMetres} m`); return false }
      if (ref === null) ref = hd
      if (angleDiff(hd, ref) > K.straightCone) {
        off += dt
        if (off > K.straightGrace) { if (run > 40) ctx.world.banner('↪️ YOU TURNED', 'The demon hops back on. Start a new straight.', 1500); run = 0; ref = hd; off = 0 }
      } else { off = 0; run += Math.min(moved, 20) }
      obj(`✝️ The straight and narrow: ${Math.round(run)}/${K.straightMetres} m — no turning${off > 0 ? ' — STRAIGHTEN UP!' : ''}`)
      return run >= K.straightMetres
    })
    ctx.objective(null)
    ctx.world.banner('✝️ EXORCIZAMUS', 'Something small and rubbery falls off your rack and bounces into a Trottinette.ai scooter.', 3000)
    await ctx.radio('stranger', 'ABBÉ DÉRAILLEUR (phone, overjoyed): It fell off! Into a SCOOTER! Oh, that is perfect. That is the most Catholic thing that has ever happened.')
    await ctx.say('stranger', 'ABBÉ DÉRAILLEUR (arriving, sweating holy water): Go in peace, my son. Ride straight. And when you find someone who rides beside you — and I think you have — keep her tyres blessed. *sprinkles you one last time, slightly too much*')
  },
}

export const STRANGERS: MissionDef[] = [
  herve1, herve2, herve3,
  margaux1, margaux2, margaux3,
  fantome1, fantome2, fantome3,
  rayon1, rayon2, rayon3,
  abbe1, abbe2, abbe3,
]
