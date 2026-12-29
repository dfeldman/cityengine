/**
 * Gives bridges the height of their decks, and ramps up to them; lays foot decks and walkways of the business district at their
 * measured heights. Changes the heights of the streets.
 *
 * Takes: streetRegion, kept, buried, waterBodies, rails, groundAt, layerCaps.
 * Leaves: preBridge, decks.
 */
import { bridgeHeights } from '../../../../tools/bridges.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { params } = given
  s.preBridge = new Map(s.kept.map((e) => [e.id, e.heights ? [...e.heights] : undefined]))
  s.decks = bridgeHeights(s.kept.filter((e) => !e.authored), { water: s.waterBodies, ground: s.groundAt, buried: s.buried, layerCaps: s.layerCaps,
    straight: new Set(s.kept.filter((e) => e.bridge && (s.streetRegion.straightDecks ?? []).includes(e.name ?? '')).map((e) => e.id)),
    liftAbutments: params['raised-approaches'],
    // (not in the river city, whose tracks are all on viaducts, in cuttings or in tunnels: there the bridge stays at grade and the
    //  rail goes down — owner, 2026-10-30; the list of bugs "Sunken rails")
    rails: !params['bridges-clear-rails'] ? [] : s.rails.filter((r) => !r.bridge && !r.heights && r.kind !== 'tram').map((r) => ({ points: r.points, layer: r.layer })) })
  // the ways lifted onto a deck are ramps: said outright, for the renderer (city/package.ts isRaised)
  for (const e of s.kept) if (s.decks.raised.has(e.id) && !e.bridge) e.ramp = true
}
