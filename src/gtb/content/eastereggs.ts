/** Hidden spots: a toast + ride line once, within EGG_RADIUS m, +€EGG_MONEY. Found ones are state.flags.egg_<id>. */
import type { GtbState, LatLon } from '../api.ts'

export const EGG_RADIUS = 15
export const EGG_MONEY = 50

export interface EggDef {
  id: string
  at: LatLon
  /** toast */
  text: string
  /** an optional JM ride line */
  jm?: string
  unlocked?: (s: GtbState) => boolean
}

export const EGGS: EggDef[] = [
  { id: 'noeggs', at: { lat: 48.8629, lon: 2.3355 }, text: '🪧 "There are no Easter eggs here. Go away."', jm: 'A sign that says there is nothing here. There is definitely something here.' },
  { id: 'mimeflat', at: { lat: 48.8873, lon: 2.3405 }, text: '🎭 Behind a shuttered window, someone practises one word. Over and over. You cannot make it out.', jm: 'He is rehearsing. I should not listen. I am listening.' },
  { id: 'ferme', at: { lat: 48.8638, lon: 2.3600 }, text: '🥖 A bakery: "FERMÉ POUR CAUSE DE FERMETURE."', jm: 'Closed because of closing. Respect.' },
  { id: 'wink', at: { lat: 48.8570, lon: 2.3415 }, text: '🗿 Henri IV, on his horse, winks. The horse does not.', jm: 'It is the heat. It is only the heat.' },
  { id: 'banned', at: { lat: 48.8690, lon: 2.3100 }, text: "🪦 A plaque: 'Here JM was banned from the Tour. Excessive smugness, 2019.'", jm: 'They spelled my name right, at least.' },
  { id: 'passport', at: { lat: 48.8530, lon: 2.3460 }, text: "🛂 A US passport in a puddle. 'Kevin, Ohio'. Photo: Kevin, smiling, upside down.", jm: 'He will be back for it. He is always back.' },
  { id: 'pigeons', at: { lat: 48.8675, lon: 2.3294 }, text: '🐦 A pigeon convention. Agenda: 1. Bread. 2. Bread. 3. Statues.', jm: 'AOB: bicycle bells.' },
  { id: 'scooters', at: { lat: 48.8760, lon: 2.3650 }, text: "🛴 PAX's scooter graveyard. Hundreds of Trottinette.ai units, all in a canal, all subscribed.", jm: 'Rest in pieces.', unlocked: s => s.done.includes('story10') },
  { id: 'monalisa', at: { lat: 48.8600, lon: 2.3330 }, text: "🖼️ A bike rack: 'Reserved for Mona Lisa'. Her bike is gone. She is smiling.", jm: 'She is not locked in. She is fine.' },
  { id: 'locks', at: { lat: 48.8583, lon: 2.3375 }, text: "🔒 The love locks were all cut in 2015. One remains: 'JM + Vélo'. You do not remember writing it.", jm: 'C\'est la vie.' },
  { id: 'pendulum', at: { lat: 48.8466, lon: 2.3450 }, text: '🌍 Foucault\'s pendulum nearby proves the Earth turns. You prove cyclists go in circles.', jm: 'Same energy.' },
  { id: 'eiffelpump', at: { lat: 48.8590, lon: 2.2930 }, text: "🗼 A plaque: 'Eiffel's first design was a bicycle pump. The council said no.'", jm: 'Historians: pump it up.' },
]

/** ids of eggs whose spot (xz via `toXZ`) is within EGG_RADIUS of `me`, unlocked and not yet found */
export function eggsHit(me: { x: number; z: number }, spots: { id: string; x: number; z: number }[], s: GtbState): string[] {
  const out: string[] = []
  for (const sp of spots) {
    if (s.flags[`egg_${sp.id}`]) continue
    const e = EGGS.find(x => x.id === sp.id)
    if (!e || (e.unlocked && !e.unlocked(s))) continue
    if (Math.hypot(me.x - sp.x, me.z - sp.z) <= EGG_RADIUS) out.push(sp.id)
  }
  return out
}
export const eggsFound = (s: GtbState): number => EGGS.filter(e => s.flags[`egg_${e.id}`]).length
