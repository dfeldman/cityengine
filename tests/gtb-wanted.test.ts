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
    snap: (p: any) => p,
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
    for (let i = 0; i < 400 && w.stars > 0; i++) { f.me.z += 20; w.tick(0.1) }
    expect(w.stars).toBe(0)
    expect(f.state.stats.maxStars).toBe(1)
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
  it('bikes keep a pool', () => {
    const f = fake(0)
    const b = createBikeTheft(f.world, f.markers, f.state)
    for (let i = 0; i < 40; i++) b.tick(1)
    expect(b.nearest(f.me, 400)).not.toBeNull()
    const id = b.spawnTarget({ x: 5, z: 5 }, 'a')
    expect(b.steal(id)?.target).toBe(true)
  })
})
