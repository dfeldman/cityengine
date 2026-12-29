/** Which baked edges cross edge <id> in plan, with flags and both heights at the crossing. npx tsx tools/.crossings.ts <city> <id> */
import { readPackage } from './bake-files.ts'
import { unpackPoints } from '../src/city/package.ts'
const [city, ids] = process.argv.slice(2), pkg = readPackage(city), id = Number(ids)
const e = pkg.edges.find((x) => x.id === id)!, p = unpackPoints(e.points)
const X = (a: any, b: any, c: any, d: any) => { const r = (b.x - a.x) * (d.z - c.z) - (b.z - a.z) * (d.x - c.x); if (Math.abs(r) < 1e-9) return null; const t = ((c.x - a.x) * (d.z - c.z) - (c.z - a.z) * (d.x - c.x)) / r, u = ((c.x - a.x) * (b.z - a.z) - (c.z - a.z) * (b.x - a.x)) / r; return t >= 0 && t <= 1 && u >= 0 && u <= 1 ? { t, u } : null }
for (const o of pkg.edges) { if (o.id === id) continue; const q = unpackPoints(o.points)
  for (let i = 1; i < p.length; i++) for (let j = 1; j < q.length; j++) { const h = X(p[i - 1], p[i], q[j - 1], q[j]); if (!h) continue
    const he = e.heights![i - 1] + (e.heights![i] - e.heights![i - 1]) * h.t, ho = o.heights ? o.heights[j - 1] + (o.heights[j] - o.heights[j - 1]) * h.u : NaN
    console.log(`x ${o.id} ${o.kind} ${o.name ?? ''} ${o.bridge ? 'B' : ''}${o.tunnel ? 'T' : ''}${o.bore ? 'O' : ''}${o.cut ? 'C' : ''}${o.trench ? 'Tr' : ''} L${o.layer ?? 0} at seg ${i} (${p[i].x.toFixed(0)},${p[i].z.toFixed(0)}): this ${he.toFixed(1)} other ${ho.toFixed(1)}`) } }
