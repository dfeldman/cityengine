import { describe, it, expect, vi } from 'vitest'
vi.mock('../src/gtb/content/bikes.ts', () => ({
  BIKES: [{ id: 'a', name: 'A', blurb: '', speed: 1, frame: '#fff', accent: '#000', value: 1, rarity: 1, heat: 1 }],
  STARTER_BIKE: 'a',
}))
import { createWanted } from '../src/gtb/core/wanted.ts'
import { createBikeTheft } from '../src/gtb/core/bikes.ts'

function fake(speed: number) {
  const me = { x: 0, z: 0 }
  const world: any = {
    pos: () => me, heading: () => 0, speed: () => speed,
    snap: (p: any) => p, groundY: () => 0,
    routePath: (a: any, b: any) => [a, b],
    randomStreetPoint: (n: any, min: number) => ({ x: n.x, z: n.z - min - 10 }),
  }
  const markers: any = { police: () => ({ move() {}, remove() {}, setVisible() {} }), bike: () => ({ move() {}, remove() {}, setVisible() {} }) }
  const state: any = { stars: 0, stats: { maxStars: 0 } }
  const ui: any = { busy: () => true, line: async () => 0 }
  return { world, markers, state, ui, me }
}

describe('wanted', () => {
  it('fades when cops are far', () => {
    const f = fake(10)
    const w = createWanted(f.world, f.markers, f.state, f.ui)
    w.set(1)
    expect(f.state.stars).toBe(1)
    // cops chase at 7 m/s but rider is gone: teleport rider far each tick
    for (let i = 0; i < 800 && w.stars > 0; i++) { f.me.z += 20; w.tick(0.1) }
    expect(w.stars).toBe(0)
    expect(f.state.stats.maxStars).toBe(1)
  })
  it('1 star lasts at least the minimum heat time', () => {
    const f = fake(10)
    const w = createWanted(f.world, f.markers, f.state, f.ui)
    w.set(1)
    for (let i = 0; i < 340; i++) { f.me.z += 20; w.tick(0.1) }
    expect(w.stars).toBe(1)
    expect(w.fading()).toBe(0)
  })
  it('busts a stopped rider', () => {
    const f = fake(0)
    const w = createWanted(f.world, f.markers, f.state, f.ui)
    const busted = vi.fn()
    w.onBusted = busted
    w.set(2)
    for (let i = 0; i < 1000 && !busted.mock.calls.length; i++) w.tick(0.1)
    expect(busted).toHaveBeenCalledTimes(1)
    expect(w.stars).toBe(0)
  })
  it('3 stars: a roadblock appears ahead, hit costs a star + callback, cleanup on clear', () => {
    const f = fake(8)
    f.ui.toast = vi.fn()
    const w: any = createWanted(f.world, f.markers, f.state, f.ui)
    const hit = vi.fn()
    w.onRoadblockHit = hit
    w.set(3)
    for (let i = 0; i < 100 && !w.roadblocks().length; i++) w.tick(0.2)
    const rb = w.roadblocks()
    expect(rb.length).toBe(1)
    expect(rb[0].z).toBeGreaterThan(100)   // heading 0: ahead is +z
    f.me.z = rb[0].z - 1
    w.tick(0.1)
    expect(hit).toHaveBeenCalledTimes(1)
    expect(w.stars).toBe(4)
    expect(w.roadblocks().length).toBe(0)
    let n = 0
    for (; n < 300 && !w.roadblocks().length; n++) { f.me.z += 1.6; w.set(3); w.tick(0.2) }
    expect(w.roadblocks().length).toBe(1)
    w.clear()
    expect(w.roadblocks().length).toBe(0)
  })
  it('a roadblock left far behind is dropped; losing 3+ stars toasts', () => {
    const f = fake(8)
    f.ui.toast = vi.fn()
    const w: any = createWanted(f.world, f.markers, f.state, f.ui)
    w.set(3)
    for (let i = 0; i < 100 && !w.roadblocks().length; i++) w.tick(0.2)
    f.me.z += 400   // jump well past it
    w.tick(0.1)
    expect(w.roadblocks().length).toBe(0)
    // away sideways: straight on, a fresh roadblock may stand in the way (crashing it adds stars: a flaky 5 ≠ 0)
    for (let i = 0; i < 2000 && w.stars > 0; i++) { f.me.x += 20; w.tick(0.1) }
    expect(w.stars).toBe(0)
    expect(f.ui.toast).toHaveBeenCalledWith(expect.stringContaining('strongly worded letter'))
  })
  it('a bell startles an officer near: he stops, then carries on', () => {
    const f = fake(8)
    const w: any = createWanted(f.world, f.markers, f.state, f.ui)
    w.set(1)
    for (let i = 0; i < 600 && !(w.cops().length && Math.hypot(w.cops()[0].at.x - f.me.x, w.cops()[0].at.z - f.me.z) < 5); i++) w.tick(0.1)
    const c0 = w.cops()[0].at
    expect(w.startle()).toBe(1)
    w.tick(0.5)
    expect(w.cops()[0].at).toEqual(c0)
    expect(w.startle()).toBe(0)   // already wobbling
    for (let i = 0; i < 40; i++) w.tick(0.1)
    expect(w.cops()[0].at).not.toEqual(c0)
  })
  it('bikes keep a pool', () => {
    const f = fake(0)
    const b = createBikeTheft(f.world, f.markers, f.state)
    for (let i = 0; i < 40; i++) b.tick(1)
    expect(b.nearest(f.me, 400)).not.toBeNull()
    const id = b.spawnTarget({ x: 5, z: 5 }, 'a')
    expect(b.steal(id)?.target).toBe(true)
  })
})
