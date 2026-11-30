/** GTB DOM UI: HUD, dialogue, splash, menu, phone, stats, toasts, radio ticker. No game logic. */
import type { GtbUi, HudState, DialogueLine, SplashKind, MenuItem, PhoneContact, PhoneText } from '../api.ts'
import { portraitSvg, portraitIdFor, type Mood } from './portraits.ts'

export type GtbUiKeys = GtbUi & {
  key(e: KeyboardEvent): boolean
  /** GTB's own action pill ("L — Steal bike"); the game's hud.action is rewritten every frame by game.ts */
  action(text: string | null, tap?: () => void): void
  /** a riding subtitle is showing (a new line would cut it off) */
  subtitle(): boolean
}

// tunables
const HUD_TOP = 236            // px: under the minimap/banner stack
const SPLASH_MS = 3500
/** the ZOÉ flourish before a ZOÉ chapter's title */
const LEAD_SPLASH_MS = 1600
/** the HUD lead badge: text and colour */
const LEAD_TAGS: Record<'jm' | 'zoe', [string, string]> = { jm: ['JM', '#e8e8e8'], zoe: ['ZOÉ', '#e0a020'] }
/** phone chat: typing dots on the newest incoming message when a thread opens; gap before a new timestamp */
const TYPING_MS = 1000, TS_GAP_S = 300
const TYPE_MS = 16             // per character
const RIDE_BASE_MS = 1200, RIDE_PER_CHAR = 45, RIDE_QUEUE_MAX = 3
/** on-screen buttons under the HUD for touch/mouse players: [icon, key code they press, tooltip] */
const HUD_BUTTONS: [string, string, string][] = [['📱', 'Tab', 'Phone (Tab)'], ['📻', 'Period', 'Next radio station (.)'], ['🔔', 'KeyK', 'Bell (K)']]
const FONT = `"Pricedown", "Impact", "Haettenschweiler", "Arial Narrow Bold", "Arial Black", sans-serif`

