// STUB — replaced by the core runtime. Shows the world adapter works.
import type { GtbWorld } from '../api.ts'
import type { GtbRuntime } from '../index.ts'

export function createRuntime(world: GtbWorld): GtbRuntime {
  world.banner('GRAND THEFT BICYCLE', 'stub runtime')
  return { tick() {}, key() { return false } }
}
