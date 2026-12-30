// Does the assembled web version start? From the splash page into a ride in each city of its menu, hands off:
//   node runtime/engine/tools/web-start.mjs --dir=runtime/build/web-version   (serves it itself meanwhile; or --url=http://...)
//   [--again] a second visit in the same browser: what does it ask for? [--then=COMMAND] what happens between the two, such as a new publish
//   [--s=30, seconds of riding] [--graphics=medium] [--city=ID, also one that is not in the menu] [--shots=DIR] [--v]
// Fails when a ride is not reached, a request fails, a shader is missing, the game asks for a file that this checkout has and the pack has not, the page or its console reports an error, or the menu differs from cities.js.
import { chromium } from 'playwright'
import { execSync, spawn } from 'node:child_process'
import { existsSync, mkdtempSync, rmSync } from 'node:fs'
import { homedir, tmpdir } from 'node:os'
const o = Object.fromEntries(process.argv.slice(2).map(x => { const [k, ...v] = x.replace(/^--/, '').split('='); return [k, v.join('=')] }))
const url = o.url ?? 'http://localhost:5257/', seconds = +(o.s ?? 30)
const args = ['--mute-audio', '--use-angle=metal', '--enable-gpu', '--ignore-gpu-blocklist', '--disable-background-timer-throttling']
const viewport = { width: 1280, height: 800 }, folders = []
// A new profile on the disk for each: a private window keeps little of what it fetched
const browse = () => { const d = mkdtempSync(tmpdir() + '/web-start-'); folders.push(d); return chromium.launchPersistentContext(d, { headless: true, channel: 'chromium', args: [...args, '--disk-cache-size=2000000000'], viewport }) }
process.on('exit', () => { for (const d of folders) rmSync(d, { recursive: true, force: true }) })
let failed = false
// The game asks for many names that may not be there; one that the checkout has should have been declared. (default.json: the developer's mark, runtime/data/files/app.json.)
const repo = new URL('../../../', import.meta.url).pathname
const forgotten = key => key !== 'runtime/data/regions/default.json' && existsSync(key.startsWith('kits/') ? homedir() + key.slice(4) : repo + key)
if (o.dir) {
  const server = spawn(process.execPath, [new URL('../../web-site/serve.mjs', import.meta.url).pathname, '--dir=' + o.dir, '--port=5257'], { stdio: ['ignore', 'pipe', 'inherit'] })
  process.on('exit', () => server.kill())
  for (const s of ['SIGTERM', 'SIGINT']) process.on(s, () => process.exit(1))
  server.on('exit', () => { console.log('the server stopped (is one running at 5257?)'); process.exit(1) })
  await new Promise(r => server.stdout.once('data', r))
}

async function splash(faults, had) {
  const context = had ?? await browse(), page = await context.newPage()
  if (!had) {
    context.on('response', r => { if (r.status() >= 400) context.told.add(r.status() + ' ' + r.url().slice(0, 200)) })
    context.on('requestfailed', r => { if (r.failure()?.errorText !== 'net::ERR_ABORTED') context.told.add(r.failure()?.errorText + ' ' + r.url().slice(0, 200)) })
  }
  context.told = faults
  page.on('pageerror', e => faults.add('page error: ' + String(e.stack ?? e).slice(0, 300)))
  page.on('crash', () => faults.add('page crashed'))
  await page.goto(url)
  await page.locator('.city').first().waitFor()
  return { context, page }
}

const faults = new Set(), first = await splash(faults)
const cities = await first.page.evaluate(async () => (await import('./cities.js')).CITIES)
const menu = await first.page.locator('.city h3').allTextContents()
await first.page.waitForTimeout(1500)
console.log('menu: ' + menu.join(', '))
if (menu.length !== cities.length || !cities.every(c => menu.some(m => m.includes(c.title)))) faults.add('the menu is not that of cities.js')
await first.context.close()
for (const f of faults) { failed = true; console.log('  FAULT ' + f) }

