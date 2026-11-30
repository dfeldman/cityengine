/**
 * STREET CRED: respect was a number nothing read. Now it climbs a ladder of titles, each with a perk the rest of the
 * game asks for (gigs pay more, food is cheaper, combos pay more, the bell scares the Brigade longer). Pure.
 */
export interface Rank {
  at: number
  title: string
  perk: string
}

export const RANKS: readonly Rank[] = [
  { at: 0, title: 'Touriste', perk: '' },
  { at: 25, title: 'Coursier', perk: 'Street gigs pay 25% more: word gets around.' },
  { at: 70, title: 'Habitué', perk: "Street food 30% off: 'for you, the regular price. The real one.'" },
  { at: 140, title: 'Figure du Quartier', perk: 'Style combos pay 25% more: people film you now.' },
  { at: 260, title: 'Légende de Paris', perk: 'Your bell stops the Brigade twice as long: they ask for autographs.' },
]

export const RANK_PERK = { gigPay: 1.25, foodPrice: 0.7, stylePay: 1.25, bellStun: 2 }

/** index into RANKS for this much respect */
export function rankIndex(respect: number): number {
  let i = 0
  for (let k = 0; k < RANKS.length; k++) if (respect >= RANKS[k].at) i = k
  return i
}
export const rankOf = (respect: number): Rank => RANKS[rankIndex(respect)]

/** the perks in force at this respect */
export function perks(respect: number): { gigPay: number; foodPrice: number; stylePay: number; bellStun: number } {
  const i = rankIndex(respect)
  return {
    gigPay: i >= 1 ? RANK_PERK.gigPay : 1,
    foodPrice: i >= 2 ? RANK_PERK.foodPrice : 1,
    stylePay: i >= 3 ? RANK_PERK.stylePay : 1,
    bellStun: i >= 4 ? RANK_PERK.bellStun : 1,
  }
}
