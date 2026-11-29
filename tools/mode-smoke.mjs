// Headless smoke test per game mode (safety net for the game.ts plug-in refactor). Needs the worktree dev server on :5210.
//
//   node tools/mode-smoke.mjs <delivery|tour|gtb|all> [--city=paris-centre] [--tour=paris-seine]
//
// Prints `RESULT <mode> PASS|FAIL <why>` and an `ERRORS` line; exit code 1 on any FAIL.
// Debug hooks relied on (keep them in game.ts): window.gameReady, window.__delivery (the Delivery instance: .phase,
// .job, .target, .update(dt, at), .accept()), window.__tour() ({id,next,of}), window.__ride() (x,z), window.__gtb
// (.state, .start, .running, .ui). The delivery rider is moved by wrapping __delivery.update so it sees the pickup's
// position (no xz teleport probe exists outside GTB, and __jump forfeits a job). Tours cannot advance a stop headless:
// the guide object is not exposed (only the Menu → Skip this stop), so that probe stops at "first stop exists".
import { chromium } from 'playwright'

const BASE = 'http://localhost:5210/'
const READY_MS = 240_000      // window.gameReady
const OFFER_MS = 90_000       // a delivery job to appear (firstOffer is 8 s of game time)
const PHASE_MS = 20_000       // phase change after "arriving"
const TOUR_SETTLE_MS = 4_000
const args = Object.fromEntries(process.argv.slice(3).map((a) => { const [k, v] = a.replace(/^--/, '').split('='); return [k, v ?? '1'] }))
const CITY = args.city ?? 'paris-centre'
const TOUR = args.tour ?? 'paris-seine'
const modes = process.argv[2] === 'all' || !process.argv[2] ? ['delivery', 'tour', 'gtb'] : [process.argv[2]]

const sleep = (ms) => new Promise((r) => setTimeout(r, ms))
async function until(page, fn, ms, every = 500) {
  const end = Date.now() + ms
  for (;;) {
    const v = await page.evaluate(fn).catch(() => null)
    if (v) return v
    if (Date.now() > end) return null
    await sleep(every)
  }
}

const probes = {
  async delivery(page) {
    // the welcome card holds the ride until any key (hold === 'welcome'), and the first offer is 8 s of ride time
    for (let i = 0; i < 20 && await page.evaluate(() => !!document.querySelector('.sr-welcome:not(.gone)')) || i < 6; i++) { await page.keyboard.press('ShiftLeft'); await sleep(1000) }
    const offered = await until(page, () => { const d = window.__delivery; return d && d.job && d.phase !== 'idle' ? d.phase : null }, OFFER_MS)
    if (!offered) return 'no delivery job offered'
    if (offered === 'offered') {
      // the offer card's accept key is Y (X declines, Space pauses), falling back to the instance
      await page.keyboard.press('KeyY')
      let ph = await until(page, () => window.__delivery.phase === 'toPickup', 3000)
      if (!ph) await page.evaluate(() => window.__delivery.accept())
      if (!(await until(page, () => window.__delivery.phase === 'toPickup', 5000))) return 'job offered but could not be accepted'
    }
    const t0 = await page.evaluate(() => ({ pk: window.__delivery.job.pickup.label, tg: !!window.__delivery.target, ride: !!window.__ride }))
    if (!t0.tg) return 'accepted job has no target'
    // the rider "arrives": __delivery.update sees the pickup's coordinates
    await page.evaluate(() => {
      const d = window.__delivery; const orig = d.update.bind(d)
      d.update = (dt, at) => { const p = d.phase === 'toPickup' ? d.job?.pickup : null; return orig(dt, p ? { x: p.x, z: p.z } : at) }
    })
    if (!(await until(page, () => window.__delivery.phase === 'toDropoff', PHASE_MS))) return `phase stuck: ${await page.evaluate(() => JSON.stringify({ ph: window.__delivery.phase, far: window.__delivery.job?.pickup.far, hold: window.__ride().hold }))}`
    const dest = await page.evaluate(() => window.__delivery.target?.label)
    return dest ? { ok: `offered -> toPickup -> toDropoff (drop-off ${dest})` } : 'toDropoff without a target'
  },
  async tour(page) {
    const st = await until(page, () => { const t = window.__tour?.(); return t && t.id ? t : null }, 60_000)
    if (!st) return 'window.__tour() has no tour id'
    if (!(st.of > 0)) return `tour ${st.id} has no stops`
    if (!(st.next >= 1)) return `tour ${st.id} has no upcoming stop (next=${st.next})`
    await sleep(TOUR_SETTLE_MS)
    const dom = await page.evaluate(() => /tour|stop/i.test(document.body.innerText))
    const rd = await page.evaluate(() => { const r = window.__ride?.(); return r && Number.isFinite(r.x) })
    if (!rd) return 'no rider position'
    return { ok: `tour ${st.id}: next stop ${st.next}/${st.of}${dom ? '' : ' (no tour text in DOM)'}` }
  },
  async gtb(page) {
    if (!(await until(page, () => !!window.__gtb?.state, 60_000))) return 'window.__gtb.state missing'
    await sleep(3000)
    await page.evaluate(() => { void window.__gtb.start('story1') })
    if (!(await until(page, () => window.__gtb.running(), 20_000))) return 'story1 not running'
    const ui = await until(page, () => { const u = window.__gtb.ui(); return u && u.trim() ? u : null }, 20_000)
    if (!ui) return 'GTB ui shows no objective'
    return { ok: `story1 running: ${ui.replace(/\s+/g, ' ').slice(0, 70)}` }
  },
}
const query = {
  delivery: `?city=${CITY}&mode=couch`,
  tour: `?city=${CITY}&mode=couch&tour=${TOUR}`,
  gtb: `?city=${CITY}&mode=couch&gtb=1&gtbreset=1&gtbtitle=0`,
}

const errs = []
let failed = false
for (const mode of modes) {
  // (a fresh browser per mode: a shared one died between modes once)
  const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 } })
  page.on('console', (m) => { if (m.type() === 'error') errs.push(`[${mode}] ${m.text().slice(0, 240)}`) })
  page.on('pageerror', (e) => errs.push(`[${mode}] PAGEERR ${e.message.slice(0, 400)}`))
  let res
  try {
    await page.goto(BASE + query[mode])
    await page.waitForFunction('window.gameReady === true', null, { timeout: READY_MS })
    res = await probes[mode](page)
  } catch (e) { res = `exception: ${e.message.split('\n')[0]}` }
  const ok = typeof res === 'object' ? res.ok : null
  if (!ok) failed = true
  console.log(`RESULT ${mode} ${ok ? 'PASS ' + ok : 'FAIL ' + res}`)
  await browser.close()
}
console.log('ERRORS', [...new Set(errs)].filter((e) => !/ERR_CONNECTION_REFUSED/.test(e)).slice(0, 20).join('\n') || 'none')
process.exit(failed ? 1 : 0)
