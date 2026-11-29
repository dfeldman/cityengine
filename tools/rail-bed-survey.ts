/**
 * Where a track's bed (tools/rail-levels.ts `bedLines`) stands over the bare earth, on IGN's lidar: every surface rail and tram
 * line of a baked Paris city, at the old grades (tram held to 0.04) and at a trial pair, the runs more than RISE m up listed biggest first. The bed
 * lays the ground within BED_WIDE of the track to its level, so a run here is a ridge heaped along the track in the game
 * (2026-11-27, Boulevard Victor).   npx tsx tools/rail-bed-survey.ts <city> [RISE=2] [trialTram=0.1] [trialRail=0.04]
 *   (HOLE=m: the trial's longest gap taken as a deck, not filled; the trial skips the ground under roofs unless ROOF=0)
 */
import { readPackage, readV2 } from './bake-files.ts'
import { unpackPoints, type PackedRail } from '../src/city/package.ts'
import { Projection } from '../src/city/geo.ts'
import { ignLidar } from './ign-lidar.ts'
import { bedLines, roofedBy } from './rail-levels.ts'

const [city, rs, tt, tr] = process.argv.slice(2)
const RISE = Number(rs ?? 2)
const pkg = readPackage(city), v2 = readV2(city, false)
const proj = new Projection(v2.index.origin)
const datum = (v2.index as unknown as { datumMsl?: number }).datumMsl ?? 32.94
const rails = (pkg.rails ?? []).filter((r) => (r.kind === 'rail' || r.kind === 'tram') && !r.funicular && !(r.bridge && r.heights && r.layer && r.layer >= 2))
  .map(({ heights: _h, ...r }) => r as PackedRail)
let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
for (const r of rails) for (const q of unpackPoints(r.points)) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
const a = proj.toLatLon({ x: x0, z: z0 }), b = proj.toLatLon({ x: x1, z: z1 })
const mnt = await ignLidar({ south: a.lat, north: b.lat, west: a.lon, east: b.lon })
const g = (x: number, z: number): number | null => { const q = proj.toLatLon({ x, z }), v = mnt.at(q.lat, q.lon); return v === null ? null : v - datum }
const ground = (x: number, z: number): number => g(x, z) ?? 0
// (the trial leaves out the lidar under roofs, as the stage now does; ROOF=0 keeps it)
const roofed = roofedBy(pkg.buildings)
const kindAt = new Map<string, string>()
for (const r of rails) for (const q of unpackPoints(r.points)) kindAt.set(`${Math.round(q.x / 8)},${Math.round(q.z / 8)}`, r.kind)
const runs = (grades?: { rail: number; tram: number }, holeLong?: number, roof = false) => {
  const { beds } = bedLines(rails, ground, (() => { let n = 9e11; return () => n++ })(), { grades, holeLong, roofed: roof ? roofed : undefined })
  if (process.env.AT) { const [ax, az] = process.env.AT.split(',').map(Number); console.log('beds at', process.env.AT, beds.filter((q) => Math.hypot(q.x - ax, q.z - az) < 12).map((q) => `${q.y.toFixed(1)}/${ground(q.x, q.z).toFixed(1)}`).join(' ')) }
  // the beds as cells 8 m across, each its worst rise; then cells joined into runs
  const cell = new Map<string, number>()
  for (const q of beds) {
    const v = g(q.x, q.z); if (v === null) continue
    const k = `${Math.round(q.x / 8)},${Math.round(q.z / 8)}`
    cell.set(k, Math.max(cell.get(k) ?? -Infinity, q.y - v))
  }
  const seen = new Set<string>(), out: { n: number; max: number; x: number; z: number; kind: string }[] = []
  for (const [k, d] of cell) {
    if (d <= RISE || seen.has(k)) continue
    const st = [k]; seen.add(k)
    let n = 0, max = 0, mx = 0, mz = 0, kind = ''
    while (st.length) {
      const c = st.pop()!, [cx, cz] = c.split(',').map(Number), v = cell.get(c)!
      n++; if (v > max) { max = v; mx = cx * 8; mz = cz * 8 }
      kind ||= kindAt.get(c) ?? ''
      for (let i = -1; i <= 1; i++) for (let j = -1; j <= 1; j++) { const o = `${cx + i},${cz + j}`; if (!seen.has(o) && (cell.get(o) ?? 0) > RISE) { seen.add(o); st.push(o) } }
    }
    if (n >= 2) out.push({ n, max, x: mx, z: mz, kind })
  }
  return out.sort((p, q) => q.n * q.max - p.n * p.max)
}
const now = runs({ rail: 0.04, tram: 0.04 })
const trial = runs({ rail: Number(tr ?? 0.04), tram: Number(tt ?? 0.1) }, process.env.HOLE ? Number(process.env.HOLE) : undefined, process.env.ROOF !== '0')
const show = (l: typeof now, label: string, top = 25) => {
  console.log(`${label}: ${l.length} runs over ${RISE} m, ${l.filter((r) => r.kind === 'tram').length} on tram track, ${(l.reduce((s, r) => s + r.n, 0) * 8)} m in all`)
  for (const r of l.slice(0, top)) { const q = proj.toLatLon({ x: r.x, z: r.z }); console.log(`  ${(r.n * 8).toString().padStart(5)} m  +${r.max.toFixed(1)}  ${r.kind.padEnd(4)}  ${q.lat.toFixed(5)},${q.lon.toFixed(5)}  x,z ${r.x},${r.z}`) }
}
show(now, 'before 2026-11-27 (tram held to a railway\'s 0.04)')
show(trial, `trial (tram ${tt ?? 0.1}, rail ${tr ?? 0.04}, a deck up to ${process.env.HOLE ?? 'HOLE_LONG'} m)`)
