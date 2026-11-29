import { describe, expect, it } from 'vitest'
import { ACHIEVEMENTS, checkAchievements } from '../src/gtb/content/achievements.ts'
import { newsLines } from '../src/gtb/content/news.ts'
import { defaultState } from '../src/gtb/core/state.ts'

describe('GTB achievements & news', () => {
  it('unique ids, 25-30 entries', () => {
    expect(new Set(ACHIEVEMENTS.map(a => a.id)).size).toBe(ACHIEVEMENTS.length)
    expect(ACHIEVEMENTS.length).toBeGreaterThanOrEqual(25)
    expect(ACHIEVEMENTS.length).toBeLessThanOrEqual(30)
  })
  it('awards once and records a flag', () => {
    const s = defaultState('t')
    expect(checkAchievements(s)).toEqual([])
    s.stats.bikesStolen = 1
    expect(checkAchievements(s)).toEqual(['gtb'])
    expect(s.flags.ach_gtb).toBe(true)
    expect(checkAchievements(s)).toEqual([])
  })
  it('news reacts to progress', () => {
    const s = defaultState('t')
    const a = newsLines(s).length
    s.done.push('story3', 'story6'); s.stats.bikesStolen = 6
    const b = newsLines(s)
    expect(b.length).toBeGreaterThan(a)
    expect(b.some(l => l.includes('Prohibition'))).toBe(true)
  })
})
