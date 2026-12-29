/**
 * Reads the city's own register of its street trees, for the pass trees: they take the place of the mapped and the guessed ones.
 *
 * Takes: proj, streetTrees.
 */
import { detailBboxOf } from '../../../../tools/cities.ts'
import type { Given, State } from '../city/state.ts'

export async function pass(s: State, given: Given): Promise<void> {
  const { spec, less } = given
  // the city's own record of its street trees, where the region has one (SF: tools/sf-trees.ts), in place of the
  // mapped and the guessed ones
  s.streetTrees = await Promise.all([import('../../../../tools/sf-trees.ts'), import('../../../../src/city/sf/trees.ts')])
      .then(async ([t, f]) => f.sfPlantings(await t.fetchStreetTrees(detailBboxOf(spec)), (g) => s.proj.toLocal(g), () => true))
      .catch((e: unknown) => { less('sf-street-trees', e); console.warn(`  sf-trees: not fetched (${String(e).slice(0, 120)})`); return undefined })
}
