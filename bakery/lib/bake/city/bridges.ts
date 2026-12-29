/**
 * Gives bridges the height of their decks, and ramps up to them; lays foot decks and walkways of the business district at their
 * measured heights. Changes the heights of the streets.
 *
 * Takes: proj, streetRegion, kept, buried, waterBodies, rails, groundAt, layerCaps.
 * Leaves: preBridge, decks.
 */
import { existsSync, readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { btSegs, fetchBdTopo, fillNoZ, segIndex } from '../../../../tools/bdtopo-zones.ts'
import { alignDeckEnds, bridgeHeights } from '../../../../tools/bridges.ts'
import { BT_FOOT_DECKS, WALKWAYS, applyWalkways, btFootDecks, btOffset, stairsAtDeckEnds } from '../../../../tools/defense-decks.ts'
import { ROOT } from '../root.ts'
import type { Given, State } from './state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  s.preBridge = new Map(s.kept.map((e) => [e.id, e.heights ? [...e.heights] : undefined]))
  s.decks = bridgeHeights(s.kept.filter((e) => !e.authored), { water: s.waterBodies, ground: s.groundAt, buried: s.buried, layerCaps: s.layerCaps,
    straight: new Set(s.kept.filter((e) => e.bridge && (s.streetRegion.straightDecks ?? []).includes(e.name ?? '')).map((e) => e.id)),
    liftAbutments: spec.region === 'paris',
    // (not in Paris, whose tracks are all on viaducts, in cuttings or in tunnels: there the bridge stays at grade and the
    //  rail goes down — owner, 2026-10-30; PARIS_BUGS.md "Sunken rails")
    rails: s.streetRegion.roadPaint === 'paris' ? [] : s.rails.filter((r) => !r.bridge && !r.heights && r.kind !== 'tram').map((r) => ({ points: r.points, layer: r.layer })) })
  // the ways lifted onto a deck are ramps: said outright, for the renderer (city/package.ts isRaised)
  for (const e of s.kept) if (s.decks.raised.has(e.id) && !e.bridge) e.ramp = true
  // La Défense's foot decks at BD TOPO's heights, replacing the one-storey cap where BD TOPO has them (tools/defense-decks.ts)
  /** NGF − package, measured in La Défense's zone by the BD TOPO pass; DEFENSE_DATUM when it did not run (docs/DEFENSE-WALKWAYS.md) */
  let walkDatum: number | undefined
  const DEFENSE_DATUM = 31.5
  if (spec.region === 'paris' && BT_FOOT_DECKS && s.layerCaps.length) {
    for (const c of s.streetRegion.footBridgeLayers ?? []) {
      const dLat = c.radius / 111200, dLon = c.radius / (111200 * Math.cos(c.lat * Math.PI / 180))
      const fs = await fetchBdTopo('troncon_de_route', c.lat - dLat, c.lon - dLon, c.lat + dLat, c.lon + dLon).catch((e) => less('bdtopo', e, []))
      if (!fs.length) { console.log(`  ${c.name}: no BD TOPO, decks left at the layer cap`); continue }
      fillNoZ(fs)
      const segs = segIndex(btSegs(fs, (lat, lon) => s.proj.toLocal({ lat, lon })))
      const cap = [{ ...s.proj.toLocal({ lat: c.lat, lon: c.lon }), radius: c.radius }]
      const zone = s.kept.filter((e) => !e.authored)
      const off = btOffset(zone, segs, cap)
      if (off === null) { console.log(`  ${c.name}: too few BD TOPO matches for an offset, decks left at the layer cap`); continue }
      walkDatum ??= off
      const ids = btFootDecks(zone, segs, cap, off, s.groundAt)
      console.log(`  ${c.name}: ${ids.length} foot decks at BD TOPO's heights (NGF − ${off.toFixed(2)})`)
    }
  }
  // La Défense's listed walkways (data/defense-walkways.json): bridges at the lidar's decks, before the ends are aligned and the ramps sloped
  if (spec.region === 'paris' && WALKWAYS && existsSync(resolve(ROOT, 'data/defense-walkways.json'))) {
    const list = JSON.parse(readFileSync(resolve(ROOT, 'data/defense-walkways.json'), 'utf8'))
    const ids = applyWalkways(s.kept.filter((e) => !e.authored), list, (lat, lon) => s.proj.toLocal({ lat, lon }), walkDatum ?? DEFENSE_DATUM, s.groundAt)
    console.log(`  ${ids.length} listed La Défense walkway ways laid at the lidar's decks (applyWalkways, NGF − ${(walkDatum ?? DEFENSE_DATUM).toFixed(2)})`)
  }
  for (const e of s.kept as (typeof s.kept[number] & { _way?: number })[]) delete e._way
  {
    const aligned = alignDeckEnds(s.kept.filter((e) => !e.authored), s.layerCaps)
    if (aligned.length) console.log(`  ${aligned.length} foot-bridge ends brought to one level where they meet (alignDeckEnds)`)
    if (spec.region === 'paris') {
      const st = stairsAtDeckEnds(s.kept.filter((e) => !e.authored), s.layerCaps)
      if (st.length) console.log(`  ${st.length} ways made or re-sloped as flights up to a deck far above them (stairsAtDeckEnds)`)
    }
  }
}
