/**
 * The city, finished: runs the passes in the order of the recipe on one state, and hands over what they left.
 *
 * Two things here are worth explaining because they are not obvious.
 *
 * **Streets are split at every shared node**, not kept as whole OSM ways. A way is a mapper's convenience: it
 * runs through six junctions and changes name halfway. What steering needs is an edge between two junctions,
 * so that "the next junction" is a real question with a real answer. Splitting is how a pile of ways becomes
 * a network a rider can be navigated through.
 *
 * **The style comes from the tag layer plus the neighbourhood's mix.** streets-gl's `getBuildingParamsFromOSMTags`
 * reads what the mapper actually said — levels, height, material, roof shape — and `chooseStyle` decides the
 * rest from the city's own character. Baking it in rather than deciding at runtime means the same building is
 * the same every session, which is what makes two rides down the same street comparable.
 */
import type { CitySpec } from '../../../tools/cities.ts'
import { PASSES } from '../../lib/bake/city/passes.ts'
import { type Given, type Params, type State, startState } from '../../lib/bake/city/state.ts'
import { isNamedPlace } from '../../lib/bake/named-nodes.ts'
import type { Baked } from '../../lib/bake/parts.ts'
import { less } from './downloads.ts'

export async function bake(spec: CitySpec, order: string[], params: Params, fixes: Given['fixes']): Promise<Baked> {
  const s = startState() as unknown as State, given: Given = { spec, less, params, fixes }
  for (const name of order) await (await PASSES[name].load()).pass(s, given)
  return {
    pkg: s.pkg, ground: s.shipped, zones: s.zones, riverDrop: s.streetRegion.riverDrop ?? 0, datumRaw: s.datumRaw,
    namedNodes: s.nodes.filter(isNamedPlace),
  }
}
