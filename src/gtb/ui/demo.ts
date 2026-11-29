import { createUi } from './index.ts'
import type { SpeakerLook } from '../api.ts'

const ui = createUi()
const g: SpeakerLook = { name: 'Tonton Gérard', colour: '#f2a33a', emoji: '🧔' }
const z: SpeakerLook = { name: 'Zoé', colour: '#4ad0c0', emoji: '🚲' }
let t = 95
ui.hud({ money: 1250, stars: 3, respect: 42, objective: 'Get to {Gérard\'s shop}.', timer: t, counter: '3/5 croissants', completion: 12, radio: '📻 Radio Baguette 92.4 — Il fait beau, roulez sur la piste cyclable !' })
setInterval(() => { t = t > 0 ? t - 1 : 95; ui.hud({ money: 1250, stars: 3, respect: 42, objective: 'Get to {Gérard\'s shop}.', timer: t, counter: '3/5 croissants', completion: 12, radio: '📻 Radio Baguette 92.4 — Il fait beau, roulez sur la piste cyclable !' }) }, 1000)
const contacts = [{ id: 'gerard', name: 'Tonton Gérard', emoji: '🧔', colour: '#f2a33a' }, { id: 'zoe', name: 'Zoé', emoji: '🚲', colour: '#4ad0c0' }]
const texts = [{ from: 'gerard', text: 'Viens au garage, j\'ai un vélo pour toi.', at: 2 }, { from: 'zoe', text: 'Critical Mass vendredi !', at: 5, read: true }]
const phoneOpts = { contacts, texts, onCall: (id: string) => ui.toast('Calling ' + id), onCheat: (c: string) => c === 'BAGUETTE' ? 'CHEAT ACTIVATED' : 'Nope', onStats: () => { void ui.stats('Stats', [['Bikes stolen', '3'], ['Metres', '12040']]) } }
const btns: [string, () => void][] = [
  ['block', () => { void ui.line({ who: g, text: 'Alors, petit, tu veux gagner des euros ? Il y a un vélo mal garé près du Louvre.', choices: ['Oui, Tonton', 'Non merci', 'Combien ?'] }).then(n => ui.toast('choice ' + n)) }],
  ['ride', () => { void ui.line({ who: z, text: 'Derrière toi, la Brigade Anti-Cycliste !', mode: 'ride' }) }],
  ['passed', () => { void ui.splash('passed', 'MISSION PASSED', 'RESPECT +50') }],
  ['failed', () => { void ui.splash('failed', 'MISSION FAILED', 'Too slow!') }],
  ['busted', () => { void ui.splash('busted', 'VERBALISÉ', 'Amende €50') }],
  ['wasted', () => { void ui.splash('exhausted', 'ÉPUISÉ') }],
  ['title', () => { void ui.splash('title', 'Chapitre 1: Le Vélo Rouge') }],
  ['menu', () => { void ui.menu('Chez Gérard', [{ label: 'Bell', detail: 'Ding ding', price: 20 }, { label: 'Beret', price: 45 }, { label: 'Gold chain', price: 9999, disabled: true }], 'Cash only') }],
  ['phone', () => ui.phone(phoneOpts)],
  ['toast', () => ui.toast('📱 New text from Tonton Gérard')],
]
const bar = document.getElementById('bar')!
for (const [n, f] of btns) { const b = document.createElement('button'); b.textContent = n; b.onclick = f; bar.appendChild(b) }
addEventListener('keydown', e => { if (e.code === 'Tab') { e.preventDefault(); ui.phoneOpen() ? ui.closePhone() : btns.find(b => b[0] === 'phone')![1](); return } if (ui.key(e)) e.preventDefault() })
;(window as unknown as { ui: unknown }).ui = ui
