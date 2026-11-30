import { describe, expect, it } from 'vitest'
import { CHALLENGES, CHALLENGES_PER_DAY, createChallenges } from '../src/gtb/core/challenges.ts'
import { defaultState } from '../src/gtb/core/state.ts'

describe("gtb today's challenges", () => {
  it('three a day, the same all day, different another day; progress from the draw, paid once', () => {
    const s = defaultState('s')
    let day = '2026-11-30'
    const paid: string[] = []
    const ch = createChallenges(s, () => day, (m, r, t) => { paid.push(t) })
    const a = ch.rows().map((r) => r.id)
    expect(a.length).toBe(CHALLENGES_PER_DAY); expect(new Set(a).size).toBe(CHALLENGES_PER_DAY)
    expect(ch.rows().map((r) => r.id)).toEqual(a)
    // complete the first: raise its counter by `need`
    const c = CHALLENGES.find((x) => x.id === a[0])!
    if (typeof c.key === 'string') s.flags[c.key] = Number(s.flags[c.key] ?? 0) + c.need
    else if (c.id === 'km5') s.stats.metres += c.need * 1000
    else if (c.id === 'steal2') s.stats.bikesStolen += c.need
    else s.flags.seg_kom_x = true
    ch.tick(); ch.tick()
    expect(paid.length).toBe(1); expect(ch.rows()[0].done).toBe(true)
    // a reload (a new instance over the same state) keeps the day
    const ch2 = createChallenges(s, () => day, () => {})
    expect(ch2.rows().map((r) => r.id)).toEqual(a); expect(ch2.rows()[0].done).toBe(true)
    // another day: a fresh draw from the counters as they are then
    const days = ['2026-12-01', '2026-12-02', '2026-12-03']
    const sets = days.map((d) => { day = d; return ch.rows().map((r) => r.id).join() })
    expect(sets.some((x) => x !== a.join())).toBe(true)
    expect(ch.rows().every((r) => r.have === 0 && !r.done)).toBe(true)
  })
  it('a save from another version (unknown ids, a broken blob) redraws the day instead of throwing', () => {
    const s = defaultState('s')
    s.flags.challenges_day = JSON.stringify({ day: '2026-11-30', ids: ['gone'], base: {}, done: [] })
    const ch = createChallenges(s, () => '2026-11-30', () => {})
    expect(() => ch.tick()).not.toThrow(); expect(ch.rows().length).toBe(CHALLENGES_PER_DAY)
    s.flags.challenges_day = '{"day":"2026-11-30"}'
    expect(() => ch.tick()).not.toThrow(); expect(ch.rows().length).toBe(CHALLENGES_PER_DAY)
  })
})
