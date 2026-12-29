// Godot spike: read back the colour texture of every Standard/PBR material (trees, plants, crowd) to <out>.tex/ + <out>.tex.json
//   node godot-spike/tools/dump-textures.mjs [--at=48.8735,2.3290] [--out=../godot-tools/dump/opera]
import { chromium } from 'playwright'
import { captureTextures, saveTextures, captureGrassMask, saveGrassMask } from './tex-capture.mjs'
import { mkdirSync, writeFileSync, openSync, writeSync, closeSync } from 'node:fs'
import { resolve, dirname } from 'node:path'
import { execFileSync } from 'node:child_process'

const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const W = Number(arg('w', '1440')), H = Number(arg('h', '900'))
const OUT = resolve(arg('out', '../godot-tools/dump/opera'))
mkdirSync(dirname(OUT), { recursive: true })
const SETTLE = Number(arg('settle', '60')), SECS = Number(arg('secs', '30'))
const profile = '/private/tmp/claude-501/tex-chrome-profile'
const ctx = await chromium.launchPersistentContext(profile, { channel: 'chrome', headless: false, viewport: null,
  args: ['--ignore-gpu-blocklist', `--window-size=${W},${H + 90}`, '--window-position=0,0', '--disable-background-timer-throttling',
    '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows', ...(process.argv.includes('--jitless') ? ['--js-flags=--jitless'] : [])] })
const page = ctx.pages()[0] ?? await ctx.newPage()
const front = async () => {
  await page.bringToFront().catch(() => {})
  try {
    const pid = execFileSync('pgrep', ['-f', `user-data-dir=${profile}`]).toString().split('\n').filter(Boolean)
      .find((p) => !execFileSync('ps', ['-o', 'command=', '-p', p]).toString().includes('--type='))
    if (pid) execFileSync('osascript', ['-e', `tell application "System Events" to set frontmost of (first process whose unix id is ${pid}) to true`], { timeout: 5000 })
  } catch { /* best effort */ }
}
await ctx.addInitScript(() => { if (!sessionStorage.getItem('abCleared')) { sessionStorage.setItem('abCleared', '1'); for (const k of Object.keys(localStorage)) if (k.startsWith('cycledash.')) localStorage.removeItem(k) } })
const url = `http://localhost:5200/dash.html?city=${arg('city', 'paris-centre')}&at=${arg('at', '48.8735,2.3290')}&mode=debug${arg('q') ? '&' + arg('q') : ''}`
const t0 = Date.now()
await front()
await page.goto(url)
await page.waitForFunction('window.gameReady === true', null, { timeout: 300_000 })
await page.waitForFunction('window.riderReady === true', null, { timeout: 120_000 }).catch(() => console.log('riderReady never came'))
console.log(`loaded ${((Date.now() - t0) / 1000) | 0}s, settling ${SETTLE}s`)

// every Standard/PBR material's colour texture, read back from the GPU as PNG, keyed by material name
console.log('grass mask', saveGrassMask(OUT, await page.evaluate(captureGrassMask)))
const n = process.argv.includes('--maskonly') ? 0 : saveTextures(OUT, await page.evaluate(captureTextures))
console.log(`textures: ${n}`, JSON.stringify(await page.evaluate(() => window.__texWhy)).slice(0, 600))
await ctx.close()
