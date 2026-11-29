import type { ShopItem } from '../api.ts'

export const SHOP_ITEMS: ShopItem[] = [
  // Bell-Nation
  { id: 'bell', name: 'Standard Bell', blurb: 'Ding. The law requires one. Inspecteur Lenteur will check.', price: 12, shop: 'bell' },
  { id: 'horn', name: 'Airhorn Horn', blurb: 'For when ding is not enough. Alarms pigeons, tourists and your own ears.', price: 40, shop: 'bell' },
  { id: 'basket', name: 'Wicker Basket', blurb: 'Fits a baguette, a cheese or an entire alibi.', price: 55, shop: 'bell' },
  { id: 'beret', name: 'Beret (Authentic-ish)', blurb: 'Boosts respect. Boosts the smell of garlic, according to the label.', price: 35, shop: 'bell' },
  { id: 'bell-approval', name: 'Bell of Approval 3000', blurb: 'Rings in the key of "well done". Tourists nod, drivers sigh, pigeons salute.', price: 250, shop: 'bell' },
  { id: 'streamers', name: 'Handlebar Streamers', blurb: 'Plastic tassels for a more innocent look. Police pity you, slightly.', price: 18, shop: 'bell' },
  { id: 'sunglasses', name: 'Mirror Shades', blurb: 'You cannot see anything, but you look unstoppable.', price: 60, shop: 'bell' },
  { id: 'marseillaise-bell', name: 'Bell That Plays La Marseillaise', blurb: 'Patriotic, loud, and extremely hard to ring discreetly.', price: 90, shop: 'bell' },
  { id: 'lycra-lux', name: 'Lycra Lux Skinsuit', blurb: 'Aerodynamic to the point of indecency. Nobody looks you in the eye.', price: 180, shop: 'bell' },
  // Docteur Dopage
  { id: 'espresso', name: 'Espresso Shot (Legal-ish)', blurb: 'A short, strong boost. Not a medical product. Doc has said so three times.', price: 8, shop: 'doc' },
  { id: 'energy-croissant', name: 'Energy Croissant', blurb: 'Butter plus mystery. May contain nuts, wings, or pastry-grade ambition.', price: 15, shop: 'doc' },
  { id: 'doc-smoothie', name: 'Green Smoothie, Do Not Ask', blurb: 'Tastes like a lawn. Side effects include confidence and the word "synergy".', price: 30, shop: 'doc' },
  { id: 'doc-gel', name: 'Mystery Energy Gel', blurb: 'Label is in Latin. Doc claims this is "just honey, mostly".', price: 25, shop: 'doc' },
  { id: 'doc-cheese-shot', name: 'Fromage Recovery Shot', blurb: 'Brigitte-approved. Slightly cheesy, entirely smelly, mildly effective.', price: 45, shop: 'doc' },
  // Repeindre & Rouler
  { id: 'respray-red', name: 'Respray: Flame Red', blurb: 'Nobody will recognise your bike. Except everyone, because it is flame red.', price: 80, shop: 'paint' },
  { id: 'respray-mat', name: 'Respray: Matte Black "Anonymous"', blurb: 'Looks like every other bike. Cops give up in despair.', price: 120, shop: 'paint' },
  { id: 'respray-pastel', name: 'Respray: Pastel Pink', blurb: 'Police never suspect pastel. Statistics, probably.', price: 90, shop: 'paint' },
  { id: 'new-plates', name: 'New Frame Number (Totally Legit)', blurb: 'Filed down by a man named Guy. Lose one star of heat, no questions.', price: 200, shop: 'paint' },
]
