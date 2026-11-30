import { describe, expect, it } from 'vitest'
import type { GtbUi, GtbWorld, XZ } from '../src/gtb/api.ts'
import { createStyle, STYLE } from '../src/gtb/core/style.ts'

type C = { id?: number; at: XZ; heading?: number; speed?: number }
function fx() {
  const w = { pos: { x: 0, z: 0 } as XZ, t: 0, speed: 8, heading: 0, walkers: [] as { id: number; at: XZ }[], cars: [] as C[] }
  const world = { pos: () => w.pos, speed: () => w.speed, heading: () => w.heading, time: () => w.t, walkers: () => w.walkers } as unknown as GtbWorld
  const toasts: string[] = [], rewards: [number, number | undefined][] = []
  const ui = { toast: (t: string) => { toasts.push(t) } } as unknown as Pick<GtbUi, 'toast'>
  const st = createStyle(world, ui, { reward: (m, r) => { rewards.push([m, r]) }, cars: () => w.cars })
  const step = (dt: number, mode: 'free' | 'travel' | 'busy' = 'free'): void => { w.t += dt; st.tick(dt, mode) }
  /** ride north at speed; a thing starts `lat` m to the side, 10 m ahead, and is passed */
  const pass = (kind: 'car' | 'walker', lat: number, id = 1): void => {
    for (let s = 0; s < 25; s++) {
      const at = { x: lat, z: 10 - s * w.speed * 0.1 }
      if (kind === 'car') w.cars = [{ id, at, heading: Math.PI, speed: 5 }]; else w.walkers = [{ id, at }]
      step(0.1)
    }
    w.cars = []; w.walkers = []
  }
  return { w, st, toasts, rewards, step, pass }
}

describe('GTB style combo', () => {
  it('near miss scores; too wide or too slow does not', () => {
    const f = fx(); f.pass('car', 2); expect(f.st.combo).toBe(1)
    const g = fx(); g.pass('car', 4); expect(g.st.combo).toBe(0)
    const h = fx(); h.w.speed = 4; h.pass('car', 2); expect(h.st.combo).toBe(0)
  })
  it('close shave scores; reckless speed breaks the combo with a toast', () => {
    const f = fx(); f.pass('walker', 1.4); expect(f.st.combo).toBe(1)
    f.w.speed = 10; f.pass('walker', 1.4, 2)
    expect(f.st.combo).toBe(0); expect(f.toasts.some(t => /baguette|slalom|Reckless/.test(t))).toBe(true); expect(f.rewards).toEqual([])
  })
  it('slipstream scores per chunk behind a moving car', () => {
    const f = fx()
    for (let i = 0; i < 40; i++) { f.w.cars = [{ id: 1, at: { x: 0, z: 5 }, heading: 0, speed: 8 }]; f.step(0.1) }
    expect(f.st.combo).toBe(2)
    const g = fx()
    for (let i = 0; i < 40; i++) { g.w.cars = [{ id: 1, at: { x: 0, z: -5 }, heading: 0, speed: 8 }]; g.step(0.1) }
    expect(g.st.combo).toBe(0)
  })
  it('overtaking a cyclist going the same way scores; one coming the other way, or a quicker one, does not', () => {
    const ride = (heading: number, speed: number): number => {
      const f = fx()
      for (let s = 0; s < 40; s++) { f.w.walkers = [{ id: 7, kind: 'cycle', heading, speed, at: { x: 2.5, z: 8 - s * (f.w.speed - speed) * 0.1 } } as never]; f.step(0.1) }
      return f.st.combo
    }
    expect(ride(0, 4)).toBe(1)          // same way, 4 m/s slower: an overtake (2.5 m aside: no close shave)
    expect(ride(Math.PI, 4)).toBe(0)    // oncoming
    expect(ride(0, 7.5)).toBe(0)        // barely slower: not an overtake
  })
  it('speed hold scores each 5 s chunk', () => {
    const f = fx(); f.w.speed = 10
    for (let i = 0; i < 110; i++) f.step(0.1)
    expect(f.st.combo).toBe(2)
  })
  it('multiplier grows and caps; banks after the timeout with the right money', () => {
    const f = fx()
    for (let i = 0; i < 12; i++) f.pass('car', 2, i + 1)
    expect(f.st.multiplier).toBe(STYLE.maxMultiplier)
    expect(f.st.hud()).toMatch(/×8/)
    const expected = Math.round((STYLE.nearMiss.points * (1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 * 5)) * STYLE.eurosPerPoint)
    f.w.speed = 8
    for (let i = 0; i < 50 && f.rewards.length === 0; i++) f.step(0.1)
    expect(f.rewards.length).toBe(1); expect(f.rewards[0]![0]).toBe(expected); expect(f.rewards[0]![1]).toBeGreaterThan(0)
    expect(f.toasts.some(t => /STYLE.*12 near misses/.test(t))).toBe(true)
    expect(f.st.hud()).toBeNull(); expect(f.st.multiplier).toBe(1)
  })
  it('busy banks; low speed banks', () => {
    const f = fx(); f.pass('car', 2); f.pass('car', 2, 2)
    f.step(0.1, 'busy'); expect(f.rewards.length).toBe(1); expect(f.st.combo).toBe(0)
    const g = fx(); g.pass('car', 2); g.w.speed = 1; g.step(0.1)
    expect(g.rewards.length).toBe(1)
  })
})
