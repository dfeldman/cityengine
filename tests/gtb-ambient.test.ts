import { describe, expect, it } from 'vitest'
import type { DialogueLine, GtbUi, GtbWorld, Markers, XZ } from '../src/gtb/api.ts'
import { AMBIENT, TRAVEL_KINDS, compass, createAmbient } from '../src/gtb/core/ambient.ts'
import { defaultState } from '../src/gtb/core/state.ts'

function fx(seed = 0.3, extra: Record<string, unknown> = {}, items: string[] = []) {
  const w = { pos: { x: 0, z: 0 } as XZ, t: 0, speed: 8, walkers: [] as { id: number; at: XZ }[] }
  const world = {
    pos: () => w.pos, speed: () => w.speed, time: () => w.t, toLocal: (ll: { lat: number; lon: number }) => ({ x: (ll.lon - 2.332) * 73000, z: (ll.lat - 48.8605) * 111000 }),
    snap: (p: XZ) => p, routePath: (a: XZ, b: XZ) => [a, { x: (a.x + b.x) / 2, z: (a.z + b.z) / 2 }, b], randomStreetPoint: (n: XZ, min: number) => ({ x: n.x + min + 10, z: n.z }),
    walkers: () => w.walkers, hold() {}, paused: () => false,
  } as unknown as GtbWorld
  const lines: DialogueLine[] = [], toasts: string[] = [], rewards: number[] = []
  let answer = 0
  const ui = { line: (l: DialogueLine) => { lines.push(l); return Promise.resolve(l.choices ? answer : -1) }, toast: (t: string) => { toasts.push(t) }, busy: () => false } as unknown as GtbUi
  const h = { move() {}, setVisible() {}, remove() {} }
  const markers = { beacon: () => h, npc: () => h, bike: () => h, rider: () => h } as unknown as Markers
  const amb = createAmbient(world, ui, markers, { ...defaultState('s'), items }, { reward: m => { rewards.push(m) }, rand: () => seed, ...extra })
  const run = (secs: number, dt = 0.5): void => { for (let i = 0; i < secs / dt; i++) { w.t += dt; amb.tick(dt, false) } }
  return { w, amb, lines, toasts, rewards, run, setAnswer: (n: number) => { answer = n } }
}

