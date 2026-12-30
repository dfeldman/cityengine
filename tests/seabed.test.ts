import { describe, expect, it } from 'vitest'
import { carveSeabed, rasterGuards, SEABED_BAKE_DEPTH, SEABED_BAKE_LIFT } from '../bakery/lib/bake/sea-bed.ts'

// a 400 m strip: land for x < 0, sea beyond; a pier ring out at x 200..220; everything 2 m over the sea
const step = 4, cols = 201, rows = 21, x0 = -200, z0 = -40, sea = 0
const grid = () => ({ h: new Float64Array(cols * rows).fill(2), cols, rows, x0, z0, step })
const seaMask = () => { const m = new Uint8Array(cols * rows); for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) m[r * cols + c] = x0 + c * step >= 0 ? 1 : 0; return m }
const at = (g: ReturnType<typeof grid>, x: number, z: number) => g.h[Math.round((z - z0) / step) * cols + Math.round((x - x0) / step)]

describe('carveSeabed', () => {
  it('lowers open sea to the bed profile, never land, never guarded posts, never raises', () => {
    const g = grid(), m = seaMask()
    g.h[Math.round((0 - z0) / step) * cols + Math.round((380 - x0) / step)] = -10 // a deep post stays deep
    const guard = rasterGuards(g, m, [{ ring: [{ x: 200, z: -8 }, { x: 220, z: -8 }, { x: 220, z: 8 }, { x: 200, z: 8 }] }])
    const r = carveSeabed(g, sea, m, guard)
    expect(r.lowered).toBeGreaterThan(0)
    expect(at(g, -20, 0)).toBe(2)                       // land
    expect(at(g, 0, 0)).toBeCloseTo(sea + SEABED_BAKE_LIFT, 0) // the shore (one step out)
    expect(at(g, 120, -40)).toBeCloseTo(sea - SEABED_BAKE_DEPTH, 1) // open sea
    expect(at(g, 208, 0)).toBe(2)                       // the pier
    expect(at(g, 208, 12)).toBe(2)                      // within PAD of it
    expect(at(g, 380, 0)).toBe(-10)                     // not raised
    expect(at(g, 208, 40)).toBeLessThan(sea + SEABED_BAKE_LIFT + 0.01) // ramps from the pier's guard
  })
  it('a coarse-shipped post keeps its data within COARSE_KEEP of the shore', () => {
    const g = grid(), m = seaMask(), coarse = m.slice()
    carveSeabed(g, sea, m, new Uint8Array(cols * rows), undefined, coarse)
    expect(at(g, 20, 0)).toBe(2)
    expect(at(g, 120, 0)).toBeLessThan(0)
  })
  it('skip leaves posts alone', () => {
    const g = grid(), m = seaMask(), skip = new Uint8Array(cols * rows).fill(1)
    expect(carveSeabed(g, sea, m, new Uint8Array(cols * rows), skip).lowered).toBe(0)
  })
})
