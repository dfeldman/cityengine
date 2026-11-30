import { describe, expect, it } from 'vitest'
import type { GtbUi, GtbWorld, Markers, XZ } from '../src/gtb/api.ts'
import { SEGMENT, createSegments, fmtTime } from '../src/gtb/core/segments.ts'
import { SEGMENTS } from '../src/gtb/content/segments.ts'
import { defaultState } from '../src/gtb/core/state.ts'

const DEF = { id: 't', name: 'Test Drag', start: { lat: 0, lon: 0 }, end: { lat: 0, lon: 0 }, par: 100, flavour: '', legend: 'Pépé' }
function fx() {
  const w = { pos: { x: 0, z: 0 } as XZ, t: 0, speed: 8, h: Math.PI / 2, wp: undefined as XZ | null | undefined }   // heading east
  const world = {
    pos: () => w.pos, speed: () => w.speed, time: () => w.t, heading: () => w.h,
    toLocal: (ll: { lat: number; lon: number }) => ({ x: ll.lon * 1000, z: ll.lat * 1000 }),
    snap: (p: XZ) => p, setWaypoint: (p: XZ | null) => { w.wp = p },
  } as unknown as GtbWorld & Record<string, unknown>
  const toasts: string[] = [], rewards: [number, number | undefined][] = []
  let alive = 0, peak = 0
  const ui = { toast: (t: string) => { toasts.push(t) } } as unknown as GtbUi
  const mk = () => { alive++; peak = Math.max(peak, alive); let gone = false; return { move() {}, setVisible() {}, remove() { if (!gone) { gone = true; alive-- } } } }
  const markers = { rider: mk, beacon: () => { alive++; peak = Math.max(peak, alive); let gone = false; return { move() {}, setVisible() {}, remove() { if (!gone) { gone = true; alive-- } } } } } as unknown as Markers
  const state = defaultState('s')
  // start at x=0 (east gate), end at x=1000
  const def = { ...DEF, start: { lat: 0, lon: 0 }, end: { lat: 0, lon: 1 } }
  const seg = createSegments(world, ui, markers, state, { reward: (m, r) => { rewards.push([m, r]) } }, [def, { ...DEF, id: 'u', name: 'Far', start: { lat: 5, lon: 0 }, end: { lat: 5, lon: 1 } }])
  const run = (s: number, mode: 'free' | 'travel' | 'busy' = 'free', dt = 0.5): void => { for (let i = 0; i < s / dt; i++) { w.t += dt; seg.tick(dt, mode) } }
  return { w, seg, state, toasts, rewards, run, alive: () => alive, peak: () => peak }
}

describe('GTB segments', () => {
  it('content: 10 segments, plausible lengths and pars', () => {
    expect(SEGMENTS.length).toBe(10)
    for (const s of SEGMENTS) {
      const m = Math.hypot((s.end.lon - s.start.lon) * 73000, (s.end.lat - s.start.lat) * 111000)
      expect(m).toBeGreaterThan(400); expect(m).toBeLessThan(2500)
      expect(s.par).toBeGreaterThan(60); expect(s.par).toBeLessThan(500)
    }
    expect(new Set(SEGMENTS.map(s => s.id)).size).toBe(10)
  })
  it('fmtTime', () => { expect(fmtTime(102)).toBe('1:42'); expect(fmtTime(5)).toBe('0:05') })
  it('starts only moving fast enough and heading toward the end', () => {
    const f = fx(); f.w.h = -Math.PI / 2; f.run(1)
    expect(f.seg.running).toBeNull()                       // wrong way
    f.w.h = Math.PI / 2; f.w.speed = 1; f.run(1)
    expect(f.seg.running).toBeNull()                       // too slow
    f.w.speed = 8; f.run(1)
    expect(f.seg.running).toBe('t'); expect(f.toasts.some((t) => /SEGMENT: Test Drag — legend: Pépé 1:40/.test(t))).toBe(true); expect(f.toasts[0]).toMatch(/heading for the finish/)
    expect(f.w.wp).toEqual({ x: 1000, z: 0 }); expect(f.seg.hud()).toMatch(/^⏱ 0:0\d · (Pépé \+\d+ s|you \+\d+ s|neck and neck) · best —/)
  })
  it('the gap to the legend: ahead, behind, and found again after a shortcut', () => {
    const f = fx(); f.run(1)
    expect(f.seg.running).toBe('t')
    // the legend rides 1000 m in par 100 s: 10 m/s. At t≈51 s (start ~1 s) he is ~500 m in
    f.w.pos = { x: 700, z: 0 }; f.run(50)
    expect(f.seg.hud()).toMatch(/you \+\d+ s/)          // 700 m in: ahead of him
    f.w.pos = { x: 300, z: 0 }; f.run(0.5)
    expect(f.seg.hud()).toMatch(/Pépé \+\d+ s/)         // 300 m in: behind (the window re-finds the rider)
    f.w.pos = { x: 950, z: 0 }; f.run(0.5)
    expect(f.seg.hud()).toMatch(/you \+\d+ s/)          // a jump ahead: the second pass finds them
  })
  it('no start in travel or busy mode', () => {
    const f = fx(); f.run(2, 'travel'); f.run(2, 'busy')
    expect(f.seg.running).toBeNull(); expect(f.alive()).toBe(0)
  })
  it('finish over par saves a PB with a small consolation; a slower rerun pays nothing', () => {
    const f = fx(); f.run(1); f.run(120)
    f.w.pos = { x: 1000, z: 0 }; f.run(0.5)
    expect(f.seg.running).toBeNull(); expect(f.state.flags.seg_best_t).toBeGreaterThan(100)
    expect(f.rewards.length).toBe(1); expect(f.rewards[0][0]).toBe(SEGMENT.money.pbOver)
    expect(f.alive()).toBe(0); expect(f.w.wp).toBeNull()
  })
  it('KOM: under par pays more the faster, saves best, crown toast', () => {
    const f = fx(); f.run(0.5); expect(f.seg.running).toBe('t'); f.run(60)
    f.w.pos = { x: 1000, z: 0 }; f.run(0.5)
    expect(f.state.flags.seg_best_t).toBeLessThan(100)
    expect(f.rewards[0][0]).toBeGreaterThan(SEGMENT.money.base + 50); expect(f.rewards[0][1]).toBeGreaterThan(0)
    expect(f.toasts.some(t => /KOM/.test(t))).toBe(true)
  })
  it('abandons on timeout, off course, busy; markers and waypoint cleaned', () => {
    const f = fx(); f.run(0.5); f.run(100 * SEGMENT.abandonX + 2)
    expect(f.seg.running).toBeNull(); expect(f.toasts.some(t => /abandoned/.test(t))).toBe(true); expect(f.alive()).toBe(0); expect(f.w.wp).toBeNull()
    const g = fx(); g.run(0.5); expect(g.seg.running).toBe('t'); g.run(1, 'busy')
    expect(g.seg.running).toBeNull(); expect(g.alive()).toBe(0); expect(g.w.wp).toBeNull()
    const h = fx(); h.run(0.5); h.w.pos = { x: 500, z: SEGMENT.offLineM + 50 }; h.run(1)
    expect(h.seg.running).toBeNull()
  })
  it('beacons only near, at most 3', () => {
    const f = fx(); f.w.pos = { x: 100, z: 0 }; f.w.h = -Math.PI / 2; f.run(1)
    expect(f.alive()).toBe(1)
    f.w.pos = { x: 5000, z: 0 }; f.run(1); expect(f.alive()).toBe(0)
    expect(f.peak()).toBeLessThanOrEqual(3)
  })
})
