/**
 * GTB title screen, controls sheet and credits roll. Pure DOM/CSS, no images.
 * showTitle() resolves with the player's choice; overlayKey() is offered every keydown by the engine first and
 * swallows everything while an overlay is open (and opens Controls on H / F1 in game).
 */
import type { GtbWorld } from '../api.ts'
import { LOADING_TIPS } from '../content/flavour.ts'
import { SAVE_KEY } from '../core/state.ts'

// tunables
const TIP_MS = 5500
const CREDITS_PX_PER_S = 48
const SKIP_FLAG = 'gtb.skipTitle'
const FONT = `"Pricedown", "Impact", "Haettenschweiler", "Arial Narrow Bold", "Arial Black", sans-serif`
const SANS = 'Arial,Helvetica,sans-serif'
const LEGAL = 'No pedestrians were harmed. Several baguettes were. Rated V for Vélo. Any resemblance to a certain open-world crime series is a coincidence and a tribute and a lawsuit waiting to happen.'

export const CONTROLS: [string, string][] = [
  ['↑ / ↓', 'Pedal harder / ease off (effort)'],
  ['← / →', 'Steer'],
  ['↓ (stuck)', 'Behind a standing car: back up (↑ to go again); hold ← / → to edge round it'],
  ['K', 'Bell: an officer alongside stops to inspect it'],
  ['Q', 'Get off / on the bike'],
  ['L', 'Interact: talk, steal a bike, shop, start a mission'],
  ['Tab', 'Phone (contacts, texts, cheats)'],
  [', / .', 'Radio: previous / next station'],
  ['`', 'Cheats (via the phone)'],
  ['1 – 4', 'Pick a dialogue choice'],
  ['Space / Enter', 'Advance dialogue'],
  ['M', 'Map'],
  ['H / F1', 'This sheet'],
  ['?gtbreset=1', 'URL param: wipe the save and start over'],
  ['?gtbdone=id,id', 'URL param: mark missions done'],
]

const CREDITS: [string, string][] = [
  ['Directed by', 'Le Mime'],
  ['Written by', 'A committee of pigeons'],
  ['Starring', 'Jean-Michel "JM" Pédale as himself, regrettably'],
  ['Catering', 'Tonton Gérard\'s boulangerie (unpaid)'],
  ['Cheese Consultant', 'Madame Brigitte Fromage (do not ask)'],
  ['Traffic Code Poetry', 'Inspecteur Hugo Lenteur'],
  ['Stunt Coordination', 'Mamie Josette (82)'],
  ['Segment Legends', 'Pépé Chaingang, Mireille Dérailleur, Le Petit Pantani'],
  ['Food Critic (unpaid)', 'Le Petit Gourmand'],
  ['Bell Acoustics', 'The Brigade Anti-Cycliste (involuntarily)'],
  ['Small Dog', 'Himself'],
  ['Navigation', 'Kevin from Ohio (lost)'],
  ['Pharmacy', 'Docteur Dopage; disclaimers by Docteur Dopage'],
  ['Disruption Synergy', 'Pierre-Alexandre de Valmont, against his will'],
  ['Fastest Courier', 'Zoé "La Fourche" (ok boomer-on-a-bike)'],
  ['Bell Department', 'Ding ding ding ding'],
  ['Special Thanks', 'The 14 Vélib\' docks that were harmed in the making'],
  ['', 'No Segways were harmed.'],
  ['', 'Several were mildly inconvenienced.'],
  ['', 'No pedestrians were harmed. Several baguettes were.'],
  ['', 'The 100% completion bar is unreachable by design.'],
  ['', 'C\'est la vie.'],
]

