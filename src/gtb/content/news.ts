/** Radio news bulletins that react to the player's progress. Pompous anchor voice. */
import type { GtbState } from '../api.ts'

const P = 'Flash Info: '
const done = (s: GtbState, id: string): boolean => s.done.includes(id)

const ALWAYS = [
  P + 'The Prefecture reminds citizens that a bicycle is not a personal opinion and should not be left unlocked.',
  P + 'Parisian pigeons deny all involvement in the recent bread-bike incident. Their lawyer is a seagull.',
  P + 'Weather: grey, with a chance of grey. Cyclists advised to bring a beret and a sense of irony.',
  P + 'The Seine remains wet. Experts are baffled.',
]
const EARLY = [
  P + 'A young man in a Belgian jumper was seen on the Rive Droite, pedalling with alarming enthusiasm.',
  P + 'Uncle Gérard\'s bicycle shop reports "a modest uptick in nephew". Sources close to the nephew decline to comment.',
  P + 'Witnesses describe a cyclist with "the calves of a man who has seen things and pedalled past them".',
]
const S3 = [
  P + 'Reports of a cyclist carrying a cheese at illegal speeds near Opéra. The cheese is said to be "unwell".',
  P + 'A fromager in the 9th demands an inquiry after his Brie was delivered "with an unseemly sense of urgency".',
  P + 'Brigitte Camembert-Dufour, local businesswoman, praises "the efficiency of a certain young man" and then, oddly, locks her office.',
]
const THEFT5 = [
  P + 'Bike theft up 400% in the Marais; police blame "a man with suspiciously good calves".',
  P + 'Parisians now lock bikes to other bikes, which are locked to still other bikes. It is bicycles all the way down.',
  P + 'The city advises owners to engrave their bikes. The thief reportedly admired the handwriting.',
]
const THEFT20 = [
  P + 'The Vélib\' network confirms a shortage and asks the public to "look inside their own flat".',
  P + 'A second-hand shop in Belleville reports its stock is "suspiciously familiar to several former owners".',
  P + 'Insurers announce the new category "Jean-Michel", priced somewhere above fire and below flood.',
]
const BUSTED = [
  P + 'The Brigade Anti-Cycliste celebrates a record month of tickets, and a small cake in the shape of a bell.',
  P + 'Inspecteur Lenteur is reported to have written a ticket in iambic pentameter. It was upheld.',
  P + 'The Commissariat has run out of ticket books and is now writing fines on croissant bags.',
]
const STARS4 = [
  P + 'Helicopters were seen over the 11th. A spokesman insists they were "birdwatching, with sirens".',
  P + 'A road block of eleven parked Smart cars failed to stop a single cyclist. The Smart cars have filed a complaint.',
]
const CROISS = [
  P + 'Gold-coloured croissants are reportedly appearing across Paris. Bakers deny any link and call it "a wonderful and flaky coincidence".',
  P + 'The price of butter has risen again. Analysts suspect a cyclist, or possibly Normandy.',
  P + 'Tourists are puzzled by a man diving into hedges for pastry. The city calls it "heritage tourism".',
]
const EXHAUSTED = [
  P + 'A cyclist has been found lying peacefully across a bench near the Louvre, whispering "épuisé". The ambulance was very French about it.',
  P + 'Doctors advise cyclists to drink water, eat bread and stop whenever Paris is looking at them.',
]
const S6 = [
  P + 'Minister Pax introduces the Bicycle Prohibition Act. Debate was lively; two deputies were hit by an irony.',
  P + 'Under the proposed Act, bicycles may only be ridden by appointment, backwards, and with a permit stamped in triplicate.',
  P + 'Pax: "A bicycle is merely a chair that has run away." The Assemblée applauded, then asked what a chair was.',
  P + 'Opposition leaders call the Act "the worst idea since the roundabout at the Étoile".',
]
const S9 = [
  P + 'Thousands of cyclists have gathered for what organisers call a Critical Mass and what traffic calls "Tuesday, but more".',
  P + 'The Périphérique is closed to cars and open to bells. Motorists describe a new feeling, thought to be patience.',
  P + 'Critical Mass coverage: the peloton, led by a man in a Belgian jumper, is said to stretch from Bastille to the horizon.',
]
const P2 = [
  P + 'Witnesses report a courier and a former professional seen arguing, loudly and at length, about whose bicycle a bicycle was. Neither party left. Neither party won.',
  P + 'The argument on the Rue de Rivoli lasted forty minutes and, according to a baker, "contained at least three compliments disguised as insults".',
  P + 'Sources confirm the courier "was faster", and the ex-pro "was nearly as fast, in his own mind". The bike has not been commented upon.',
  P + 'Inspecteur Lenteur has opened a file on "the duo". The file is, he says, "mostly the way they look at each other".',
]
const R5 = [
  P + 'Romance on the quays? A courier and a man in a Belgian jumper were seen riding side by side at dusk, in what experts call "suspiciously good light".',
  P + 'Parisians along the Seine report two cyclists riding so close their handlebars appear to have been introduced.',
  P + 'The couple, who deny being a couple, were last seen not talking, in the way only couples do.',
  P + 'Tonton Gérard has issued a statement on the affair. It is eleven pages long and mostly a request that someone invite him.',
  P + 'A pigeon at the Pont des Arts is said to have "witnessed everything" and has declined to take the stand, citing taste.',
]
const S8 = [
  P + 'The Golden Vélib\' has been sighted at the headquarters of Trottinette.ai, in the arms of a courier. Observers describe the scene as "regrettable and, in its way, shiny".',
  P + 'A man in a cycling cap was reportedly seen outside the Trottinette.ai tower, watching a window, saying nothing. A source adds: "he looked, how you say, bereft."',
  P + 'PAX has addressed the press: "The Golden Vélib\' is now a synergy asset." The Golden Vélib\' has not been reached for comment.',
  P + 'Benali Cycles in Belleville has apparently received a significant payment. The owner, asked how, replied that she "was not told", and sat down.',
]
const S9R = [
  P + 'The two leaders of the Critical Mass were seen at the front, together, apparently no longer arguing. Some say they never were.',
  P + 'In a ceremony on the Place de la République, the couple leading the peloton rang a pair of bells in unison. Nobody knows why. Everybody wept.',
  P + 'Gérard has been seen in tears at the roadside, waving a flag that reads "NEVEU & ZOÉ". He was asked to lower it. He was asked three times.',
  P + 'The tandem rumoured to be used for the finale was spotted near Hôtel de Ville, steered by two people who clearly have been talking.',
  P + 'Romance update: sources close to the courier say she "does not do feelings". Sources close to the ex-pro say he is "in a state of panic, with beautiful calves".',
]
const GIGS = [
  P + 'The gig economy reaches bicycles: a Camembert arrived on time, upright and, witnesses say, flattered.',
  P + 'Couriers report a new rival who delivers parcels and refuses the tip. Unions are suspicious of such serenity.',
]
const COMBO = [
  P + 'A near-miss artist has terrified a bus driver into early retirement. The bus is said to be relieved.',
  P + 'Judges at a nearby kerb awarded a passing cyclist a perfect score for style. The kerb declined to comment.',
]
const KOM = [
  P + 'A record on the Rivoli stretch has fallen. Pépé Chaingang demands a recount, and a sit-down, and a coffee.',
  P + 'Local legends are said to be "reviewing their retirement". Mireille Dérailleur has asked for the stopwatch to be inspected.',
]
const SEGS = [
  P + 'Timekeepers on the quais report a mysterious pace. The pigeon who never yields has, for once, yielded.',
  P + 'Strava is down. A spokesman blames "a man who keeps asking whether his time has been verified".',
]
const BLEND = [
  P + 'Tourist numbers are up by one suspicious man, pretending to read a menu upside down.',
  P + 'Police describe a suspect as "average height, average beret, average everything". The crowd closed ranks around him.',
]
const FOOD = [
  P + 'A street vendor reports a regular customer who eats while riding. The crêpe has not complained.',
  P + 'Dieticians warn against second lunch, third lunch and "whatever that man is doing near Saint-Michel".',
]
const CHANCE = [
  P + 'Owners of unlocked bikes report a new phenomenon: "a gap of eleven seconds, and then a gap where the bike was".',
  P + 'The Prefecture asks owners to return to their bikes more quickly. Owners ask the bikes to stop leaving.',
]
const STARTLE = [
  P + 'The Brigade Anti-Cycliste has requested ear defenders after "an incident involving a small bell and a large dignity".',
  P + 'An officer was seen standing very still, listening. He later said he was "reconsidering his career in bells".',
]
const RANK1 = [
  P + 'The word "Coursier" is trending in the 10th. Nobody can say who promoted him, least of all him.',
]
const RANK2 = [
  P + 'Café owners in the 6th now serve "the regular price, the real one" to a certain cyclist. The menu was not available to others.',
]
const RANK3 = [
  P + 'A local figure of the neighbourhood has been filmed three hundred times this week, mostly from behind and mostly in a hurry.',
]
const RANK4 = [
  P + 'Paris has a legend. The legend is reported to be "late, and sweating, and delighted". The Brigade asked for an autograph.',
]
const END = [
  P + 'Minister Pax has withdrawn the Bicycle Prohibition Act and announced a city-run pedalo rental on the Seine, "for transparency".',
  P + 'Paris declares a Day of the Bicycle. Cars asked to behave and to look, for once, a little ashamed.',
  P + 'Uncle Gérard\'s shop is now open nine hours a day, a world record for a man who naps.',
  P + 'Experts agree: Paris is a better city on two wheels. Experts have been asked to say that.',
]

