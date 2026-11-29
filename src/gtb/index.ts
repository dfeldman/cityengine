/**
 * Grand Theft Bicycle's entry point (docs/GTB.md). game.ts builds a GtbWorld (src/gtb/world.ts) and calls
 * startGtb; the runtime it returns is ticked every frame and offered every keydown first.
 */
import type { GtbWorld } from './api.ts'

export interface GtbRuntime {
  /** every frame, after the rider is placed; dt in seconds (0 while paused) */
  tick(dt: number): void
  /** a keydown, before the game's own handlers see it; true = consumed (the caller stops propagation) */
  key(e: KeyboardEvent): boolean
}

export async function startGtb(world: GtbWorld): Promise<GtbRuntime> {
  const { createRuntime } = await import('./core/runtime.ts')
  return createRuntime(world)
}