const CSS = `
#gtb-title{position:fixed;inset:0;z-index:60;font-family:${FONT};color:#fff;user-select:none;display:flex;flex-direction:column;align-items:center;justify-content:center;
 background:radial-gradient(ellipse at 50% 40%,rgba(0,0,0,.55),rgba(0,0,0,.92));animation:gtbTfade .8s ease-out}
@keyframes gtbTfade{from{opacity:0}}
#gtb-title.over{background:rgba(0,0,0,.82)}
body:has(#gtb-title:not(.over)) #gtb-ui .gtb-hud{visibility:hidden}
#gtb-title *{box-sizing:border-box}
.gtbt-logo{display:flex;flex-direction:column;align-items:center;line-height:.82;transform:rotate(-3deg);margin-bottom:6px}
.gtbt-w{font-size:min(15vh,17vw);letter-spacing:2px;-webkit-text-stroke:min(1.6vh,10px) #000;paint-order:stroke fill;text-shadow:5px 7px 0 #000;font-weight:normal;text-transform:uppercase}
.gtbt-w.y{color:#ffd21f}.gtbt-w.w{color:#fff}.gtbt-w.s{font-size:min(19vh,21vw)}
.gtbt-paris{margin-top:min(2.4vh,18px);font:900 min(5vh,40px) "Stencil","Impact",${SANS};letter-spacing:.7em;padding-left:.7em;color:#e8e8e8;text-shadow:0 0 0 #000;border-top:4px dashed #ffd21f;border-bottom:4px dashed #ffd21f;padding-top:2px;padding-bottom:2px}
.gtbt-menu{margin-top:min(3.5vh,28px);display:flex;flex-direction:column;gap:4px;min-width:min(340px,80vw)}
.gtbt-item{font-size:min(4.4vh,32px);letter-spacing:2px;padding:3px 18px;cursor:pointer;color:#ccc;-webkit-text-stroke:4px #000;paint-order:stroke fill;text-shadow:2px 3px 0 #000;text-align:center;border:2px solid transparent;border-radius:6px}
.gtbt-item.sel{color:#ffd21f;background:rgba(255,210,31,.12);border-color:#ffd21f}
.gtbt-item.off{opacity:.35;cursor:default}
.gtbt-tip{margin-top:min(3vh,24px);height:2.6em;max-width:min(680px,88vw);text-align:center;font:italic 700 15px/1.3 ${SANS};color:#ffd96a;text-shadow:1px 1px 0 #000;transition:opacity .5s}
.gtbt-legal{position:absolute;bottom:10px;left:0;right:0;text-align:center;font:11px/1.3 ${SANS};color:#888;padding:0 5vw}
.gtbt-hint{position:absolute;bottom:42px;left:0;right:0;text-align:center;font:12px ${SANS};color:#777}
.gtbt-sheet{background:#111118;border:3px solid #ffd21f;border-radius:14px;padding:16px 24px;max-width:94vw;max-height:84vh;overflow:auto;box-shadow:0 10px 50px #000}
.gtbt-sheet h2{margin:0 0 10px;font-size:34px;font-weight:normal;color:#ffd21f;-webkit-text-stroke:4px #000;paint-order:stroke fill;letter-spacing:1px}
.gtbt-row{display:flex;gap:22px;padding:5px 0;font:700 16px ${SANS};border-bottom:1px solid rgba(255,255,255,.08)}
.gtbt-row b{flex:none;width:150px;color:#ffd21f;font-family:ui-monospace,Menlo,monospace}
.gtbt-foot{margin-top:12px;font:12px ${SANS};color:#888;text-align:center;cursor:pointer}
.gtbt-roll{position:absolute;inset:0;overflow:hidden;cursor:pointer;-webkit-mask-image:linear-gradient(transparent,#000 12%,#000 85%,transparent)}
.gtbt-roll>div{position:absolute;left:0;right:0;top:100%;text-align:center;animation:gtbRoll var(--dur,40s) linear forwards}
@keyframes gtbRoll{to{transform:translateY(calc(-100% - 100vh))}}
.gtbt-cr{margin:0 0 26px}.gtbt-cr small{display:block;font:700 13px ${SANS};letter-spacing:3px;color:#ffd21f;text-transform:uppercase}
.gtbt-cr span{font-size:30px;-webkit-text-stroke:4px #000;paint-order:stroke fill;letter-spacing:1px}
`

interface Overlay { key(e: KeyboardEvent): boolean; close(): void }
let active: Overlay | null = null
let world: Pick<GtbWorld, 'hold'> | null = null

function el<K extends keyof HTMLElementTagNameMap>(tag: K, cls?: string, text?: string): HTMLElementTagNameMap[K] {
  const e = document.createElement(tag)
  if (cls) e.className = cls
  if (text != null) e.textContent = text
  return e
}
function ensureCss(): void {
  if (document.getElementById('gtb-title-css')) return
  const s = document.createElement('style'); s.id = 'gtb-title-css'; s.textContent = CSS; document.head.appendChild(s)
}

