import { describe, expect, it } from 'vitest'
import type { DialogueLine, GtbUi, GtbWorld, Markers, XZ } from '../src/gtb/api.ts'
import { AMBIENT, compass, createAmbient } from '../src/gtb/core/ambient.ts'
import { defaultState } from '../src/gtb/core/state.ts'

function fx(seed = 0.3) {
  const w = { pos: { x: 0, z: 0 } as XZ, t: 0, speed: 8, walkers: [] as { id: number; at: XZ }[] }
  const world = {
    pos: () => w.pos, speed: () => w.speed, time: () => w.t, toLocal: (ll: { lat: number; lon: number }) => ({ x: (ll.lon - 2.332) * 73000, z: (ll.lat - 48.8605) * 111000 }),
    snap: (p: XZ) => p, routePath: (a: XZ, b: XZ) => [a, b], randomStreetPoint: (n: XZ, min: number) => ({ x: n.x + min + 10, z: n.z }),
    walkers: () => w.walkers, hold() {}, paused: () => false,
  } as unknown as GtbWorld
  const lines: DialogueLine[] = [], toasts: string[] = [], rewards: number[] = []
  let answer = 0
  const ui = { line: (l: DialogueLine) => { lines.push(l); return Promise.resolve(l.choices ? answer : -1) }, toast: (t: string) => { toasts.push(t) }, busy: () => false } as unknown as GtbUi
  const h = { move() {}, setVisible() {}, remove() {} }
  const markers = { beacon: () => h, npc: () => h, bike: () => h, rider: () => h } as unknown as Markers
  const amb = createAmbient(world, ui, markers, defaultState('s'), { reward: m => { rewards.push(m) }, rand: () => seed })
  const run = (secs: number, dt = 0.5): void => { for (let i = 0; i < secs / dt; i++) { w.t += dt; amb.tick(dt, false) } }
  return { w, amb, lines, toasts, rewards, run, setAnswer: (n: number) => { answer = n } }
}

describe('GTB ambient', () => {
  it('compass: x east, z north', () => {
    expect(compass({ x: 0, z: 0 }, { x: 0, z: 10 })).toBe(0)
    expect(compass({ x: 0, z: 0 }, { x: 10, z: 0 })).toBe(2)
  })
  it('starts an event after the delay, and none during a mission', () => {
    const f = fx()
    f.run(30)
    expect(f.amb.current()).toBeNull()
    f.run(AMBIENT.firstMaxS)
    expect(f.amb.current()).not.toBeNull()
    f.amb.tick(0.5, true)
    expect(f.amb.current()).toBeNull()
  })
  it('pigeon: slow rider is pooped on (-5), fast rider is paid', () => {
    const a = fx(); a.amb.start('pigeon'); a.w.speed = 2; a.run(3)
    expect(a.rewards).toEqual([-AMBIENT.pigeon.fine]); expect(a.amb.current()).toBeNull()
    const b = fx(); b.amb.start('pigeon'); b.w.speed = 8; b.run(12)
    expect(b.rewards).toEqual([AMBIENT.pigeon.money])
  })
  it('van: riding past pays', () => {
    const f = fx(); f.amb.start('van'); f.run(1)
    expect(f.amb.current()).toBe('van')
    f.w.pos = { x: 100, z: 0 }; f.run(1)
    expect(f.rewards).toEqual([AMBIENT.van.money])
  })
  it('tourist: L action only near, right answer pays', async () => {
    const f = fx(); f.amb.start('tourist')
    expect(f.amb.action()).toBeNull()
    f.w.pos = { x: 100, z: 0 }; f.w.speed = 1
    const a = f.amb.action(); expect(a).not.toBeNull()
    f.setAnswer(-1); await a!.run()
    expect(f.rewards).toEqual([])
    expect(f.lines.at(-1)!.choices).toBeUndefined()
    const g = fx(); g.amb.start('tourist'); g.w.pos = { x: 100, z: 0 }; g.w.speed = 1
    let idx = -1
    for (let i = 0; i < 3 && idx < 0; i++) {   // find the right choice by trying
      const h = fx(); h.amb.start('tourist'); h.w.pos = { x: 100, z: 0 }; h.w.speed = 1; h.setAnswer(i)
      await h.amb.action()!.run()
      if (h.rewards.length) idx = i
    }
    expect(idx).toBeGreaterThanOrEqual(0)
  })
  it('shouts are rate limited', () => {
    const f = fx(); f.w.walkers = [{ id: 1, at: { x: 2, z: 0 } }]; f.w.speed = 12
    f.run(30)
    expect(f.lines.filter(l => l.mode === 'ride' && l.who.name === 'Passer-by').length).toBe(1)
    f.run(40)
    expect(f.lines.filter(l => l.who.name === 'Passer-by').length).toBeGreaterThanOrEqual(2)
  })
})
