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
  if (s.flags.game_complete || done(s, 'story10')) out.push(...END)
  return out
}
