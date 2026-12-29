/**
 * A TOUR AS A SMOOTH FILM (owner, 2026-11-27: "a movie from a bike tour … for debugging so I can quickly see if there
 * are problems in the existing tours without running the game, but also for making videos to post progress").
 *
 *   npm run tour-movie -- --tour=paris-seine
 *   npm run tour-movie -- --tour=paris-seine --speed=4 --res=720 --quality=medium --duration=120
 *   npm run tour-movie -- --tour=sf-wharf --city=san-francisco --set=time=dusk,weather=clear --nohud
 *
 * The real game, in a HEADFUL Chromium (a headless one draws WebGL with no GPU worth the name), riding the tour the
 * way tour mode does (`?tour=<id>`: the game's GPS steers, the tool only sets the pace through the game's own arrow
 * keys, as tools/route-movie.ts does). Unlike route-movie's time-lapse stills, every frame of the film is a frame
 * of the game: the page's clocks are STEPPED (./clock.ts), so each output frame is exactly `speed / fps` seconds of
 * game time however long it took to draw. That is what makes it smooth — no dropped frames, no hitches, no slow
 * motion — and why the run can take far longer than the film (it is render-bound).
 *
 * The game clamps a frame to 0.1 s (src/game.ts `frame`), so at a high --speed each output frame is several game
 * frames (`substeps`, printed at the start): physics and camera smoothing then behave exactly as in a real ride.
 *
 * Options
 *   --tour=<id>            required (src/city/paris/tours.ts, src/city/sf/tours.ts)
 *   --at=lat,lon[,bearing] --to=lat,lon [--name=x]   instead of --tour: ride A to B by the game's GPS (for clips)
 *   --city=<id>            paris-centre by default; san-francisco for the SF tours (guessed from the tour id)
 *   --speed=<x>            game seconds per film second (1 = real time); default 1
 *   --fps=<n>              film frame rate; default 30
 *   --res=720|1080         default 1080
 *   --portrait             9:16 (1080×1920 at --res=1080) for vertical video; tools/tour-movie/reel.ts --vertical cuts it
 *   --quality=high|medium|low      the game's Graphics → Quality (High is `tier=desktop`); default high
 *   --set=k=v,k=v          any other setting from src/ui/settings.ts (fog=false, time=dusk, weather=rain, litter=on …)
 *   --extra=&foo=1         raw URL parameters (?without=life, ?farmass …)
 *   --kmh=<n>              target pace; default 20 (harder up hills, like route-movie); --watts=<n> pins it
 *   --skip=<s>             game seconds ridden before filming starts (not captured; still rendered)
 *   --duration=<s>         game seconds to film; default: the whole tour
 *   --capture=page|canvas  page (default) includes the HUD and tour cards; canvas is the 3D view only (a bit faster)
 *   --nohud                page capture with the DOM overlay hidden (for posting)
 *   --codec=h264|hevc      default h264 (libx264); --crf=<n> default 23 (h264) / 26 (hevc); CRF 18 made 830 MB for a 5-minute 4× film; --preset=slow
 *   --jpeg=<q>             frame quality into ffmpeg, 0–100; default 92
 *   --realtime             no stepped clock: frames taken as the game runs (jerky; for comparing)
 *   --keep-frames          also write each JPEG to <out>.frames/ (GBs at 1080p)
 *   --out=<file>           default tools/tour-movie/out/<tour>-<speed>x-<res>p.mp4
 *
 * Debugging (env): PROBE='<js expr>' prints it before and after filming; TRACE=<url part> lists matching requests and
 * those still pending at the end; CHANNEL=chrome uses installed Chrome; CHFLAGS='--flag …' adds Chromium flags;
 * --verbose prints every console line.
 *
 * Beside the film, <out>.json: one row per frame (game seconds, film seconds, lat/lon, km/h, next stop), so a frame
 * that shows a bug can be photographed with tools/ride-shot.ts --at=<lat,lon>.
 *
 * Gotchas: the dev server must be up (:5200, or SHOTS_BASE). Keep the Chromium window on screen; the throttling flags
 * below stop Chrome pausing an occluded window, but a minimised one may still present stale frames.
 */
import { chromium, type CDPSession } from 'playwright'
import { spawn } from 'node:child_process'
import { existsSync, mkdirSync, writeFileSync } from 'node:fs'
import { resolve, dirname } from 'node:path'
import { CRR, DEFAULTS } from '../../src/sim/ride.ts'
import { SF_TOURS } from '../../src/city/sf/tours.ts'
import { PARIS_TOURS } from '../../src/city/paris/tours.ts'
import { clockShim } from './clock.ts'