/** Bulletins matching what the player has done so far (never empty). */
export function newsLines(s: GtbState): string[] {
  const out = [...ALWAYS]
  if (!done(s, 'story1') || s.done.length < 3) out.push(...EARLY)
  if (done(s, 'story3')) out.push(...S3)
  if (s.stats.bikesStolen >= 5) out.push(...THEFT5)
  if (s.stats.bikesStolen >= 20) out.push(...THEFT20)
  if (s.stats.timesBusted >= 1) out.push(...BUSTED)
  if (s.stats.maxStars >= 4) out.push(...STARS4)
  if (s.collected.length >= 3) out.push(...CROISS)
  if (s.stats.timesExhausted >= 1) out.push(...EXHAUSTED)
  if (done(s, 'story6')) out.push(...S6)
  if (done(s, 'story9')) out.push(...S9)
  const zoe = (s.rel && typeof s.rel.zoe === 'number') ? s.rel.zoe : 0
  const dn = Array.isArray(s.done) ? s.done : []
  if (done(s, 'story2')) out.push(...P2)
  if (done(s, 'story5')) out.push(...R5)
  if (done(s, 'story8')) out.push(...S8)
  if (done(s, 'story9') || done(s, 'story10') || (dn.length >= 9 && zoe >= 20)) out.push(...S9R)
  const f = s.flags || {}
  const num = (k: string): number => (typeof f[k] === 'number' ? (f[k] as number) : 0)
  if (num('n_gigs') >= 3) out.push(...GIGS)
  if (num('max_combo') >= 6) out.push(...COMBO)
  const keys = Object.keys(f)
  if (keys.some((k) => k.startsWith('seg_kom_') && f[k])) out.push(...KOM)
  if (keys.some((k) => k.startsWith('seg_best_'))) out.push(...SEGS)
  if (num('n_blend') >= 1) out.push(...BLEND)
  if (num('n_food') >= 5) out.push(...FOOD)
  if (num('n_chance') >= 3) out.push(...CHANCE)
  if (num('n_startle') >= 5) out.push(...STARTLE)
  const r = s.respect || 0
  if (r >= 20) out.push(...RANK1)
  if (r >= 50) out.push(...RANK2)
  if (r >= 100) out.push(...RANK3)
  if (r >= 200) out.push(...RANK4)
  if (s.flags.game_complete || done(s, 'story10')) out.push(...END)
  return out
}
