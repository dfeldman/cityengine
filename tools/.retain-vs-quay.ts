// each Paris retaining wall: share of its length within D m of a bake quay wall. npx tsx tools/.retain-vs-quay.ts city [D] [ids,...]
import { readPackage } from './bake-files.ts'
const [city, Ds, ids] = process.argv.slice(2), D = Number(Ds ?? 3)
const pkg = readPackage(city) as any, Q = pkg.quayWalls ?? []
const sd = (x: number, z: number, ax: number, az: number, bx: number, bz: number) => { const dx = bx - ax, dz = bz - az, l = dx * dx + dz * dz || 1e-9, t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / l)); return Math.hypot(ax + dx * t - x, az + dz * t - z) }
const want = ids ? new Set(ids.split(',').map(Number)) : null
let tot = 0, near = 0, nw = 0
for (const w of pkg.walls ?? []) {
  if (w.railing !== 'retaining' || (want && !want.has(w.id))) continue
  const p = w.points; let L = 0, Ln = 0, dmin = Infinity
  for (let i = 2; i < p.length; i += 2) for (let s = 0; s < 1; s += 0.25) {
    const x = p[i - 2] + (p[i] - p[i - 2]) * (s + 0.125), z = p[i - 1] + (p[i + 1] - p[i - 1]) * (s + 0.125), l = Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1]) / 4
    let d = Infinity; for (const q of Q) d = Math.min(d, sd(x, z, q.ax, q.az, q.bx, q.bz))
    L += l; if (d < D) Ln += l; dmin = Math.min(dmin, d)
  }
  nw++; tot += L; near += Ln
  if (want) console.log(w.id, `L ${L.toFixed(0)}m near ${(100 * Ln / L).toFixed(0)}% dmin ${dmin.toFixed(1)}`)
}
console.log(`${nw} retaining walls, ${tot.toFixed(0)} m; ${near.toFixed(0)} m within ${D} m of a quay wall`)
