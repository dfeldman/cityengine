/**
 * Street food (core/ambient.ts 'vendor'): a stand turns up near the rider, L while slow to buy. Food refills couch
 * mode's energy bar (owner, 2026-11-29: "we could also allow buying food or items"; and ÉPUISÉ came too easily), some
 * of it with a short speed boost. Prices in €, energy as a fraction of the bar.
 */
export interface FoodItem {
  name: string
  price: number
  /** fraction of the energy bar it gives back, 0–1 */
  energy: number
  boost?: { factor: number; seconds: number }
  /** what happens when you eat it (a toast) */
  line: string
}
export interface Vendor {
  id: string
  name: string
  colour: string
  emoji: string
  /** what its stall's table shows (render/market-stalls.ts trades) */
  stall?: 'produce' | 'flowers' | 'cheese' | 'bread' | 'fish'
  /** the toast when it turns up */
  spotted: string
  /** the vendor's opener, in the menu */
  greet: string
  items: FoodItem[]
}

export const VENDORS: Vendor[] = [
  {
    id: 'crepes', name: 'Crêpe stand', colour: '#f2a541', emoji: '🥞', stall: 'bread',
    spotted: '🥞 A crêpe stand ahead. The smell reaches you before the GPS does.',
    greet: 'Bonjour! Sucre, Nutella, or the complète for a man with somewhere to be?',
    items: [
      { name: 'Crêpe au sucre', price: 4, energy: 0.35, line: 'Butter, sugar, lemon. Your legs file a thank-you note.' },
      { name: 'Crêpe Nutella-banane', price: 7, energy: 0.6, line: 'Half of it is on your jersey. The other half is rocket fuel.' },
      { name: 'Galette complète', price: 10, energy: 0.9, line: 'Ham, egg, cheese, buckwheat. A Breton grandmother nods somewhere.' },
    ],
  },
  {
    id: 'boulangerie', name: 'Boulangerie window', colour: '#d9a35b', emoji: '🥐', stall: 'bread',
    spotted: '🥐 A boulangerie with its window open. There is a queue. The queue is worth it.',
    greet: 'Monsieur. We have croissants, we have pain au chocolat, we do not have patience.',
    items: [
      { name: 'Croissant', price: 2, energy: 0.25, line: 'Flakes everywhere. Pigeons begin to follow you.' },
      { name: 'Pain au chocolat', price: 3, energy: 0.35, line: 'Do NOT call it a chocolatine. She is watching.' },
      { name: 'Jambon-beurre', price: 6, energy: 0.7, line: 'A baguette, butter, ham. Nothing else. Perfection is subtraction.' },
    ],
  },
  {
    id: 'cafe', name: 'Café terrace', colour: '#8b5a2b', emoji: '☕', stall: 'bread',
    spotted: '☕ A café terrace on the corner. A waiter is ignoring everyone with real skill.',
    greet: '…Oui? *sighs in a way that has its own appellation contrôlée*',
    items: [
      { name: 'Un express', price: 2, energy: 0.1, boost: { factor: 1.08, seconds: 30 }, line: 'Tiny. Bitter. Your eyelids are now at 120 rpm.' },
      { name: 'Café crème + tartine', price: 6, energy: 0.45, line: 'Bread, butter, jam, dunked. The waiter almost smiles.' },
      { name: 'Croque-monsieur', price: 11, energy: 0.85, line: 'Molten. Dangerous. Worth the burnt palate.' },
    ],
  },
  {
    id: 'glace', name: 'Ice-cream cart', colour: '#f7a8c4', emoji: '🍦', stall: 'produce',
    spotted: '🍦 An ice-cream cart. In any weather. This is Paris.',
    greet: 'Une boule, deux boules? Deux. Trust me. Deux.',
    items: [
      { name: 'Une boule (framboise)', price: 3, energy: 0.2, line: 'Brain freeze at 25 km/h. Character-building.' },
      { name: 'Deux boules, chocolat-caramel', price: 5, energy: 0.4, boost: { factor: 1.05, seconds: 20 }, line: 'Sugar rush detected. Your bell rings by itself.' },
    ],
  },
  {
    id: 'fruits', name: 'Market fruit stall', colour: '#5fb85a', emoji: '🍑', stall: 'produce',
    spotted: '🍑 A market stall shouting prices at the street. Fruit, honestly priced, aggressively sold.',
    greet: 'Allez allez! Les pêches! Les abricots! Pour le cycliste, un prix de cycliste!',
    items: [
      { name: 'A bag of apricots', price: 3, energy: 0.3, line: 'Healthy. Gérard would be suspicious of you.' },
      { name: 'Banana + a fistful of dates', price: 4, energy: 0.5, line: 'Actual sports nutrition. Doc Dopage would be furious.' },
    ],
  },
  {
    id: 'falafel', name: 'Falafel window', colour: '#e0c060', emoji: '🧆', stall: 'produce',
    spotted: '🧆 A falafel window with a queue round the block. The queue moves fast. So will you, after.',
    greet: 'Spécial? Everything? Extra sauce? Of course extra sauce.',
    items: [
      { name: 'Falafel spécial', price: 8, energy: 0.8, line: 'Aubergine, falafel, tahini, a structural miracle in pita. You are reborn.' },
      { name: 'Lemonade, mint', price: 3, energy: 0.15, boost: { factor: 1.05, seconds: 25 }, line: 'Cold. Sharp. Your calves wake up shouting.' },
    ],
  },
]
