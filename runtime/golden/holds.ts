// GOLDEN: runtime/geo/avatarkit/holds.hpp <- avatarkit src/anim/lounge.ts addLoungeClips (loadClips runs it) and src/presets.ts beachSpec.
//   npx vite-node runtime/golden/holds.ts   -> runtime/golden/out/holds.json
import { mkdirSync, writeFileSync } from 'node:fs'
import { LOUNGE_CLIPS, beachSpec, loadClips } from '/Users/dfeldman/avatarkit/src/index.ts'
import { setAssetBase } from '/Users/dfeldman/avatarkit/src/body/mhassets.ts'

setAssetBase('/Users/dfeldman/avatarkit/public/mh/')
const set = await loadClips()
const clips = LOUNGE_CLIPS.map((n) => { const c = set.clips[n]; const every = Math.max(1, Math.floor(c.frames / 5)), N = set.bones.length * 4
  const at = Array.from({ length: Math.ceil(c.frames / every) }, (_, i) => i * every)
  return { name: n, frames: c.frames, at, rot: at.flatMap((f) => c.rot.slice(f * N, (f + 1) * N)), hips: at.flatMap((f) => c.hips.slice(f * 3, f * 3 + 3)) } })
// beach-crowd.ts:107 the eight bodies, and some more seeds
const specs = [...Array.from({ length: 8 }, (_, i) => 0x2545f491 ^ Math.imul(i + 1, 0x9e3779b9)), 1, 2, 3, 77, 123456, -9].map((seed) => ({ seed, spec: beachSpec(seed) }))
mkdirSync('runtime/golden/out', { recursive: true })
writeFileSync('runtime/golden/out/holds.json', JSON.stringify({ clips, specs }))
console.log('holds golden:', clips.length, 'clips', specs.length, 'specs')
process.exit(0)
