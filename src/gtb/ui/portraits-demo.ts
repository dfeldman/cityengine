import { portraitSvg, PORTRAIT_IDS, type Mood } from './portraits.ts'

// ?mood=happy → one wrapping grid of that mood at 2× size; default → a row of every mood per character
const moods: Mood[] = ['neutral', 'happy', 'sad', 'angry', 'smug']
const out = document.getElementById('out')!
const only = new URLSearchParams(location.search).get('mood') as Mood | null
if (only) {
  out.className = 'row'; out.style.flexWrap = 'wrap'
  out.innerHTML = PORTRAIT_IDS.map(id => `<div class="p" style="width:240px;height:288px" title="${id}">${portraitSvg(id, only)}</div>`).join('')
} else {
  for (const id of PORTRAIT_IDS) {
    const row = document.createElement('div'); row.className = 'row'
    row.innerHTML = `<b>${id}</b>` + moods.map(m => `<div class="p" title="${m}">${portraitSvg(id, m)}</div>`).join('')
    out.appendChild(row)
  }
}
