// TRAILERS from the C++ game, with the TS edition's captions and cuts: records each clip with cityride --film (every picture the same slice of game time on), then hands them to tools/tour-movie/reel.ts.
//   node runtime/tools/trailer.mjs --clips=wharf,eiffel4,hyde [--title='City Ride'] [--subtitle='San Francisco · Paris'] [--outro='line|line']     the places of tools/tour-movie/clips.json (--list shows them)
//   node runtime/tools/trailer.mjs my-trailer.json                       reel.ts's spec; a clip may carry at, to, city, kmh, set, tour, skip instead of an existing "file"
//   node runtime/tools/trailer.mjs --tour=paris-seine --speed=4 --hud    a whole tour as one film, no captions
// --cut=7 seconds of each clip in the trailer · --res=1080 (the recording's short side) · --vertical (9:16) · --quality=desktop · --speed=1 · --out=file.mp4 · --small=360 a small copy beside it · --again records clips it has already
// --set=time=dusk,weather=rain · --kmh=20 (a tour's pace) · --dur=<seconds of a tour> · --game=<cityride> · clips are kept in runtime/build/film/ (never tools/tour-movie/out: those are the browser's)
import { spawn, spawnSync } from 'node:child_process'
import { existsSync, mkdirSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs'
import { basename, dirname, resolve } from 'node:path'
const ROOT = resolve(import.meta.dirname, '../..'), arg = (n, f = '') => (process.argv.find((a) => a.startsWith(`--${n}=`)) ?? `=${f}`).split('=').slice(1).join('='), flag = (n) => process.argv.includes(`--${n}`)
const FPS = 30, SKIP_S = 8, SPARE_S = 1, CRF = 18   // SKIP_S: ridden before the camera runs (the rider gets up to speed); SPARE_S: filmed past the cut
const cut = Number(arg('cut', '7')), res = Number(arg('res', '1080')), VERTICAL = flag('vertical'), long = Math.round(res * 16 / 9 / 2) * 2, W = VERTICAL ? res : long, H = VERTICAL ? long : res, speed = Number(arg('speed', '1')), quality = arg('quality', 'desktop')
const dir = resolve(ROOT, 'runtime/build/film', `${W}x${H}`), game = resolve(ROOT, arg('game', 'runtime/build/engine/cityride')), known = JSON.parse(readFileSync(resolve(ROOT, 'tools/tour-movie/clips.json'), 'utf8')).clips
if (flag('list')) { for (const c of known) console.log(c.name.padEnd(18), c.city.padEnd(14), c.title, c.note ? `(${c.note})` : ''); process.exit(0) }
const CITY = { 'san-francisco': 'San Francisco', 'paris-centre': 'Paris' }
if (!existsSync(game)) { console.log(`no game at ${game}: build it (runtime/SOKOL.md) or give --game=`); process.exit(1) }
mkdirSync(dir, { recursive: true })

/** one recording: the game writes raw pictures into a pipe, ffmpeg reads them; beside it a .json of tour-movie.ts's form */
async function record(c, seconds) {
  const out = resolve(dir, `${c.name}.mp4`), log = `${out}.log`
  if (existsSync(out) && !flag('again') && JSON.parse(readFileSync(`${out}.json`, 'utf8')).frames.length >= seconds * FPS / speed - 2) return out
  const pipe = `${out}.pipe`; rmSync(pipe, { force: true }); if (spawnSync('mkfifo', [pipe]).status) throw new Error('mkfifo failed')
  const env = { ...process.env }; for (const kv of [c.set, arg('set')].filter(Boolean).join(',').split(',').filter(Boolean)) { const [k, v] = kv.split('='); if (k === 'time') env.GP_TIME = v; else if (k === 'weather') env.GP_WEATHER = v; else console.log(`  (setting ${kv} is not known here)`) }
  const a = [`--film=${pipe}`, `--city=${c.city}`, `--size=${W}x${H}`, `--quality=${quality}`, `--film-fps=${FPS}`, `--film-speed=${speed}`, `--film-skip=${c.skip ?? (c.tour ? 0 : SKIP_S)}`, `--film-kmh=${c.kmh ?? 20}`, ...(Number.isFinite(seconds) ? [`--film-s=${seconds}`] : []), ...(c.tour ? [`--tour=${c.tour}`] : [`--film-at=${c.at}`, `--film-to=${c.to}`]), ...(flag('hud') ? ['--film-hud'] : [])]
  console.log(`== ${c.name} (${c.city}) ${W}x${H}`)
  const tmp = `${out}.part.mp4`, ff = spawn('ffmpeg', ['-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgba', '-s', `${W}x${H}`, '-framerate', String(FPS), '-i', pipe, '-c:v', 'libx264', '-preset', 'medium', '-crf', String(CRF), '-pix_fmt', 'yuv420p', '-movflags', '+faststart', tmp], { stdio: ['ignore', 'inherit', 'inherit'] })
  const ffDone = new Promise((r) => ff.on('close', r)), g = spawn(game, a, { env, stdio: ['ignore', 'pipe', 'pipe'] }); let text = '', part = ''; const frames = []
  const eat = (d) => { part += d; const l = part.split('\n'); part = l.pop(); for (const s of l) { if (s.startsWith('FILM-ROW ')) frames.push(JSON.parse(s.slice(9))); else { text += s + '\n'; if (/^FILM |^RIDE-TOUR|^RIDE error/.test(s)) console.log('  ' + s) } } }
  g.stdout.on('data', eat); g.stderr.on('data', (d) => { text += d }); const code = await new Promise((r) => g.on('close', r)); writeFileSync(log, text)
  if (!frames.length) ff.kill(); await ffDone; rmSync(pipe, { force: true }); const ended = /FILM end '([^']*)'/.exec(text)?.[1] ?? `exit ${code}`
  if (!frames.length || code) { rmSync(tmp, { force: true }); console.log(`  FAILED (${ended}), see ${log}`); return null }
  spawnSync('mv', [tmp, out]); writeFileSync(`${out}.json`, JSON.stringify({ tour: c.tour ?? null, at: c.at ?? null, to: c.to ?? null, city: c.city, fps: FPS, speed, res, size: [W, H], quality, ended, frames })); return out
}
const small = (f) => { const h = Number(arg('small', '0')); if (!h) return; const o = f.replace(/\.mp4$/, `-${h}.mp4`); spawnSync('ffmpeg', ['-v', 'error', '-y', '-i', f, '-vf', VERTICAL ? `scale=${h}:-2` : `scale=-2:${h}`, '-crf', '24', o], { stdio: 'inherit' }); console.log(`${o} ${(statSync(o).size / 1e6).toFixed(1)} MB`) }

