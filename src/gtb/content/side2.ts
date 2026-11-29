/**
 * Side missions, volume 2: strangers (and a few story NPCs) with problems only a bicycle can solve.
 *   bouquiniste · pétanque hustler · waiter's crossword · Zoé's couture job · marathon detour · the borrowed
 *   accordion · the lost tour flag · the bateau-mouche race · the Mona Lisa "replica" · the pigeon union ·
 *   one last climb · Lenteur's Vélib' amnesty.
 * Every tunable number lives in K.
 */
import type { MissionCtx, MissionDef, Place, Speaker, XZ } from '../api.ts'

const K = {
  mps: 7, // assumed riding speed for time limits (a real rider averages 8–10 world m/s)
  slack: 1.4, // time-limit slack multiplier
  petanqueBet: 50, petanqueWin: 120, petanqueSlack: 1.25,
  coutureFragile: 4.0,
  monaFragile: 3.2,
  marathonRunnerMps: 7.0,
  boatMps: 8.0, boatBonus: 120,
  flagTourists: 6, flagRadius: 320,
  pigeonBakeries: 5, pigeonRadius: 380,
  climbSlack: 1.15,
  crosswordLetters: 4, crosswordRadius: 260,
}

const LL = (lat: number, lon: number) => ({ lat, lon })

