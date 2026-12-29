import { test, expect } from 'vitest'
import { waterLookup } from '../src/render/watermask.ts'
const naive = (ring: { x: number; z: number }[], x: number, z: number) => { let hit = false; for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) { const a = ring[i], b = ring[j]; if ((a.z > z) !== (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit } return hit }
test('cell index exact', () => {
  let seed = 7; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647
  let diff = 0, wet = 0
  for (let t = 0; t < 20; t++) {
    const n = 50 + Math.floor(rnd() * 400), ring = [] as { x: number; z: number }[]
    for (let i = 0; i < n; i++) { const a = (i / n) * Math.PI * 2, r = 100 + rnd() * 300; ring.push({ x: Math.cos(a) * r * 3 + rnd() * 10, z: Math.sin(a) * r }) }
    const hole = ring.filter((_, i) => i % 5 === 0).map((p) => ({ x: p.x * 0.2, z: p.z * 0.2 }))
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const q of ring) { x0 = Math.min(x0, q.x); x1 = Math.max(x1, q.x); z0 = Math.min(z0, q.z); z1 = Math.max(z1, q.z) }
    const look = waterLookup([{ ring, holes: [hole], x0, x1, z0, z1, level: 1 }])
    for (let k = 0; k < 40000; k++) {
      const x = (rnd() - 0.5) * 2600, z = (rnd() - 0.5) * 900
      const want = naive(ring, x, z) && !naive(hole, x, z)
      const got = look(x, z) !== null
      if (got) wet++
      if (want !== got) diff++
    }
  }
  expect(wet).toBeGreaterThan(1000)
  expect(diff).toBe(0)
})