const CSS = `
#gtb-ui{position:fixed;inset:0;pointer-events:none;z-index:30;font-family:${FONT};color:#fff;user-select:none}
#gtb-ui *{box-sizing:border-box}
.gtb-stroke{-webkit-text-stroke:5px #000;paint-order:stroke fill;text-shadow:2px 3px 0 #000}
.gtb-hud{position:absolute;right:18px;top:${HUD_TOP}px;text-align:right;display:flex;flex-direction:column;align-items:flex-end;gap:2px}
.gtb-money{font-size:38px;letter-spacing:1px;color:#6fcf4a;-webkit-text-stroke:5px #000;paint-order:stroke fill;text-shadow:2px 3px 0 #000}
.gtb-stars{font-size:30px;letter-spacing:2px;line-height:1}
.gtb-star{display:inline-block;color:rgba(0,0,0,.35);-webkit-text-stroke:3px #000;paint-order:stroke fill}
.gtb-star.on{color:#fff;animation:gtbStar 1s steps(2) infinite}
@keyframes gtbStar{50%{color:#bcd4ff}}
.gtb-cop{font:700 17px Arial,sans-serif;color:#bcd4ff;background:rgba(0,0,0,.55);border:1px solid #2f5fd0;border-radius:6px;padding:2px 8px;margin-top:2px}
.gtb-respect{font-size:15px;color:#e8c1ff;-webkit-text-stroke:3px #000;paint-order:stroke fill;letter-spacing:1px}
.gtb-radio{width:320px;overflow:hidden;white-space:nowrap;background:rgba(0,0,0,.55);border-radius:6px;padding:3px 0;margin-top:4px;font:700 15px Arial,sans-serif;color:#ffd96a;border:1px solid rgba(255,255,255,.2)}
.gtb-btns{display:flex;gap:6px;margin-top:6px;pointer-events:auto;position:relative;z-index:40}
.gtb-hbtn{width:34px;height:34px;border-radius:50%;background:rgba(0,0,0,.5);border:1px solid rgba(255,255,255,.25);display:flex;align-items:center;justify-content:center;font:18px Arial,sans-serif;cursor:pointer;opacity:.75;touch-action:manipulation}
.gtb-hbtn:hover{opacity:1;background:rgba(0,0,0,.75)}
.gtb-num{font-style:normal;color:#ffd21f;margin-right:8px;font-family:Arial,sans-serif;font-weight:700}
.gtb-radio span{display:inline-block;padding-left:100%;animation:gtbMarq 14s linear infinite}
@keyframes gtbMarq{to{transform:translateX(-100%)}}
.gtb-timer{position:absolute;top:70px;left:50%;transform:translateX(-50%);font-size:44px;letter-spacing:2px}
.gtb-timer.low{color:#ff4a3a}
.gtb-counter{position:absolute;top:122px;left:50%;transform:translateX(-50%);font-size:22px;color:#ffd96a}
.gtb-obj{position:absolute;bottom:96px;left:50%;transform:translateX(-50%);max-width:88vw;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;text-align:center;font-size:24px;-webkit-text-stroke:4px #000;paint-order:stroke fill;text-shadow:1px 2px 0 #000;letter-spacing:.5px}
.gtb-act{position:absolute;bottom:52px;left:50%;transform:translateX(-50%);background:#ffd21f;color:#000;font:700 18px Arial,sans-serif;padding:7px 18px;border-radius:22px;border:3px solid #000;box-shadow:0 3px 0 #000;pointer-events:auto;cursor:pointer;white-space:nowrap;display:none}
.gtb-obj b{font-weight:normal;color:#ffd21f}
.gtb-sub{position:absolute;bottom:146px;left:50%;transform:translateX(-50%);max-width:70vw;text-align:center;font-size:21px;background:rgba(0,0,0,.55);padding:6px 16px;border-radius:8px;font-family:Arial,Helvetica,sans-serif;font-weight:700;line-height:1.3}
.gtb-hasdlg .gtb-sub{bottom:286px}
.gtb-toasts{position:absolute;top:16px;left:16px;display:flex;flex-direction:column;gap:6px;align-items:flex-start}
.gtb-toast{background:rgba(10,10,14,.82);border-left:5px solid #ffd21f;padding:7px 14px;border-radius:6px;font:700 15px Arial,sans-serif;animation:gtbIn .25s ease-out;max-width:340px}
.gtb-toast.out{opacity:0;transform:translateX(-30px);transition:.4s}
@keyframes gtbIn{from{opacity:0;transform:translateX(-30px)}}
@media (max-width:760px),(max-height:520px){
.gtb-obj{font-size:16px;-webkit-text-stroke:3px #000;bottom:88px}
.gtb-sub{font-size:14px;bottom:116px;max-width:86vw;padding:4px 10px}
.gtb-toast{font-size:12px;max-width:46vw;padding:5px 10px}
.gtb-counter{top:84px;font-size:16px}
.gtb-timer{top:56px;font-size:30px}
.gtb-act{font-size:14px;padding:5px 12px}
}
.gtb-dlg{position:absolute;bottom:58px;left:50%;transform:translateX(-50%);width:min(820px,94vw);background:rgba(8,8,12,.88);border-radius:16px;padding:14px 18px;display:flex;gap:16px;pointer-events:auto;cursor:pointer;box-shadow:0 6px 30px rgba(0,0,0,.6)}
.gtb-av{flex:none;width:66px;height:66px;border-radius:50%;display:flex;align-items:center;justify-content:center;font-size:36px;border:4px solid #fff}
.gtb-av.gtb-pt{width:120px;height:144px;border-radius:10px;border-width:3px;overflow:hidden;margin:-48px 0 0 -6px;align-self:flex-start;box-shadow:0 4px 14px rgba(0,0,0,.6)}
.gtb-dlg-body{flex:1;min-width:0}
.gtb-name{font-size:24px;letter-spacing:1px;-webkit-text-stroke:3px #000;paint-order:stroke fill}
.gtb-text{font:600 19px/1.35 Arial,Helvetica,sans-serif;min-height:52px;margin-top:2px}
.gtb-hint{font:12px Arial,sans-serif;color:#999;text-align:right}
.gtb-choices{display:flex;flex-direction:column;gap:5px;margin-top:8px}
.gtb-choice{font:700 17px Arial,sans-serif;background:#23232c;padding:7px 12px;border-radius:8px;cursor:pointer;border:2px solid transparent}
.gtb-choice:hover{border-color:#ffd21f;background:#2f2f3a}
.gtb-choice i{font-style:normal;color:#ffd21f;margin-right:10px}
.gtb-modal{position:absolute;inset:0;background:rgba(0,0,0,.55);display:flex;align-items:center;justify-content:center;pointer-events:auto}
.gtb-panel{background:#111118;border:3px solid #ffd21f;border-radius:14px;padding:18px 22px;min-width:340px;max-width:92vw;max-height:84vh;overflow:auto;box-shadow:0 10px 50px #000}
.gtb-panel h2{margin:0 0 10px;font-size:34px;font-weight:normal;color:#ffd21f;-webkit-text-stroke:4px #000;paint-order:stroke fill;letter-spacing:1px}
.gtb-item{display:flex;justify-content:space-between;gap:20px;padding:8px 12px;border-radius:8px;font:700 17px Arial,sans-serif;cursor:pointer;border:2px solid transparent}
.gtb-item.sel{background:#2c2c38;border-color:#ffd21f}
.gtb-item.dis{opacity:.4;cursor:default}
.gtb-item small{display:block;font-weight:400;color:#aaa;font-size:13px;margin-top:2px}
.gtb-price{color:#6fcf4a;white-space:nowrap}
.gtb-foot{font:13px Arial,sans-serif;color:#999;margin-top:10px}
.gtb-row{display:flex;justify-content:space-between;gap:40px;padding:6px 0;border-bottom:1px solid #2a2a34;font:700 17px Arial,sans-serif}
.gtb-row span:last-child{color:#ffd21f}
.gtb-btn{display:inline-block;margin-top:14px;background:#ffd21f;color:#000;font:700 16px Arial,sans-serif;padding:8px 20px;border-radius:8px;cursor:pointer}
.gtb-splash{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;opacity:0;animation:gtbSplash ${SPLASH_MS}ms ease-out forwards;text-align:center}
@keyframes gtbSplash{0%{opacity:0;transform:scale(1.2)}10%{opacity:1;transform:scale(1)}82%{opacity:1}100%{opacity:0}}
.gtb-big{font-size:clamp(46px,11vw,150px);line-height:1;-webkit-text-stroke:10px #000;paint-order:stroke fill;text-shadow:5px 7px 0 #000;letter-spacing:2px}
.gtb-ssub{font-size:clamp(20px,3.4vw,44px);margin-top:14px;-webkit-text-stroke:6px #000;paint-order:stroke fill;color:#fff}
.gtb-splash.exhausted{backdrop-filter:grayscale(.95) contrast(1.1) brightness(.75);background:rgba(90,0,0,.25)}
.gtb-splash.title .gtb-big{font-size:clamp(34px,6vw,84px);-webkit-text-stroke:6px #000;font-weight:normal}
.gtb-splash.title::before,.gtb-splash.title::after{content:"";position:absolute;left:0;right:0;height:15vh;background:#000}
.gtb-splash.title::before{top:0}.gtb-splash.title::after{bottom:0}
.gtb-splash.title{background:rgba(0,0,0,.45)}
.gtb-splash.zoe{animation-duration:${LEAD_SPLASH_MS}ms;background:rgba(0,0,0,.35)}
.gtb-splash.zoe .gtb-big{font-size:clamp(70px,14vw,200px);letter-spacing:8px;-webkit-text-stroke:8px #000;transform:skewX(-8deg)}
.gtb-lead{font-size:16px;padding:1px 8px;border:3px solid #000;border-radius:4px;color:#000;letter-spacing:2px;box-shadow:2px 3px 0 #000}
.gtb-hearts{color:#ff5a8a;margin-left:6px;letter-spacing:1px}
.gtb-phone-bg{position:absolute;inset:0;pointer-events:auto}
.gtb-phone{position:absolute;right:26px;bottom:20px;width:276px;height:480px;background:#16161c;border-radius:36px;border:5px solid #3a3a46;padding:14px 10px 12px;pointer-events:auto;transform:translateY(115%);transition:transform .35s cubic-bezier(.2,.9,.3,1);box-shadow:0 10px 40px #000;display:flex;flex-direction:column;font-family:Arial,sans-serif}
.gtb-phone.open{transform:none}
.gtb-phone::before{content:"";width:70px;height:6px;border-radius:3px;background:#000;margin:0 auto 8px}
.gtb-ptitle{text-align:center;font:400 15px ${FONT};color:#ff7aa8;letter-spacing:1px;margin-bottom:6px}
.gtb-tabs{display:flex;gap:2px;margin-bottom:6px}
.gtb-tab{flex:1;text-align:center;font:700 11px Arial;padding:6px 0;background:#23232c;border-radius:8px;cursor:pointer;color:#bbb}
.gtb-tab.sel{background:#ff5c8a;color:#fff}
.gtb-scr{flex:1;overflow:auto;background:#0c0c10;border-radius:14px;padding:6px}
.gtb-pi{display:flex;align-items:center;gap:8px;padding:6px 8px;border-radius:10px;cursor:pointer;font-size:14px;border:2px solid transparent}
.gtb-pi.sel,.gtb-pi:hover{background:#23232c;border-color:#ff5c8a}
.gtb-pi .gtb-ci{width:30px;height:30px;border-radius:50%;display:flex;align-items:center;justify-content:center;font-size:18px;flex:none}
.gtb-pi.unread{font-weight:700}.gtb-pi:not(.unread){font-weight:400;color:#bbb}
.gtb-pi small{display:block;font-weight:700;color:#ff9db8;font-size:11px}
.gtb-pcv{display:flex;align-items:center;gap:8px;padding:6px 8px;border-radius:12px;cursor:pointer;border:2px solid transparent;color:#bbb}
.gtb-pcv.sel,.gtb-pcv:hover{background:#23232c;border-color:#ff5c8a}
.gtb-pcv .gtb-av{width:36px;height:36px;border-radius:50%;overflow:hidden;display:flex;align-items:center;justify-content:center;font-size:20px;flex:none;position:relative}
.gtb-pcv .gtb-av svg{width:100%;height:100%;display:block}
.gtb-pcv .gtb-cm{flex:1;min-width:0}
.gtb-pcv .gtb-cn{display:flex;justify-content:space-between;font-size:13px;color:#eee;font-weight:700}
.gtb-pcv .gtb-cn i{font:400 10px Arial;color:#888;font-style:normal;flex:none;margin-left:4px}
.gtb-pcv .gtb-cp{font-size:12px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.gtb-pcv.unread .gtb-cp{color:#fff;font-weight:700}
.gtb-pcv .gtb-dot{width:9px;height:9px;border-radius:50%;background:#3a8dff;flex:none;visibility:hidden}
.gtb-pcv.unread .gtb-dot{visibility:visible}
.gtb-pin{color:#ff5a8a;margin-left:4px}
.gtb-thh{display:flex;align-items:center;gap:6px;padding:0 0 6px;border-bottom:1px solid #23232c;margin-bottom:6px;position:sticky;top:0;background:#0c0c10}
.gtb-thh .gtb-back{font:700 22px Arial;color:#3a8dff;cursor:pointer;padding:0 6px;line-height:1}
.gtb-thh .gtb-av{width:28px;height:28px;border-radius:50%;overflow:hidden;display:flex;align-items:center;justify-content:center;font-size:16px}
.gtb-thh .gtb-av svg{width:100%;height:100%}
.gtb-thh b{font-size:13px;color:#eee}
.gtb-bub{max-width:82%;padding:7px 10px;border-radius:16px;margin:2px 0;font:14px/1.25 Arial;color:#fff;word-wrap:break-word;width:fit-content}
.gtb-bub.in{border-bottom-left-radius:4px;margin-right:auto}
.gtb-bub.out{background:#2a7bf6;border-bottom-right-radius:4px;margin-left:auto}
.gtb-bts{font:10px Arial;color:#777;text-align:center;margin:8px 0 2px}
.gtb-bts.out{text-align:right}
.gtb-typing{display:flex;gap:4px;padding:11px 12px}
.gtb-typing span{width:7px;height:7px;border-radius:50%;background:#ddd;opacity:.4;animation:gtb-tdot 1s infinite}
.gtb-typing span:nth-child(2){animation-delay:.15s}.gtb-typing span:nth-child(3){animation-delay:.3s}
@keyframes gtb-tdot{0%,60%,100%{opacity:.3;transform:none}30%{opacity:1;transform:translateY(-3px)}}
.gtb-pcode{font:700 24px monospace;text-align:center;background:#000;border-radius:8px;padding:8px;min-height:44px;color:#6fcf4a;letter-spacing:3px;word-break:break-all}
.gtb-preply{font:700 14px Arial;text-align:center;margin-top:10px;color:#ffd21f;min-height:20px}
`

