// Grand Theft Bicycle RIDING playtest bot (docs/archive/GTB.md). Needs the worktree dev server on :5210.
//
//   node tools/gtb-ride-bot.mjs <missionId[,missionId…]|side3|strangers|zoe> [--speed=N] [--ghost] [--steps=400]
//        [--choice=1] [--pick=<choice text>] [--done=story1,…] [--shot=out.jpg] [--verbose]
//
// Like tools/gtb-play.mjs, but RIDES: per mission it teleports once to the mission's start (its `at`), then holds a
// speed with the test cruise control (window.__gtbWorld.cruise) while the GPS steers. The target speed is read off
// the objective text each step (speedFor below), or --speed=N. It answers dialogue (Digit<choice>, or the choice whose
// text contains --pick; Enter, not Space: Space pauses the game), presses L for action pills, K when the objective asks
// for a bell, U when a facing step says "wrong way". --ghost turns on
// testMode({ ghostTraffic }) so cars neither hold nor hit the rider. Several missions run in one page load; a line
// `RESULT <id> PASS|FAIL|TIMEOUT <why>` is printed for each. 'side3', 'strangers', 'zoe' expand to whole files.
import { chromium } from 'playwright'

const argv = process.argv.slice(2)
const args = Object.fromEntries(argv.filter((a) => a.startsWith('--')).map((a) => { const [k, ...v] = a.replace(/^--/, '').split('='); return [k, v.length ? v.join('=') : '1'] }))
const list = (argv.find((a) => !a.startsWith('--')) ?? '').split(',').filter(Boolean)
/** wall-clock ms between steps (the headless sim runs ~3× slower than the wall) */
const STEP_MS = Number(args.stepms ?? 600)
const STEPS = Number(args.steps ?? 400)

