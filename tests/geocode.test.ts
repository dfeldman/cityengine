import { describe, expect, it } from 'vitest'
import { decodeGeo, encodeGeo, type Pose } from '../src/ui/geocode.ts'

const metres = (a: Pose, b: { lat: number; lon: number }): number => {
  const k = Math.cos(a.lat * Math.PI / 180)
  return Math.hypot((a.lat - b.lat) * 110_574, (a.lon - b.lon) * 111_320 * k)
}
const ok = (t: string): Pose & { region: string } => {
  const d = decodeGeo(t)
  if (!d || 'error' in d) throw new Error(`no decode: ${t} ${JSON.stringify(d)}`)
  return d
}

describe('geocode', () => {
  const poses: Pose[] = [
    { lat: 48.8605, lon: 2.332, alt: 3.5, heading: 0 },               // paris origin
    { lat: 48.892, lon: 2.0735, alt: 150, heading: 4 },                // ~19 km west (La Défense side)
    { lat: 48.8247, lon: 2.4660, alt: 1.7, heading: 6.27 },             // the far south-east corner
    { lat: 37.7700, lon: -122.4500, alt: 40, heading: 2 },               // sf-mini
    { lat: 37.8766, lon: -122.523, alt: 12, heading: 1 },               // Sausalito-ish
  ]
  for (const p of poses) {
    it(`round-trips ${p.lat}, ${p.lon}`, () => {
      const code = encodeGeo(p)!
      expect(code).toMatch(/^[0-9A-HJKMNP-TV-Z]{4}-[0-9A-HJKMNP-TV-Z]{4}$/)
      const d = ok(code)
      expect(metres(p, d)).toBeLessThan(1.5)
      expect(Math.abs(((d.heading - p.heading + 3 * Math.PI) % (2 * Math.PI)) - Math.PI)).toBeLessThan(0.07)
      expect(d.alt / p.alt).toBeGreaterThan(0.7)
      expect(d.alt / p.alt).toBeLessThan(1.3)
      expect(d.region).toBe(p.lon > 0 ? 'paris' : 'sf')
      // lower case or spaced, in a sentence; bare capitals
      expect(ok(`bug at ${code.toLowerCase()} by the bridge`).lat).toBe(d.lat)
      expect(ok(code.replace(/-/g, ' ')).lat).toBe(d.lat)
      expect(ok(code.replace(/-/g, '')).lat).toBe(d.lat)
      // Crockford: O read as 0, I and L as 1
      expect(ok(code.replace(/0/g, 'O').replace(/1/g, 'l')).lat).toBe(d.lat)
    })
  }
  it('catches a misread letter and a swapped pair', () => {
    const code = encodeGeo(poses[1])!.replace(/-/g, '')
    for (let i = 0; i < 8; i++) {
      const A = '0123456789ABCDEFGHJKMNPQRSTVWXYZ'
      const bad = code.slice(0, i) + A[(A.indexOf(code[i]) + 1) % 32] + code.slice(i + 1)
      const d = decodeGeo(bad)
      // a wrong one may still pass as the OTHER region's code (1 in 32) — never as this one's
      if (d && !('error' in d)) expect(d.region).not.toBe('paris')
    }
    for (let i = 0; i < 7; i++) {
      if (code[i] === code[i + 1]) continue
      const bad = code.slice(0, i) + code[i + 1] + code[i] + code.slice(i + 2)
      const d = decodeGeo(bad)
      if (d && !('error' in d)) expect(d.region).not.toBe('paris')
    }
  })
  it('ignores text without a code, and refuses outside the regions', () => {
    expect(decodeGeo('48.85, 2.35')).toBeNull()
    expect(decodeGeo('paris-centre')).toBeNull()
    expect(decodeGeo('something interesting')).toBeNull()
    expect(decodeGeo('call 415 5551234 or 12345678')).toBeNull()
    expect(encodeGeo({ lat: 0, lon: 0, alt: 1, heading: 0 })).toBeNull()
  })
})
