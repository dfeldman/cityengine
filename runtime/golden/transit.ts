/**
 * GOLDEN: runtime/geo/game/transit.hpp, ferris_ride.hpp, balloon_ride.hpp, viewpoints.hpp <- src/sim/transit.ts (the real Transit), src/render/sf/ferris.ts and
 * src/render/paris/balloons.ts (boarding: views, askOff, dueOff, cameraAboard; through the patched copies golden/ferris.ts and golden/balloons.ts leave in out/),
 * src/game/stations.ts, src/game/observe-points.ts and the San Francisco list in src/game.ts (read out of its text).
 *
 *   npx vite-node runtime/golden/transit.ts      (after ferris.ts and balloons.ts)
 */
import { readFileSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { Transit } from '../../src/sim/transit.ts'
import { PARIS_STATIONS, SF_STATIONS, destinations } from '../../src/game/stations.ts'
import { PARIS_OBSERVE } from '../../src/game/observe-points.ts'

const lines: string[] = []; const emit = (o: unknown): void => { lines.push(JSON.stringify(o)) }
let s = 2026; const rnd = (): number => { s = (s + 0x6d2b79f5) | 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }
const kinds = ['cable', 'streetcar', 'gondola', 'wheel'] as const
// the boarding machine: vehicles come and go round a rider, who boards, gets off and gives up at random
{
  const t = new Transit(); let fleet: any[] = []; let next = 0
  for (let i = 0; i < 6000; i++) {
    if (fleet.length < 5 && rnd() < 0.3) fleet.push({ id: String(next++), kind: kinds[Math.floor(rnd() * 4)], x: rnd() * 160 - 80, z: rnd() * 160 - 80, y: rnd() * 9, heading: rnd() * 6 - 3, speed: rnd() * 5, dwelling: rnd() < 0.5, ...(rnd() < 0.3 ? { name: 'N' + next } : {}), ...(rnd() < 0.2 ? { near: 60 } : {}) })
    for (const v of fleet) { v.x += rnd() * 10 - 5; v.z += rnd() * 10 - 5; v.dwelling = rnd() < 0.5 }
    if (rnd() < 0.06) fleet.splice(Math.floor(rnd() * fleet.length), 1)
    const place = rnd() < 0.15 ? null : { pos: { edgeId: i, s: rnd() * 50, reversed: rnd() < 0.5 }, d: rnd() * 45 }
    const from = { edgeId: 100000 + i, s: 3, reversed: false }, op = rnd()
    t.update({ x: 0, z: 0 }, fleet); const prompt = t.prompt(); let did: any = null
    if (op < 0.1) did = { op: 'board', ok: !!t.board(from as any) }
    else if (op < 0.16) { const r: any = t.alight((() => place) as any); did = { op: 'alight', pos: r.status === 'ok' ? r.pos : null } }
    else if (op < 0.19) { const r: any = t.abandon((() => place) as any); did = { op: 'abandon', pos: r ?? null } }
    emit({ kind: 'transit', fleet, place, from, prompt, did, aboard: t.aboard?.id ?? null, lost: t.vehicleLost })
  }
}
const cam = (c: any): number[] | null => c ? [c.eye.x, c.eye.y, c.eye.z, c.look.x, c.look.y, c.look.z] : null
const ride = (name: string, r: any, dts: number[], n: number): void => {
  const rows: any[] = []; let on = false, leave = 0
  for (let i = 0; i < n; i++) {
    r.update(dts[i % dts.length]); const v = r.views(); const row: any = { dt: dts[i % dts.length], views: v.map((q: any) => ({ id: q.id, x: q.x, y: q.y, z: q.z, heading: q.heading, dwelling: q.dwelling, name: q.name, near: q.near ?? null })) }
    if (!on && v.length && v[0].dwelling && rnd() < 0.05) { r.boarded(v[0].id); on = true; leave = rnd() < 0.5 ? Math.floor(rnd() * 300) : -1; row.board = v[0].id }
    else if (on && leave-- === 0) row.ask = r.askOff()
    row.due = r.dueOff(); row.cam = cam(r.cameraAboard()); if (row.due) { r.alighted(); on = false }
    rows.push(row)
  }
  emit({ kind: 'ride', name, rows })
}
const F: any = await import(resolve('runtime/golden/out/ferris-mirror.ts')), B: any = await import(resolve('runtime/golden/out/balloons-mirror.ts'))
const { Vector3 } = await import('@babylonjs/core/Maths/math.vector')
for (const spec of [F.SKYSTAR, F.ROUE_DE_PARIS]) {
  const w: any = Object.create(F.FerrisWheel.prototype); w.W = spec; w.PIVOT = F.pivotOf(spec); w.face = spec.heading; w.base = new Vector3(123.4, 5.6, -789.1); w.angle = 0; w.riding = null
  w.update = (dt: number): void => { const k = (Math.PI * 2) / spec.turn; w.angle = (w.angle + k * dt) % (Math.PI * 2); if (w.riding) w.riding.turned += k * dt }   // (update's first lines, ferris.ts:294: the rest is matrices)
  ride('ferris:' + spec.id, w, [0.05, 0.1, 0.25, 0.016], 6000)
}
for (const [spec, x, z, g] of [[B.BALLON_DE_PARIS, 123.4, -567.8, 31.25], [B.VASQUE, -40.5, 210.25, 33.1]] as any[]) ride('balloon:' + spec.id, new B.Balloon({}, x, z, g, spec), [0.25, 0.1, 0.25, 0.2], 8000)
for (const [region, all] of [['san-francisco', SF_STATIONS], ['paris', PARIS_STATIONS]] as const) emit({ kind: 'stations', region, all: all.map((q) => ({ name: q.name, ferry: q.line === 'ferry', lat: q.lat, lon: q.lon, to: destinations(q, all).map((d) => d.name) })) })
const src = readFileSync('src/game.ts', 'utf8'), a = src.indexOf("const OBSERVE = (pkg.region === 'san-francisco' ? ["), b = src.indexOf('\n  ]', a)
const eye = Number(/THREE_GEMS_EYE = ([\d.]+)/.exec(readFileSync('src/render/landmarks/sf/de-young-garden.ts', 'utf8'))![1])
const sf = new Function('THREE_GEMS_EYE', 'return ' + src.slice(src.indexOf('[', src.indexOf('?', a)), b) + ']')(eye) as any[]
for (const [region, all] of [['san-francisco', sf], ['paris', PARIS_OBSERVE]] as [string, any[]][]) emit({ kind: 'observe', region, all: all.map((o) => ({ name: o.name, lat: o.lat, lon: o.lon, top: o.top, reach: o.reach ?? 150, exact: !!o.exact, aloft: !!o.aloft, obscura: !!o.obscura, skyspace: !!o.skyspace })) })
writeFileSync('runtime/golden/out/transit.jsonl', lines.join('\n') + '\n'); console.log(`transit: ${lines.length} lines`)