/** the target world speed (m/s) for an objective; tunable numbers inline */
export function speedFor(t) {
  const n = (re) => { const m = re.exec(t); return m ? Number(m[1]) : null }
  // (STOP in capitals is the 'now' cue; "ride there and stop facing it" is not)
  if ((/\bSTOP\b/.test(t) || /\b(stand still|hold still|stay still|don'?t move|wait here)\b/i.test(t)) && !/never stop|don'?t stop|keep moving/i.test(t)) return 0
  const between = /between (\d+(?:\.\d+)?) and (\d+(?:\.\d+)?) m\/s/i.exec(t)
  if (between) return (Number(between[1]) + Number(between[2])) / 2
  const floor = n(/never (?:drop )?(?:under|below) (\d+(?:\.\d+)?) m\/s/i) ?? n(/(?:at least|minimum) (\d+(?:\.\d+)?) m\/s/i)
  if (floor !== null) return floor + 2.5
  const toward = n(/[\d.]+\/(\d+(?:\.\d+)?) m\/s/) // 'Wind it up: 7.2/11 m/s'
  if (toward !== null) return toward + 1.5
  const reach = n(/get to (\d+(?:\.\d+)?) m\/s/i)
  if (reach !== null) return reach + 2
  const above = n(/(?:above|over|faster than|beat) (\d+(?:\.\d+)?) m\/s/i)
  if (above !== null) return above + 1.5
  const under = n(/(?:under|below|slower than|no faster than|max(?:imum)?) (\d+(?:\.\d+)?) m\/s/i)
  if (under !== null) return Math.max(1.5, under - 1)
  const ceil = n(/≤ ?(\d+(?:\.\d+)?) m\/s/) // a ceiling with someone to stay beside (Odette): well under it
  if (ceil !== null) return Math.max(1.5, ceil * 0.55)
  // a pacer to tail (Pigeon Zero, Le Fantôme): bang-bang on the gap against its band
  if (/TOO CLOSE|drop back|back off/i.test(t)) return 2
  if (/Losing it|Dropped!|Close up|get back on/i.test(t)) return 10
  const band = /(\d+) m \((?:keep )?(\d+)[–-](\d+) m/.exec(t)
  if (band) { const [g, lo, hi] = [Number(band[1]), Number(band[2]), Number(band[3])]; return g < lo + (hi - lo) * 0.3 ? 3.5 : g > lo + (hi - lo) * 0.7 ? 9 : 6.5 }
  if (/don'?t get caught/i.test(t)) return 10 // keep ahead of the cops
  if (/go back to (her|him)/i.test(t)) return 3.5 // an escort waiting: back at a walk (they have a ceiling too)
  if (/keep the brigade|keep \d★/i.test(t)) return 6 // keep the heat: let the cops keep up
  const lap = n(/\bLap (\d)\b/)
  if (lap !== null) return 6 + 2 * lap // each lap faster than the last
  if (/\b(slowly|gently|slow|crawl|walking pace)\b/i.test(t)) return 3
  if (/\b(FAST|sprint|flat out|full speed)\b/.test(t)) return 12
  if (/\brace\b/i.test(t)) return 12 // a race against a rival
  return 8
}

/** a stop-in-a-spot step ('…and stop facing X'): roll in slowly over the last metres, or the stop overshoots the spot */
function approach(t, gps) {
  // (a street stand: slow right down by it, so the L pill — which wants ≤ 4.5 m/s — comes up)
  if (gps !== null && gps < 25 && /street stands|food stand|Buy food/i.test(t)) return 2
  return gps !== null && gps < APPROACH_M && /then stop|and stop|stop facing|stop dead/i.test(t) && !/\bSTOP\b/.test(t) ? APPROACH_MPS : null
}
const APPROACH_M = 90, APPROACH_MPS = 3.5
/** a GPS route this long to a pacer means it is behind the rider (U-turn) */
const LOOP_M = 120

const MODS = ['side3', 'strangers', 'hangouts', 'story1', 'story2', 'side', 'side2', 'side4']
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=metal', '--ignore-gpu-blocklist'] })
const page = await browser.newPage({ viewport: { width: 1280, height: 800 } })
const errs = []
page.on('console', (m) => { if (m.type() === 'error') errs.push(m.text().slice(0, 240)) })
page.on('pageerror', (e) => errs.push('PAGEERR ' + e.message.slice(0, 400)))
const done = args.done ? `&gtbdone=${args.done}` : ''
await page.goto(`http://localhost:5210/?city=paris-centre&gtb=1&mode=couch&gtbreset=1${done}${args.q ?? ''}`)
await page.waitForFunction('window.gameReady === true', null, { timeout: 300_000 })
await page.waitForFunction('!!window.__gtb?.state && !!window.__gtbWorld', null, { timeout: 60_000 })
await page.waitForTimeout(3000)
// every mission's start, from the content modules themselves (Vite serves them)
const starts = await page.evaluate(async (mods) => {
  const out = {}
  for (const f of mods) {
    const m = await import(`/src/gtb/content/${f}.ts`)
    for (const v of Object.values(m)) if (Array.isArray(v)) for (const d of v) if (d && d.id && d.at) out[d.id] = { at: d.at, file: f }
  }
  return out
}, MODS)
const ids = list.flatMap((x) => x === 'side3' || x === 'strangers' || x === 'hangouts' ? Object.keys(starts).filter((k) => starts[k].file === x)
  : x === 'zoe' ? ['hangout-zoe-date'] : [x])
if (args.ghost) await page.evaluate(() => window.__gtbWorld.testMode({ ghostTraffic: true }))

const results = []
// 'id:choice text' picks that choice whenever offered (a Zoé date by title); a mission whose pick is not offered is
// failed at once and run again, up to PICK_TRIES times (a failed date does not count towards dates_n)
const PICK_TRIES = 6
const queue = ids.map((x) => { const [id, ...p] = x.split(':'); return { id, pick: p.join(':') || args.pick, tries: 0 } })
while (queue.length) {
  const job = queue.shift(), id = job.id, pick = job.pick
  const st = starts[id]
  if (!st) { console.log('RESULT', id, 'SKIP no such mission'); continue }
  // the ONE teleport: onto the mission's start
  await page.evaluate((at) => {
    const g = window.__gtb, w = window.__gtbWorld
    g.setWanted(0); w.refillEnergy(); w.cruise(null)
    if (typeof at === 'string') g.tp(at); else { const p = w.toLocal(at); g.tpXZ(p.x, p.z) }
  }, st.at)
  await page.waitForTimeout(1500)
  await page.evaluate((m) => { void window.__gtb.start(m) }, id)
  let last = '', why = '', outcome = 'TIMEOUT', speed = -1, lastU = -99
  const hist = []
  const t0 = Date.now()
  for (let i = 0; i < STEPS; i++) {
    await page.waitForTimeout(STEP_MS)
    const s = await page.evaluate(() => ({
      run: window.__gtb.running(), ui: window.__gtb.ui(), hud: window.__gtb.hud?.() ?? null, v: window.__gtbWorld.speed(), wp: window.__gtbWorld.waypointDistance(),
      choices: [...document.querySelectorAll('#gtb-ui .gtb-choice')].filter((e) => e.offsetParent).map((e) => e.textContent ?? ''),
      act: document.querySelector('#hud [class*=action]')?.textContent ?? '',
    }))
    const key = s.ui.replace(/📻[^📱]*/, '').replace(/[\d.]+/g, '#')
    if (key !== last || (args.verbose && i % 25 === 0)) { if (args.verbose) console.log(`  [${i}] v=${s.v.toFixed(1)} gps=${s.wp === null ? '-' : Math.round(s.wp)}`, s.ui.replace(/^.*?📻[^📱]*📱 📻 🔔/, '').slice(0, 200)); last = key; hist.push(s.ui.replace(/^.*?📻[^📱]*📱 📻 🔔/, '').slice(0, 200)); if (hist.length > 4) hist.shift() }
    const f = /(MISSION FAILED|FAILED)[^📻]{0,160}/.exec(s.ui); if (f) why = f[0]
    if (!s.run && i > 3) { outcome = 'END'; if (!why) { await page.waitForTimeout(400); const u = await page.evaluate(() => window.__gtb.ui()); const g = /(MISSION FAILED|FAILED)[^📻]{0,160}/.exec(u); if (g) why = g[0] } break }
    if (s.choices.length) {
      await page.keyboard.press('Enter')
      const k = pick ? s.choices.findIndex((c) => c.toLowerCase().includes(pick.toLowerCase())) : -1
      if (pick && k < 0 && s.choices.some((c) => /pick/i.test(c)) && /pick one|options|list/i.test(s.ui)) { why = `pick "${pick}" not offered`; await page.evaluate(() => window.__gtb.fail('bot: pick not offered')); continue }
      await page.keyboard.press(`Digit${k >= 0 ? k + 1 : Math.min(s.choices.length, Number(args.choice ?? 1))}`)
    } else await page.keyboard.press('Enter')
    if (/\(Tab\)/.test(s.ui)) { await page.keyboard.press('Tab'); await page.waitForTimeout(300); await page.keyboard.press('Tab') }
    const lp = /L\s*[—-][^€]*/.exec(s.ui)?.[0] ?? (/L\s*[—-]/.test(s.act) ? s.act : '')
    if (lp && (!/Steal/i.test(lp) || args.steal || /steal|nick|take|grab|borrow/i.test(s.ui.replace(lp, '')))) await page.keyboard.press('KeyL')
    if (/\b(ring|bell|ding)\b/i.test(s.ui)) await page.keyboard.press('KeyK')
    // facing steps ('wrong way! Ride in TOWARDS…'): U turns the rider round (the game's own hint), then roll slowly so the
    // mission sees the new direction of travel before STOP fires
    const wrong = /wrong (way|angle)|NO TOWER/i.test(s.ui)
    // a pacer just behind or beside: the GPS route to it is a loop round the block (it is BEHIND the rider) — turn round
    const gap = /(\d+) m \((?:keep )?\d+[–-]\d+ m/.exec(s.ui)
    const loop = /Tail |wheel|Losing it|Dropped!|TOO CLOSE|drop back|Odette has stopped|Follow /.test(s.ui) && s.wp !== null && s.wp > LOOP_M && (gap ? s.wp > 3 * Number(gap[1]) + 40 : s.wp > 2 * LOOP_M)
    if ((wrong || loop) && i - lastU > 6) { await page.keyboard.press('KeyU'); lastU = i }
    // speed cues from the HUD's own objective/counter (the whole screen has radio and toasts with m/s in them too)
    const cue = s.hud ? [s.hud.objective, s.hud.counter].filter(Boolean).join('  ') : s.ui
    const want = args.speed !== undefined ? Number(args.speed) : wrong ? 3 : approach(cue, s.wp) ?? speedFor(cue)
    // with fragile cargo aboard ("gently"), ease the speed down a step at a time: a cruise that drops 9 → 3.5 m/s at once
    // brakes harder than the Époisses forgives (story3's "bruised")
    const fragile = /gently|fragile|Époisses|do not shake/i.test(s.ui)
    const next = fragile && speed != null && want < speed - 1 ? speed - 1 : want
    if (next !== speed) { speed = next; await page.evaluate((v) => window.__gtbWorld.cruise(v), next) }
  }
  const end = await page.evaluate((m) => ({ done: (window.__gtb.state.done ?? []).includes?.(m) ?? !!window.__gtb.state.done?.[m], ui: window.__gtb.ui(), run: window.__gtb.running() }), id)
  if (end.run) await page.evaluate(() => window.__gtb.fail('bot: out of steps'))
  await page.evaluate(() => window.__gtbWorld.cruise(null))
  const pass = outcome === 'END' && end.done
  if (!pass && !why) why = (hist.slice(-2).join(' | ') + ' | ' + end.ui.slice(0, 160)).replace(/\s+/g, ' ')
  const res = `${pass ? 'PASS' : outcome === 'END' ? 'FAIL' : 'TIMEOUT'} ${Math.round((Date.now() - t0) / 1000)}s ${pass ? '' : why.slice(0, 400)}`
  if (/not offered/.test(why) && ++job.tries < PICK_TRIES) { queue.unshift(job); for (let j = 0; j < 6; j++) { await page.keyboard.press('Enter'); await page.waitForTimeout(400) } continue }
  console.log('RESULT', id + (pick ? `:${pick}` : ''), res)
  results.push([id, res])
  // let the end-of-mission banner and any dialogue clear
  for (let j = 0; j < 6; j++) { await page.keyboard.press('Enter'); await page.waitForTimeout(400) }
}
if (args.shot) await page.screenshot({ path: args.shot, type: 'jpeg', quality: 40 })
console.log('ERRORS', [...new Set(errs)].filter((e) => !/ERR_CONNECTION_REFUSED/.test(e)).slice(0, 12).join('\n') || 'none')
await browser.close()