const arg = (n: string, f = ''): string => (process.argv.find((a) => a.startsWith(`--${n}=`)) ?? `=${f}`).split('=').slice(1).join('=')
const flag = (n: string): boolean => process.argv.includes(`--${n}`)
const num = (n: string, f: number): number => { const v = Number(arg(n, String(f))); return Number.isFinite(v) ? v : f }

// ---- tunables ------------------------------------------------------------------------------------------
/** the game's own frame clamp (src/game.ts `Math.min(0.1, …)`): no substep may be longer */
const MAX_DT = 0.1
/** game seconds with under STALL_M metres covered before the ride is called stuck (the film is kept) */
const STALL_S = 45
/** output frames in a row with the game clock not moving before the run gives up: the game held and never let go
 *  (2026-12-05: a clip at Notre-Dame froze and filmed for 23 hours). Shorter holds recover; tools/tour-movie/record-clips.py cuts them out */
const FROZEN_FILM_S = 180
const STALL_M = 5
/** how often (game seconds) the pace is nudged and a progress line printed */
const PACE_EVERY = 1
const LOG_EVERY = 30
/** real ms of zero-length frames once the city is idle, before filming (fades, late tiles) */
const SETTLE_MS = 2000
/** real ms to wait for the rider's and strangers' textures (a cold download can be slow) */
const BODIES_WAIT_MS = 240_000
/** real ms between the zero-length frames pumped while loading (time for workers and fetches) */
const PUMP_GAP_MS = 10
/** power bounds for the hill-climbing pace (route-movie's) */
const W_MIN = 45, W_MAX = 330, W_STEP = 15, W_START = 180

const ALL = [...PARIS_TOURS, ...SF_TOURS]
const tour = ALL.find((t) => t.id === arg('tour')) ?? null
/** A-TO-B mode (no --tour): start at --at=lat,lon[,bearing] and let the game's GPS ride to --to=lat,lon */
const atLL = arg('at'), toLL = arg('to')
if (!tour && !(atLL && toLL)) { console.log(`--tour=<id> (${ALL.map((t) => t.id).join(' ')}), or --at=lat,lon --to=lat,lon --city=<id>`); process.exit(1) }
const city = arg('city', tour && SF_TOURS.includes(tour) ? 'san-francisco' : 'paris-centre')
const name = tour ? tour.id : arg('name', 'a-to-b')
/** A-to-B: metres short of --to that count as arrived */
const ARRIVED_M = 25
const speed = Math.max(0.05, num('speed', 1))
const fps = Math.max(1, num('fps', 30))
const resH = arg('res', '1080') === '720' ? 720 : 1080
/** --portrait: a 9:16 window (1080×1920 / 720×1280) for Reels/TikTok; the game's FOV is vertical, so it frames like a centre crop */
const PORTRAIT = flag('portrait')
const LONG = resH === 720 ? 1280 : 1920
const W = PORTRAIT ? resH : LONG, H = PORTRAIT ? LONG : resH
/** portrait is taller than most screens, so its window is 1/DPR the size and draws at DPR× pixel density (game ?dpr=) */
const DPR = PORTRAIT ? 2 : 1
const TIERS: Record<string, string> = { high: 'desktop', medium: 'phone', low: 'ultra' }
const quality = arg('quality', 'high')
if (!TIERS[quality]) { console.log('--quality=high|medium|low'); process.exit(1) }
const capture = arg('capture', 'page') === 'canvas' ? 'canvas' : 'page'
const codec = arg('codec', 'h264') === 'hevc' ? 'hevc' : 'h264'
const crf = num('crf', codec === 'hevc' ? 26 : 23)
const jpegQ = Math.min(100, Math.max(1, num('jpeg', 92)))
const kmh = num('kmh', 20)
const skip = Math.max(0, num('skip', 0))
const duration = num('duration', Infinity)
const BASE = process.env.SHOTS_BASE ?? `http://localhost:${arg('port', '5200')}`

const settings: Record<string, unknown> = { quality: TIERS[quality] }
for (const kv of arg('set').split(',').filter(Boolean)) {
  const [k, v] = kv.split('=')
  settings[k] = v === 'true' ? true : v === 'false' ? false : v
}

/** game seconds per output frame, and how many game frames make it */
const perFrame = speed / fps
const substeps = Math.max(1, Math.ceil(perFrame / MAX_DT - 1e-9))
const stepMs = (perFrame / substeps) * 1000