const esc = (s: string): string => s.replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' } as Record<string, string>)[c])
const markup = (s: string): string => esc(s).replace(/\{(.*?)\}/g, '<b>$1</b>')
const eur = (n: number): string => (n < 0 ? '-' : '') + '€' + String(Math.round(Math.abs(n))).padStart(8, '0')

function el(tag: string, cls: string, html = '', parent?: HTMLElement): HTMLElement {
  const e = document.createElement(tag)
  e.className = cls
  if (html) e.innerHTML = html
  if (parent) parent.appendChild(e)
  return e
}

export function createUi(): GtbUiKeys {
  if (!document.getElementById('gtb-ui-style')) {
    const st = document.createElement('style'); st.id = 'gtb-ui-style'; st.textContent = CSS; document.head.appendChild(st)
  }
  const old = document.getElementById('gtb-ui'); if (old) old.remove()
  const root = el('div', ''); root.id = 'gtb-ui'; document.body.appendChild(root)

  // ---------------- HUD
  const hudEl = el('div', 'gtb-hud', '', root)
  const leadEl = el('div', 'gtb-lead', '', hudEl)
  const moneyEl = el('div', 'gtb-money', '', hudEl)
  const starsEl = el('div', 'gtb-stars', '', hudEl)
  const starSpans: HTMLElement[] = []
  for (let i = 0; i < 5; i++) starSpans.push(el('span', 'gtb-star', '★', starsEl))
  const copEl = el('div', 'gtb-cop', '', hudEl); copEl.style.display = 'none'
  const respectEl = el('div', 'gtb-respect', '', hudEl)
  const radioEl = el('div', 'gtb-radio', '', hudEl); radioEl.style.display = 'none'
  // touch / mouse: the same as Tab (phone), Period (next station), KeyK (bell) — synthesized keydowns on window
  const btns = el('div', 'gtb-btns', '', hudEl)
  for (const [icon, code, tip] of HUD_BUTTONS) {
    const b = el('div', 'gtb-hbtn', icon, btns); b.title = tip
    b.addEventListener('pointerdown', ev => { ev.preventDefault(); ev.stopPropagation(); window.dispatchEvent(new KeyboardEvent('keydown', { code, key: code === 'Period' ? '.' : code === 'KeyK' ? 'k' : code, bubbles: true, cancelable: true })) })
  }
  const timerEl = el('div', 'gtb-timer gtb-stroke', '', root)
  const counterEl = el('div', 'gtb-counter gtb-stroke', '', root)
  const objEl = el('div', 'gtb-obj', '', root)
  const actEl = el('div', 'gtb-act', '', root)
  let actTap: (() => void) | null = null
  actEl.addEventListener('click', ev => { ev.stopPropagation(); actTap?.() })
  function action(text: string | null, tap?: () => void): void {
    actTap = tap ?? null
    actEl.style.display = text ? 'block' : 'none'
    if (text && actEl.textContent !== text) actEl.textContent = text
  }
  const last: Record<string, unknown> = {}
  const set = <T,>(k: string, v: T, f: (v: T) => void): void => { if (last[k] !== v) { last[k] = v; f(v) } }

  /** extra HudState fields: `lead` (JM/ZOÉ badge), `police` ("🚓 42 m ⬅️": nearest cop while wanted, null hides) */
  function hud(s: HudState & { lead?: 'jm' | 'zoe'; police?: string | null }): void {
    set('lead', s.lead ?? 'jm', v => { const [t, c] = LEAD_TAGS[v]; leadEl.textContent = t; leadEl.style.background = c })
    set('m', s.money, v => { moneyEl.textContent = eur(v) })
    set('p', s.police ?? null, v => { copEl.style.display = v ? '' : 'none'; copEl.textContent = v ?? '' })
    set('s', s.stars, v => starSpans.forEach((e, i) => e.classList.toggle('on', i < v)))
    const respectText = (): string => `${s.rank ? `${s.rank.toUpperCase()} · ` : ''}RESPECT ${Math.round(s.respect)}${s.completion ? ` · ${Math.round(s.completion)}%` : ''}`
    set('r', `${s.respect}|${s.rank ?? ''}`, () => { respectEl.textContent = respectText() })
    set('c', s.completion, () => { respectEl.textContent = respectText() })
    set('o', s.objective, v => { objEl.style.display = v ? '' : 'none'; objEl.innerHTML = v ? markup(v) : '' })
    set('t', s.timer == null ? null : Math.ceil(s.timer), v => {
      timerEl.style.display = v == null ? 'none' : ''
      if (v != null) { timerEl.textContent = `${Math.floor(v / 60)}:${String(v % 60).padStart(2, '0')}`; timerEl.classList.toggle('low', v <= 10) }
    })
    set('k', s.counter, v => { counterEl.style.display = v ? '' : 'none'; counterEl.textContent = v ?? '' })
    set('rad', s.radio, v => {
      radioEl.style.display = v ? '' : 'none'
      radioEl.innerHTML = ''
      if (v) { const sp = el('span', '', '', radioEl); sp.textContent = v; sp.style.animationDuration = Math.max(10, v.length * 0.28) + 's' }
    })
  }
  hud({ money: 0, stars: 0, respect: 0, objective: null, timer: null, counter: null, completion: 0, radio: null })

  // ---------------- dialogue
  interface Dlg { mode: 'block' | 'ride'; resolve(n: number): void; node: HTMLElement; timer: number; full: string; txt?: HTMLElement; choicesEl?: HTMLElement; n: number; typing: boolean; ti?: number; hint?: HTMLElement }
  /** the blocking dialogue box */
  let dlg: Dlg | null = null
  /**
   * the riding subtitle: its own slot, so a phone call / chatter / shout never cuts off (and resolves) a blocking
   * line or choice. Ride lines queue behind each other (at most RIDE_QUEUE_MAX waiting; the oldest waiting is dropped).
   */
  let sub: { node: HTMLElement; timer: number; resolve(n: number): void } | null = null
  const rideQ: { l: DialogueLine; resolve(n: number): void }[] = []

  function subDone(): void {
    const s = sub; if (!s) return
    sub = null; clearTimeout(s.timer); s.node.remove(); s.resolve(-1)
    const nx = rideQ.shift()
    if (nx) showRide(nx.l, nx.resolve)
  }
  function showRide(l: DialogueLine, resolve: (n: number) => void): void {
    const node = el('div', 'gtb-sub', `<span style="color:${esc(l.who.colour)}">${esc(l.who.name)}</span>: ${markup(l.text)}`, root)
    const ms = l.ms ?? RIDE_BASE_MS + RIDE_PER_CHAR * l.text.length
    sub = { node, resolve, timer: window.setTimeout(subDone, ms) }
  }
  /** closes everything: the block line, the subtitle and the ride queue (mission aborted) */
  function closeDialogue(): void {
    for (const q of rideQ.splice(0)) q.resolve(-1)
    subDone()
    closeBlock()
  }
  function closeBlock(): void {
    const d = dlg; if (!d) return
    dlg = null
    root.classList.remove('gtb-hasdlg')
    clearTimeout(d.timer); if (d.ti) clearInterval(d.ti)
    d.node.remove(); d.resolve(-1)
  }
  function finish(n: number): void {
    const d = dlg; if (!d) return
    dlg = null; root.classList.remove('gtb-hasdlg'); clearTimeout(d.timer); if (d.ti) clearInterval(d.ti)
    d.node.remove(); d.resolve(n)
  }
  function completeTyping(d: Dlg): void {
    if (d.ti) clearInterval(d.ti); d.ti = undefined; d.typing = false
    if (d.txt) d.txt.textContent = d.full
    if (d.choicesEl) d.choicesEl.style.display = ''
    if (d.hint) d.hint.style.display = ''
  }
  function advance(): void { // click / Space / Enter
    const d = dlg; if (!d || d.mode !== 'block') return
    if (d.typing) completeTyping(d)
    else if (d.n === 0) finish(-1)
  }
  function line(l: DialogueLine): Promise<number> {
    if (l.mode === 'ride') {
      return new Promise<number>(resolve => {
        if (!sub) { showRide(l, resolve); return }
        rideQ.push({ l, resolve })
        while (rideQ.length > RIDE_QUEUE_MAX) rideQ.shift()!.resolve(-1)
      })
    }
    closeBlock()
    return new Promise<number>(resolve => {
      const mode = 'block' as const
      const who = l.who
      root.classList.add('gtb-hasdlg')
      const node = el('div', 'gtb-dlg', '', root)
      const xw = who as typeof who & { id?: string; mood?: Mood }, pid = xw.id ?? portraitIdFor(who.name)
      const pt = pid ? portraitSvg(pid, xw.mood) : null
      const av = el('div', pt ? 'gtb-av gtb-pt' : 'gtb-av', pt ?? esc(who.emoji), node); if (!pt) av.style.background = who.colour
      const body = el('div', 'gtb-dlg-body', '', node)
      const nm = el('div', 'gtb-name', esc(who.name), body); nm.style.color = who.colour
      const txt = el('div', 'gtb-text', '', body)
      const choices = (l.choices ?? []).slice(0, 4)
      let choicesEl: HTMLElement | undefined
      if (choices.length) {
        choicesEl = el('div', 'gtb-choices', '', body); choicesEl.style.display = 'none'
        choices.forEach((c, i) => {
          const b = el('div', 'gtb-choice', `<i>${i + 1}</i>${esc(c)}`, choicesEl)
          b.addEventListener('click', ev => { ev.stopPropagation(); if (dlg && !dlg.typing) finish(i) })
        })
      }
      const hint = el('div', 'gtb-hint', choices.length ? '' : 'Space ▸', body); hint.style.display = 'none'
      const d: Dlg = { mode, resolve, node, timer: 0, full: l.text, txt, choicesEl, n: choices.length, typing: true, hint }
      let i = 0
      d.ti = window.setInterval(() => { i += 1; txt.textContent = l.text.slice(0, i); if (i >= l.text.length) completeTyping(d) }, TYPE_MS)
      node.addEventListener('click', advance)
      dlg = d
    })
  }

  // ---------------- splash
  const splashes = new Set<() => void>()
  function splash(kind: SplashKind, title: string, sub?: string): Promise<void> {
    return new Promise<void>(resolve => {
      const colours: Record<string, string> = { passed: '#f7d11e', failed: '#e0241d', busted: '#4a86ff', exhausted: '#d03a3a', title: '#fff', custom: '#fff', zoe: LEAD_TAGS.zoe[1] }
      const node = el('div', 'gtb-splash ' + kind, '', root)
      const big = el('div', 'gtb-big', esc(title), node); big.style.color = colours[kind]
      if (sub) el('div', 'gtb-ssub', markup(sub), node)
      const done = (): void => { if (!splashes.delete(done)) return; clearTimeout(t); node.remove(); resolve() }
      const t = window.setTimeout(done, (kind as string) === 'zoe' ? LEAD_SPLASH_MS : SPLASH_MS)
      splashes.add(done)
    })
  }

  // ---------------- toasts
  const TOASTS_MAX = 3
  const toastsEl = el('div', 'gtb-toasts', '', root)
  function toast(text: string, ms = 3500): void {
    const t = el('div', 'gtb-toast', markup(text), toastsEl)
    // three at most: with calls, street events, gigs and combos the stack piled up over the road (2026-11-29)
    while (toastsEl.children.length > TOASTS_MAX) toastsEl.firstElementChild?.remove()
    setTimeout(() => { t.classList.add('out'); setTimeout(() => t.remove(), 450) }, ms)
  }

  // ---------------- menu
  interface Menu { node: HTMLElement; items: MenuItem[]; sel: number; resolve(n: number): void }
  let menuS: Menu | null = null
  function menuDone(n: number): void { const m = menuS; if (!m) return; menuS = null; m.node.remove(); m.resolve(n) }
  function menu(title: string, items: MenuItem[], footer?: string): Promise<number> {
    if (menuS) menuDone(-1)
    return new Promise<number>(resolve => {
      const node = el('div', 'gtb-modal', '', root)
      const panel = el('div', 'gtb-panel', `<h2>${esc(title)}</h2>`, node)
      const rows: HTMLElement[] = []
      const m: Menu = { node, items, sel: Math.max(0, items.findIndex(i => !i.disabled)), resolve }
      items.forEach((it, i) => {
        const r = el('div', 'gtb-item' + (it.disabled ? ' dis' : ''),
          `<div>${i < 9 ? `<i class="gtb-num">${i + 1}</i>` : ''}${esc(it.label)}${it.detail ? `<small>${esc(it.detail)}</small>` : ''}</div>${it.price != null ? `<div class="gtb-price">€${it.price}</div>` : ''}`, panel)
        r.addEventListener('mouseenter', () => { if (!it.disabled) { m.sel = i; paint() } })
        r.addEventListener('click', () => { if (!it.disabled) menuDone(i) })
        rows.push(r)
      })
      el('div', 'gtb-foot', esc(footer ?? '') + (footer ? '<br>' : '') + '1–9 / ↑↓ Enter · Esc to leave', panel)
      node.addEventListener('click', e => { if (e.target === node) menuDone(-1) })
      const paint = (): void => rows.forEach((r, i) => r.classList.toggle('sel', i === m.sel))
      ;(m as Menu & { paint?: () => void }).paint = paint
      paint(); menuS = m
    })
  }
  function menuKey(e: KeyboardEvent): void {
    const m = menuS as (Menu & { paint?: () => void }) | null; if (!m) return
    const step = (d: number): void => {
      const n = m.items.length; if (!n) return
      for (let k = 1; k <= n; k++) { const j = (m.sel + d * k + n * k) % n; if (!m.items[j].disabled) { m.sel = j; break } }
      m.paint?.()
    }
    const dg = /^(?:Digit|Numpad)([1-9])$/.exec(e.code)
    if (dg) { const j = +dg[1] - 1; if (m.items[j] && !m.items[j].disabled) menuDone(j); return }
    if (e.code === 'ArrowDown') step(1)
    else if (e.code === 'ArrowUp') step(-1)
    else if (e.code === 'Enter' || e.code === 'Space' || (e.code === 'KeyL' && !e.repeat)) { if (m.items[m.sel] && !m.items[m.sel].disabled) menuDone(m.sel) }
    else if (e.code === 'Escape' || e.code === 'Backspace') menuDone(-1)
  }

  // ---------------- stats
  let statsS: { node: HTMLElement; resolve(): void } | null = null
  function statsDone(): void { const s = statsS; if (!s) return; statsS = null; s.node.remove(); s.resolve() }
  function stats(title: string, rows: [string, string][]): Promise<void> {
    statsDone()
    return new Promise<void>(resolve => {
      const node = el('div', 'gtb-modal', '', root)
      const panel = el('div', 'gtb-panel', `<h2>${esc(title)}</h2>`, node)
      for (const [a, b] of rows) el('div', 'gtb-row', `<span>${esc(a)}</span><span>${esc(b)}</span>`, panel)
      const btn = el('div', 'gtb-btn', 'Fermer', panel)
      btn.addEventListener('click', statsDone)
      node.addEventListener('click', e => { if (e.target === node) statsDone() })
      statsS = { node, resolve }
    })
  }

  // ---------------- phone
  type Tab = 'contacts' | 'texts' | 'cheats' | 'stats'
  const TABS: [Tab, string][] = [['contacts', '📇 Contacts'], ['texts', '💬 Textos'], ['cheats', '🔢 Codes'], ['stats', '📊 Stats']]
  interface Phone { convo: string | null; typingUntil: number; bg: HTMLElement; node: HTMLElement; tab: Tab; sel: number; code: string; reply: string; contacts: PhoneContact[]; texts: PhoneText[]; opts: { onCall(id: string): void; onCheat(code: string): string; onStats?: () => void; now?: number | (() => number) } }
  let ph: Phone | null = null
  const isOut = (t: PhoneText): boolean => t.from === 'jm' || t.from === 'me'
  const lightColour = (c: string): boolean => { const m = /^#([0-9a-f]{6})$/i.exec(c); if (!m) return false; const n = parseInt(m[1], 16); return (0.3 * (n >> 16) + 0.59 * ((n >> 8) & 255) + 0.11 * (n & 255)) > 150 }
  function phoneNow(p: Phone): number {
    const n = p.opts.now
    const v = typeof n === 'function' ? n() : n
    return typeof v === 'number' && isFinite(v) ? v : Math.max(0, ...p.texts.map(t => t.at))
  }
  function relTime(d: number): string {
    if (d < 10) return 'now'
    if (d < 60) return Math.floor(d) + ' s ago'
    if (d < 3600) return Math.floor(d / 60) + ' min ago'
    if (d < 86400) return Math.floor(d / 3600) + ' h ago'
    return Math.floor(d / 86400) + ' d ago'
  }
  function avatar(id: string, c?: PhoneContact): string { return portraitSvg(id) ?? esc(c ? c.emoji : '👤') }
  /** conversations by sender (outgoing texts are grouped under `to` if present, else skipped from grouping), Zoé pinned, newest first */
  function convos(p: Phone): { id: string; c?: PhoneContact; texts: PhoneText[]; last: PhoneText; unread: boolean }[] {
    const m = new Map<string, PhoneText[]>()
    for (const t of p.texts) { const k = isOut(t) ? ((t as PhoneText & { to?: string }).to ?? '') : t.from; if (!k) continue; (m.get(k) ?? m.set(k, []).get(k)!).push(t) }
    const out = [...m].map(([id, texts]) => ({ id, c: p.contacts.find(x => x.id === id), texts, last: texts.reduce((a, b) => (b.at >= a.at ? b : a)), unread: texts.some(t => !isOut(t) && !t.read) }))
    out.sort((a, b) => (a.id === 'zoe' ? -1 : 0) - (b.id === 'zoe' ? -1 : 0) || b.last.at - a.last.at)
    return out
  }
  function phoneOpenConvo(p: Phone, id: string): void {
    p.convo = id
    const cv = convos(p).find(x => x.id === id)
    if (cv) { const newest = cv.last; if (!isOut(newest)) p.typingUntil = performance.now() + TYPING_MS; for (const t of cv.texts) t.read = true }
    phoneRender()
  }
  function phoneBack(p: Phone): void { p.convo = null; p.typingUntil = 0; phoneRender() }
  function phoneRender(): void {
    const p = ph; if (!p) return
    p.node.innerHTML = ''
    el('div', 'gtb-ptitle', '🍎 Pomme Phone', p.node)
    const tabs = el('div', 'gtb-tabs', '', p.node)
    TABS.forEach(([id, label]) => {
      const t = el('div', 'gtb-tab' + (id === p.tab ? ' sel' : ''), label.replace(/^\S+ /, ''), tabs)
      t.addEventListener('click', () => { p.tab = id; p.sel = 0; p.convo = null; phoneRender() })
    })
    const scr = el('div', 'gtb-scr', '', p.node)
    if (p.tab === 'contacts') {
      p.contacts.forEach((c, i) => {
        const r = el('div', 'gtb-pi unread' + (i === p.sel ? ' sel' : ''), `<div class="gtb-ci" style="background:${esc(c.colour)}">${esc(c.emoji)}</div><div>${esc(c.name)}${(c as PhoneContact & { hearts?: string }).hearts ? `<span class="gtb-hearts">${esc((c as PhoneContact & { hearts?: string }).hearts!)}</span>` : ''}</div><div style="margin-left:auto">📞</div>`, scr)
        r.addEventListener('click', () => p.opts.onCall(c.id))
      })
      if (!p.contacts.length) scr.textContent = 'Aucun contact.'
    } else if (p.tab === 'texts') {
      if (p.convo) {
        const cv = convos(p).find(x => x.id === p.convo)
        if (!cv) { p.convo = null; phoneRender(); return }
        const h = el('div', 'gtb-thh', '', scr)
        const bk = el('div', 'gtb-back', '‹', h); bk.addEventListener('click', () => phoneBack(p))
        el('div', 'gtb-av', avatar(cv.id, cv.c), h).style.background = cv.c ? cv.c.colour : '#555'
        el('b', '', esc(cv.c ? cv.c.name : cv.id), h)
        const msgs = [...cv.texts].sort((x, y) => x.at - y.at)
        const nw = phoneNow(p)
        let last = -1e9
        msgs.forEach((t, i) => {
          const out = isOut(t)
          if (t.at - last > TS_GAP_S) el('div', 'gtb-bts' + (out ? ' out' : ''), esc(relTime(nw - t.at)), scr)
          last = t.at
          const b = el('div', 'gtb-bub ' + (out ? 'out' : 'in'), '', scr)
          if (!out && cv.c) b.style.background = cv.c.colour
          if (!out && cv.c && lightColour(cv.c.colour)) b.style.color = '#111'
          if (i === msgs.length - 1 && !out && p.typingUntil > performance.now()) {
            b.classList.add('gtb-typing'); b.innerHTML = '<span></span><span></span><span></span>'
            setTimeout(() => { if (ph === p) phoneRender() }, p.typingUntil - performance.now() + 20)
          } else b.textContent = t.text
        })
        scr.scrollTop = scr.scrollHeight
      } else {
        const list = convos(p)
        const nw = phoneNow(p)
        list.forEach((cv, i) => {
          const r = el('div', 'gtb-pcv' + (cv.unread ? ' unread' : '') + (i === p.sel ? ' sel' : ''), '', scr)
          el('div', 'gtb-av', avatar(cv.id, cv.c), r).style.background = cv.c ? cv.c.colour : '#555'
          el('div', 'gtb-cm', `<div class="gtb-cn"><span>${esc(cv.c ? cv.c.name : cv.id)}${cv.id === 'zoe' ? '<span class="gtb-pin">♥</span>' : ''}</span><i>${esc(relTime(nw - cv.last.at))}</i></div><div class="gtb-cp">${isOut(cv.last) ? 'You: ' : ''}${esc(cv.last.text)}</div>`, r)
          el('div', 'gtb-dot', '', r)
          r.addEventListener('click', () => { p.sel = i; phoneOpenConvo(p, cv.id) })
        })
        if (!list.length) scr.textContent = 'Aucun message.'
      }
    } else if (p.tab === 'cheats') {
      el('div', 'gtb-pcode', esc(p.code) || '&nbsp;', scr)
      el('div', 'gtb-preply', esc(p.reply), scr)
      el('div', 'gtb-foot', 'Tapez un code, puis Entrée.', scr)
    } else {
      const b = el('div', 'gtb-btn', 'Ouvrir les stats', scr)
      b.addEventListener('click', () => p.opts.onStats?.())
    }
  }
  /** extra opts beyond GtbUi's: `tab` opens on that tab (Backquote: 'cheats'), `onStats` the stats button */
  function phone(opts: { contacts: PhoneContact[]; texts: PhoneText[]; onCall(id: string): void; onCheat(code: string): string; tab?: Tab; onStats?: () => void; now?: number | (() => number) }): void {
    closePhone()
    const bg = el('div', 'gtb-phone-bg', '', root)
    const node = el('div', 'gtb-phone', '', root)
    bg.addEventListener('click', closePhone)
    ph = { convo: null, typingUntil: 0, bg, node, tab: opts.tab && TABS.some(t => t[0] === opts.tab) ? opts.tab : 'contacts', sel: 0, code: '', reply: '', contacts: opts.contacts, texts: opts.texts, opts: opts as Phone['opts'] }
    phoneRender()
    requestAnimationFrame(() => requestAnimationFrame(() => node.classList.add('open')))
  }
  function closePhone(): void {
    const p = ph; if (!p) return
    ph = null; p.bg.remove(); p.node.classList.remove('open')
    setTimeout(() => p.node.remove(), 400)
  }
  function phoneKey(e: KeyboardEvent): void {
    const p = ph; if (!p) return
    const ti = TABS.findIndex(t => t[0] === p.tab)
    const goTab = (d: number): void => { p.convo = null; p.tab = TABS[(ti + d + TABS.length) % TABS.length][0]; p.sel = 0; phoneRender() }
    const count = p.tab === 'contacts' ? p.contacts.length : p.tab === 'texts' ? (p.convo ? 0 : convos(p).length) : 0
    if (p.convo && ['Escape', 'Backspace', 'ArrowLeft'].includes(e.code)) { phoneBack(p); return }
    if (e.code === 'Escape') { closePhone(); return }
    if (e.code === 'Backquote') { if (p.tab === 'cheats') closePhone(); else { p.tab = 'cheats'; p.sel = 0; phoneRender() } return }
    if (e.code === 'ArrowLeft') goTab(-1)
    else if (e.code === 'ArrowRight') goTab(1)
    else if (e.code === 'ArrowDown' && count) { p.sel = (p.sel + 1) % count; phoneRender() }
    else if (e.code === 'ArrowUp' && count) { p.sel = (p.sel - 1 + count) % count; phoneRender() }
    else if (e.code === 'Enter') {
      if (p.tab === 'contacts') { const c = p.contacts[p.sel]; if (c) p.opts.onCall(c.id) }
      else if (p.tab === 'texts') { if (!p.convo) { const cv = convos(p)[p.sel]; if (cv) phoneOpenConvo(p, cv.id) } }
      else if (p.tab === 'cheats') { if (p.code) { p.reply = p.opts.onCheat(p.code); p.code = ''; phoneRender() } }
      else if (p.tab === 'stats') p.opts.onStats?.()
    } else if (p.tab === 'cheats') {
      if (e.code === 'Backspace') { p.code = p.code.slice(0, -1); phoneRender() }
      else if (e.key.length === 1 && !e.ctrlKey && !e.metaKey) { p.code += e.key.toUpperCase(); p.reply = ''; phoneRender() }
    }
  }

  // ---------------- keys
  function key(e: KeyboardEvent): boolean {
    if (statsS) {
      if (['Escape', 'Enter', 'Space', 'Backspace'].includes(e.code)) statsDone()
      return true
    }
    if (menuS) { menuKey(e); return true }
    if (ph) { if (e.code === 'Tab') return false; phoneKey(e); return true }
    const d = dlg
    if (d && d.mode === 'block') {
      const m = /^(?:Digit|Numpad)([1-4])$/.exec(e.code)
      if (m) { if (d.typing) completeTyping(d); else if (+m[1] <= d.n) finish(+m[1] - 1); return true }
      if (e.code === 'Space' || e.code === 'Enter') { advance(); return true }
    }
    return false
  }

  return {
    hud, line, closeDialogue, splash, toast, menu, phone, closePhone, stats, key, action,
    phoneOpen: () => !!ph,
    /** a riding subtitle (phone call, chatter) is showing */
    subtitle: () => !!sub,
    busy: () => !!(dlg && dlg.mode === 'block') || !!menuS || !!ph || !!statsS,
  }
}
