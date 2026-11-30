/**
 * Gérard's tune-ups: bought in his garage, they go with JM onto whatever he rides (his legs, his kit, his secret
 * butter), a speed factor on top of the bike's. A money sink now that gigs, combos and segments pay (2026-11-29).
 */
export interface Upgrade { id: string; name: string; blurb: string; price: number; mul: number }

export const UPGRADES: Upgrade[] = [
  { id: 'up-tyres', name: 'Puncture-Proof Tyres (Mostly)', blurb: 'Gérard swears by them. He also swore by the café.', price: 120, mul: 1.02 },
  { id: 'up-chain', name: 'Chain Lubed with "The Secret"', blurb: 'The secret is butter. Normandy butter. +3%, and pigeons follow you.', price: 260, mul: 1.03 },
  { id: 'up-gears', name: 'Gears from a Belgian Commune', blurb: 'Eleven speeds, all of them called "forward". Smells of porridge.', price: 520, mul: 1.04 },
  { id: 'up-wheels', name: 'Carbon Wheels (Fell off a Team Car)', blurb: 'Light, fast, and legally a grey area. +5%.', price: 950, mul: 1.05 },
]

/** the speed factor from the tune-ups owned */
export const upgradeMul = (items: readonly string[]): number => UPGRADES.reduce((m, u) => (items.includes(u.id) ? m * u.mul : m), 1)