if (arg('tour')) {
  const t = arg('tour'), city = arg('city', /^(paris|race|versailles)/.test(t) ? 'paris-centre' : 'san-francisco'), f = await record({ name: `tour-${t}-${speed}x${flag('hud') ? '-hud' : ''}`, tour: t, city, kmh: Number(arg('kmh')) || undefined }, Number(arg('dur', 'NaN')) || Infinity)
  if (!f) process.exit(1); console.log(f); small(f); process.exit(0)
}
const file = process.argv.slice(2).find((a) => !a.startsWith('--')), names = arg('clips').split(',').filter(Boolean)
if (!file && !names.length) { console.log('--clips=name,name (see --list), a spec.json, or --tour=<id>'); process.exit(1) }
const spec = file ? JSON.parse(readFileSync(file, 'utf8')) : { clips: names.map((n) => { const c = known.find((k) => k.name === n); if (!c) { console.log(`no clip '${n}' (see --list)`); process.exit(1) } return { ...c } }) }
spec.title = arg('title', spec.title ?? 'City Ride'); spec.subtitle = arg('subtitle', spec.subtitle ?? [...new Set(spec.clips.map((c) => CITY[c.city]).filter(Boolean))].join(' · ')); if (arg('outro')) spec.outro = arg('outro').split('|')
const clips = []
for (const [i, c] of spec.clips.entries()) {
  if (c.file) { clips.push({ ...c, file: resolve(dirname(file), c.file) }); continue }
  const dur = c.cut ?? cut, f = await record({ ...c, name: c.name ?? `clip-${i}` }, (dur + SPARE_S) * speed); if (!f) process.exit(1)
  const got = JSON.parse(readFileSync(`${f}.json`, 'utf8')).frames.length / FPS; clips.push({ file: f, start: 0, dur: Math.min(dur, got), title: c.title, sub: c.sub ?? CITY[c.city], cx: c.cx })
}
const out = resolve(arg('out', resolve(dir, `trailer-${clips.length}-${basename(clips[0].file, '.mp4')}.mp4`))), made = `${out}.spec.json`; mkdirSync(dirname(out), { recursive: true }); writeFileSync(made, JSON.stringify({ ...spec, clips }, null, 1))
const r = spawnSync('node', ['--experimental-strip-types', '--no-warnings', resolve(ROOT, 'tools/tour-movie/reel.ts'), made, `--out=${out}`, ...(VERTICAL ? ['--vertical'] : [])], { cwd: ROOT, stdio: 'inherit' })
if (r.status) process.exit(r.status); console.log(`${out} ${(statSync(out).size / 1e6).toFixed(1)} MB`); small(out)
