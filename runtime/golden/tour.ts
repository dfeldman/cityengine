/**
 * GOLDEN: runtime/geo/game/tour.hpp, tours_data.hpp <- src/game/tour.ts, tour-same.ts, src/ui/tour.ts duration; runtime/geo/sim/energy.hpp <- src/sim/energy.ts.
 * Every tour ridden along straight lines from stop to stop with wandering, dropped routes, shortcuts and skips; the sights along the same way; every real name against every other.
 *   npx vite-node runtime/golden/tour.ts
 */
import { readFileSync, writeFileSync } from 'node:fs'
import { Sights, TourGuide, difficultyOf, minutesOf, statsOf, toursFor } from '../../src/game/tour.ts'
import { sameThing } from '../../src/game/tour-same.ts'
import { sightsFor } from '../../src/city/sights.ts'
import { Energy } from '../../src/sim/energy.ts'
const dur = readFileSync('src/ui/tour.ts', 'utf8').match(/export function duration\(min: number\): string \{([\s\S]*?)\n\}/)![1]
const duration = new Function('min', dur) as (m: number) => string
const lines: string[] = []; const emit = (o: unknown): void => { lines.push(JSON.stringify(o)) }
let s = 77; const rnd = (): number => { s = (s + 0x6d2b79f5) | 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
const M = 111320
for (const city of ['san-francisco', 'paris-centre']) {
  const tours = toursFor(city), o = tours[0].stops[0], k = Math.cos(o.lat * Math.PI / 180) * M
  const loc = (q: { lat: number; lon: number }) => ({ x: (q.lon - o.lon) * k, z: (q.lat - o.lat) * M })
  emit({ kind: 'city', city, lat: o.lat, lon: o.lon, k, m: M, tours: tours.length })
  for (const t of tours) {
    const st = statsOf(t)
    emit({ kind: 'tour', id: t.id, name: t.name, blurb: t.blurb, stops: t.stops.map((q) => ({ lat: q.lat, lon: q.lon, name: q.name ?? '', text: q.text ?? '' })), stats: st, diff: st && difficultyOf(st), took: st && [1, 1.25, 2].map((v) => [minutesOf(st, v), duration(minutesOf(st, v))]) })
    const g = new TourGuide(t, loc), sights = new Sights(tours, loc, () => [], sightsFor(city)), rows: any[] = []
    let at = { ...loc(t.stops[0]) }, card = 0; at.x += 300
    for (let i = 0; i < 4000 && !g.done; i++) {
      const q = g.target!, d = Math.hypot(q.x - at.x, q.z - at.z) || 1, step = 5 + rnd() * 25, off = rnd() < 0.02 && g.next + 1 < g.stops.length
      if (off) { const j = g.stops[g.next + 1]; at = { x: j.x + rnd() * 20, z: j.z } } else at = { x: at.x + (q.x - at.x) / d * step + rnd() * 6 - 3, z: at.z + (q.z - at.z) / d * step + rnd() * 6 - 3 }
      const left = rnd() < 0.1 ? null : Math.hypot(q.x - at.x, q.z - at.z) * (1 + rnd() * 0.5), end = left === null ? null : { x: q.x + rnd() * 30, z: q.z }
      const skip = rnd() < 0.004, ev = skip ? [g.skip()!] : g.update(at, left, end), can = card-- <= 0
      const hit = sights.update(at, g.stops.filter((p) => p.n !== null), () => can, i % 2 === 0); if (hit) card = 5
      if (ev.length || hit || i % 40 === 0) rows.push({ i, at, left, end, skip, can, ev: ev.map((e) => ({ k: e.kind, i: e.stop.i, n: e.stop.n ?? 0, r: e.stop.revisit, next: e.kind === 'arrive' ? e.next?.i ?? -1 : -1, skipped: e.kind === 'arrive' ? e.skipped : 0 })), hit: hit?.name ?? '', up: g.upcoming?.i ?? -1 })
      else rows.push({ i, at, left, end, skip, can })
    }
    emit({ kind: 'ride', id: t.id, count: g.count, rows })
  }
  // (one place for all: only the words decide)
  const info = city === 'paris-centre' ? Object.keys(JSON.parse(readFileSync('public/landmarks/paris-info.json', 'utf8'))) : []
  const names = [...new Set([...tours.flatMap((t) => t.stops.map((q) => q.name ?? '')), ...sightsFor(city).map((q) => q.name), ...info])].filter(Boolean)
  emit({ kind: 'same', names, pairs: names.flatMap((a, i) => names.flatMap((b, j) => i < j && sameThing({ name: a, x: 0, z: 0 }, { name: b, x: 10, z: 0 }) ? [[i, j]] : [])) })
}
{ const e = new Energy(), rows: number[][] = []; for (let i = 0; i < 3000; i++) { const w = i % 600 < 300 ? 300 + rnd() * 300 : rnd() * 200, dt = 0.02 + rnd() * 0.2, a = e.allowed(w); e.spend(a, dt); rows.push([w, dt, a, e.level, e.bonked ? 1 : 0]) } emit({ kind: 'energy', rows }) }
writeFileSync('runtime/golden/out/tour.jsonl', lines.join('\n') + '\n'); console.log(`tour golden: ${lines.length} lines`)