type Mode = 'menu' | 'confirm' | 'controls' | 'credits'
interface Item { label: string; off?: boolean; run(): void }

/** one overlay host: a menu plus sub-views (confirm / controls / credits). `over` = in-game controls sheet only. */
function open(opts: { hasSave: boolean; over?: boolean; startMode?: Mode; onChoice?: (c: 'continue' | 'new') => void; onClose?: () => void }): Overlay {
  ensureCss()
  const root = el('div'); root.id = 'gtb-title'
  if (opts.over) root.classList.add('over')
  document.body.appendChild(root)
  world?.hold(true)
  let mode: Mode = opts.startMode ?? 'menu'
  let sel = 0
  let tipI = Math.floor(Math.random() * LOADING_TIPS.length)
  let tipTimer = 0
  let tipEl: HTMLElement | null = null
  let items: Item[] = []

  const close = (): void => {
    clearInterval(tipTimer); root.remove()
    if (active === ov) active = null
    world?.hold(false)
    opts.onClose?.()
  }
  const back = (): void => { if (opts.over) close(); else { mode = 'menu'; sel = 0; render() } }
  const choose = (c: 'continue' | 'new'): void => { opts.onChoice?.(c); close() }
  const newGame = (): void => {
    if (!opts.hasSave) return choose('new')
    try { localStorage.removeItem(SAVE_KEY); sessionStorage.setItem(SKIP_FLAG, '1') } catch { /* ignore */ }
    const u = new URL(location.href); u.searchParams.set('gtbreset', '1')
    location.href = u.toString()   // reload: loadState sees gtbreset and starts clean
  }

  function menuItems(): Item[] {
    if (mode === 'confirm') return [
      { label: 'No, keep my save', run: back },
      { label: 'Yes, erase everything', run: newGame },
    ]
    return [
      { label: 'Continue', off: !opts.hasSave, run: () => choose('continue') },
      { label: 'New Game', run: () => { if (opts.hasSave) { mode = 'confirm'; sel = 0; render() } else newGame() } },
      { label: 'Controls', run: () => { mode = 'controls'; render() } },
      { label: 'Credits', run: () => { mode = 'credits'; render() } },
    ]
  }

  function render(): void {
    clearInterval(tipTimer); root.textContent = ''; tipEl = null
    if (mode === 'controls') {
      const sheet = el('div', 'gtbt-sheet'); sheet.appendChild(el('h2', undefined, 'CONTROLS'))
      for (const [k, d] of CONTROLS) { const r = el('div', 'gtbt-row'); r.append(el('b', undefined, k), el('span', undefined, d)); sheet.appendChild(r) }
      const f = el('div', 'gtbt-foot', 'Esc / Enter / H to close'); f.onclick = back
      sheet.appendChild(f); root.appendChild(sheet); return
    }
    if (mode === 'credits') {
      const roll = el('div', 'gtbt-roll'); const col = el('div')
      col.style.setProperty('--dur', `${Math.round((CREDITS.length * 90 + window.innerHeight) / CREDITS_PX_PER_S)}s`)
      const head = el('div', 'gtbt-cr'); head.innerHTML = '<span style="font-size:52px;color:#ffd21f">GRAND THEFT BICYCLE</span>'; col.appendChild(head)
      for (const [role, who] of CREDITS) { const c = el('div', 'gtbt-cr'); if (role) c.appendChild(el('small', undefined, role)); c.appendChild(el('span', undefined, who)); col.appendChild(c) }
      col.addEventListener('animationend', back)
      roll.appendChild(col); roll.onclick = back; root.appendChild(roll)
      root.appendChild(Object.assign(el('div', 'gtbt-hint', 'Esc / Enter to skip'), { style: 'z-index:2' })); return
    }
    if (!opts.over) {
      const logo = el('div', 'gtbt-logo')
      ;[['GRAND', 'y'], ['THEFT', 'w'], ['BICYCLE', 'y s']].forEach(([t, c]) => logo.appendChild(el('div', `gtbt-w ${c}`, t)))
      root.append(logo, el('div', 'gtbt-paris', 'PARIS'))
    }
    items = menuItems()
    if (items[sel]?.off) sel = items.findIndex(i => !i.off)
    const menu = el('div', 'gtbt-menu')
    if (mode === 'confirm') menu.appendChild(Object.assign(el('div', 'gtbt-item', 'Overwrite your save?'), { style: 'color:#ff6a5a;cursor:default' }))
    items.forEach((it, i) => {
      const d = el('div', 'gtbt-item' + (i === sel ? ' sel' : '') + (it.off ? ' off' : ''), it.label)
      d.onmouseenter = () => { if (!it.off && sel !== i) { sel = i; menu.querySelectorAll('.gtbt-item.sel').forEach(n => n.classList.remove('sel')); d.classList.add('sel') } }
      d.onclick = () => { if (!it.off) it.run() }
      menu.appendChild(d)
    })
    root.appendChild(menu)
    tipEl = el('div', 'gtbt-tip', LOADING_TIPS[tipI] ?? '')
    root.appendChild(tipEl)
    tipTimer = window.setInterval(() => {
      if (!tipEl) return
      tipEl.style.opacity = '0'
      setTimeout(() => { tipI = (tipI + 1) % LOADING_TIPS.length; if (tipEl) { tipEl.textContent = LOADING_TIPS[tipI]; tipEl.style.opacity = '1' } }, 500)
    }, TIP_MS)
    root.append(el('div', 'gtbt-hint', '↑ ↓ choose · Enter select · H controls'), el('div', 'gtbt-legal', LEGAL))
  }

  const ov: Overlay = {
    close,
    key(e) {
      if (e.type !== 'keydown') return true
      if (mode === 'controls') { if (['Escape', 'Enter', 'Space', 'KeyH', 'F1', 'Backspace'].includes(e.code)) back(); return true }
      if (mode === 'credits') { if (['Escape', 'Enter', 'Space', 'Backspace'].includes(e.code)) back(); return true }
      const n = items.length
      const move = (d: number): void => { let i = sel; do { i = (i + d + n) % n } while (items[i].off && i !== sel); sel = i; render() }
      if (e.code === 'ArrowDown') move(1)
      else if (e.code === 'ArrowUp') move(-1)
      else if (e.code === 'Enter' || e.code === 'Space') { if (!items[sel]?.off) items[sel]?.run() }
      else if (e.code === 'Escape' && mode === 'confirm') back()
      else if (e.code === 'KeyH' || e.code === 'F1') { mode = 'controls'; render() }
      return true
    },
  }
  active = ov
  render()
  return ov
}

