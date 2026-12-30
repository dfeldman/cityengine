/**
 * The city, finished, but for what the steps after it put into it: runs the passes in the order of the recipe on one state, and writes
 * what they left in parts.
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
import { reader, write } from '../../lib/job.ts'
import { exactText } from '../../lib/bake/exact.ts'
import { KIT } from '../../lib/bake/city/passes.ts'
import { measuredOf } from '../../lib/bake/ground-measured/files.ts'
import { landmarkClaims } from '../../lib/bake/hand-files.ts'
import { isNamedPlace } from '../../lib/bake/named-nodes.ts'
import { partsOf } from '../../lib/bake/parts.ts'
import { run } from '../../lib/bake/run.ts'

const { place, given } = measuredOf(reader('ground'))
const s = await run(KIT, place, given)
const claimed = landmarkClaims(s.pkg.region ?? place.id), SPORTS = new Set(['pitch', 'playground', 'sports_centre', 'stadium'])
write('place.json', [exactText(place, 'place')])
for (const [file, content] of partsOf({
  pkg: s.pkg, ground: s.shipped, zones: s.zones, riverDrop: s.streetRegion.riverDrop ?? 0, datumRaw: s.datumRaw,
  handed: {
    namedNodes: s.nodes.filter(isNamedPlace), laidStreets: s.laidStreets, namedBuildings: s.named,
    sportsWays: s.areaWays.filter((w) => SPORTS.has(w.tags.leisure)), landmarkWays: s.ways.filter((w) => claimed.has(w.id)),
    waterRings: s.waterBodies.map(({ ring }) => ({ ring })), mappedTrees: s.trees, quayWallsFound: s.quayWalls,
  },
})) write(file, content)
write('archetypes.json', [JSON.stringify(s.audit)])