const here = import.meta.dirname
const out = resolve(arg('out', resolve(here, 'out', `${name}-${speed}x-${resH}p${PORTRAIT ? '-portrait' : ''}.mp4`)))
mkdirSync(dirname(out), { recursive: true })
const framesDir = flag('keep-frames') ? `${out}.frames` : null
if (framesDir) mkdirSync(framesDir, { recursive: true })

const wattsFor = (target: number): number => {
  const v = target / 3.6
  const m = DEFAULTS.riderMassKg + DEFAULTS.bikeMassKg
  return (0.5 * 1.225 * DEFAULTS.cdA * v ** 3 + CRR.asphalt * m * 9.81 * v) / DEFAULTS.drivetrain
}

console.log(`${tour ? tour.name : `${atLL} → ${toLL}`} (${city}) → ${out}`)
console.log(`${W}×${H} @ ${fps} fps, ${speed}× (${perFrame.toFixed(3)} game s/frame = ${substeps} game frame${substeps > 1 ? 's' : ''} of ${stepMs.toFixed(1)} ms), quality ${quality}, ${capture} capture, ${codec} crf ${crf}`)

// ---- ffmpeg, fed JPEGs as they are taken (rendering is the bottleneck, so a slow preset costs nothing) ----
const ffArgs = ['-hide_banner', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-c:v', 'mjpeg', '-framerate', String(fps), '-i', '-',
  '-vf', `scale=${W}:${H}:flags=lanczos`, '-pix_fmt', 'yuv420p',
  ...(codec === 'hevc' ? ['-c:v', 'libx265', '-tag:v', 'hvc1', '-x265-params', 'log-level=error'] : ['-c:v', 'libx264']),
  '-preset', arg('preset', 'slow'), '-crf', String(crf), '-movflags', '+faststart', out]
const ff = spawn('ffmpeg', ffArgs, { stdio: ['pipe', 'inherit', 'pipe'] })
let ffErr = ''
ff.stderr.on('data', (d) => { ffErr += d })
ff.stdin.on('error', (e) => console.error('ffmpeg pipe:', e.message))
const ffDone = new Promise<number>((r) => ff.on('close', (c) => r(c ?? 1)))
const write = (buf: Buffer): Promise<void> => new Promise((r) => { if (!ff.stdin.write(buf)) ff.stdin.once('drain', r); else r() })

// ---- the browser -----------------------------------------------------------------------------------------
/*
 * A PERSISTENT PROFILE, so the asset bucket's downloads are cached between runs the way a player's browser caches
 * them. A fresh Playwright profile fetches ~550 files from the bucket at once on every run, and some of the avatar
 * textures never arrive (2026-11-27: the rider rode as a bare bike, the strangers as boxes — their materials never
 * became ready). Delete tools/cache/tour-movie-profile to start cold.
 */
const profile = resolve(here, '..', 'cache', 'tour-movie-profile')
const browser = await chromium.launchPersistentContext(profile, {
  headless: false, ...(process.env.CHANNEL ? { channel: process.env.CHANNEL } : {}),
  viewport: { width: W / DPR, height: H / DPR }, deviceScaleFactor: DPR,
  args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist', '--disable-background-timer-throttling',
    '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows', ...(process.env.CHFLAGS ?? '').split(' ').filter(Boolean), `--window-size=${W / DPR},${H / DPR + 100}`],
})
const page = browser.pages()[0] ?? await browser.newPage()
page.on('pageerror', (e) => console.error('  page threw:', e.message))
page.on('console', (m) => { if (flag('verbose') || (m.type() === 'error' && !m.text().startsWith('Failed to load resource'))) console.error(`  page ${m.type()}:`, m.text().slice(0, 300)) })
const failedHosts = new Set<string>()
/** TRACE=<substring>: requests whose URL contains it, and which are still pending at the end (debugging loads) */
const pending = new Map<string, number>()
if (process.env.TRACE) {
  page.on('request', (r) => { if (r.url().includes(process.env.TRACE!)) pending.set(r.url(), Date.now()) })
  page.on('requestfinished', async (r) => { if (pending.delete(r.url())) console.log(`  TRACE done ${(await r.response())?.status()} ${r.url().slice(-60)}`) })
  page.on('requestfailed', (r) => { if (pending.delete(r.url())) console.log(`  TRACE failed ${r.failure()?.errorText} ${r.url().slice(-60)}`) })
}
page.on('requestfailed', (r) => { const h = new URL(r.url()).origin; if (!failedHosts.has(h)) { failedHosts.add(h); console.error(`  fetch failed: ${r.url().slice(0, 200)} (${r.failure()?.errorText}; further failures from ${h} not shown)`) } })
await page.addInitScript(clockShim(settings))
/** the game page: dash.html since the landing page took index.html (2026-12-05), / before */
const GAME_PAGE = existsSync(resolve(import.meta.dirname, '..', '..', 'dash.html')) ? 'dash.html' : ''
const url = `${BASE}/${GAME_PAGE}?city=${city}${tour ? `&tour=${tour.id}` : `&at=${atLL}`}&device=bike&starthold=0&tier=${TIERS[quality]}${DPR > 1 ? `&dpr=${DPR}` : ''}${arg('extra')}`
console.log(`opening ${url}`)
await page.goto(url)
/*
 * The clock is taken over at once: tour mode puts the rider on the road as soon as the game is up, and a real-time
 * load is two minutes of tour ridden before the first frame. Until the city is ready the tool pumps ZERO-length
 * steps — frames are drawn and tiles built, but the game's dt is ~0, so the rider waits at the first stop.
 */
