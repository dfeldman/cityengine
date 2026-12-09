// Summarise ab-sweep.sh logs: per config, the loading part of the ride (t < --split s after page load) and the steady part.
//   node tools/perf/ab-summary.mjs dir/paris [--split=170]      (reads dir/paris.<label>.log, in the order of dir/paris.order)
import { readFileSync, readdirSync, existsSync } from 'node:fs'
import { dirname, basename } from 'node:path'
const stem = process.argv[2], split = Number((process.argv.find((a) => a.startsWith('--split=')) ?? '--split=170').slice(8))
const dir = dirname(stem), pre = basename(stem) + '.'
const order = existsSync(stem + '.order') ? readFileSync(stem + '.order', 'utf8').trim().split('\n') : readdirSync(dir).filter((f) => f.startsWith(pre) && f.endsWith('.log')).map((f) => f.slice(pre.length, -4))
const med = (a) => { if (!a.length) return NaN; const b = a.slice().sort((x, y) => x - y); return b[Math.floor(b.length / 2)] }
const f = (v, w = 6) => (Number.isFinite(v) ? v.toFixed(1) : '-').padStart(w)
console.log(`${''.padEnd(14)} | LOADING (t<${split}s)              | STEADY (t>=${split}s)                    |`)
console.log(`${'config'.padEnd(14)} |   fps loopJS   gpu  >100/min |   fps loopJS   gpu  >100/min  draws |  fg`)
for (const label of order) {
  const file = `${dir}/${pre}${label}.log`
  if (!existsSync(file)) continue
  const txt = readFileSync(file, 'utf8')
  const rows = txt.split('\n').filter((l) => /^ +\d+ +-?\d+ +-?\d+ /.test(l)).map((l) => l.trim().split(/\s+/)).map((c) => ({ t: +c[0], fps: +c[3], loop: +c[6], gpu: +c[7], draws: +c[8], h100: +(c[11] ?? NaN) }))
  const part = (rs) => { const secs = rs.length * 5; return [med(rs.map((r) => r.fps)), med(rs.map((r) => r.loop)), med(rs.map((r) => r.gpu)), rs.reduce((a, r) => a + r.h100, 0) / (secs / 60), med(rs.map((r) => r.draws))] }
  const a = part(rows.filter((r) => r.t < split)), b = part(rows.filter((r) => r.t >= split))
  const fg = (txt.match(/^foreground: (\d+\/\d+)/m) ?? [])[1] ?? '?'
  console.log(`${label.padEnd(14)} | ${f(a[0])} ${f(a[1])} ${f(a[2])} ${f(a[3], 9)} | ${f(b[0])} ${f(b[1])} ${f(b[2])} ${f(b[3], 9)} ${String(b[4]).padStart(6)} | ${fg}`)
}
