/**
 * GOLDEN: src/city/park-planting.ts deckPlantings (the trees of a landmark's raised deck, MeshBuilder.decks) on fixed rings.
 *   npx vite-node runtime/golden/deck-plantings.ts   ->  runtime/golden/out/deck-plantings.jsonl   (checked by runtime/tests/deck_plantings_test.cpp)
 * The rings are mirrored in the C++ test (CASES there); keep both in step.
 */
import { writeFileSync } from 'node:fs'
import { deckPlantings, singleForm } from '../../src/city/park-planting.ts'

const rot = (pts: [number, number][], a: number, ox: number, oz: number) => pts.map(([x, z]) => ({ x: ox + x * Math.cos(a) - z * Math.sin(a), z: oz + x * Math.sin(a) + z * Math.cos(a) }))
const park = rot([[-70, -45], [60, -50], [75, 10], [40, 48], [-55, 40]], 0.37, 1234.567, -987.654)
const strip = rot([[-40, -1.5], [40, -1.5], [40, 1.5], [-40, 1.5]], 0.785, -310.25, 455.5)
const bed = rot([[-12, -8], [12, -8], [12, 8], [-12, 8]], -0.2, 50.5, 60.25)
const tiny = rot([[-6, -5], [6, -5], [6, 5], [-6, 5]], 0, 10, 10)
const big = rot([[-210, -160], [220, -150], [200, 170], [-190, 150]], 0.1, 3000.3, 2100.7)
type R = { x: number; z: number }[]
// name, ring, y, keepOff, form ('' = DECK_PLANTING), h, spacing (0 = none)
const args: [string, R, number, number, string, [number, number], number][] = [
  ['park', park, 12.5, 6.5, '', [0, 0], 0],
  ['parkKeep2', park, 3, 2, '', [0, 0], 0],
  ['planes', park, 7, 4, 'plane', [10, 14], 0],
  ['strip', strip, 5.25, 0.3, 'plane', [9, 12], 6],
  ['bedSpacing', bed, 1, 6.5, '', [0, 0], 4.5],
  ['tiny', tiny, 2, 6.5, '', [0, 0], 0],
  ['big', big, 20, 3, '', [0, 0], 0],
]
const lines = args.map(([name, ring, y, keepOff, form, h, spacing]) => {
  const ps = deckPlantings(ring, y, keepOff, form ? singleForm(form as never, h) : undefined, spacing || undefined)
  return JSON.stringify({ name, ring: ring.flatMap((q) => [q.x, q.z]), y, keepOff, form, h, spacing, ps: ps.map((p) => [p.x, p.z, p.y, p.height, p.spin, p.form]) })
})
writeFileSync('runtime/golden/out/deck-plantings.jsonl', lines.join('\n') + '\n')
console.log(lines.map((l) => { const j = JSON.parse(l); return `${j.name}=${j.ps.length}` }).join(' '))
