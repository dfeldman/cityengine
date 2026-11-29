/**
 * Purchasable properties (Vice City's real estate, parodied with Paris prices). The blurb quotes the "real" price;
 * the game charges `price`, which mission money can reach. Each owned property is a safehouse (core/estate.ts).
 */
import type { GtbState, LatLon } from '../api.ts'

export interface PropertyDef {
  id: string
  name: string
  emoji: string
  at: LatLon
  /** what the player pays (€) */
  price: number
  /** € per INCOME_PERIOD_S of play */
  income: number
  /** the parody listing, with the "real" Paris price */
  blurb: string
  /** the text after the first accrual: "Your crêpe stand made €60. Probably." */
  payText: string
  /** shown when locked */
  lockedText?: string
  unlocked?: (s: GtbState) => boolean
  /** extra effect on purchase (Gérard cries) */
  onBuy?: (s: GtbState) => string | void
}

export const INCOME_PERIOD_S = 300
/** unattended income stops piling up after this many periods */
export const INCOME_CAP_PERIODS = 12

export const PROPERTIES: PropertyDef[] = [
  { id: 'bouquiniste', name: 'Bouquiniste box, Quai de Conti', emoji: '📚', at: { lat: 48.8574, lon: 2.3395 }, price: 800, income: 25,
    blurb: 'A green box on the quai. Sells postcards of itself. Listed at €48,000 "for the location".', payText: 'Your bouquiniste box made €25. Two postcards and a pity purchase.' },
  { id: 'velibdock', name: "Vélib' dock (just the dock)", emoji: '🅿️', at: { lat: 48.8602, lon: 2.3482 }, price: 1500, income: 35,
    blurb: "One dock. No bike, no station, no questions. Listed at €120,000 as 'a mobility asset'.", payText: "Your Vélib' dock made €35. Someone parked a scooter in it. You did not complain." },
  { id: 'chambre', name: 'Chambre de bonne, 9 m²', emoji: '🛏️', at: { lat: 48.8845, lon: 2.3335 }, price: 2500, income: 60,
    blurb: '6th floor, no lift, shared toilet on the 5th. The view is of another chambre de bonne. Listed at €95,000.', payText: 'Your chambre de bonne made €60 from a student who "loves the character". He has not left the bed.' },
  { id: 'crepes', name: 'Failing crêpe stand, Trocadéro', emoji: '🥞', at: { lat: 48.8618, lon: 2.2890 }, price: 3500, income: 80,
    blurb: 'Sells to tourists who are looking at the tower, not the menu. Listed at €210,000 "with the tower".', payText: 'Your crêpe stand made €80. Probably.' },
  { id: 'gerard', name: "Gérard's shop (pay off his debt)", emoji: '🔧', at: { lat: 48.8576, lon: 2.3606 }, price: 5000, income: 15,
    blurb: "Clear Gérard's debt to Brigitte. Income goes to Gérard, who cries on the phone. You keep a sliver, out of spite.",
    lockedText: 'Brigitte has not yet named her price. Finish "The Cheese Run" first.', unlocked: s => s.done.includes('story3'),
    onBuy: s => { s.rel.gerard = Math.min(100, (s.rel.gerard ?? 0) + 30); return 'Gérard sobs with joy. He will owe you for the rest of his life.' },
    payText: "Gérard's shop made €15 for you, €400 for Gérard. He cried a little." },
  { id: 'peniche', name: 'Péniche, Canal Saint-Martin', emoji: '🛥️', at: { lat: 48.8672, lon: 2.3652 }, price: 7000, income: 150,
    blurb: "A barge with a leak and a view of hipsters. Listed at €480,000, 'water included, unfortunately'.", payText: 'Your péniche made €150 from a pop-up natural-wine bar that opens on Tuesdays only.' },
  { id: 'defense', name: 'Rooftop, La Défense', emoji: '🏙️', at: { lat: 48.8905, lon: 2.2390 }, price: 12000, income: 300,
    blurb: 'A rooftop with a heliport nobody has used. Income is paid in "equity". Listed at €3,200,000.', payText: 'Your rooftop made €300. The accountant says it is "unrealised", but he gave you the cash anyway.' },
]

export const propOwned = (s: GtbState, id: string): boolean => !!s.flags[`prop_${id}`]
export const propCash = (s: GtbState, id: string): number => Number(s.flags[`propcash_${id}`]) || 0
