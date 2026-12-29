// Does the assembled web version start? From the splash page into a ride in each city of its menu, hands off:
//   node port/engine/tools/web-start.mjs --dir=port/build/web-version   (serves it itself meanwhile; or --url=http://...)
//   [--s=30, seconds of riding] [--graphics=medium] [--city=ID] [--shots=DIR] [--v]
// Fails when a ride is not reached, a request fails, a shader is missing, the game asks for a file that this checkout has and the pack has not, the page or its console reports an error, or the menu differs from cities.js.
import { chromium } from 'playwright'
import { spawn } from 'node:child_process'
import { existsSync } from 'node:fs'
import { homedir } from 'node:os'
const o = Object.fromEntries(process.argv.slice(2).map(x => { const [k, ...v] = x.replace(/^--/, '').split('='); return [k, v.join('=')] }))
const url = o.url ?? 'http://localhost:5257/', seconds = +(o.s ?? 30)
const args = ['--mute-audio', '--use-angle=metal', '--enable-gpu', '--ignore-gpu-blocklist', '--disable-background-timer-throttling']
const browser = await chromium.launch({ headless: true, channel: 'chromium', args })
let failed = false
// The game asks for many names that may not be there; one that the checkout has should have been declared. (default.json: the developer's mark, port/data/files/app.json.)
const repo = new URL('../../../', import.meta.url).pathname
const forgotten = key => key !== 'port/data/regions/default.json' && existsSync(key.startsWith('kits/') ? homedir() + key.slice(4) : repo + key)
if (o.dir) {
  const server = spawn(process.execPath, [new URL('../../web-site/serve.mjs', import.meta.url).pathname, '--dir=' + o.dir, '--port=5257'], { stdio: ['ignore', 'pipe', 'inherit'] })
  process.on('exit', () => server.kill())
  await new Promise(r => server.stdout.once('data', r))
}

async function splash(faults) {
  const context = await browser.newContext({ viewport: { width: 1280, height: 800 } }), page = await context.newPage()
  page.on('pageerror', e => faults.add('page error: ' + String(e.stack ?? e).slice(0, 300)))
  page.on('crash', () => faults.add('page crashed'))
  context.on('response', r => { if (r.status() >= 400) faults.add(r.status() + ' ' + r.url().slice(0, 200)) })
  context.on('requestfailed', r => { if (r.failure()?.errorText !== 'net::ERR_ABORTED') faults.add(r.failure()?.errorText + ' ' + r.url().slice(0, 200)) })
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

for (const city of cities.filter(c => !o.city || c.id === o.city)) {
  const faults = new Set(), { context, page } = await splash(faults)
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
  await page.locator('.city', { has: page.locator('h3', { hasText: city.title }) }).click()
  for (const [k, v] of [['game', 'free'], ['time', 'day'], ['graphics', o.graphics ?? 'medium']]) await page.click(`[data-choice=${k}] button[value=${v}]`)
  const start = Date.now()
  await page.locator('#play').click()
  while (!seen && Date.now() - start < 150e3) await page.waitForTimeout(200)
  if (!seen) faults.add('no ride in view after 150 s')
  await page.waitForTimeout(seconds * 1000)
  if (o.shots) await page.screenshot({ path: `${o.shots}/start-${city.id}.jpg`, type: 'jpeg', quality: 60, scale: 'css' })
  console.log(`${city.id}: ${seen ? 'ride in view after ' + ((seen - start) / 1000).toFixed(1) + ' s' : 'NOT STARTED'}, ${faults.size} faults`)
  for (const f of [...faults].slice(0, 20)) console.log('  FAULT ' + f)
  failed ||= faults.size > 0
  await context.close()
}
await browser.close()
process.exit(failed ? 1 : 0)
