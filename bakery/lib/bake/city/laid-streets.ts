/**
 * Keeps the streets as they are laid at this moment, without their heights: for the steps that place things beside them (furniture,
 * name-plates). Later passes may still change the streets themselves.
 *
 * Takes: kept.
 * Leaves: laidStreets.
 */
import type { Given, State } from './state.ts'

export function pass(s: State, _given: Given): void {
  s.laidStreets = s.kept.map(({ heights: _heights, ...e }) => ({ ...e, points: [...e.points] }))
}
