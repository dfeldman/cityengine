/**
 * The game's view from each Panoramax camera in <dir>/pairs.json: one look-at load per cluster, one view per photo.
 *   node --experimental-strip-types tools/pmx-pairs/shoot.ts <dir> [--city=paris-centre] [--res=low] [--only=3,7]
 * Camera at the photo's position, CAM_H above the ground, level, looking AIM_M along the azimuth, with the photo's
 * vertical fov. Writes <dir>/game/<id>.png. Skips ids already shot.
 */
import { readFileSync, existsSync, mkdirSync } from 'node:fs'
import { resolve } from 'node:path'
import { spawnSync } from 'node:child_process'
import { Projection } from '../../src/city/geo.ts'

const CAM_H = Number(process.env.CAM_H ?? 2.4) // imajbox rigs are on car roofs; bikes and hand-helds a little lower
const AIM_M = 40
// --aerial: straight down over AERIAL_AHEAD_M along the heading, north up, a narrow lens from high so walls barely lean;
// the frame spans 2·AERIAL_HALF_W east-west (tools/pmx-pairs/aerial.py fetches the IGN orthophoto of the same frame)
const AERIAL = process.argv.includes('--aerial')
const AERIAL_HALF_W = 105, AERIAL_AHEAD_M = 30, AERIAL_FOV = 45
const dir = resolve(process.argv[2])
const arg = (n: string, f: string) => process.argv.find((a) => a.startsWith(`--${n}=`))?.slice(n.length + 3) ?? f
const city = arg('city', 'paris-centre')
const res = arg('res', 'low')
const only = arg('only', '') ? new Set(arg('only', '').split(',').map(Number)) : null
const pairs = JSON.parse(readFileSync(`${dir}/pairs.json`, 'utf8')) as { id: string; cluster: number; lat: number; lon: number; az: number; vfov: number; pitch?: number }[]
const { origin } = JSON.parse(readFileSync(resolve(import.meta.dirname, '../../public/cities', city, 'v3/index.json'), 'utf8'))
const P = new Projection(origin)
const sub = AERIAL ? 'game-aerial' : 'game'
mkdirSync(`${dir}/${sub}`, { recursive: true })
const clusters = [...new Set(pairs.map((p) => p.cluster))].filter((c) => !only || only.has(c))
for (const c of clusters) {
  const ps = pairs.filter((p) => p.cluster === c && !existsSync(`${dir}/${sub}/${p.id}.png`))
  if (!ps.length) continue
  const views = ps.map((p) => {
    const { x, z } = P.toLocal({ lat: p.lat, lon: p.lon })
    const b = (p.az * Math.PI) / 180
    if (AERIAL) {
      const cx = x + Math.sin(b) * AERIAL_AHEAD_M, cz = z + Math.cos(b) * AERIAL_AHEAD_M
      // vertical span = HALF_W·2/1.75, seen through AERIAL_FOV: height = (span/2)/tan(fov/2); bearing 180 + pitch 89.9 = north up
      const h = (AERIAL_HALF_W / 1.75) / Math.tan((AERIAL_FOV * Math.PI) / 360)
      return `out=${dir}/${sub}/${p.id}.png at=${cx.toFixed(1)},${cz.toFixed(1)} height=${h.toFixed(0)} pitch=89.9 bearing=180 fov=${AERIAL_FOV} res=${res}`
    }
    const tx = x + Math.sin(b) * AIM_M, tz = z + Math.cos(b) * AIM_M
    // aimh: level aim; the target's ground may differ from the camera's, so the page levels it below via from's ground
    return `out=${dir}/game/${p.id}.png at=${tx.toFixed(1)},${tz.toFixed(1)} from=${x.toFixed(1)},${z.toFixed(1)},${CAM_H} fov=${p.vfov} aimh=${(CAM_H - AIM_M * Math.tan(((p.pitch ?? 0) * Math.PI) / 180)).toFixed(2)} res=${res}`
  })
  // the rider starts at the cluster's centroid, so its tiles and late-built detail cover every view
  const first = P.toLocal({ lat: ps.reduce((a, p) => a + p.lat, 0) / ps.length, lon: ps.reduce((a, p) => a + p.lon, 0) / ps.length })
  const t0 = Date.now()
  const r = spawnSync('node', ['--experimental-strip-types', 'tools/look-at.ts', `--city=${city}`, `--at=${first.x.toFixed(1)},${first.z.toFixed(1)}`, `--views=${views.join('|')}`],
    { cwd: resolve(import.meta.dirname, '../..'), encoding: 'utf8', timeout: 900_000 })
  console.log(`cluster ${c}: ${ps.length} views, ${Math.round((Date.now() - t0) / 1000)} s, ${(r.stdout ?? '').trim().split('\n').pop()?.slice(0, 120)} ${r.status !== 0 ? (r.stderr ?? '').slice(-300) : ''}`)
}
