/** The rings of the zones with authored levels, as lists of numbers in metres, and a test: is a point in one, close to one, or in the river's band? */
import { inRing as inRingTT } from '../../../src/city/terrain-tweaks.ts'
import { DZ_SINK_MARGIN } from '../../../tools/deck-zones.ts'



export function deckZoneRings(zones: { ring: [number, number][] }[], bandAt: (x: number, z: number) => boolean, toLocal: (q: { lat: number; lon: number }) => { x: number; z: number }): { rings: number[][]; near: (x: number, z: number) => boolean } {
  const rings = zones.map((z: { ring: [number, number][] }) => z.ring.flatMap(([lat, lon]) => { const q = toLocal({ lat, lon }); return [q.x, q.z] }))
  // a mouth inside a deck zone, or within DZ_SINK_MARGIN of its ring, is left to the zone (tools/deck-zones.ts)
  const near = (x: number, z: number): boolean => bandAt(x, z) || rings.filter((r: number[]) => r.length).some((r: number[]) => {
    if (inRingTT(r, x, z)) return true
    for (let i = 0; i < r.length; i += 2) {
      const j = (i + 2) % r.length, dx = r[j] - r[i], dz = r[j + 1] - r[i + 1]
      const t = Math.max(0, Math.min(1, ((x - r[i]) * dx + (z - r[i + 1]) * dz) / (dx * dx + dz * dz || 1)))
      if (Math.hypot(r[i] + dx * t - x, r[i + 1] + dz * t - z) < DZ_SINK_MARGIN) return true
    }
    return false
  })
  return { rings, near }
}
