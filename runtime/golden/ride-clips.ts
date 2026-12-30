/**
 * GOLDEN: runtime/geo/avatarkit/ride_clips.hpp <- avatarkit src/anim/ride.ts (addRideClips on the loaded clip library).
 *   npx vite-node runtime/golden/ride-clips.ts   -> runtime/golden/out/ride-clips.json
 * Per riding clip: frames, loop, and the float64 rot / hips arrays as base64 (compared by bytes), plus a check that a second call changes nothing.
 */
import { mkdirSync, writeFileSync, readFileSync } from 'node:fs'
import { setAssetBase } from '/Users/dfeldman/avatarkit/src/body/mhassets.ts'
import { addRideClips, RIDE_CLIPS } from '/Users/dfeldman/avatarkit/src/index.ts'

setAssetBase('/Users/dfeldman/avatarkit/public/mh/')
const set = JSON.parse(readFileSync('/Users/dfeldman/avatarkit/public/mh/anim/ual.json', 'utf8'))
const b64 = (a: number[]): string => { const f = new Float64Array(a); return Buffer.from(f.buffer).toString('base64') }
addRideClips(set)
const n1 = Object.keys(set.clips).length
addRideClips(set)
const out: Record<string, unknown> = { idempotent: n1 === Object.keys(set.clips).length, clips: {} }
for (const name of Object.values(RIDE_CLIPS)) {
  const c = set.clips[name]
  if (!c) { (out.clips as any)[name] = null; continue }
  ;(out.clips as any)[name] = { frames: c.frames, loop: c.loop, nrot: c.rot.length, nhips: c.hips.length, rot: b64(c.rot), hips: b64(c.hips) }
}
mkdirSync('runtime/golden/out', { recursive: true })
writeFileSync('runtime/golden/out/ride-clips.json', JSON.stringify(out))
console.log('ride clips:', Object.keys(out.clips as object).join(','))
