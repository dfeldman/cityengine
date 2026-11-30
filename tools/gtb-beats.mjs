// GTB pacing probe: how often does something happen? Needs the :5210 dev server.
//   node tools/gtb-beats.mjs [--mission=story1] [--secs=300] [--speed=6] [--done=…] [--quiet=30] [--sheet=prefix --every=30]
// New game, starts the mission (none: free roam), cruises at --speed m/s while the GPS steers, answers dialogue
// (Enter, Digit1), presses L at pills. Prints every beat (__gtb.beats(): lines and toasts, game clock), then the gaps
// longer than --quiet seconds and the beats per minute.
import { chromium } from 'playwright'
const a = Object.fromEntries(process.argv.slice(2).map((x) => { const [k, ...v] = x.replace(/^--/, '').split('='); return [k, v.length ? v.join('=') : '1'] }))
const secs = Number(a.secs ?? 300), quiet = Number(a.quiet ?? 30)
const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const p = await b.newPage({ viewport: { width: 640, height: 400 } })
const errs = []
p.on('pageerror', (e) => errs.push('PAGEERR ' + e.message.slice(0, 300)))
await p.goto(`http://localhost:5210/?city=paris-centre&gtb=1&mode=couch&gtbreset=1${a.done ? '&gtbdone=' + a.done : ''}${a.q ?? ''}`)
await p.waitForFunction('window.gameReady === true && !!window.__gtb?.beats', null, { timeout: 300_000 })
await p.waitForTimeout(3000)
if (a.lead === 'zoe') {   // roam as Zoé (needs --done=…story6)
  console.log('switch', await p.evaluate(() => window.__gtb.switchLead('zoe')))
  for (let i = 0; i < 10; i++) { await p.keyboard.press('Enter'); await p.waitForTimeout(700) }
}
const mission = a.mission ?? 'story1'
const t0 = await p.evaluate((m) => { if (m !== 'none' && !window.__gtb.running()) window.__gtb.start(m); window.__gtbWorld.cruise(null); return window.__gtbWorld.time() }, mission)
let now = t0, last = '', lw = ''
const census = () => p.evaluate(() => ({ meshes: window.__scene.meshes.length, materials: window.__scene.materials.length, nodes: window.__scene.transformNodes.length, textures: window.__scene.textures.length, gtbNodes: window.__scene.transformNodes.filter((n) => /^(npc|stall|beacon|rider|police|bike|croissant|scooter|cast-ph|zoe-ph|npc-ph)$/.test(n.name)).length, gtbTex: window.__scene.textures.filter((t) => /npc-label/.test(t.name)).length }))
const c0 = a.leak ? await census() : null
const shots = []; let nextShot = 15
while (now - t0 < secs) {
  await p.waitForTimeout(700)
  const s = await p.evaluate(() => ({ ui: window.__gtb.ui(), act: window.__gtb.action(), t: window.__gtbWorld.time() }))
  now = s.t
  if (a.why) { const w = await p.evaluate(() => window.__gtb.pacing.why()); const k = JSON.stringify({ ...w, quiet: 0 }); if (k !== lw) console.log('WHY', (now - t0).toFixed(0), JSON.stringify(w)); lw = k }
  if (/\b1\b.*\b2\b/.test(s.ui) && /choose|\[1\]|1 ·|①/.test(s.ui)) await p.keyboard.press('Digit1')
  else if (s.ui !== last && /Enter|Space|▶|continue/i.test(s.ui)) await p.keyboard.press('Enter')
  else await p.keyboard.press('Digit1')
  if (s.act && !/Steal|Start:|Respray/.test(s.act)) await p.keyboard.press('KeyL')   // (no steals: heat busts the run; no mission starts or resprays)
  await p.evaluate((v) => window.__gtbWorld.cruise(v), Number(a.speed ?? 6))
  last = s.ui
  if (a.sheet && now - t0 >= nextShot) { const f = `${a.sheet}-${String(Math.round(now - t0)).padStart(3, '0')}.jpg`; await p.screenshot({ path: f, type: 'jpeg', quality: 40 }); shots.push(f); nextShot += Number(a.every ?? 30) }
}
if (shots.length) console.log('SHOTS', shots.join(' '))
const beats = (await p.evaluate(() => window.__gtb.beats())).filter((x) => x.t >= t0).map((x) => ({ ...x, t: +(x.t - t0).toFixed(1) }))
for (const x of beats) console.log(String(x.t).padStart(6), x.k.padEnd(5), x.text)
let prev = 0; const gaps = []
for (const x of [...beats, { t: +(now - t0).toFixed(1) }]) { if (x.t - prev > quiet) gaps.push(`${prev}–${x.t} (${Math.round(x.t - prev)} s)`); prev = x.t }
console.log('GAPS >', quiet, 's:', gaps.join(', ') || 'none')
console.log('BEATS/min', (beats.length / ((now - t0) / 60)).toFixed(1), 'over', Math.round(now - t0), 's; mission now', await p.evaluate(() => window.__gtb.running()?.id ?? window.__gtb.running() ?? null))
if (c0) console.log('CENSUS start', JSON.stringify(c0), 'end', JSON.stringify(await census()))
console.log('LEAD', await p.evaluate(() => window.__gtb.lead?.()), 'calls', beats.filter((x) => /📞/.test(x.text)).length, 'gig offers', beats.filter((x) => /signalling|job|gig/i.test(x.text)).length)
console.log('PERF', JSON.stringify(await p.evaluate(() => window.__gtb.perf?.() ?? null)), 'ms per frame in the GTB engine')
console.log('ERRORS', [...new Set(errs)].slice(0, 6).join('\n') || 'none')
await b.close()