await page.waitForFunction('!!window.__movie', null, { timeout: 60_000 })
if (!flag('realtime')) await page.evaluate('window.__movie.start()')
const pumpUntil = async (cond: string, ms: number, what: string): Promise<void> => {
  const t0 = Date.now()
  while (!(await page.evaluate(`!!(${cond})`))) {
    if (Date.now() - t0 > ms) { console.warn(`(${what})`); return }
    await page.evaluate('window.__movie.step(0)')
    await page.waitForTimeout(PUMP_GAP_MS)
  }
}
await pumpUntil('window.gameReady === true && window.riderReady === true', 240_000, 'game never ready')
await pumpUntil('window.treesReady === true', 180_000, 'vegetation still loading')
await pumpUntil('window.__cityIdle && window.__cityIdle() === true', 180_000, 'city never went idle')
/*
 * The rider's body and the strangers draw only once every texture has arrived (Babylon skips a mesh whose material is
 * not ready); until then the film shows a bare bike and boxes. Their first download from the bucket can take minutes.
 */
const BODIES_READY = `(() => { const s = window.__scene; const b = s.getMeshByName('player.body');
  const crowd = s.meshes.filter((m) => m.name.startsWith('crowd') && m.material && m.getTotalVertices() > 1000);
  return (!b || b.isReady(true)) && crowd.every((m) => m.isReady(true)) })()`
if (!/without=[^&]*life/.test(arg('extra'))) await pumpUntil(BODIES_READY, BODIES_WAIT_MS, 'rider or strangers still not textured: they will be missing from the film')
for (let t0 = Date.now(); Date.now() - t0 < SETTLE_MS;) { await page.evaluate('window.__movie.step(0)'); await page.waitForTimeout(PUMP_GAP_MS) }
if (flag('nohud')) await page.addStyleTag({ content: 'body > *:not(canvas):not(#app), #minimap { visibility: hidden !important }' })

// the pace, through the game's keys (src/controls.ts: 15 W a press, from 180 W)
let watts = arg('watts') ? num('watts', W_START) : Math.round(wattsFor(kmh) / W_STEP) * W_STEP
const presses = Math.round((watts - W_START) / W_STEP)
for (let i = 0; i < Math.abs(presses); i++) await page.keyboard.press(presses > 0 ? 'ArrowUp' : 'ArrowDown')
watts = W_START + presses * W_STEP
const holdPace = async (v: number): Promise<void> => {
  if (arg('watts')) return
  if (v < kmh * 0.8 && watts < W_MAX) { await page.keyboard.press('ArrowUp'); watts += W_STEP }
  else if (v > kmh * 1.15 && watts > W_MIN) { await page.keyboard.press('ArrowDown'); watts -= W_STEP }
}

const cdp: CDPSession | null = capture === 'page' ? await browser.newCDPSession(page) : null
if (!tour) {
  const r = await page.evaluate(`window.__route(${toLL})`) as { length: number } | null
  if (!r) { console.error(`no route from ${atLL} to ${toLL}`); await browser.close(); process.exit(1) }
  console.log(`route ${r.length} m`)
}

type Probe = { s: number; m: number; v: number; ll: string; left: number | null; tour: { next: number | null; of: number | null; ended: boolean } }
const probe = async (): Promise<Probe> => page.evaluate(`(() => { const c = window.__clock(); return { s: c.seconds, m: c.travelled, v: c.speed * 3.6, ll: window.__here(), tour: window.__tour(), left: window.__routeLeft() } })()`) as Promise<Probe>

