// retaining walls / steps near points: npx tsx tools/.near-walls.ts city x,z ...
import { readPackage } from './bake-files.ts'
import { unpackPoints } from '../src/city/package.ts'
const [city, ...pts] = process.argv.slice(2)
const pkg = readPackage(city) as any
const walls = Object.entries(pkg).filter(([k, v]) => Array.isArray(v) && (v as any[])[0]?.railing !== undefined || k === 'walls')
for (const p of pts) {
  const [x, z] = p.split(',').map(Number)
  const sd = (ax: number, az: number, bx: number, bz: number) => { const dx = bx - ax, dz = bz - az, l = dx * dx + dz * dz || 1e-9, t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / l)); return Math.hypot(ax + dx * t - x, az + dz * t - z) }
  const near = (a: number[]) => { let d = a.length >= 2 ? Math.hypot(a[0] - x, a[1] - z) : Infinity; for (let i = 2; i < a.length; i += 2) d = Math.min(d, sd(a[i - 2], a[i - 1], a[i], a[i + 1])); return d }
  const out: string[] = []
  for (const [k, list] of walls) for (const w of list as any[]) { if (!w.points) continue; const d = near(w.points); if (d < 25) out.push(`${k}:${w.id} ${w.railing ?? (w.sea ? 'sea' : '-')} h${w.height ?? ''} ${d.toFixed(1)}m`) }
  for (const e of pkg.edges) if (e.kind === 'steps') { const q = unpackPoints(e.points); let d = Infinity; for (const r of q) d = Math.min(d, Math.hypot(r.x - x, r.z - z)); if (d < 25) out.push(`steps ${e.id} ${d.toFixed(1)}m`) }
  console.log(p, out.join(' | ') || 'none')
}
