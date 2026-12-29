/**
 * Picks the buildings that matter most and puts their name on the wall to the street, or on a post. Sorts the named buildings by rank.
 *
 * Takes: kept, named.
 * Leaves: landmarks.
 */
import { frontageOf, totemPoint } from '../../../../src/city/landmark-place.ts'
import { landmarkKind, score } from '../../../../tools/landmark-rank.ts'
import { centroidOf } from '../rings.ts'
import type { Given, State } from '../city/state.ts'

/** How many landmark name plates a city gets: the cells in the plate texture (render/signs.ts). */
const LANDMARK_CAP = 256

export function pass(s: State, _given: Given): void {
  /*
   * ---- names on the buildings that matter: a plate on the street-facing wall, and for the top tier a
   * totem at the kerb. Ranked by tools/landmark-rank.ts, capped at LANDMARK_CAP (the plate texture's cells).
   * A building with no wall facing a street gets nothing — a plate on a courtyard wall helps nobody.
   */
  const surfaceEdges = s.kept.filter((e) => !e.tunnel && ((e.layer ?? 0) >= 0 || e.bridge))
  s.landmarks = []
  const seenName = new Set<string>()
  for (const n of s.named.sort((a, b) => score(b.tags) - score(a.tags))) {
    if (s.landmarks.length >= LANDMARK_CAP) break
    // a church mapped as three parts is one name, once
    if (seenName.has(n.tags.name)) continue
    const front = frontageOf(n.ring, surfaceEdges)
    if (!front) continue
    seenName.add(n.tags.name)
    const tier: 1 | 2 = score(n.tags) >= 5 || n.tags.wikidata ? 1 : 2
    const c = centroidOf(n.ring)
    const r2 = (v: number): number => Math.round(v * 100) / 100
    const totem = tier === 1 ? totemPoint(front, surfaceEdges) : null
    s.landmarks.push({
      id: n.id, name: n.tags.name, kind: landmarkKind(n.tags), tier, x: r2(c.x), z: r2(c.z),
      frontage: { x: r2(front.x), z: r2(front.z), nx: r2(front.nx), nz: r2(front.nz), len: r2(front.len) },
      ...(totem ? { totem: { x: r2(totem.x), z: r2(totem.z) } } : {}),
    })
  }
  console.log(`  landmarks named: ${s.landmarks.length} (${s.landmarks.filter((l) => l.tier === 1).length} tier 1, `
    + `${s.landmarks.filter((l) => l.totem).length} totems) of ${s.named.length} candidates`)
}
