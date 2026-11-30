import { describe, expect, it } from 'vitest'
import { createPacing, PACING, type PacingDeps } from '../src/gtb/core/pacing.ts'
import type { PhoneCall } from '../src/gtb/content/calls.ts'
import type { AmbientMode } from '../src/gtb/core/ambient.ts'

const CALLS: PhoneCall[] = [
  { id: 'early', from: 'gerard', before: 'story2', lines: [['them', 'Neveu!']] },
  { id: 'later', from: 'josette', after: ['story2'], lines: [['them', 'Chéri.']] },
  { id: 'job', from: 'kevin', when: 'free', offer: 'side-x', lines: [['them', 'Dude.']] },
  { id: 'forZoe', from: 'josette', to: 'zoe', lines: [['them', 'Ma petite.']] },
]

function rig(over: Partial<PacingDeps> = {}, r = 0) {
  const w = { t: 0, beat: 0, mode: 'travel' as AmbientMode, kicks: 0, rung: [] as string[], made: new Set<string>(), done: new Set<string>(), active: false }
  const p = createPacing({
    now: () => w.t, mode: () => w.mode, lastBeat: () => w.beat, canTalk: () => true,
    ambient: { get engaged() { return w.active }, kick: () => { w.kicks++; return true } },
    calls: CALLS, done: (id) => w.done.has(id), taken: (id) => w.done.has(id), made: (id) => w.made.has(id),
    call: async (c) => { w.rung.push(c.id); w.made.add(c.id); w.beat = w.t },
    rand: () => r, ...over,
  })
  return { p, w }
}
const flush = () => new Promise((r) => setTimeout(r, 0))

describe('gtb pacing', () => {
  it('a call rings for the lead it is meant for', () => {
    let lead: 'jm' | 'zoe' = 'jm'
    const { p } = rig({ lead: () => lead })
    expect(p.eligible().map((c) => c.id)).not.toContain('forZoe')
    lead = 'zoe'
    const ids = p.eligible().map((c) => c.id)
    expect(ids).toContain('forZoe'); expect(ids).not.toContain('early')
  })
  it('stays out of the way until a quiet stretch', async () => {
    const { p, w } = rig()
    w.t = PACING.quietS.travel - 1; p.tick(); await flush()
    expect(w.rung).toEqual([])
    w.t = PACING.quietS.travel + 1; p.tick(); await flush()
    expect(w.rung).toEqual(['early'])
  })
  it('mid-mission: no free-roam calls, nothing while busy', async () => {
    const { p, w } = rig()
    w.done.add('story2'); w.t = 100; p.tick(); await flush()
    expect(w.rung).toEqual(['later'])
    w.mode = 'busy'; w.t = 1000; p.tick(); await flush()
    expect(w.rung).toEqual(['later'])
    expect(p.eligible().map((c) => c.id)).toEqual([])
  })
  it('a street event fills it when the dice say so, or a call is too soon', async () => {
    const { p, w } = rig({}, 0.99)
    w.t = 100; p.tick(); await flush()
    expect(w.kicks).toBe(1); expect(w.rung).toEqual([])
  })
  it('offers a job in free roam until the mission is taken', () => {
    const { p, w } = rig(); w.mode = 'free'
    expect(p.eligible().map((c) => c.id)).toContain('job')
    w.done.add('side-x')
    expect(p.eligible().map((c) => c.id)).not.toContain('job')
  })
})