const wanted = o.city && !cities.some(c => c.id === o.city) ? [{ id: o.city }] : cities.filter(c => !o.city || c.id === o.city)
let before = new Set()   // what the first visit was sent
const served = async () => o.dir ? (await fetch(url + 'served')).json() : null
for (const city of wanted) for (let visit = 1, context; visit <= ('again' in o || o.then ? 2 : 1); visit++) {
  if (visit === 2 && o.then) execSync(o.then, { stdio: 'inherit' })
  await served()
  const faults = new Set(), { page, ...opened } = await splash(faults, context)
  context = opened.context
  let seen = 0
  page.on('console', m => {
    const t = m.text()
    if ('v' in o) console.log('    ' + m.type() + ' ' + t.slice(0, 300))
    if (/^RIDE-SEEN/.test(t)) seen ||= Date.now()
    const absent = /not in pack (\S+)/.exec(t)?.[1]
    if (absent && forgotten(absent)) faults.add('not packed: ' + absent)
    // (what the program prints to stderr comes as a warning)
    if (m.type() === 'error' || /ENGINE-EXIT|RIDE-LOST|no shader|shader.*(fail|missing|not )|SCRIPT ERROR|^ERROR/i.test(t)) faults.add(m.type() + ': ' + t.slice(0, 300))
  })
  if (city.title) await page.locator('.city', { has: page.locator('h3', { hasText: city.title }) }).click()
  if (city.title) for (const [k, v] of [['game', 'free'], ['time', 'day'], ['graphics', o.graphics ?? 'medium']]) await page.click(`[data-choice=${k}] button[value=${v}]`)
  const start = Date.now()
  if (city.title) await page.locator('#play').click()
  else await page.goto(`${url}ride.html?ride&fresh&free&city=${city.id}&graphics=${o.graphics ?? 'medium'}`)
  while (!seen && Date.now() - start < 150e3) await page.waitForTimeout(200)
  if (!seen) faults.add('no ride in view after 150 s')
  const heap = () => page.evaluate(() => typeof HEAPU8 === "object" ? Math.round(HEAPU8.length / 1048576) : 0).catch(() => 0), first = await served(), heapThen = await heap()
  await page.waitForTimeout(seconds * 1000)
  if (o.shots) await page.screenshot({ path: `${o.shots}/start-${city.id}.jpg`, type: 'jpeg', quality: 60, scale: 'css' })
  console.log(`${city.id}: ${seen ? 'ride in view after ' + ((seen - start) / 1000).toFixed(1) + ' s' : 'NOT STARTED'}, ${faults.size} faults`)
  if (first) {
    const all = await served(), sum = (a, b) => `${a.list.length + (b?.list.length ?? 0)} files, ${(a.MB + (b?.MB ?? 0)).toFixed(1)} MB sent, ${a.same.length + (b?.same.length ?? 0)} the same`
    console.log(`  visit ${visit}: until the ride is in view ${sum(first)}; with ${seconds} s of riding ${sum(first, all)}; heap ${heapThen} MB, then ${await heap()} MB`)
    const got = [...first.list, ...all.list].map(x => x[0])
    if (visit === 2) for (const [what, l] of [['fetched a second time', got.filter(x => before.has(x))], ['only looked at', [...first.same, ...all.same]], ['new', got.filter(x => !before.has(x))]]) console.log(`  ${what}: ${l.length} ${l.slice(0, 20).join(' ')}`)
    before = new Set(got)
    for (const m of [...first.missing, ...all.missing]) if (!/favicon/.test(m)) faults.add('asked for and not there: ' + m)
  }
  for (const f of [...faults].slice(0, 20)) console.log('  FAULT ' + f)
  failed ||= faults.size > 0
  await page.close()
  if (visit === ('again' in o || o.then ? 2 : 1)) await context.close()
}
process.exit(failed ? 1 : 0)
