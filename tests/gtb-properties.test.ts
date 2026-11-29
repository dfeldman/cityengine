import { describe, expect, it } from 'vitest'
import { accrue, buyProperty, collectProperty } from '../src/gtb/core/estate.ts'
import { INCOME_CAP_PERIODS, INCOME_PERIOD_S, PROPERTIES } from '../src/gtb/content/properties.ts'
import { EGGS, eggsHit } from '../src/gtb/content/eastereggs.ts'
import type { GtbState } from '../src/gtb/api.ts'

const st = (o: Partial<GtbState> = {}): GtbState => ({ money: 0, respect: 0, stars: 0, bike: 'x', garage: [], done: [], collected: [], rel: {}, flags: {}, items: [], stats: {} as never, texts: [], ...o })

describe('properties', () => {
  it('data is sane', () => {
    expect(PROPERTIES.length).toBeGreaterThanOrEqual(6)
    for (const p of PROPERTIES) { expect(p.price).toBeGreaterThanOrEqual(800); expect(p.price).toBeLessThanOrEqual(12000) }
    expect(new Set(PROPERTIES.map(p => p.id)).size).toBe(PROPERTIES.length)
  })
  it('accrues per period with a cap', () => {
    expect(accrue(0, INCOME_PERIOD_S - 1, 40, 0)).toEqual({ carry: INCOME_PERIOD_S - 1, earned: 0 })
    expect(accrue(INCOME_PERIOD_S - 1, 1, 40, 0).earned).toBe(40)
    expect(accrue(0, INCOME_PERIOD_S * 100, 40, 0).earned).toBe(40 * INCOME_CAP_PERIODS)
    expect(accrue(0, INCOME_PERIOD_S, 40, 40 * INCOME_CAP_PERIODS).earned).toBe(0)
  })
  it('buy, lock, poor, collect', () => {
    const g = PROPERTIES.find(p => p.id === 'gerard')!, b = PROPERTIES.find(p => p.id === 'bouquiniste')!
    expect(buyProperty(st({ money: 99999 }), g)).toBe('locked')
    expect(buyProperty(st({ money: 10 }), b)).toBe('poor')
    const s = st({ money: 1000, done: ['story3'] })
    expect(buyProperty(s, b)).toBe('ok'); expect(s.money).toBe(200); expect(s.flags.prop_bouquiniste).toBe(true)
    expect(buyProperty(s, b)).toBe('owned')
    s.flags.propcash_bouquiniste = 75
    expect(collectProperty(s, 'bouquiniste')).toBe(75); expect(s.flags.propcash_bouquiniste).toBe(0)
  })
})

describe('easter eggs', () => {
  const spots = EGGS.map((e, i) => ({ id: e.id, x: i * 1000, z: 0 }))
  it('triggers once within radius, respects unlock', () => {
    const s = st()
    expect(eggsHit({ x: 5, z: 0 }, spots, s)).toEqual([EGGS[0].id])
    s.flags[`egg_${EGGS[0].id}`] = true
    expect(eggsHit({ x: 5, z: 0 }, spots, s)).toEqual([])
    const i = EGGS.findIndex(e => e.id === 'scooters')
    expect(eggsHit({ x: i * 1000, z: 0 }, spots, s)).toEqual([])
    s.done.push('story10')
    expect(eggsHit({ x: i * 1000, z: 0 }, spots, s)).toEqual(['scooters'])
  })
})
