/** Parody achievements, checked from state every ~2 s by the engine. Earned ids are recorded as flags `ach_<id>`. */
import type { GtbState } from '../api.ts'

export interface Achievement { id: string; name: string; blurb: string; test(s: GtbState): boolean }

const done = (s: GtbState, id: string): boolean => s.done.includes(id)
const flag = (s: GtbState, k: string): boolean => !!s.flags[k]
const owns = (s: GtbState, bike: string): boolean => s.bike === bike || s.garage.includes(bike)

export const ACHIEVEMENTS: Achievement[] = [
  { id: 'gtb', name: 'Grand Theft Bicycle', blurb: 'Steal your first bike.', test: s => s.stats.bikesStolen >= 1 },
  { id: 'serial', name: 'Serial Pédaleur', blurb: 'Steal 10 bikes.', test: s => s.stats.bikesStolen >= 10 },
  { id: 'ring', name: 'Organised Crime Ring (of Bells)', blurb: 'Steal 30 bikes.', test: s => s.stats.bikesStolen >= 30 },
  { id: 'kleptochic', name: 'Kleptomaniac Chic', blurb: 'Steal a Pinarellooo Carbonissimo. The dentist is crying.', test: s => owns(s, 'carbon-pinarellooo') },
  { id: 'verbalise', name: 'Verbalisé', blurb: 'Get busted. Politely.', test: s => s.stats.timesBusted >= 1 },
  { id: 'repeat', name: 'Repeat Offender', blurb: 'Get busted 5 times.', test: s => s.stats.timesBusted >= 5 },
  { id: 'regular', name: 'Regular at the Commissariat', blurb: 'Get busted 15 times. They know your coffee order.', test: s => s.stats.timesBusted >= 15 },
  { id: 'story1', name: 'Welcome Back, Neveu', blurb: 'Pass your first mission.', test: s => done(s, 'story1') },
  { id: 'fromage', name: 'Fromage Fatale', blurb: 'Deliver the cheese. Do not ask which.', test: s => done(s, 'story3') },
  { id: 'half', name: 'Halfway to Legend', blurb: 'Pass the fifth story mission.', test: s => done(s, 'story5') },
  { id: 'prohib', name: 'Enemy of the Republic (Cycling Division)', blurb: 'Pass the sixth story mission.', test: s => done(s, 'story6') },
  { id: 'critical', name: 'Critical Mass', blurb: 'Pass the ninth story mission.', test: s => done(s, 'story9') },
  { id: 'finish', name: '99%', blurb: 'Finish the story. The last 1% is croissants.', test: s => done(s, 'story10') || flag(s, 'game_complete') },
  { id: 'stars5', name: 'Five Star General', blurb: 'Reach five wanted stars.', test: s => s.stats.maxStars >= 5 },
  { id: 'stars3', name: 'Mildly Notorious', blurb: 'Reach three wanted stars.', test: s => s.stats.maxStars >= 3 },
  { id: 'croiss10', name: 'Croissant Connoisseur', blurb: 'Find 10 golden croissants.', test: s => s.collected.length >= 10 },
  { id: 'croiss25', name: 'Pâtissier Privé', blurb: 'Find 25 golden croissants.', test: s => s.collected.length >= 25 },
  { id: 'croiss50', name: 'Butter Fingers', blurb: 'Find 50 golden croissants.', test: s => s.collected.length >= 50 },
  { id: 'nolend', name: 'Never Lent Gérard Money', blurb: 'Pass the fifth story mission without lending Tonton twenty euros.', test: s => done(s, 'story5') && !flag(s, 'gerard_lent_money') },
  { id: 'lender', name: 'Family Bank', blurb: 'Lend Gérard twenty euros. He will remember it fondly.', test: s => flag(s, 'gerard_lent_money') },
  { id: 'forgiver', name: 'Debt Forgiveness Programme', blurb: 'Tell Gérard to keep the twenty euros.', test: s => flag(s, 'gerard_forgiven') },
  { id: 'cheater', name: 'Cheater', blurb: 'Use a cheat code. Your mother is disappointed.', test: s => s.stats.cheatsUsed >= 1 },
  { id: 'epuise', name: 'ÉPUISÉ', blurb: 'Run out of energy. Collapse gracefully.', test: s => s.stats.timesExhausted >= 1 },
  { id: 'marathon', name: 'Marathon Man', blurb: 'Ride 42.195 km.', test: s => s.stats.metres >= 42195 },
  { id: 'tour', name: 'Tour de Ville', blurb: 'Ride 100 km.', test: s => s.stats.metres >= 100000 },
  { id: 'ding', name: 'Ding Ding Ding', blurb: 'Ring your bell 100 times.', test: s => s.stats.bellsRung >= 100 },
  { id: 'richesse', name: 'Petit Capitaliste', blurb: 'Earn €1000 in total.', test: s => s.stats.moneyEarned >= 1000 },
  { id: 'flop', name: 'Failure Is Also Cycling', blurb: 'Fail 5 missions.', test: s => s.stats.missionsFailed >= 5 },
  { id: 'garage', name: 'Garage Sale', blurb: 'Keep 5 bikes in Gérard\'s garage.', test: s => s.garage.length >= 5 },
]

/** Newly earned ids (also recorded as flags `ach_<id>`). */
export function checkAchievements(s: GtbState): string[] {
  const out: string[] = []
  for (const a of ACHIEVEMENTS) {
    if (s.flags[`ach_${a.id}`]) continue
    let ok = false
    try { ok = a.test(s) } catch { ok = false }
    if (ok) { s.flags[`ach_${a.id}`] = true; out.push(a.id) }
  }
  return out
}
