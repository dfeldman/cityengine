// Grand Theft Bicycle playtest driver (docs/archive/GTB.md). Needs the worktree dev server on :5210.
//
//   node tools/gtb-play.mjs <missionId> [--done=story1,story2] [--choice=1] [--shot=out.jpg] [--steps=200] [--keep]
//
// Loads paris-centre with ?gtb=1&gtbreset=1, marks --done missions passed, starts <missionId>, then loops:
// answers dialogue (Space, or Digit<choice> when choices show), presses L when an action pill offers one, and
// teleports onto the current GPS target (window.__gtb.target()). Prints the GTB UI text each step and the outcome.
import { chromium } from 'playwright'

const args = Object.fromEntries(process.argv.slice(3).map((a) => { const [k, v] = a.replace(/^--/, '').split('='); return [k, v ?? '1'] }))
const id = process.argv[2]
const done = args.done ? `&gtbdone=${args.done}` : ''
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: { width: 1280, height: 800 } })
const errs = []
page.on('console', (m) => { if (m.type() === 'error') errs.push(m.text().slice(0, 240)) })
page.on('pageerror', (e) => errs.push('PAGEERR ' + e.message.slice(0, 400)))
await page.goto(`http://localhost:5210/?city=paris-centre&gtb=1&mode=couch&gtbreset=1${done}${args.q ?? ''}`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 240_000 })
await page.waitForFunction('!!window.__gtb?.state', null, { timeout: 60_000 })
await page.waitForTimeout(3000)
let last = ''
const ui = () => page.evaluate(() => window.__gtb.ui())
// --switch=zoe|jm: the free-roam character switch first (phone Missions menu → 🔄 Switch to …)
if (args.switch) {
  const ok = await page.evaluate((to) => window.__gtb.switchLead(to), args.switch)
  await page.waitForTimeout(4500)
  console.log('SWITCH', args.switch, ok, JSON.stringify(await page.evaluate(() => ({ lead: window.__gtb.lead(), roam: window.__gtb.state.flags.roam_lead }))))
}
if (id && id !== 'none') {
  await page.evaluate((m) => { void window.__gtb.start(m) }, id)
  const steps = Number(args.steps ?? 200)
  for (let i = 0; i < steps; i++) {
    await page.waitForTimeout(700)
    const s = await page.evaluate(() => ({
      run: window.__gtb.running(), t: window.__gtb.target(), ui: window.__gtb.ui(),
      choices: [...document.querySelectorAll('#gtb-ui .gtb-choice')].filter((e) => e.offsetParent).length,
      act: document.querySelector('#hud [class*=action]')?.textContent ?? '',
    }))
    if (s.ui !== last) { console.log(`[${i}]`, s.ui.slice(0, 300)); last = s.ui }
    if (/MISSION FAILED/.test(s.ui)) console.log('FAILED:', (s.ui.match(/MISSION FAILED.{0,160}/) ?? [s.ui.slice(0, 200)])[0])
    if (!s.run && i > 3) break
    if (s.choices) { await page.keyboard.press('Space'); await page.keyboard.press(`Digit${Math.min(s.choices, Number(args.choice ?? 1))}`) }
    else await page.keyboard.press('Space')
    if (/\(Tab\)/.test(s.ui)) { await page.keyboard.press('Tab'); await page.waitForTimeout(300); await page.keyboard.press('Tab') }
    // L for mission/talk/shop pills; steal only when the objective asks for it (or --steal)
    const lp = /L\s*[—-][^€]*/.exec(s.ui)?.[0] ?? (/L\s*[—-]/.test(s.act) ? s.act : '')
    if (lp && (!/Steal/i.test(lp) || args.steal || /steal|nick|take|grab|borrow/i.test(s.ui.replace(lp, '')))) await page.keyboard.press('KeyL')
    // 'Lose the Brigade' steps: jump well away from every cop (they then lose the trail and the heat fades)
    if (/\bLose\b/i.test(s.ui) && !args.noTp) {
      await page.evaluate(() => { const w = window.__gtbWorld; const me = w.pos(); const p = w.randomStreetPoint(me, 450, 700); if (p) window.__gtb.tpXZ(p.x, p.z) })
      continue
    }
    // 'stop' steps (red lights, photo stops): let go of the pedals
    if (/\bstop\b/i.test(s.ui)) await page.keyboard.press('ArrowDown')
    // steal steps: jump next to the mission's target bike (its kerb spot can snap to another street than the waypoint)
    if (/Steal/i.test(s.ui) && !args.noTp) {
      const ok = await page.evaluate(() => { const b = (window.__gtb.bikes?.() ?? []).find((x) => x.target); if (b) { window.__gtb.tpXZ(b.at.x + 2, b.at.z); return true } return false })
      if (ok) continue
    }
    if (s.t && !args.noTp) await page.evaluate((p) => window.__gtb.tpXZ(p.x, p.z), s.t.p)
  }
}
const st = await page.evaluate(() => ({ lead: window.__gtb.lead?.(), done: window.__gtb.state.done, money: window.__gtb.state.money, stars: window.__gtb.state.stars, run: window.__gtb.running() }))
console.log('RESULT', JSON.stringify(st))
if (args.shot) await page.screenshot({ path: args.shot, type: 'jpeg', quality: 40 })
console.log('ERRORS', [...new Set(errs)].filter((e) => !/ERR_CONNECTION_REFUSED/.test(e)).slice(0, 20).join('\n') || 'none')
await browser.close()
