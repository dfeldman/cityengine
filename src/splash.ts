/**
 * THE SPLASH PAGE (index.html; owner, 2026-12-04: "a much simpler page that loads instantly"). Nothing of the game
 * is imported here, only two small JSON files, so this page is up long before the game's script would be. It
 * chooses the city, the game, the time of day and the graphics level, and sends them to the game (dash.html) as
 * the query parameters the game already reads (src/main.ts):
 *
 *   city=<id>   tour=1 (tours) | tour=free (free ride) | none (deliveries)   time=dawn|day|dusk|night   tier=ultra|phone|desktop
 *   running=1&device=treadmill (running, not maintained)
 *
 * Numbers per city come from src/splash-stats.json (tools/splash-stats.ts, re-run after a bake).
 */
import CITIES from './cities.json'
import STATS from './splash-stats.json'

// ---- tunables ---------------------------------------------------------------------------------------------------
/** the trailer: a file next to index.html (public/), or any URL; leave it '' to hide the trailer */
const TRAILER_URL = 'trailer.mp4'
/** shown before the trailer plays, and in its place while there is no trailer */
const TRAILER_POSTER = 'og.jpg'
/** screenshots per city and time: public/splash/<key>-<day|night>.jpg; a missing one falls back to og.jpg */
const SHOT_KEY: Record<string, string> = { 'san-francisco': 'sf', 'paris-centre': 'paris' }
/** one line per city on its card */
const BLURB: Record<string, string> = {
  'san-francisco': 'San Francisco, Marin County, and islands in the Bay',
  'paris-centre': 'Paris, La Défense, and Versailles',
}
/** the name on the splash page, where it differs from src/cities.json's */
const NAME: Record<string, string> = { 'paris-centre': 'Paris' }
/** under this much memory (GB, Chrome's navigator.deviceMemory, which caps at 8) a computer gets the warning */
const MIN_MEMORY_GB = 8
/** under this many CPU threads, likewise */
const MIN_THREADS = 4
/** where the choices are kept between visits */
const STORE = 'cycledash.splash'

type Game = 'delivery' | 'tour' | 'free'
type Time = 'dawn' | 'day' | 'dusk' | 'night'
type Tier = 'auto' | 'ultra' | 'phone' | 'desktop'
interface Choice { city: string; game: Game; time: Time; tier: Tier; run: boolean }
interface CityStats { name: string; roadKm: number; pathKm: number; buildings: number; landmarks?: number }

const cities = CITIES as { id: string; name: string }[]
const stats = STATS as Record<string, CityStats>
const $ = <T extends Element = HTMLElement>(sel: string): T => document.querySelector(sel) as T

// ---- the device check (the same phone test as src/tier.ts: an iPad asks for the desktop site and calls itself a Mac)
const ua = navigator.userAgent
const ios = /iPhone|iPad|iPod/.test(ua) || (navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1)
const mobile = ios || /Android/.test(ua)

function deviceWarnings(): { level: 'bad' | 'warn'; text: string }[] {
  const out: { level: 'bad' | 'warn'; text: string }[] = []
  if (mobile) out.push({ level: 'warn', text: 'Cycle Dash is made for desktop and laptop computers. On a phone or tablet it can run out of memory and close: Low graphics is chosen for you, and a computer is much better.' })
  let gl: WebGL2RenderingContext | null = null
  try { gl = document.createElement('canvas').getContext('webgl2') } catch { /* no WebGL at all */ }
  if (!gl) {
    out.push({ level: 'bad', text: 'This browser has no WebGL 2, which the game needs. Try a current Chrome, Edge, Firefox or Safari, with hardware acceleration on.' })
  } else {
    const info = gl.getExtension('WEBGL_debug_renderer_info')
    const renderer = info ? String(gl.getParameter(info.UNMASKED_RENDERER_WEBGL)) : ''
    if (/SwiftShader|llvmpipe|Software|Microsoft Basic Render/i.test(renderer)) {
      out.push({ level: 'bad', text: 'Your browser is drawing 3D without the graphics card (hardware acceleration is off or unavailable), so the game will be far too slow.' })
    }
    gl.getExtension('WEBGL_lose_context')?.loseContext()
  }
  const mem = (navigator as Navigator & { deviceMemory?: number }).deviceMemory
  if (!mobile && mem !== undefined && mem < MIN_MEMORY_GB) out.push({ level: 'warn', text: `This computer reports ${mem} GB of memory. The game is happiest with ${MIN_MEMORY_GB} GB or more: try Low graphics if it struggles.` })
  if (!mobile && navigator.hardwareConcurrency && navigator.hardwareConcurrency < MIN_THREADS) out.push({ level: 'warn', text: 'This looks like an older computer: the game may be slow. Try Low graphics.' })
  return out
}

// ---- the choices -------------------------------------------------------------------------------------------------
function load(): Choice {
  const base: Choice = { city: cities.find((c) => c.id === 'san-francisco')?.id ?? cities[0].id, game: 'delivery', time: 'day', tier: mobile ? 'ultra' : 'auto', run: false }
  try {
    const kept = JSON.parse(localStorage.getItem(STORE) ?? '{}') as Partial<Choice>
    const c = { ...base, ...kept }
    if (!cities.some((x) => x.id === c.city)) c.city = base.city
    if (mobile && kept.tier === undefined) c.tier = 'ultra'
    if (!['dawn', 'day', 'dusk', 'night'].includes(c.time)) c.time = 'day'
    return c
  } catch { return base }
}
const choice = load()
const save = (): void => { try { localStorage.setItem(STORE, JSON.stringify(choice)) } catch { /* private mode */ } }

