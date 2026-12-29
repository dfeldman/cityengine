/**
 * SHORT LINKS THE RIDE NEEDS, between two OSM nodes a few metres apart that OSM leaves unjoined (tools/deck-conform.ts
 * takes them in as ground cycleways, graded like any path). Owner, 2026-12-11: the crossings into the Bois de Boulogne
 * matter ("lots of people want to cycle in nature").
 */
import type { AuthoredWay } from '../sf/bridges.ts'

const link = (name: string, a: number, b: number): AuthoredWay =>
  ({ name, kind: 'cycleway', layer: 0, ground: true, a: { node: a }, b: { node: b }, points: [] })

export const PARIS_RIDE_LINKS: AuthoredWay[] = [
  // Porte Dauphine: the paths over the Périphérique's cover end on the place's pavements, 5 m short of its cycleway
  // (east) and 8 m short of the Route de Suresnes (west)
  link('Porte Dauphine link east', 11520230360, 11520230290),
  link('Porte Dauphine link west', 9110994966, 27373209),
]
