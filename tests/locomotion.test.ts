import { describe, expect, it } from 'vitest'
import { Locomotion, type LocoBody, type LocoDeps } from '../src/game/locomotion.ts'

function rig(over: Partial<LocoDeps> = {}, body?: Partial<LocoBody>) {
  let v = 5
  const log: string[] = []
  const b: LocoBody = {
    switching: false,
    switchTo: async (to) => { log.push(`switch:${to}`); return to === 'bike' ? { x: 1, z: 2, heading: 0 } : null },
    parkedBike: () => null,
    swapBike: async () => { log.push('swap'); return { at: { x: 3, z: 4, heading: 1 }, left: { node: 'old', spot: { x: 0, z: 0, heading: 0 } } } },
    releaseParked: () => null,
    ...body,
  }
  const d: LocoDeps = {
    body: b, canSwitch: true,
    speed: () => v, cap: (w) => { v = Math.min(v, w) }, halt: () => { v = 0 },
    placeAt: (p) => log.push(`place:${p.x},${p.z}`),
    adopt: (l) => `adopted:${String(l.node)}`,
    ...over,
  }
  return { loco: new Locomotion('bike', d), log, speed: () => v }
}
const flush = () => new Promise((r) => setTimeout(r, 0))

describe('locomotion', () => {
  it('brakes to a stop, then gets off', async () => {
    const { loco, log, speed } = rig()
    const done = loco.request('foot')
    loco.frame(0.1)
    expect(loco.braking).toBe(true)
    expect(loco.kind).toBe('bike')
    for (let i = 0; i < 30; i++) loco.frame(0.1)
    expect(speed()).toBe(0)
    expect(loco.kind).toBe('foot')
    expect(await done).toBe(true)
    expect(log).toEqual(['switch:foot'])
    expect(loco.switching).toBe(false)
  })
  it('gets on and carries on from the bike', async () => {
    const { loco, log } = rig({ speed: () => 0 })
    loco.request('foot'); loco.frame(0.1); await flush()
    const on = loco.request('bike'); loco.frame(0.1)
    expect(await on).toBe(true)
    expect(log).toEqual(['switch:foot', 'switch:bike', 'place:1,2'])
  })
  it('swaps bikes, handing the old one over', async () => {
    const { loco, log } = rig({ speed: () => 0 })
    const r = loco.swap({ x: 3, z: 4, heading: 1 }, { frame: '#000' }); loco.frame(0.1)
    expect(await r).toBe('adopted:old')
    expect(log).toEqual(['swap', 'place:3,4'])
    expect(loco.kind).toBe('bike')
  })
  it('a game can refuse, and a real device cannot switch', async () => {
    const notes: string[] = []
    expect(await rig({ veto: () => 'not now', note: (t) => notes.push(t) }).loco.request('foot')).toBe(false)
    expect(await rig({ canSwitch: false }).loco.request('foot')).toBe(false)
    expect(notes).toEqual(['not now'])
  })
})
