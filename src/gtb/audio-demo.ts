import { createAudio, type GtbAudio } from './audio'

const au = createAudio()
const ui = document.getElementById('ui')!
const row = (title: string, items: [string, () => void][]) => {
  const d = document.createElement('div'); d.append(title + ': ')
  for (const [l, f] of items) { const b = document.createElement('button'); b.textContent = l; b.onclick = f; d.append(b) }
  ui.append(d)
}
row('jingles', (['passed', 'failed', 'busted', 'exhausted', 'title'] as const).map(k => [k, () => au.jingle(k)]))
const ones: (keyof GtbAudio)[] = ['ring', 'textPing', 'bell', 'horn', 'coin', 'croissant', 'steal']
row('sfx', ones.map(k => [k, () => (au[k] as () => void)()]))
row('siren', [['on', () => au.siren(true)], ['off', () => au.siren(false)]])
row('radio', [...['baguette', 'accordeon', 'mime', 'talkvelo', 'trottinette', 'classique', 'kohio', 'unknown-x'].map(s => [s, () => au.radio(s)] as [string, () => void]), ['stop', () => au.radio(null)]])
row('master', [['mute', () => au.muted(true)], ['unmute', () => au.muted(false)], ['vol 0.3', () => au.volume(0.3)], ['vol 1', () => au.volume(1)]])

row('score', [...(['love', 'zoe', 'heist', 'heartbreak', 'chase', 'finale'] as const).map(c => [c, () => au.score(c)] as [string, () => void]), ['off', () => au.score(null)]])
