import { describe, expect, it } from 'vitest'
import { perks, rankOf, RANKS } from '../src/gtb/core/rank.ts'

describe('gtb street cred', () => {
  it('titles climb with respect, perks pile up', () => {
    expect(rankOf(0).title).toBe(RANKS[0].title)
    expect(rankOf(RANKS[1].at).title).toBe(RANKS[1].title)
    expect(perks(0)).toEqual({ gigPay: 1, foodPrice: 1, stylePay: 1, bellStun: 1 })
    const top = perks(RANKS[RANKS.length - 1].at)
    expect(top.gigPay).toBeGreaterThan(1); expect(top.foodPrice).toBeLessThan(1); expect(top.bellStun).toBeGreaterThan(1)
  })
})