/** one output frame's worth of game time; the last substep's picture is the frame */
const advance = async (grab: boolean): Promise<Buffer | null> => {
  if (flag('realtime')) await page.waitForTimeout(perFrame * 1000)
  else for (let i = 0; i < substeps; i++) {
    const last = i === substeps - 1
    if (last && grab && capture === 'canvas') {
      const d = await page.evaluate(`(() => { window.__movie.step(${stepMs}); return window.__movie.canvas(${jpegQ / 100}) })()`) as string | null
      return d ? Buffer.from(d.slice(d.indexOf(',') + 1), 'base64') : null
    }
    await page.evaluate(`window.__movie.step(${stepMs})`)
  }
  if (!grab || !cdp) return null
  const r = await cdp.send('Page.captureScreenshot', { format: 'jpeg', quality: jpegQ, optimizeForSpeed: true })
  return Buffer.from(r.data, 'base64')
}

if (process.env.PROBE) console.log('PROBE before:', await page.evaluate(process.env.PROBE))
const probeEnd = async (): Promise<void> => { if (process.env.PROBE) console.log('PROBE after:', await page.evaluate(process.env.PROBE)) }
const rows: { f: number; t: number; s: number; lat: number; lon: number; kmh: number; next: number | null }[] = []
let p = await probe()
const s0 = p.s
let lastPace = p.s, lastLog = p.s, stallAt = p.s, stallM = p.m
let ended = ''
let clockF = 0, clockS = p.s
const wall0 = Date.now()
console.log(`pace ${watts} W (target ${kmh} km/h)${skip ? `; skipping ${skip} s` : ''}`)
for (let f = 0, filmed = 0; ; f++) {
  const filming = p.s - s0 >= skip
  const jpg = await advance(filming)
  p = await probe()
  if (filming && jpg) {
    if (framesDir) writeFileSync(resolve(framesDir, `${String(filmed).padStart(6, '0')}.jpg`), jpg)
    await write(jpg)
    const [lat, lon] = p.ll.split(',').map(Number)
    rows.push({ f: filmed, t: +(filmed / fps).toFixed(3), s: +p.s.toFixed(2), lat, lon, kmh: +p.v.toFixed(1), next: p.tour.next })
    filmed++
  }
  if (p.s - lastPace >= PACE_EVERY) { lastPace = p.s; await holdPace(p.v) }
  if (p.s - lastLog >= LOG_EVERY) {
    lastLog = p.s
    const wall = (Date.now() - wall0) / 1000
    console.log(`  game ${Math.round(p.s - s0)} s · ${(p.m / 1000).toFixed(2)} km · ${p.v.toFixed(0)} km/h · stop ${p.tour.next ?? '-'}/${p.tour.of ?? '-'} · ${filmed} frames · ${(f / Math.max(1, wall)).toFixed(1)} frames/s real`)
  }
  if (p.m - stallM > STALL_M) { stallM = p.m; stallAt = p.s }
  if (p.s !== clockS) { clockS = p.s; clockF = f }
  if (f - clockF > FROZEN_FILM_S * fps) { ended = `FROZEN at ${p.ll} (game clock still for ${FROZEN_FILM_S} s of film)`; break }
  if (p.tour.ended) { ended = 'tour finished'; break }
  if (!tour && p.left !== null && p.left < ARRIVED_M) { ended = 'arrived'; break }
  if (p.s - stallAt > STALL_S) { ended = `STALLED at ${p.ll} (no ground covered for ${STALL_S} s)`; break }
  if (filming && p.s - s0 - skip >= duration) { ended = `--duration reached`; break }
}
await probeEnd()
if (process.env.TRACE) console.log(`  TRACE still pending: ${[...pending.keys()].map((u) => u.slice(-60)).join(' ') || 'none'}`)
ff.stdin.end()
const code = await ffDone
await browser.close()
writeFileSync(`${out}.json`, JSON.stringify({ tour: tour?.id ?? null, at: atLL || null, to: toLL || null, city, fps, speed, res: resH, size: [W, H], quality, settings, ended, frames: rows }, null, 0))
if (code !== 0) { console.error(ffErr.slice(-2000)); process.exit(1) }
console.log(`${ended}. ${rows.length} frames (${(rows.length / fps).toFixed(1)} s of film) in ${((Date.now() - wall0) / 60000).toFixed(1)} min → ${out}`)
