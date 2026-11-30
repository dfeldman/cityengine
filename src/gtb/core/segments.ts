/**
 * GTB segments engine: ride through a start gate (moving, heading for the finish) and a timer runs to the finish gate.
 * Beat your saved best (state.flags seg_best_<id>) and the legend's par for money and respect; under par = KOM crown.
 * Pure of game internals: world + ui + markers + state.
 */
import type { GtbState, GtbUi, GtbWorld, MarkerHandle, Markers, XZ } from '../api.ts'
import { SEGMENTS, type SegmentDef } from '../content/segments.ts'

export const SEGMENT = {
  showM: 250, maxBeacons: 3, startM: 12, minSpeed: 2, dirDot: 0.3, finishM: 15,
  abandonX: 2.5, offLineM: 400, rearmM: 60, scanS: 0.5,
  /** under par: base + scale × (fraction under par, capped at capFrac / capFrac) */
  // (base 30 / pbOver 8 / repeat 0.25 paid less than a minute of combos for a hard-won crown)
  money: { base: 60, scale: 120, capFrac: 0.4, pbOver: 20, repeatShare: 0.4 },
  respect: { kom: 5, pb: 2 },
  /** the legend's ghost rides the segment at par pace (a rival to see, not a line on the HUD); its jersey */
  ghost: true, ghostColour: '#f2f2f2',
}

export type SegmentMode = 'free' | 'travel' | 'busy'
export interface SegmentBlip { at: XZ; colour: string; label: string }
export interface Segments {
  tick(dt: number, mode: SegmentMode): void
  /** the running segment's id */
  readonly running: string | null
  hud(): string | null
  blips(): SegmentBlip[]
}
export interface SegmentDeps { reward(money: number, respect?: number): void }

export const fmtTime = (s: number): string => { const t = Math.max(0, Math.round(s)); return `${Math.floor(t / 60)}:${String(t % 60).padStart(2, '0')}` }
const dist = (a: XZ, b: XZ): number => Math.hypot(a.x - b.x, a.z - b.z)
const bestKey = (id: string): string => `seg_best_${id}`
const komKey = (id: string): string => `seg_kom_${id}`

/** distance from p to the segment a-b */
export function distToLine(p: XZ, a: XZ, b: XZ): number {
  const dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz
  const t = l2 > 0 ? Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / l2)) : 0
  return Math.hypot(p.x - (a.x + t * dx), p.z - (a.z + t * dz))
}

interface Seg { def: SegmentDef; a: XZ; b: XZ; armed: boolean; beacon: MarkerHandle | null; /** the wrong-way hint shown this visit */ hinted: boolean }