export interface TitleOpts {
  world: Pick<GtbWorld, 'hold'>
  /** a save exists (Continue enabled) */
  hasSave: boolean
}

/** Show the title screen over the loading city; resolves when the player picks Continue or New Game (a New Game over a save reloads the page instead). */
export function showTitle(opts: TitleOpts): Promise<'continue' | 'new'> {
  world = opts.world
  if (typeof document === 'undefined') return Promise.resolve('continue')
  try {
    const q = new URLSearchParams(location.search).get('gtbtitle')
    const auto = (navigator as Navigator & { webdriver?: boolean }).webdriver
    if (q === '0' || (auto && q !== '1')) return Promise.resolve(opts.hasSave ? 'continue' : 'new')   // playtests skip it
    if (sessionStorage.getItem(SKIP_FLAG)) { sessionStorage.removeItem(SKIP_FLAG); return Promise.resolve('new') }   // we just reloaded from New Game
  } catch { /* storage blocked: show it */ }
  return new Promise(res => { open({ hasSave: opts.hasSave, onChoice: res }) })
}

/** offered every keydown by the engine: true = consumed. H / F1 open the Controls sheet when `busy` is false. */
export function overlayKey(e: KeyboardEvent, busy: boolean): boolean {
  if (typeof document === 'undefined') return false
  if (active) { e.preventDefault(); return active.key(e) }
  if ((e.code === 'KeyH' || e.code === 'F1') && !e.repeat && !busy && !e.ctrlKey && !e.metaKey && !e.altKey) {
    e.preventDefault(); open({ hasSave: false, over: true, startMode: 'controls' }); return true
  }
  return false
}

/** true while any title / controls / credits overlay is up */
export const overlayOpen = (): boolean => active !== null
