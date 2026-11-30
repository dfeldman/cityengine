import { describe, it, expect } from 'vitest'
import { SIDE_4 } from '../src/gtb/content/side4.ts'
import { SIDE_3 } from '../src/gtb/content/side3.ts'
import { STORY_1 } from '../src/gtb/content/story1.ts'
import { STORY_2 } from '../src/gtb/content/story2.ts'
import { PLACES } from '../src/gtb/content/places.ts'
import { NPCS } from '../src/gtb/content/npcs.ts'

describe('side4 missions', () => {
  const others = [...STORY_1, ...STORY_2, ...SIDE_3]
  it('has unique ids that do not clash', () => {
    const ids = SIDE_4.map(m => m.id)
    expect(new Set(ids).size).toBe(ids.length)
    for (const id of ids) expect(others.some(m => m.id === id)).toBe(false)
  })
  it('requires exist, places resolve, givers exist, rewards in range', () => {
    const all = new Set([...others, ...SIDE_4].map(m => m.id))
    for (const m of SIDE_4) {
      for (const r of m.requires ?? []) expect(all.has(r), `${m.id} requires ${r}`).toBe(true)
      if (typeof m.at === 'string') expect(PLACES[m.at], `${m.id} at ${m.at}`).toBeDefined()
      if (m.giver !== 'stranger') expect(NPCS[m.giver], `${m.id} giver`).toBeDefined()
      expect(m.kind).toBe('side')
      expect(m.reward.money).toBeGreaterThanOrEqual(80)
      expect(m.reward.money).toBeLessThanOrEqual(250)
      expect(m.reward.respect).toBeGreaterThanOrEqual(3)
      expect(m.reward.respect).toBeLessThanOrEqual(8)
    }
  })
})