function dist(ctx: MissionCtx, a: Place, b: Place): number {
  const A = ctx.at(a), B = ctx.at(b)
  return ctx.world.routeLength(A, B) ?? Math.hypot(A.x - B.x, A.z - B.z) * 1.4
}
function limit(ctx: MissionCtx, a: Place, b: Place, extra = 20, slack = K.slack): number {
  return Math.round(dist(ctx, a, b) / K.mps * slack + extra)
}
function chainLength(ctx: MissionCtx, pts: Place[], from: Place = ctx.world.pos()): number {
  let prev = from, d = 0
  for (const q of pts) { d += dist(ctx, prev, q); prev = q }
  return d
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
/** fire-and-forget riding subtitles; die quietly when the mission ends */
function chatter(ctx: MissionCtx, who: Speaker, lines: string[], gap: number): void {
  void (async () => {
    try { for (const l of lines) { await ctx.radio(who, l); await ctx.wait(gap) } } catch { /* mission over */ }
  })()
}

// ---------------------------------------------------------------- 1. The bouquiniste
const QUAI_AUGUSTINS = LL(48.8552, 2.3412)
const bouquiniste: MissionDef = {
  id: 'side2-bouquiniste', title: 'First Edition', giver: 'stranger', kind: 'side', requires: ['story2'], at: QUAI_AUGUSTINS,
  blurb: 'A bouquiniste needs a rare book in a collector\'s hands before her rival gets there.',
  reward: { money: 160, respect: 3 }, passText: 'Paris: where the books are older than the bridges.',
  async run(ctx) {
    await ctx.say('stranger', 'HORTENSE (bouquiniste, green box no. 47): Young man. You have legs and no dignity. Perfect.')
    await ctx.say('stranger', 'HORTENSE: A collector in the Place des Vosges wants a first edition of "Le Vélo et Moi". Raoul — box no. 48, the snake — is already pedalling there with a photocopy.')
    const c = await ctx.choose('jm', 'She holds out a book wrapped in a Le Monde from 1974.', ['I will beat Raoul', 'What is it about?'])
    if (c === 1) await ctx.say('stranger', 'HORTENSE: A man and his bicycle. Four hundred pages. The bicycle dies on page twelve. It is a masterpiece.')
    const drop = 'placeVosges'
    chatter(ctx, 'stranger', [
      'HORTENSE (phone): Raoul has been seen at Châtelet. He is wearing a scarf. Aggressively.',
      'HORTENSE: Do not fold the corners. I will know. I always know.',
      'HORTENSE: Raoul just stopped to buy a crêpe. Classic Raoul. Go, go!',
    ], 12)
    await ctx.deliver({ pickup: QUAI_AUGUSTINS, dropoff: drop, cargo: 'first edition', timeLimit: limit(ctx, QUAI_AUGUSTINS, drop, 30) })
    await ctx.say('stranger', 'THE COLLECTOR: A first edition! And it smells of the Seine. Tell Hortense: Raoul may keep his photocopy.')
    ctx.text('kevin', 'hey buddy is a bouquiniste a kind of soup')
  },
}

// ---------------------------------------------------------------- 2. The pétanque hustler
const PLACE_DAUPHINE = LL(48.8566, 2.3424)
const petanque: MissionDef = {
  id: 'side2-petanque', title: 'Le Cochonnet', giver: 'stranger', kind: 'side', requires: ['story3'], at: PLACE_DAUPHINE,
  blurb: 'Dédé bets you cannot ride to Sacré-Cœur and back before his game ends.',
  reward: { money: 60, respect: 4 }, passText: 'Dédé has demanded a rematch. Dédé always demands a rematch.',
  async run(ctx) {
    await ctx.say('stranger', 'DÉDÉ (pétanque, 40 years undefeated, allegedly): Eh, the cyclist. My game has about half an hour left, and I am stalling. I bet you cannot ride to Sacré-Cœur and back before the last boule.')
    const canBet = ctx.state.money >= K.petanqueBet
    const c = await ctx.choose('jm', 'Dédé is polishing a boule with the confidence of a man who has never lost a bet he remembers.',
      canBet ? [`Bet €${K.petanqueBet}`, 'No bet. Just pride.'] : ['No bet. Just pride. (You are broke.)'])
    const bet = canBet && c === 0
    if (bet) { ctx.reward(-K.petanqueBet, 0); await ctx.say('stranger', 'DÉDÉ: Ha! The pot is on the bench. The bench is honest. I am... mostly honest.') }
    else await ctx.say('stranger', 'DÉDÉ: Pride! Pride is free. Also worthless. Allez!')
    const there = dist(ctx, PLACE_DAUPHINE, 'sacreCoeur')
    const total = Math.round(there * 2 / K.mps * K.petanqueSlack + 30)
    const t0 = ctx.world.time()
    chatter(ctx, 'stranger', [
      'DÉDÉ (phone): First boule: a carreau! The crowd is weeping.',
      'DÉDÉ: Second boule. I measured with my foot. My foot says I win.',
      'DÉDÉ: A pigeon has sat on the cochonnet. We are negotiating.',
      'DÉDÉ: Last end! Where are you? Is that you, panting, or the wind?',
    ], 18)
    ctx.objective('Touch the steps of Sacré-Cœur.')
    await ctx.goTo('sacreCoeur', { radius: 45, label: 'Sacré-Cœur', timeLimit: total })
    ctx.objective('Back to Place Dauphine before the last boule!')
    await ctx.goTo(PLACE_DAUPHINE, { radius: 35, label: 'Dédé\'s game', timeLimit: Math.max(20, Math.round(total - (ctx.world.time() - t0))) })
    if (bet) ctx.reward(K.petanqueWin, 0)
    await ctx.say('stranger', bet ? `DÉDÉ: Impossible. You took a taxi. No? ...Fine. €${K.petanqueWin}. Do not tell my wife.` : 'DÉDÉ: Impossible. You took a taxi. No? Then you have legs of a god and the brain of a boule.')
  },
}

// ---------------------------------------------------------------- 3. The waiter's crossword
const CAFE = LL(48.8540, 2.3330)
const LETTERS = ['V', 'É', 'L', 'O']
const crossword: MissionDef = {
  id: 'side2-crossword', title: '7 Down', giver: 'stranger', kind: 'side', requires: ['story2'], at: CAFE,
  blurb: 'A waiter will not serve you until his crossword is finished. Find the letters.',
  reward: { money: 70, respect: 2 }, passText: 'Service compris. Crossword compris.',
  async run(ctx) {
    await ctx.say('stranger', 'THIERRY (waiter, Saint-Germain, 22 years): Monsieur. I see you. I have always seen you. I am busy.')
    await ctx.say('stranger', 'THIERRY: 7 down. "Two-wheeled freedom, four letters." I have been on this one since 2009.')
    const c = await ctx.choose('jm', 'He has not looked up from the newspaper.', ['Have you tried "VÉLO"?', 'I will find it for you'])
    if (c === 0) await ctx.say('stranger', 'THIERRY: A guess. How American. The letters must be FOUND, monsieur. On the street. With effort. That is the rule.')
    else await ctx.say('stranger', 'THIERRY: Finally, a customer with initiative. The letters are on the street. Somewhere. Go.')
    const pts = around(ctx, K.crosswordLetters, K.crosswordRadius)
    ctx.objective('Ride through the four letters of 7 down.')
    chatter(ctx, 'stranger', ['THIERRY (shouting across the terrace): The coffee is getting cold! Not yours. Mine.', 'THIERRY: 12 across is "ennui". It is always "ennui".'], 14)
    const n = await ctx.collect(pts, { label: 'Letter', all: true, timeLimit: Math.round(chainLength(ctx, pts) / K.mps * K.slack + 40) })
    ctx.objective('Back to the café.')
    await ctx.goTo(CAFE, { radius: 30, label: 'Thierry', timeLimit: 300 })
    await ctx.say('stranger', `THIERRY: ${n} letters... ${LETTERS.join('-')}. VÉLO. Of course. It was so obvious it was insulting. I hate you. What will you have?`)
    await ctx.say('jm', 'An espresso.')
    await ctx.say('stranger', 'THIERRY: We are closed.')
  },
}

// ---------------------------------------------------------------- 4. Zoé's couture job
const ATELIER = LL(48.8695, 2.3165) // Faubourg Saint-Honoré
const PALAIS_TOKYO = LL(48.8640, 2.2970)
const couture: MissionDef = {
  id: 'side2-couture', title: 'Do Not Crease', giver: 'zoe', kind: 'side', requires: ['story5'], at: 'zoeSpot',
  blurb: 'Zoé subcontracts you a fashion-week dress. It must not crease. Brake like silk.',
  reward: { money: 260, respect: 4 }, passText: 'The dress walked the runway. You walked nowhere. Your legs are gone.',
  async run(ctx) {
    await ctx.say('zoe', 'ok so. fashion week. a designer needs a dress taken from the atelier to the show at palais de tokyo')
    await ctx.say('zoe', 'i don\'t do creases. you look like a man who has never ironed anything. ideal, you have nothing to lose')
    const c = await ctx.choose('jm', 'Zoé is already scrolling.', ['How much?', 'I iron. Sometimes. Mentally.'])
    await ctx.say('zoe', c === 0 ? 'more than you deserve. less than i got. that\'s the gig economy babe' : 'mentally. sure. go before i change my mind')
    chatter(ctx, 'stranger', [
      'MAXIMILIEN (designer, phone): Is it creased? Do not tell me. Tell me. No — do not.',
      'MAXIMILIEN: The model is wearing a bin bag in the meantime. It is accidentally the best look of the season.',
      'MAXIMILIEN: Every pothole you hit, a fashion journalist dies inside.',
    ], 12)
    await ctx.deliver({ pickup: ATELIER, dropoff: PALAIS_TOKYO, cargo: 'couture dress', fragile: K.coutureFragile, timeLimit: Math.round(chainLength(ctx, [ATELIER, PALAIS_TOKYO]) / K.mps * K.slack + 60) })
    await ctx.say('stranger', 'MAXIMILIEN: Not a crease! And you — your sweat — your desperation — the jersey! Walk in the show. No? Fine. Take my card. It is made of linen.')
    ctx.text('zoe', 'heard you didn\'t crease it. respect. still boomer tho')
    ctx.rel('zoe', 5)
  },
}

// ---------------------------------------------------------------- 5. The marathon detour
const marathon: MissionDef = {
  id: 'side2-marathon', title: 'Wrong Turn at Kilometre 31', giver: 'stranger', kind: 'side', requires: ['story4'], at: 'bastille',
  blurb: 'A marathon runner took a wrong turn. Pace her back to the course before the sweeper bus.',
  reward: { money: 140, respect: 4 }, passText: 'She finished 4,812th. She has never been happier.',
  async run(ctx) {
    await ctx.say('stranger', 'SIOBHAN (marathon runner, Dublin, bib 4812): Is this the course? There were barriers and a man with a drum and then there was a falafel shop and now there is no course.')
    await ctx.say('stranger', 'SIOBHAN: The sweeper bus is coming. If it catches me I have to get ON it. I will NOT get on it.')
    const c = await ctx.choose('jm', 'She is jogging on the spot. She cannot stop. If she stops, she says, she dies.', ['Follow me. Stay close.', 'The course is that way. Probably.'])
    if (c === 1) await ctx.say('stranger', 'SIOBHAN: "Probably" is how I got here! You are pacing me. That is final.')
    const course = [LL(48.8505, 2.3650), LL(48.8462, 2.3672), LL(48.8430, 2.3720)] // Quai de la Rapée, back on the course
    chatter(ctx, 'stranger', [
      'SIOBHAN (puffing): Slower! No, faster! I don\'t know! I am a puddle with legs!',
      'SIOBHAN: A man just offered me a cigarette. Paris is incredible.',
      'SIOBHAN: I can hear the sweeper bus. It sounds like disappointment.',
    ], 10)
    ctx.objective('Pace Siobhan back to the course. Stay ahead of her!')
    const r = await ctx.checkpoints(course, { rival: { name: 'Siobhan', mps: K.marathonRunnerMps }, timeLimit: Math.round(chainLength(ctx, course) / K.mps * K.slack + 40), label: 'Marathon course' })
    if (r.beatRival) await ctx.say('stranger', 'SIOBHAN: The course! The drums! You are the best pacer in France and you are on a bicycle, which I think is cheating, but I do not care!')
    else { await ctx.say('stranger', 'SIOBHAN: I overtook my own pacer! On foot! At kilometre 31! I am a GODDESS. Thanks, I suppose.'); ctx.reward(0, -2) }
  },
}

// ---------------------------------------------------------------- 6. The borrowed accordion
const ABBESSES = LL(48.8845, 2.3384)
const CARGO_SPOT = LL(48.8878, 2.3478) // Rue de Clignancourt
const accordion: MissionDef = {
  id: 'side2-accordion', title: 'La Vie en Cargo', giver: 'stranger', kind: 'side', requires: ['story4'], at: ABBESSES,
  blurb: 'A cargo-bike courier took an accordionist\'s accordion for a parcel. Steal the cargo bike back.',
  reward: { money: 180, respect: 5 }, passText: 'Montmartre is in tune again. Mostly.',
  async run(ctx) {
    await ctx.say('stranger', 'LUCIEN (accordionist, Abbesses, 31 years on this corner): A courier! A cargo bike! He saw my accordion in its box and said "parcel for Clignancourt" and pedalled away with it.')
    await ctx.say('stranger', 'LUCIEN: Without it I am just a man in a beret, standing. Which is also art, but it pays less.')
    const c = await ctx.choose('jm', 'Lucien hums "La Vie en Rose" nervously, with his mouth.', ['I will get it back', 'Have you tried humming for money?'])
    if (c === 1) await ctx.say('stranger', 'LUCIEN: I hummed for money in 1997. A child gave me a stone. I still have the stone.')
    ctx.objective('Find the cargo bike on Rue de Clignancourt.')
    await ctx.stealBike({ at: CARGO_SPOT, bike: 'cargo-bike', label: 'Cargo bike (with accordion)', timeLimit: limit(ctx, ctx.world.pos(), CARGO_SPOT, 90) })
    ctx.setWanted(2)
    await ctx.radio('stranger', 'COURIER (in the distance): HÉ! That is my bike AND my parcel! Police! The man with the calves!')
    chatter(ctx, 'stranger', [
      'THE ACCORDION (in the box, every pothole): *hwaaaa*',
      'THE ACCORDION: *hwee-hwaaa-hwonk*',
      'LUCIEN (phone): I can hear her! She sounds frightened! She sounds in B-flat!',
    ], 9)
    ctx.objective('Lose the Brigade Anti-Cycliste.')
    await ctx.loseHeat({ timeLimit: 300 })
    ctx.objective('Bring the accordion back to Lucien.')
    await ctx.goTo(ABBESSES, { radius: 35, label: 'Lucien', timeLimit: limit(ctx, ctx.world.pos(), ABBESSES, 90) })
    await ctx.say('stranger', 'LUCIEN: My darling! *plays three notes, weeps, plays three more* For you, monsieur: a song. And the cargo bike — leave it by the courier\'s depot, eh? With a note. We are not animals.')
  },
}

// ---------------------------------------------------------------- 7. The lost tour flag
const tourFlag: MissionDef = {
  id: 'side2-tour-flag', title: 'Follow the Yellow Umbrella', giver: 'stranger', kind: 'side', requires: ['story5'], at: 'louvre',
  blurb: 'A tour guide lost her umbrella. Her group — retired Osaka cyclists — scattered. Round them up.',
  reward: { money: 200, respect: 4 }, passText: 'Six retirees, one umbrella, zero patience for your pace.',
  async run(ctx) {
    await ctx.say('stranger', 'MS. TANAKA (tour guide, Osaka Cycling Club, Silver Section): Excuse me. The wind took my yellow umbrella. Without it my group does not know where to go.')
    await ctx.say('stranger', 'MS. TANAKA: They are all seventy-five. They are all faster than you. They are scattered around the Louvre buying fridge magnets.')
    const c = await ctx.choose('jm', 'She offers you a spare umbrella. It is also yellow.', ['Hold the umbrella high and ride', 'Shout "TOUR GROUP" in French'])
    if (c === 1) await ctx.say('stranger', 'MS. TANAKA: That will gather every tour group in Paris. Please, the umbrella.')
    ctx.world.banner('☂ UMBRELLA EQUIPPED', 'Aerodynamics: terrible', 2000)
    const pts = around(ctx, K.flagTourists, K.flagRadius)
    chatter(ctx, 'stranger', [
      'MS. TANAKA (phone): Mr. Saito says you have a "lazy cadence". He means it kindly.',
      'MS. TANAKA: Mrs. Ito has bought a beret for each of her nine grandchildren. Please be patient.',
      'MS. TANAKA: They are following you now. They are drafting you. You are their domestique.',
    ], 12)
    ctx.objective(`Collect the ${K.flagTourists} lost tourists.`)
    const n = await ctx.collect(pts, { label: 'Lost tourist', all: true, timeLimit: Math.round(chainLength(ctx, pts) / K.mps * K.slack + 60) })
    ctx.followers(n)
    ctx.objective('Lead the group back to Ms. Tanaka.')
    await ctx.goTo('louvre', { radius: 45, label: 'Ms. Tanaka', timeLimit: 300 })
    await ctx.say('stranger', 'MS. TANAKA: Everyone is here. They voted: you may join the Silver Section. As a trainee. Probation: twelve years.')
  },
}

// ---------------------------------------------------------------- 8. Race the bateau-mouche
const ALMA = LL(48.8640, 2.3012)
const QUAIS = [LL(48.8655, 2.3125), LL(48.8622, 2.3290), LL(48.8590, 2.3420), LL(48.8572, 2.3500)]
const bateau: MissionDef = {
  id: 'side2-bateau', title: 'Faster Than a Bateau', giver: 'stranger', kind: 'side', requires: ['story5'], at: ALMA,
  blurb: 'A bateau-mouche guide bets her boat beats you along the quays to the Hôtel de Ville.',
  reward: { money: 150, respect: 5 }, passText: 'The tourists waved. You waved back. You lost a second. Worth it.',
  async run(ctx) {
    await ctx.say('stranger', 'GASTONNE (guide, "Le Bateau", microphone permanently on): Mesdames et messieurs, on your left, a cyclist! He thinks he is faster than a boat!')
    await ctx.say('stranger', 'GASTONNE: Race us to the Hôtel de Ville along the quays. If you win, I tell 300 tourists you are a famous monument.')
    const c = await ctx.choose('jm', 'Three hundred phones turn toward you.', ['Race', 'Race, and flex the calves'])
    if (c === 1) await ctx.say('stranger', 'GASTONNE: On your right, ladies and gentlemen, a calf. Very old. Seventeenth century.')
    chatter(ctx, 'stranger', [
      'GASTONNE (loudspeaker): On your left: the Pont Alexandre III. On your right: a sweating man.',
      'GASTONNE: The Louvre, which has 35,000 works of art and one cyclist in front of it, losing.',
      'GASTONNE: The Pont Neuf, the oldest bridge in Paris. Older than our cyclist. Just.',
    ], 11)
    const r = await ctx.checkpoints(QUAIS, { rival: { name: 'Le Bateau', mps: K.boatMps }, timeLimit: Math.round(chainLength(ctx, QUAIS) / K.mps * K.slack + 40), label: 'Quay' })
    if (r.beatRival) {
      ctx.reward(K.boatBonus, 2)
      await ctx.say('stranger', 'GASTONNE: Mesdames et messieurs, the cyclist has WON. Please photograph the monument. He is called... the Pédale. Built: this morning.')
    } else await ctx.say('stranger', 'GASTONNE: The boat wins! As always! The Seine does not have traffic lights, monsieur. Come back when you are a river.')
  },
}

// ---------------------------------------------------------------- 9. The Mona Lisa "replica"
const ATELIER_MARAIS = LL(48.8603, 2.3635) // Rue de Turenne
const CARROUSEL = LL(48.8620, 2.3330)
const mona: MissionDef = {
  id: 'side2-mona-lisa', title: 'Definitely a Replica', giver: 'stranger', kind: 'side', requires: ['story6'], at: ATELIER_MARAIS,
  blurb: 'A painter\'s "Mona Lisa replica" must reach the Louvre gift shop. Gently. And without questions.',
  reward: { money: 320, respect: 5 }, passText: 'The gift shop sold it for €14.99. It may have been the best deal in history.',
  async run(ctx) {
    await ctx.say('stranger', 'FERNAND (painter, Marais, beret, smock, alibi): The Louvre gift shop has ordered a replica of the Mona Lisa. I made it. It is a replica. Look how much it is a replica.')
    await ctx.say('stranger', 'FERNAND: It is signed "Léonard (probablement)". That is a joke. Probably.')
    const c = await ctx.choose('jm', 'The paint looks five hundred years dry.', ['It is a replica.', 'Is it, though?'])
    if (c === 1) { await ctx.say('stranger', 'FERNAND: Monsieur. Every painting is a replica of a feeling. Do not bump it.'); ctx.state.flags.monaDoubt = true }
    chatter(ctx, 'stranger', [
      'FERNAND (phone): Every bump, she smiles a little less. Or more. It is hard to tell with her.',
      'FERNAND: If anyone asks, you are delivering a pizza. A flat, Renaissance pizza.',
    ], 14)
    await ctx.deliver({ pickup: ATELIER_MARAIS, dropoff: CARROUSEL, cargo: '"replica" Mona Lisa', fragile: K.monaFragile, timeLimit: limit(ctx, ATELIER_MARAIS, CARROUSEL, 60) })
    await ctx.say('stranger', 'GIFT SHOP MANAGER: Lovely. Very convincing. Too convincing. Hm. A guard is looking at you.')
    ctx.setWanted(1)
    await ctx.radio('narrator', 'A Brigade Anti-Cycliste officer asks if your bike has a permit to carry art.')
    ctx.objective('Lose the heat. Nothing happened. It was a replica.')
    await ctx.loseHeat({ timeLimit: 200 })
    ctx.text('brigitte', 'Monsieur Pédale. I hear you deliver paintings now. A good Mimolette also has a mysterious smile. We should talk.')
  },
}

// ---------------------------------------------------------------- 10. The pigeon union (Le Mime translates)
const pigeons: MissionDef = {
  id: 'side2-pigeon-union', title: 'Syndicat des Pigeons', giver: 'mime', kind: 'side', requires: ['story7'], at: 'mimeCorner',
  blurb: 'The pigeons\' union rep has demands. Le Mime translates. Ride past five bakeries.',
  reward: { money: 120, respect: 4 }, passText: 'Negotiations concluded. Crumbs were distributed fairly.',
  async run(ctx) {
    await ctx.say('stranger', 'RAYMOND (pigeon, union rep, one foot): Rrroo. Rrroo-rrroo. *taps the pavement twice, sternly*')
    await ctx.say('mime', '*unrolls an invisible scroll. Reads it. Points at you. Points at five imaginary bakeries. Mimes crumbs falling from a bicycle.*')
    const c = await ctx.choose('jm', 'Raymond waits, unblinking.', ['Accept the terms', 'Counter-offer: four bakeries'])
    if (c === 1) {
      await ctx.say('stranger', 'RAYMOND: RRROO.')
      await ctx.say('mime', '*shakes his head slowly. Mimes a strike: pigeons, everywhere, on every statue in Paris.*')
      await ctx.say('jm', 'Five it is.')
    }
    const pts = around(ctx, K.pigeonBakeries, K.pigeonRadius)
    chatter(ctx, 'mime', [
      '*pretends to be a pigeon, pecking. The crowd is uncomfortable.*',
      '*mimes a tiny pigeon contract. Mimes signing it with a feather.*',
      '*holds up five fingers. Then four. Then mimes you. Then a sad face.*',
    ], 12)
    ctx.objective(`Ride past ${K.pigeonBakeries} boulangeries (drop the crumbs).`)
    await ctx.collect(pts, { label: 'Boulangerie', all: true, timeLimit: Math.round(chainLength(ctx, pts) / K.mps * K.slack + 50) })
    ctx.objective('Report to Raymond.')
    await ctx.goTo('mimeCorner', { radius: 35, label: 'Raymond', timeLimit: 300 })
    await ctx.say('stranger', 'RAYMOND: Rroo. *bows, which pigeons can do, it turns out*')
    await ctx.say('mime', '*shakes hands with Raymond. Raymond shakes back. It is the most diplomatic thing you have ever seen.*')
    ctx.rel('mime', 4)
  },
}

// ---------------------------------------------------------------- 11. One last climb
const CLIMB = [LL(48.8838, 2.3395), LL(48.8846, 2.3375), LL(48.8862, 2.3345), LL(48.8870, 2.3388), 'sacreCoeur'] as Place[]
const lastClimb: MissionDef = {
  id: 'side2-last-climb', title: 'One Last Climb', giver: 'stranger', kind: 'side', requires: ['story6'], at: 'moulinRouge',
  blurb: 'A Tour de France has-been wants to see one last climb to Sacré-Cœur. Against the clock. With excuses.',
  reward: { money: 220, respect: 6 }, passText: 'He says it was a doping-free ascent. He also says the beef was contaminated.',
  async run(ctx) {
    await ctx.say('stranger', 'GILBERT "LA CHAUDIÈRE" MOUTARDE (lanterne rouge, Tour 1987): Pédale! I know you. Banned for smugness! I was banned for... it is a long story. It involves my twin brother.')
    await ctx.say('stranger', 'GILBERT: My knees are made of baguette now. But I want to see one more climb. Montmartre, to the Sacré-Cœur, the way we did it in \'87. You ride. I shout.')
    const c = await ctx.choose('jm', 'He produces a stopwatch from 1987. It is still running.', ['For the old days', 'Was it really your twin?'])
    if (c === 1) await ctx.say('stranger', 'GILBERT: My twin. Who was also me. It is complicated. Allez, the clock!')
    const tl = Math.round(chainLength(ctx, CLIMB) / K.mps * K.climbSlack + 25)
    chatter(ctx, 'stranger', [
      'GILBERT (from the café, through a megaphone): Rue des Martyrs! The test was positive because of a cassoulet! A contaminated cassoulet!',
      'GILBERT: Abbesses! Dance on the pedals! The syringe belonged to my horse! I did not HAVE a horse! That is how they got me!',
      'GILBERT: Rue Lepic! The pain is your friend! My doctor was also my friend. He is now in Belgium.',
      'GILBERT: The last ramp! I see the dome! I see my youth! I see a man selling Eiffel Towers on a ring!',
    ], 8)
    const r = await ctx.checkpoints(CLIMB, { timeLimit: tl, label: 'Climb' })
    await ctx.say('stranger', `GILBERT: ${Math.round(r.seconds)} seconds! In '87 I did it in... I don't remember. They took my results away. *sniffs* Merci, Pédale. You climb like a man with nothing to hide.`)
  },
}

// ---------------------------------------------------------------- 12. Lenteur's Vélib' amnesty
const VELIB_A = LL(48.8640, 2.3600) // a "lost" Vélib' near Arts et Métiers
const VELIB_B = LL(48.8505, 2.3540) // and one near Maubert
const amnesty: MissionDef = {
  id: 'side2-velib-amnesty', title: 'Amnistie Vélib\'', giver: 'lenteur', kind: 'side', requires: ['story8'], at: 'commissariat',
  blurb: 'Lenteur declares a Vélib\' amnesty. Bring two "lost" Vélibs to the Hôtel de Ville dock. For the cameras.',
  reward: { money: 200, respect: 3 }, passText: 'The amnesty was a great success. Lenteur was in the newspaper. You were "a cyclist".',
  async run(ctx) {
    await ctx.say('lenteur', 'Monsieur Pédale. After the Golden Vélib\' affair, the Prefect wants Results. I have declared an Amnesty. Lost Vélibs, returned, no questions.')
    await ctx.say('lenteur', 'There is a photographer at the Hôtel de Ville at the dock. I need two Vélibs returned in front of him. By you. Holding them. Looking ashamed.')
    await ctx.say('lenteur', 'A poem, for the occasion: "Return the bicycle, / the dock is open-hearted, / my career is too."')
    const c = await ctx.choose('jm', 'He is already practising his photograph face.', ['Fine. No tickets.', 'Is it an amnesty if you are blackmailing me?'])
    if (c === 1) await ctx.say('lenteur', 'It is an amnesty FOR YOU. From me. It is generous. Ring your bell if you agree. ...You have no bell. Anarchy.')
    for (const [i, spot] of [VELIB_A, VELIB_B].entries()) {
      ctx.objective(`Find lost Vélib' ${i + 1} of 2.`)
      await ctx.stealBike({ at: spot, bike: 'velib', label: `Lost Vélib' ${i + 1}`, timeLimit: limit(ctx, ctx.world.pos(), spot, 120) })
      ctx.setWanted(0) // the amnesty covers it. Allegedly.
      if (i === 0) ctx.radio('lenteur', 'Do not get stopped. My officers have not been told about the amnesty. Nobody has. It is very new.').catch(() => {})
      else ctx.radio('lenteur', 'The photographer is getting bored. He is photographing a pigeon. The pigeon looks better than you.').catch(() => {})
      ctx.objective('Return it to the Hôtel de Ville dock.')
      await ctx.goTo('hotelDeVille', { radius: 40, label: 'Amnesty dock', timeLimit: limit(ctx, spot, 'hotelDeVille', 90) })
    }
    ctx.world.banner('📸 FLASH', 'You look ashamed. Perfect.', 1800)
    await ctx.say('lenteur', 'Magnificent. The headline will read: "INSPECTOR LENTEUR RECOVERS VÉLIBS". You will be in the background. Slightly blurred. As is right.')
    ctx.rel('lenteur', 4)
  },
}

export const SIDE_2: MissionDef[] = [
  bouquiniste, petanque, crossword, couture, marathon, accordion, tourFlag, bateau, mona, pigeons, lastClimb, amnesty,
]
