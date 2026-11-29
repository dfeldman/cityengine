import type { CheatDef } from '../api.ts'

export const CHEATS: CheatDef[] = [
  { code: 'BAGUETTE', blurb: 'Pocket money', apply: c => { c.giveMoney(250); return 'CHEAT ACTIVATED: €250 appears. Do not ask the baker.' } },
  { code: 'LAISSEZMOI', blurb: 'Lose the heat', apply: c => { c.setWanted(0); return 'CHEAT ACTIVATED: The Brigade has a sudden urge for coffee. Wanted level cleared.' } },
  { code: 'ALLSTARS', blurb: 'Five stars', apply: c => { c.setWanted(5); return 'CHEAT ACTIVATED: 5 stars. Why would you.' } },
  { code: 'TOURDEFRANCE', blurb: 'Speed boost', apply: c => { c.boost(1.6, 60); return 'CHEAT ACTIVATED: 1.6x speed for 60 s. Please do not look at the doctor.' } },
  { code: 'GOLDENBOY', blurb: 'Golden Vélib\'', apply: c => { c.setBike('golden-velib'); return 'CHEAT ACTIVATED: A golden bike materialises. Brigitte is furious.' } },
  { code: 'PENNY', blurb: 'Penny-farthing', apply: c => { c.setBike('penny-farthing'); return 'CHEAT ACTIVATED: Welcome to 1880. Mind the cobbles.' } },
  { code: 'RADAR', blurb: 'Croissant radar', apply: c => { c.flags.croissantRadar = true; return 'CHEAT ACTIVATED: Croissant radar online. Smells like victory.' } },
  { code: 'GRAVITY', blurb: 'Gravity', apply: c => { c.boost(1.2, 30); return 'CHEAT ACTIVATED: Gravity mildly reconsidered for 30 s.' } },
  { code: 'JETPACK', blurb: 'Jetpack', apply: () => 'This is a bicycle game.' },
  { code: 'PEDALER', blurb: 'Go go go', apply: c => { c.boost(1.3, 120); return 'CHEAT ACTIVATED: Legs of legend, 120 s. Calves approve.' } },
  { code: 'FROMAGE', blurb: 'Rich quick', apply: c => { c.giveMoney(1000); return 'CHEAT ACTIVATED: €1000. Brigitte sends regards and a bill.' } },
  { code: 'VELIB', blurb: 'Vélib\'', apply: c => { c.setBike('velib'); return 'CHEAT ACTIVATED: One Vélib\', slightly borrowed.' } },
  { code: 'DINGDING', blurb: 'Bell obsession', apply: c => { c.flags.bellMania = true; return 'CHEAT ACTIVATED: Everything is a bell now. Inspecteur Lenteur weeps with pride.' } },
  { code: 'MAMIE', blurb: 'Josette\'s lesson', apply: c => { c.setBike('rusty-peugeot'); c.setWanted(0); return 'CHEAT ACTIVATED: Mamie Josette tuts, hands you a biscuit and a clean slate.' } },
]
