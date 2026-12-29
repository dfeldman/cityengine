/**
 * Makes the railways, sorted by whether they run at grade or above, in a cutting, or under the ground.
 *
 * Takes: railways, proj.
 * Leaves: rails, sunkRails, buriedRails.
 */
import { haversine } from '../../../../src/city/geo.ts'
import { packPoints } from '../../../../src/city/package.ts'
import { parisRailRecord } from '../../../../tools/rail-levels.ts'
import type { Given, State } from './state.ts'

export function pass(s: State, given: Given): void {
  const { spec } = given
  // ---- the railways trains run on
  s.rails = []
  s.sunkRails = []
  // (the tracks in tunnels, not drawn: a street that dips over one near its mouth is on a deck the bare earth has not got: rail-levels.ts `spanOverRailways`)
  s.buriedRails = []
  for (const w of s.railways) {
    if (!w.geometry || w.geometry.length < 2) continue
    // A tunnel is a railway you cannot see, and a train on one drives straight through the buildings above
    // it. OSM tags Paris full of these; `layer` below zero catches the rest.
    // (Paris: which of those are really under something is `railFate`'s and the ground's: tools/rail-levels.ts)
    if (spec.region === 'paris') {
      const got = parisRailRecord(w.tags, w.id, packPoints(w.geometry.map((g) => s.proj.toLocal(g))))
      if (got.rail) (got.fate === 'sunk' ? s.sunkRails : s.rails).push(got.rail)
      else if (got.buried) s.buriedRails.push({ points: packPoints(w.geometry.map((g) => s.proj.toLocal(g))) })
      continue
    }
    if ((w.tags.tunnel && w.tags.tunnel !== 'no') || w.tags.covered === 'yes' || parseInt(w.tags.layer ?? '0', 10) < 0) {
      if (w.tags.railway === 'rail') s.buriedRails.push({ points: packPoints(w.geometry.map((g) => s.proj.toLocal(g))) })
      continue
    }
    /*
     * …and a railway OSM puts below the street some other way: `level` below zero, or `cutting=yes`, with no layer to
     * say otherwise. The RER C along the Quai André-Citroën is mapped so (level=-1, cutting=yes, no layer), and drawn at
     * the surface it ran at grade across the port roads — when, as the owner says (2026-10-30), "Paris has essentially
     * no at-grade rail crossings, so when one appears … it is because the levels are coded incorrectly in OSM".
     * Set aside until the ground is known: where the ground really has the cutting, the track lies in it (below).
     */
    const sunk = !(parseInt(w.tags.layer ?? '', 10) >= 0) && (parseFloat(w.tags.level ?? '') < 0 || w.tags.cutting === 'yes')
    const pts = w.geometry.map((g) => s.proj.toLocal(g))
    let len = 0
    for (let k = 1; k < w.geometry.length; k++) len += haversine(w.geometry[k - 1], w.geometry[k])
    if (len < 30) continue
    const r = w.tags.railway
    const layer = parseInt(w.tags.layer ?? '', 10)
    ;(sunk ? s.sunkRails : s.rails).push({
      id: w.id, points: packPoints(pts),
      kind: r === 'tram' || r === 'light_rail' ? 'tram' : r === 'subway' ? 'subway' : 'rail',
      ...(r === 'tram' && w.tags.electrified === 'no' ? { cable: true as const } : {}),
      ...(r === 'light_rail' ? { light: true as const } : {}),
      // (the Montmartre funicular: one cabin a track shuttling up and down the butte, boarded like a cable car — its
      //  heights are the ground's, laid below once the ground is sampled)
      ...(r === 'funicular' ? { funicular: true as const } : {}),
      ...(w.tags.bridge && w.tags.bridge !== 'no' ? { bridge: true } : {}),
      ...(Number.isFinite(layer) && layer !== 0 ? { layer } : {}),
    })
  }
  console.log(`  ${s.rails.length} railways`)
}