export function gameUrl(c: Choice): string {
  const q = new URLSearchParams({ city: c.city })
  if (c.game === 'tour') q.set('tour', '1')
  if (c.game === 'free') q.set('tour', 'free')
  q.set('time', c.time)
  if (c.tier !== 'auto') q.set('tier', c.tier)
  if (c.run) { q.set('running', '1'); q.set('device', 'treadmill') }
  return `dash.html?${q}`
}

// ---- numbers -----------------------------------------------------------------------------------------------------
const imperial = /^en-(US|GB|LR|MM)/i.test(navigator.language)
const fmt = (n: number): string => n.toLocaleString(undefined, { maximumFractionDigits: 0 })
/** a round figure, "110,000" not "111,645": it is a boast, not a census */
const round = (n: number): number => { const p = 10 ** Math.max(0, Math.floor(Math.log10(n)) - 1); return Math.floor(n / p) * p }
const dist = (km: number): string => {
  const mi = km * 0.621371
  return imperial ? `${fmt(round(mi))} mi <small>(${fmt(round(km))} km)</small>` : `${fmt(round(km))} km <small>(${fmt(round(mi))} mi)</small>`
}

const shot = (id: string, time: Time): string => {
  const key = SHOT_KEY[id]
  return key ? `splash/${key}-${time}.jpg` : 'og.jpg'
}

// ---- the page ----------------------------------------------------------------------------------------------------
function render(): void {
  const grid = $('#cities')
  grid.innerHTML = ''
  let totalRoad = 0, totalBuildings = 0, totalLandmarks = 0
  for (const c of cities) {
    const s = stats[c.id]
    if (s) { totalRoad += s.roadKm; totalBuildings += s.buildings; totalLandmarks += s.landmarks ?? 0 }
    const card = document.createElement('button')
    card.type = 'button'
    card.className = 'city'
    card.setAttribute('role', 'radio')
    card.setAttribute('aria-checked', String(c.id === choice.city))
    card.innerHTML = `<div class="shot"><img alt="" loading="lazy" decoding="async"></div>
      <div class="body"><h3></h3><p class="blurb"></p>
      ${s ? `<dl><div><dt>Roads</dt><dd>${dist(s.roadKm)}</dd></div><div><dt>Paths &amp; trails</dt><dd>${dist(s.pathKm)}</dd></div>
      <div><dt>Buildings</dt><dd>${fmt(round(s.buildings))}+</dd></div>
      ${s.landmarks ? `<div><dt>Landmarks</dt><dd>${fmt(round(s.landmarks))}+</dd></div>` : ''}</dl>` : ''}</div>`
    card.querySelector('h3')!.textContent = NAME[c.id] ?? c.name
    card.querySelector('.blurb')!.textContent = BLURB[c.id] ?? ''
    const img = card.querySelector('img')!
    img.onerror = () => { img.onerror = null; img.src = 'og.jpg' }
    img.src = shot(c.id, choice.time)
    card.addEventListener('click', () => { choice.city = c.id; save(); render() })
    grid.appendChild(card)
  }
  $('#total-road').innerHTML = dist(totalRoad)
  $('#total-buildings').textContent = `${fmt(round(totalBuildings))}+`
  $('#total-landmarks').textContent = `${fmt(round(totalLandmarks))}+`
  for (const group of document.querySelectorAll<HTMLElement>('[data-choice]')) {
    const key = group.dataset.choice as 'game' | 'time' | 'tier'
    for (const b of group.querySelectorAll<HTMLButtonElement>('button')) b.setAttribute('aria-checked', String(b.value === choice[key]))
  }
  $<HTMLInputElement>('#run').checked = choice.run
  const city = cities.find((c) => c.id === choice.city)
  for (const a of document.querySelectorAll<HTMLAnchorElement>('a.play')) {
    a.href = gameUrl(choice)
    a.querySelector('.play-city')!.textContent = city ? NAME[city.id] ?? city.name : ''
  }
  // the hero follows the chosen city and time
  $<HTMLImageElement>('#hero-img').src = shot(choice.city, choice.time)
}

function wire(): void {
  for (const group of document.querySelectorAll<HTMLElement>('[data-choice]')) {
    const key = group.dataset.choice as 'game' | 'time' | 'tier'
    group.addEventListener('click', (e) => {
      const b = (e.target as HTMLElement).closest('button')
      if (!b) return
      ;(choice as unknown as Record<string, string>)[key] = b.value
      save(); render()
    })
  }
  $<HTMLInputElement>('#run').addEventListener('change', (e) => { choice.run = (e.target as HTMLInputElement).checked; save(); render() })
  $<HTMLImageElement>('#hero-img').onerror = function (this: HTMLImageElement) { if (!this.src.endsWith('og.jpg')) this.src = 'og.jpg' }

  // the trailer: a plain <video>, fetched only when played
  const box = $('#trailer')
  if (!TRAILER_URL) { box.hidden = true } else {
    const v = box.querySelector('video')!
    v.poster = TRAILER_POSTER
    v.src = TRAILER_URL
    v.addEventListener('error', () => box.classList.add('missing'))
  }

  const warnings = deviceWarnings()
  const w = $('#warn')
  for (const x of warnings) {
    const p = document.createElement('p')
    p.className = x.level
    p.textContent = x.text
    w.appendChild(p)
  }
  w.hidden = warnings.length === 0
}

wire()
render()
