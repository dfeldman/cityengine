/**
 * Lowers the walls of buildings with a high lean-to roof to its eaves.
 *
 * Takes: buildings.
 */
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  /*
   * OSM's `height` is to the top of the roof, and the city's walls go up to `height` with the roof on top of that. On most roofs the difference is
   * a storey, but a tower with a tall slope (the Tours Société Générale: 167 m, roof:height=30) stood at 197 m (owner, 2026-10-30: "the roofs are
   * tilted into the sky"). the river city's: its walls stop at the eaves.
   */
  for (const b of s.buildings) if (b.roof === 'skillion' && b.roofHeight >= 6 && (b.height ?? 0) - b.roofHeight > 3) b.height = Math.round((b.height! - b.roofHeight) * 100) / 100
}
