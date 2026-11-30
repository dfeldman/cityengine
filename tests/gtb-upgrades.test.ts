import { describe, expect, it } from 'vitest'
import { UPGRADES, upgradeMul } from '../src/gtb/content/upgrades.ts'

describe("gtb Gérard's tune-ups", () => {
  it('stack multiplicatively, only those owned, to about ×1.15', () => {
    expect(upgradeMul([])).toBe(1)
    expect(upgradeMul(['up-tyres', 'bell'])).toBeCloseTo(1.02)
    const all = upgradeMul(UPGRADES.map((u) => u.id))
    expect(all).toBeGreaterThan(1.13); expect(all).toBeLessThan(1.17)
  })
  it('unique ids, ascending prices', () => {
    expect(new Set(UPGRADES.map((u) => u.id)).size).toBe(UPGRADES.length)
    for (let i = 1; i < UPGRADES.length; i++) expect(UPGRADES[i].price).toBeGreaterThan(UPGRADES[i - 1].price)
  })
})