export function createSegments(world: GtbWorld, ui: GtbUi, markers: Markers, state: GtbState, deps: SegmentDeps, defs: SegmentDef[] = SEGMENTS): Segments {
  let segs: Seg[] | null = null
  const all = (): Seg[] => segs ??= defs.map(def => {
    const a = world.toLocal(def.start), b = world.toLocal(def.end)
    return { def, a: world.snap(a) ?? a, b: world.snap(b) ?? b, armed: true, beacon: null, hinted: false }
  })
  let run: { seg: Seg; t0: number; finish: MarkerHandle | null; ghost: { h: MarkerHandle; path: XZ[]; cum: number[]; along: number } | null } | null = null
  let scan = 0
  const best = (id: string): number | null => { const v = state.flags[bestKey(id)]; return typeof v === 'number' && v > 0 ? v : null }

  const clearBeacons = (): void => { for (const s of all()) if (s.beacon) { s.beacon.remove(); s.beacon = null } }
  const end = (): void => {
    if (!run) return
    run.finish?.remove()
    run.ghost?.h.remove()
    world.setWaypoint(null)
    run = null
  }

  function finish(): void {
    const r = run!, id = r.seg.def.id, par = r.seg.def.par
    const t = world.time() - r.t0, prev = best(id)
    const pb = prev === null || t < prev
    if (pb) state.flags[bestKey(id)] = Math.round(t * 10) / 10
    const M = SEGMENT.money
    let money = 0, respect = 0, msg: string
    if (t < par) {
      const frac = Math.min(M.capFrac, (par - t) / par)
      money = Math.round(M.base + M.scale * frac / M.capFrac)
      const firstKom = state.flags[komKey(id)] !== true
      state.flags[komKey(id)] = true
      if (!pb && !firstKom) money = Math.round(money * M.repeatShare)
      else respect = SEGMENT.respect.kom + (pb ? SEGMENT.respect.pb : 0)
      msg = `👑 KOM! ${r.seg.def.name}: ${fmtTime(t)} beats ${r.seg.def.legend}'s ${fmtTime(par)}${pb ? ' (new best)' : ''}`
    } else if (pb) {
      money = M.pbOver; respect = 1
      msg = `⏱ ${r.seg.def.name}: ${fmtTime(t)}, a personal best. ${r.seg.def.legend} did ${fmtTime(par)}.`
    } else {
      msg = `⏱ ${r.seg.def.name}: ${fmtTime(t)}. Best ${fmtTime(prev!)}, ${r.seg.def.legend} ${fmtTime(par)}.`
    }
    end()
    r.seg.armed = false
    ui.toast(msg, 6000)
    if (money || respect) deps.reward(money, respect)
  }

  function abandon(why: string): void {
    const s = run!.seg
    end()
    s.armed = false
    ui.toast(`⏱ Segment abandoned: ${s.def.name} (${why})`, 3500)
  }

  /** the legend on the street: a rider along the route at the par pace */
  function makeGhost(s: Seg): { h: MarkerHandle; path: XZ[]; cum: number[]; along: number } | null {
    const path = (world as { routePath?(a: XZ, b: XZ): XZ[] | null }).routePath?.(s.a, s.b) ?? [s.a, s.b]
    if (path.length < 2) return null
    const cum = [0]
    for (let i = 1; i < path.length; i++) cum.push(cum[i - 1] + dist(path[i - 1], path[i]))
    if (cum[cum.length - 1] < 1) return null   // a degenerate route: no ghost (and no 0/0 gap)
    const h = markers.rider(s.a, SEGMENT.ghostColour, s.def.legend)
    return { h, path, cum, along: 0 }
  }
  /** where the ghost is t seconds in (the whole path takes par), and its heading */
  function ghostAt(g: { path: XZ[]; cum: number[] }, t: number, par: number): { p: XZ; h: number } {
    const L = g.cum[g.cum.length - 1], d = Math.min(L, (t / par) * L)
    let i = 1
    while (i < g.cum.length - 1 && g.cum[i] < d) i++
    const a = g.path[i - 1], b = g.path[i], k = (d - g.cum[i - 1]) / Math.max(1e-6, g.cum[i] - g.cum[i - 1])
    return { p: { x: a.x + (b.x - a.x) * k, z: a.z + (b.z - a.z) * k }, h: Math.atan2(b.x - a.x, b.z - a.z) }
  }

  function start(s: Seg): void {
    if (s.beacon) { s.beacon.remove(); s.beacon = null }
    clearBeacons()
    s.armed = false
    const finish = markers.beacon(s.b, '#ffd23f')
    run = { seg: s, t0: world.time(), finish, ghost: SEGMENT.ghost ? makeGhost(s) : null }
    world.setWaypoint(s.b, s.def.name)
    const b = best(s.def.id)
    ui.toast(`⏱ SEGMENT: ${s.def.name} — legend: ${s.def.legend} ${fmtTime(s.def.par)}${b !== null ? ` · your best ${fmtTime(b)}` : ''}`, 5000)
  }

  function tick(dt: number, mode: SegmentMode): void {
    void dt
    if (run) {
      if (mode !== 'free') { abandon(mode === 'busy' ? 'busy' : 'on a mission'); return }
      const me = world.pos(), r = run
      if (r.ghost) { const g = ghostAt(r.ghost, world.time() - r.t0, r.seg.def.par); r.ghost.h.move(g.p, g.h) }
      if (dist(me, r.seg.b) <= SEGMENT.finishM) { finish(); return }
      if (world.time() - r.t0 > r.seg.def.par * SEGMENT.abandonX) { abandon('too slow'); return }
      if (distToLine(me, r.seg.a, r.seg.b) > SEGMENT.offLineM) { abandon('off course'); return }
      return
    }
    if (mode !== 'free') { clearBeacons(); return }
    const me = world.pos(), ss = all()
    for (const s of ss) {
      if (!s.armed && dist(me, s.a) > SEGMENT.rearmM) s.armed = true
      if (s.hinted && dist(me, s.a) > SEGMENT.rearmM) s.hinted = false
    }
    // start check every tick (a 12 m gate at speed is crossed in under a second)
    if (world.speed() >= SEGMENT.minSpeed) {
      const h = world.heading(), fx = Math.sin(h), fz = Math.cos(h)
      for (const s of ss) {
        if (!s.armed || dist(me, s.a) > SEGMENT.startM) continue
        const L = dist(s.a, s.b) || 1
        if (((s.b.x - s.a.x) * fx + (s.b.z - s.a.z) * fz) / L > SEGMENT.dirDot) { start(s); return }
        // at the gate the wrong way: say which way (once per gate visit)
        if (s.hinted !== true) { s.hinted = true; ui.toast(`⏱ ${s.def.name}: ride through the gate heading for the finish to start the clock.`, 4000) }
      }
    }
    // beacons: the nearest few within showM
    scan -= dt
    if (scan > 0) return
    scan = SEGMENT.scanS
    const near = ss.filter(s => s.armed && dist(me, s.a) <= SEGMENT.showM).sort((p, q) => dist(me, p.a) - dist(me, q.a)).slice(0, SEGMENT.maxBeacons)
    for (const s of ss) {
      const want = near.includes(s)
      if (want && !s.beacon) s.beacon = markers.beacon(s.a, '#3fd2ff')
      else if (!want && s.beacon) { s.beacon.remove(); s.beacon = null }
    }
  }

  return {
    tick,
    get running() { return run ? run.seg.def.id : null },
    hud() {
      if (!run) return null
      const b = best(run.seg.def.id), t = world.time() - run.t0
      // the gap to the legend: how far along the route each of you is, in seconds at the par pace
      let gap = ''
      if (run.ghost) {
        const g = run.ghost, L = g.cum[g.cum.length - 1], me = world.pos()
        // the nearest point of the route, searched only near where the rider was last (a route that doubles back would
        // otherwise jump the gap to its other leg)
        let bestD = Infinity, along = g.along
        for (let pass = 0; pass < 2 && !(bestD < 40); pass++) for (let i = 1; i < g.path.length; i++) {
          // (a second pass over the whole route when the rider is nowhere near the window: a shortcut, a parallel street)
          if (pass === 0 && (g.cum[i] < g.along - 60 || g.cum[i - 1] > g.along + 120)) continue
          const a = g.path[i - 1], c = g.path[i], dx = c.x - a.x, dz = c.z - a.z, l2 = dx * dx + dz * dz || 1
          const k = Math.max(0, Math.min(1, ((me.x - a.x) * dx + (me.z - a.z) * dz) / l2))
          const d = Math.hypot(a.x + dx * k - me.x, a.z + dz * k - me.z)
          if (d < bestD) { bestD = d; along = g.cum[i - 1] + k * Math.sqrt(l2) }
        }
        g.along = along
        const secs = Math.round((Math.min(L, (t / run.seg.def.par) * L) - along) / (L / run.seg.def.par))
        gap = secs > 0 ? ` · ${run.seg.def.legend.split(' ')[0]} +${secs} s` : secs < 0 ? ` · you +${-secs} s` : ' · neck and neck'
      }
      return `⏱ ${fmtTime(t)}${gap} · best ${b === null ? '—' : fmtTime(b)}`
    },
    blips() {
      if (run) return [{ at: run.seg.b, colour: '#ffd23f', label: `Finish: ${run.seg.def.name}` }]
      const me = world.pos()
      return all().filter(s => s.armed && dist(me, s.a) <= SEGMENT.showM * 2).map(s => ({ at: s.a, colour: '#3fd2ff', label: `Segment: ${s.def.name}` }))
    },
  }
}