describe('GTB ambient', () => {
  it('steal chance: taken in time = respect, no heat; left = the owner takes it back (loud, removed)', () => {
    const mk = () => { const b = { taken: false, removed: false, loud: false }; return { b, dep: { chanceBike: () => ({ name: 'X', blurb: '', stolen: () => b.taken, remove: () => { if (!b.taken) b.removed = true }, loud: () => { if (!b.taken) b.loud = true } }) } } }
    const a = mk(); const f = fx(0, a.dep); f.amb.start('chance'); f.run(5); a.b.taken = true; f.run(1)
    expect(f.rewards).toEqual([0]); expect(a.b.removed).toBe(false); expect(f.amb.current()).toBeNull()
    const c = mk(); const g = fx(0, c.dep); g.amb.start('chance'); g.run(AMBIENT.chance.windowS + 1)
    expect(c.b.removed).toBe(true); expect(c.b.loud).toBe(true); expect(g.rewards).toEqual([])
  })
  it('vendor: stop, buy, eat (paid, energy back); skint buys nothing; hungry riders get food first', async () => {
    let energy = 0.2; const eaten: number[] = []
    const f = fx(0, { energy: () => energy, eat: (x: number) => { eaten.push(x); energy += x }, money: () => 50 })
    expect(f.amb.kick()).toBe(true)
    expect(f.amb.current()).toBe('vendor')
    f.w.pos = { x: AMBIENT.spawnMinM * 0.6 + 10, z: 0 }; f.w.speed = 1
    const act = f.amb.action()
    expect(act?.text).toMatch(/Buy food/)
    f.setAnswer(0); await act!.run()
    expect(f.rewards.length).toBe(1); expect(f.rewards[0]).toBeLessThan(0)
    expect(eaten.length).toBe(1); expect(f.amb.current()).toBeNull()
    const g = fx(0, { energy: () => 0.9, eat: () => {}, money: () => 0 })
    g.amb.start('vendor'); g.w.pos = { x: AMBIENT.spawnMinM * 0.6 + 10, z: 0 }; g.w.speed = 1
    g.setAnswer(0); await g.amb.action()!.run()
    expect(g.rewards).toEqual([])
  })
  it('compass: x east, z north', () => {
    expect(compass({ x: 0, z: 0 }, { x: 0, z: 10 })).toBe(0)
    expect(compass({ x: 0, z: 0 }, { x: 10, z: 0 })).toBe(2)
  })
  it('starts an event after the delay, and none during a mission', () => {
    const f = fx(0.05)   // the first kind is the tourist, who waits (a pigeon would be over before the check)
    f.run(AMBIENT.firstMinS - 2)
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
  it('dog: outrun pays, too slow loses the sandwich; travel-safe', () => {
    expect(TRAVEL_KINDS).toContain('dog')
    const a = fx(); a.amb.start('dog'); a.w.speed = 8; a.run(AMBIENT.dog.seconds + 1)
    expect(a.rewards).toEqual([AMBIENT.dog.money]); expect(a.amb.current()).toBeNull()
    const b = fx(); b.amb.start('dog'); b.w.speed = 1; b.run(4)
    expect(b.rewards).toEqual([-AMBIENT.dog.fine]); expect(b.amb.current()).toBeNull()
  })
  it('highfive: moderate pass pays, too fast does not, a miss does not', () => {
    expect(TRAVEL_KINDS).toContain('highfive')
    const a = fx(); a.amb.start('highfive'); a.w.pos = { x: 100, z: 1 }; a.w.speed = 5; a.run(1)
    expect(a.rewards).toEqual([AMBIENT.highfive.money]); expect(a.amb.current()).toBeNull()
    const b = fx(); b.amb.start('highfive'); b.w.pos = { x: 100, z: 1 }; b.w.speed = 12; b.run(1)
    expect(b.rewards).toEqual([]); expect(b.amb.current()).toBeNull(); expect(b.toasts.join()).toMatch(/arm off/)
    const c = fx(); c.amb.start('highfive'); c.w.pos = { x: 100, z: 20 }; c.w.speed = 5; c.run(1)
    c.w.pos = { x: 100, z: 60 }; c.run(1)
    expect(c.rewards).toEqual([]); expect(c.amb.current()).toBeNull()
  })
  it('baguette: caught gives a snack and a little cash; expiry gives nothing', () => {
    expect(TRAVEL_KINDS).toContain('baguette')
    const eaten: number[] = []
    const a = fx(0.3, { eat: (x: number) => { eaten.push(x) } }); a.amb.start('baguette'); a.w.pos = { x: 100, z: 1 }; a.run(1)
    expect(a.rewards).toEqual([AMBIENT.baguette.money]); expect(eaten).toEqual([AMBIENT.baguette.energy]); expect(a.amb.current()).toBeNull()
    const b = fx(); b.amb.start('baguette'); b.run(AMBIENT.baguette.limitS + 2)
    expect(b.rewards).toEqual([]); expect(b.amb.current()).toBeNull()
  })
  it('manif: free roam only; chanting pays respect, a detour or timeout pays nothing', async () => {
    expect(TRAVEL_KINDS).not.toContain('manif')
    const f = fx(); f.amb.start('manif'); expect(f.amb.current()).toBe('manif'); expect(f.amb.action()).toBeNull()
    f.w.pos = { x: 100, z: 3 }; f.w.speed = 1
    const act = f.amb.action(); expect(act?.text).toMatch(/chant/)
    f.setAnswer(0); await act!.run()
    expect(f.rewards).toEqual([0]); expect(f.amb.current()).toBeNull()
    const g = fx(); g.amb.start('manif'); g.w.pos = { x: 100, z: 3 }; g.w.speed = 1; g.setAnswer(2); await g.amb.action()!.run()
    expect(g.rewards).toEqual([]); expect(g.amb.current()).toBeNull()
    const h = fx(); h.amb.start('manif'); h.w.pos = { x: 100 + AMBIENT.leaveM + 50, z: 0 }; h.run(1)
    expect(h.rewards).toEqual([]); expect(h.amb.current()).toBeNull()
  })
  it('flashmob: slow ride joins (respect), fast scatters (nothing), travel-safe', () => {
    expect(TRAVEL_KINDS).not.toContain('flashmob')   // (joining is a detour: free roam only)
    const a = fx(); a.amb.start('flashmob'); expect(a.amb.current()).toBe('flashmob'); a.w.pos = { x: 100, z: 1 }; a.w.speed = 2; a.run(1)
    expect(a.rewards).toEqual([0]); expect(a.amb.current()).toBeNull()
    const b = fx(); b.amb.start('flashmob'); b.w.pos = { x: 100, z: 1 }; b.w.speed = 9; b.run(1)
    expect(b.rewards).toEqual([]); expect(b.toasts.join()).toMatch(/400 phones/); expect(b.amb.current()).toBeNull()
    const c = fx(); c.amb.start('flashmob'); c.w.pos = { x: 100, z: 30 }; c.run(AMBIENT.flashmob.limitS + 2)
    expect(c.rewards).toEqual([]); expect(c.amb.current()).toBeNull()
  })
  it('wedding: free roam only; bell rings for more respect, no bell waves; timeout pays nothing', async () => {
    expect(TRAVEL_KINDS).not.toContain('wedding')
    const a = fx(0.3, {}, ['bell']); a.amb.start('wedding'); expect(a.amb.action()).toBeNull()
    a.w.pos = { x: 65, z: 3 }
    expect(a.amb.action()?.text).toMatch(/Ring for the newlyweds/); await a.amb.action()!.run()
    expect(a.rewards).toEqual([0]); expect(a.toasts.join()).toMatch(new RegExp(`\\+${AMBIENT.wedding.bellRespect} respect`)); expect(a.amb.current()).toBeNull()
    const b = fx(); b.amb.start('wedding'); b.w.pos = { x: 65, z: 3 }
    expect(b.amb.action()?.text).toMatch(/Wave/); await b.amb.action()!.run()
    expect(b.toasts.join()).toMatch(new RegExp(`\\+${AMBIENT.wedding.waveRespect} respect`)); expect(b.amb.current()).toBeNull()
    const c = fx(); c.amb.start('wedding'); c.run(AMBIENT.wedding.limitS + 2)
    expect(c.rewards).toEqual([]); expect(c.amb.current()).toBeNull()
  })
  it('shortcut: free roam only; following 25 s boosts, falling behind loses her without penalty', () => {
    expect(TRAVEL_KINDS).not.toContain('shortcut')
    const boosts: number[][] = []
    const a = fx(0.3, { boost: (f: number, s: number) => { boosts.push([f, s]) } }); a.amb.start('shortcut'); expect(a.amb.current()).toBe('shortcut')
    for (let i = 0; i < 80 && a.amb.current(); i++) { a.w.pos = { x: AMBIENT.shortcut.mps * (i * 0.5), z: 0 }; a.run(0.5) }
    expect(boosts).toEqual([[AMBIENT.shortcut.boost, AMBIENT.shortcut.boostS]]); expect(a.rewards).toEqual([0]); expect(a.amb.current()).toBeNull()
    const b = fx(0.3, { boost: (f: number, s: number) => { boosts.push([f, s]) } }); b.amb.start('shortcut'); b.run(15)
    expect(boosts.length).toBe(1); expect(b.rewards).toEqual([]); expect(b.amb.current()).toBeNull(); expect(b.toasts.join()).toMatch(/disappears/)
  })
})
