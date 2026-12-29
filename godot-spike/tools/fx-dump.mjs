// Capture the game's compiled shaders, per-material uniform values and textures at one spot (tools/fx-capture.mjs).
//   node godot-spike/tools/fx-dump.mjs [--city=paris-centre --at=48.8735,2.3290] [--settle=40] [--out=~/godot-tools/fx/opera]
// Own Chrome profile, so it can run beside dump-scene / dump-tiles.
import { chromium } from 'playwright'
import { mkdirSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { homedir } from 'node:os'
import { captureEffects } from './fx-capture.mjs'
const arg = (n, f = '') => { const h = process.argv.slice(2).find((a) => a.startsWith(`--${n}=`)); return h ? h.slice(n.length + 3) : f }
const OUT = resolve(arg('out', homedir() + '/godot-tools/fx/opera'))
mkdirSync(OUT + '/tex', { recursive: true })
const ctx = await chromium.launchPersistentContext('/private/tmp/claude-501/fx-probe-profile', { channel: 'chrome', headless: false, viewport: { width: 1200, height: 750 }, args: ['--ignore-gpu-blocklist'] })
const page = ctx.pages()[0] ?? await ctx.newPage()
await page.goto(`http://localhost:5200/dash.html?city=${arg('city', 'paris-centre')}&at=${arg('at', '48.8735,2.3290')}&mode=debug`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 300000 })
await page.waitForTimeout(Number(arg('settle', '40')) * 1000)
const r = await page.evaluate(captureEffects)
if (r.error) { console.log(r.error); process.exit(1) }
let png = 0, f32 = 0
for (const [id, t] of Object.entries(r.textures)) {
  if (t.png) { writeFileSync(`${OUT}/tex/${id}.png`, Buffer.from(t.png, 'base64')); delete t.png; t.file = id + '.png'; png++ }
  if (t.f32) { writeFileSync(`${OUT}/tex/${id}.f32`, Buffer.from(t.f32, 'base64')); delete t.f32; t.file = id + '.f32'; f32++ }
}
writeFileSync(OUT + '/fx.json', JSON.stringify(r))
const why = Object.values(r.textures).filter((t) => t.why).map((t) => `${t.name}:${t.why}`)
console.log(`${Object.keys(r.effects).length} effects, ${Object.keys(r.mats).length} material bindings, ${Object.keys(r.textures).length} textures (${png} png, ${f32} float), ${why.length} unread`)
console.log('unread:', why.slice(0, 12).join(' | '))
await ctx.close()
