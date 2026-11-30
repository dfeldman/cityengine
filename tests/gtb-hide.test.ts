import { describe, expect, it } from 'vitest'
import type { GtbWorld, XZ } from '../src/gtb/api.ts'
import { createHide, HIDE } from '../src/gtb/core/hide.ts'

function rig(walkers: number, copAt: XZ, speed = 0) {
  const st = { stars: 2, speed }
  const world = {
    pos: () => ({ x: 0, z: 0 }), speed: () => st.speed,
    walkers: () => Array.from({ length: walkers }, (_, i) => ({ id: i, at: { x: 2, z: i * 0.5 } })),
  } as unknown as GtbWorld
  const toasts: string[] = []
  const h = createHide(world, { toast: (t: string) => { toasts.push(t) } }, {
    get stars() { return st.stars }, set: (n) => { st.stars = n }, cops: () => [{ at: copAt }],
  }, () => 0)
  const run = (s: number) => { for (let i = 0; i < s / 0.25; i++) h.tick(0.25) }
  return { h, st, toasts, run }
}

describe('gtb hide (blend into a crowd)', () => {
  it('still, in a crowd, no officer near: a star per holdS', () => {
    const r = rig(HIDE.crowd, { x: 100, z: 0 })
    r.run(HIDE.holdS + 0.1)
    expect(r.st.stars).toBe(1)
    r.run(HIDE.holdS + 0.1)
    expect(r.st.stars).toBe(0)
  })
  it('no crowd, an officer near, or moving: nothing', () => {
    for (const r of [rig(HIDE.crowd - 1, { x: 100, z: 0 }), rig(HIDE.crowd, { x: 10, z: 0 }), rig(HIDE.crowd, { x: 100, z: 0 }, 3)]) {
      r.run(HIDE.holdS * 2)
      expect(r.st.stars).toBe(2)
      expect(r.h.progress()).toBeNull()
    }
  })
})
