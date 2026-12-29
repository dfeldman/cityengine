/**
 * The passes of a city's bake, and what each takes from the state and leaves there (state.ts). Their order is no matter of this file:
 * it is the parameter `passes` of the step `city`, which a recipe changes with `pass-changes`, a list of changes under each name:
 *
 *     {"after": "bridges", "add": ["my-pass"]}   puts passes in after another
 *     {"drop": ["trees"]}                        leaves passes out
 *     {"replace": "fringe", "with": ["other"]}   puts others in its place
 *
 * The lists are applied in the order of their names, so a city writes "1-city" and a small map of it adds "2-map": recipes merge by
 * name, and the small map keeps all its city has. A child that writes "1-city" itself puts its own list in place of the city's.
 *
 * No pass asks which city it is in. What only some cities need is a pass of its own that a recipe adds, a parameter (step.json), or
 * data (port/data/cities/<city>/fixes). What such a pass fills is there from the start, empty (`startState`), and counts as taken.
 * In the comments "the river city" and "the bay city" are the two in which the rules were learnt.
 *
 * A new pass is a file beside this one with one function `pass`, and an entry here. `tests/split.ts` compares `takes` and `leaves`
 * with the code. The order is checked before anything runs: a pass must find all it takes. It cannot be checked that a list has
 * already been changed in the way a pass expects; that stands on top of each pass.
 */
import { type Pass, type State, startState } from './state.ts'

type Field = keyof State
type Entry = { load: () => Promise<{ pass: Pass }>; takes: Field[]; leaves: Field[] }
export type Change = { after: string; add: string[] } | { drop: string[] } | { replace: string; with: string[] }

export const PASSES: Record<string, Entry> = {
  osm: {
    load: () => import('./osm.ts'),
    takes: [],
    leaves: ['wholeBox', 'ways', 'nodes', 'relations', 'copyright', 'timestamp', 'campusWays', 'authored'],
  },
  place: {
    load: () => import('./place.ts'),
    takes: [],
    leaves: ['proj', 'streetRegion', 'layerCaps'],
  },
  'river-band': {
    load: () => import('./river-band.ts'),
    takes: ['ways', 'proj', 'river', 'bandAt', 'bandAny', 'streetRegion'],
    leaves: [],
  },
  ways: {
    load: () => import('./ways.ts'),
    takes: ['ways', 'proj', 'streetRegion'],
    leaves: ['streets', 'railways', 'roundabouts'],
  },
  'building-outlines': {
    load: () => import('./building-outlines.ts'),
    takes: ['ways', 'relations', 'proj'],
    leaves: ['shipModels', 'boatWays', 'isPart', 'outlines', 'parts', 'superseded', 'ownerOf', 'relOwnerOf', 'raiseTo', 'capTo', 'buildingWays'],
  },
  streets: {
    load: () => import('./streets.ts'),
    takes: ['authored', 'streets', 'proj', 'streetRegion'],
    leaves: ['edges', 'kept'],
  },
  'records-from-property-roll': {
    load: () => import('./records-from-property-roll.ts'),
    takes: ['recordOf'],
    leaves: [],
  },
  'records-from-survey': {
    load: () => import('./records-from-survey.ts'),
    takes: ['recordOf'],
    leaves: [],
  },
  'building-records': {
    load: () => import('./building-records.ts'),
    takes: ['relations', 'proj', 'outlines', 'parts', 'ownerOf', 'recordOf'],
    leaves: ['reg', 'classify', 'ringOfWay', 'withLevels', 'tallest', 'inferredCount', 'audit'],
  },
  buildings: {
    load: () => import('./buildings.ts'),
    takes: ['campusWays', 'proj', 'shipModels', 'isPart', 'outlines', 'superseded', 'ownerOf', 'relOwnerOf', 'raiseTo', 'capTo', 'buildingWays', 'classify', 'recordOf', 'ringOfWay', 'withLevels', 'tallest', 'inferredCount', 'audit'],
    leaves: ['buildings', 'raisedOutlines', 'named'],
  },
  'street-widths': {
    load: () => import('./street-widths.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'buildings'],
    leaves: [],
  },
  'parking-lanes-from-kerb': {
    load: () => import('./parking-lanes-from-kerb.ts'),
    takes: ['kept', 'buildings'],
    leaves: [],
  },
  'main-road-widths': {
    load: () => import('./main-road-widths.ts'),
    takes: ['streetRegion', 'kept', 'buildings'],
    leaves: [],
  },
  areas: {
    load: () => import('./areas.ts'),
    takes: ['wholeBox', 'ways', 'relations', 'proj', 'streetRegion'],
    leaves: ['areas', 'areaWays', 'areaRels', 'islands', 'buried'],
  },
  'sports-grounds': {
    load: () => import('./sports-grounds.ts'),
    takes: ['proj', 'streetRegion', 'areaWays'],
    leaves: ['sportsCourts'],
  },
  'sea-and-squares': {
    load: () => import('./sea-and-squares.ts'),
    takes: ['wholeBox', 'ways', 'proj', 'streetRegion', 'edges', 'areas'],
    leaves: [],
  },
  relations: {
    load: () => import('./relations.ts'),
    takes: ['proj', 'superseded', 'classify', 'recordOf', 'withLevels', 'buildings', 'inferredCount', 'named', 'areas', 'areaRels'],
    leaves: [],
  },
  'buildings-checked': {
    load: () => import('./buildings-checked.ts'),
    takes: ['buildings', 'inferredCount', 'areas'],
    leaves: [],
  },
  'buildings-from-footprints': {
    load: () => import('./buildings-from-footprints.ts'),
    takes: ['ways', 'proj', 'classify', 'buildings'],
    leaves: [],
  },
  'lean-to-roofs': {
    load: () => import('./lean-to-roofs.ts'),
    takes: ['buildings'],
    leaves: [],
  },
  passages: {
    load: () => import('./passages.ts'),
    takes: ['kept', 'buildings'],
    leaves: [],
  },
  rails: {
    load: () => import('./rails.ts'),
    takes: ['railways', 'proj'],
    leaves: ['rails', 'sunkRails', 'buriedRails'],
  },
  'rails-any-level': {
    load: () => import('./rails-any-level.ts'),
    takes: ['railways', 'proj'],
    leaves: ['rails', 'sunkRails', 'buriedRails'],
  },
  survey: {
    load: () => import('./survey.ts'),
    takes: ['proj'],
    leaves: ['ext', 'elevation', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inFineGrid', 'heights', 'fine'],
  },
  lidar: {
    load: () => import('./lidar.ts'),
    takes: ['proj', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'heights', 'fine', 'lidarPosts'],
    leaves: [],
  },
  'bare-earth': {
    load: () => import('./bare-earth.ts'),
    takes: ['areas', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'heights', 'fine'],
    leaves: ['inRing', 'wetMask', 'wetIndex', 'fineWet', 'ground', 'fineGround'],
  },
  relief: {
    load: () => import('./relief.ts'),
    takes: ['proj', 'kept', 'buildings', 'fx0', 'fz0', 'fcols', 'frows', 'inRing', 'fine', 'lidarPosts', 'structMask', 'fineWet', 'fineGround'],
    leaves: [],
  },
  'hand-levels': {
    load: () => import('./hand-levels.ts'),
    takes: ['proj', 'streetRegion', 'fx0', 'fz0', 'fcols', 'frows', 'inRing', 'fineWet', 'fineGround'],
    leaves: [],
  },
  'lower-quays': {
    load: () => import('./lower-quays.ts'),
    takes: ['bandAt', 'streetRegion', 'kept', 'fx0', 'fz0', 'fcols', 'frows', 'wetIndex', 'fineGround', 'shelfPosts'],
    leaves: [],
  },
  'water-beds': {
    load: () => import('./water-beds.ts'),
    takes: ['areas', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inRing', 'lidarPosts', 'wetMask', 'fineWet', 'ground', 'fineGround'],
    leaves: ['shoreRaw'],
  },
  datum: {
    load: () => import('./datum.ts'),
    takes: ['fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround'],
    leaves: ['datumRaw'],
  },
  'raised-slabs': {
    load: () => import('./raised-slabs.ts'),
    takes: ['proj', 'streetRegion', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'datumRaw'],
    leaves: [],
  },
  'sea-bed': {
    load: () => import('./sea-bed.ts'),
    takes: ['ways', 'relations', 'proj', 'buildings', 'areas', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inFineGrid', 'ground', 'fineGround', 'datumRaw', 'shoreRaw'],
    leaves: [],
  },
  'coarse-ground': {
    load: () => import('./coarse-ground.ts'),
    takes: ['proj', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inFineGrid', 'ground', 'fineGround', 'datumRaw', 'shoreRaw'],
    leaves: ['seaLevel', 'terrain', 'terrainFine'],
  },
  'fine-tiles': {
    load: () => import('./fine-tiles.ts'),
    takes: ['proj', 'fx0', 'fz0', 'fcols', 'frows'],
    leaves: ['zones', 'blockTiles', 'fineTiles'],
  },
  'fine-ground-at-rails': {
    load: () => import('./fine-ground-at-rails.ts'),
    takes: ['rails', 'sunkRails', 'shelfPosts', 'blockTiles', 'fineTiles'],
    leaves: [],
  },
  'quay-detail': {
    load: () => import('./quay-detail.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'boatWays', 'buildings', 'areas', 'fx0', 'fz0', 'fcols', 'frows', 'inRing', 'wetIndex', 'fineGround', 'datumRaw', 'blockTiles', 'fineTiles', 'quayDetail', 'lowKeys', 'quayNodeKey', 'quayWallsOf'],
    leaves: [],
  },
  'bridge-ends': {
    load: () => import('./bridge-ends.ts'),
    takes: ['streetRegion', 'kept', 'areas', 'fx0', 'fz0', 'fcols', 'frows', 'wetIndex', 'fineGround', 'datumRaw', 'blockTiles', 'fineTiles'],
    leaves: [],
  },
  'ground-model': {
    load: () => import('./ground-model.ts'),
    takes: ['rails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'terrain', 'terrainFine', 'zones', 'blockTiles', 'fineTiles', 'quayDetail'],
    leaves: ['shipped', 'groundFine'],
  },
  'funiculars-straight': {
    load: () => import('./funiculars-straight.ts'),
    takes: ['rails', 'groundFine'],
    leaves: [],
  },
  'street-heights': {
    load: () => import('./street-heights.ts'),
    takes: ['kept', 'fx0', 'fz0', 'fcols', 'frows', 'structMask', 'groundFine'],
    leaves: ['underground'],
  },
  junctions: {
    load: () => import('./junctions.ts'),
    takes: ['kept', 'underground'],
    leaves: [],
  },
  'water-levels': {
    load: () => import('./water-levels.ts'),
    takes: ['streetRegion', 'areas', 'tx0', 'tz0', 'cols', 'rows', 'ground', 'datumRaw', 'seaLevel'],
    leaves: ['wetAreas', 'waterBodies', 'groundAt'],
  },
  covers: {
    load: () => import('./covers.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'areas', 'inRing', 'zones'],
    leaves: [],
  },
  'cycle-lanes-into-bridges': {
    load: () => import('./cycle-lanes-into-bridges.ts'),
    takes: ['kept'],
    leaves: [],
  },
  bridgeheads: {
    load: () => import('./bridgeheads.ts'),
    takes: ['bandAt', 'kept', 'lowKeys', 'quayNodeKey', 'plateWays', 'plateEnds'],
    leaves: [],
  },
  overpasses: {
    load: () => import('./overpasses.ts'),
    takes: ['kept', 'groundFine'],
    leaves: [],
  },
  bridges: {
    load: () => import('./bridges.ts'),
    takes: ['streetRegion', 'kept', 'buried', 'waterBodies', 'rails', 'groundAt', 'layerCaps'],
    leaves: ['preBridge', 'decks'],
  },
  'foot-decks-from-survey': {
    load: () => import('./foot-decks-from-survey.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'groundAt', 'walkDatum'],
    leaves: [],
  },
  'listed-walkways': {
    load: () => import('./listed-walkways.ts'),
    takes: ['proj', 'kept', 'groundAt', 'walkDatum'],
    leaves: [],
  },
  'deck-ends': {
    load: () => import('./deck-ends.ts'),
    takes: ['kept', 'layerCaps'],
    leaves: [],
  },
  'stairs-at-deck-ends': {
    load: () => import('./stairs-at-deck-ends.ts'),
    takes: ['kept', 'layerCaps'],
    leaves: [],
  },
  'deck-clearance': {
    load: () => import('./deck-clearance.ts'),
    takes: ['bandAt', 'bandAny', 'kept', 'lowKeys', 'quayNodeKey', 'plateWays', 'plateEnds'],
    leaves: [],
  },
  'sea-walks': {
    load: () => import('./sea-walks.ts'),
    takes: ['ways', 'relations', 'proj', 'kept', 'wetAreas', 'seaLevel', 'groundAt'],
    leaves: [],
  },
  tunnels: {
    load: () => import('./tunnels.ts'),
    takes: ['proj', 'bandAt', 'streetRegion', 'kept', 'fx0', 'fz0', 'fcols', 'frows', 'fineGround', 'zones', 'groundAt'],
    leaves: ['lidSlabsOut'],
  },
  'lids-over-underpasses': {
    load: () => import('./lids-over-underpasses.ts'),
    takes: ['proj', 'river', 'bandAt', 'bandAny', 'streetRegion', 'kept', 'groundFine', 'lidSlabsOut'],
    leaves: [],
  },
  'sunk-tunnel-mouths': {
    load: () => import('./sunk-tunnel-mouths.ts'),
    takes: ['proj', 'bandAt', 'streetRegion', 'kept'],
    leaves: [],
  },
  'bridge-models': {
    load: () => import('./bridge-models.ts'),
    takes: ['bandAny', 'kept', 'groundAt'],
    leaves: [],
  },
  cuts: {
    load: () => import('./cuts.ts'),
    takes: ['kept', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'preBridge'],
    leaves: [],
  },
  'rail-levels': {
    load: () => import('./rail-levels.ts'),
    takes: ['rails', 'sunkRails', 'groundFine', 'groundAt', 'decks'],
    leaves: [],
  },
  'rail-levels-by-ground': {
    load: () => import('./rail-levels-by-ground.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'buildings', 'rails', 'sunkRails', 'buriedRails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'groundFine', 'decks'],
    leaves: [],
  },
  'laid-walks': {
    load: () => import('./laid-walks.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'buildings', 'inRing', 'groundAt'],
    leaves: [],
  },
  'name-plates': {
    load: () => import('./name-plates.ts'),
    takes: ['kept', 'named'],
    leaves: ['landmarks'],
  },
  fringe: {
    load: () => import('./fringe.ts'),
    takes: ['proj', 'reg', 'ext', 'withLevels', 'buildings'],
    leaves: ['fringe'],
  },
  furniture: {
    load: () => import('./furniture.ts'),
    takes: ['ways', 'nodes', 'proj', 'reg', 'kept', 'roundabouts', 'areas', 'waterBodies'],
    leaves: ['furniture', 'trees'],
  },
  'surface-ways': {
    load: () => import('./surface-ways.ts'),
    takes: ['bandAny', 'kept', 'underground', 'shipped'],
    leaves: [],
  },
  'no-walks-on-tracks': {
    load: () => import('./no-walks-on-tracks.ts'),
    takes: ['kept', 'rails'],
    leaves: [],
  },
  start: {
    load: () => import('./start.ts'),
    takes: ['proj', 'streetRegion', 'kept'],
    leaves: ['start'],
  },
  'buildings-inside-others': {
    load: () => import('./buildings-inside-others.ts'),
    takes: ['buildings', 'audit'],
    leaves: [],
  },
  'public-buildings': {
    load: () => import('./public-buildings.ts'),
    takes: ['proj', 'recordOf', 'buildings'],
    leaves: [],
  },
  'floating-parts': {
    load: () => import('./floating-parts.ts'),
    takes: ['buildings', 'raisedOutlines'],
    leaves: [],
  },
  arcades: {
    load: () => import('./arcades.ts'),
    takes: ['kept', 'buildings'],
    leaves: [],
  },
  'deck-zones': {
    load: () => import('./deck-zones.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'rails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'datumRaw', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped'],
    leaves: ['deckZones'],
  },
  multilevel: {
    load: () => import('./multilevel.ts'),
    takes: ['proj', 'river', 'kept', 'boatWays', 'areas', 'rails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'datumRaw', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'lidSlabsOut', 'stepSkipRings', 'earlyRamps'],
    leaves: [],
  },
  'trench-walls': {
    load: () => import('./trench-walls.ts'),
    takes: ['kept', 'lidSlabsOut'],
    leaves: [],
  },
  'buildings-under-decks': {
    load: () => import('./buildings-under-decks.ts'),
    takes: ['kept', 'buildings', 'groundAt', 'layerCaps'],
    leaves: [],
  },
  package: {
    load: () => import('./package.ts'),
    takes: ['copyright', 'timestamp', 'proj', 'ext', 'kept', 'roundabouts', 'start', 'boatWays', 'buildings', 'areas', 'islands', 'sportsCourts', 'rails', 'elevation', 'datumRaw', 'seaLevel', 'terrain', 'shipped', 'quayWallsOf', 'lidSlabsOut', 'stepSkipRings', 'deckZones', 'landmarks', 'fringe', 'furniture', 'trees'],
    leaves: ['pkg'],
  },
  walls: {
    load: () => import('./walls.ts'),
    takes: ['proj', 'pkg'],
    leaves: [],
  },
  'park-railings': {
    load: () => import('./park-railings.ts'),
    takes: ['proj', 'areas', 'pkg'],
    leaves: [],
  },
  gardens: {
    load: () => import('./gardens.ts'),
    takes: ['proj', 'gardenRows', 'gardenClears', 'pkg'],
    leaves: [],
  },
  'bridge-outlines': {
    load: () => import('./bridge-outlines.ts'),
    takes: ['proj', 'lidSlabsOut', 'pkg'],
    leaves: [],
  },
  'bridges-cleared': {
    load: () => import('./bridges-cleared.ts'),
    takes: ['groundFine', 'pkg'],
    leaves: [],
  },
  'street-trees-from-register': {
    load: () => import('./street-trees-from-register.ts'),
    takes: ['proj', 'streetTrees'],
    leaves: [],
  },
  trees: {
    load: () => import('./trees.ts'),
    takes: ['proj', 'zones', 'streetTrees', 'gardenRows', 'gardenClears', 'pkg'],
    leaves: [],
  },
  'last-edits': {
    load: () => import('./last-edits.ts'),
    takes: ['proj', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'earlyRamps', 'pkg'],
    leaves: [],
  },
}
/** what the finished city is made of (steps/city/bake.ts) */
export const RESULT: Field[] = ['nodes', 'streetRegion', 'datumRaw', 'zones', 'shipped', 'pkg']

const list = (v: unknown): v is string[] => Array.isArray(v) && v.every((x) => typeof x === 'string')

/** the order with a recipe's changes: the lists by their names, each change after the other; one that does not fit is an error */
export function changed(order: string[], lists: Record<string, Change[]>): string[] {
  const changes = Object.keys(lists).sort().flatMap((k) => lists[k])
  const out = [...order]
  const at = (name: string, c: Change): number => {
    const i = out.indexOf(name)
    if (i < 0) throw new Error(`pass-changes: ${JSON.stringify(c)}: there is no pass ${name} in the list`)
    return i
  }
  for (const c of changes) {
    const keys = Object.keys(c ?? {}).sort().join()
    if (keys === 'add,after' && 'after' in c && list(c.add)) out.splice(at(c.after, c) + 1, 0, ...c.add)
    else if (keys === 'replace,with' && 'replace' in c && list(c.with)) out.splice(at(c.replace, c), 1, ...c.with)
    else if (keys === 'drop' && 'drop' in c && list(c.drop)) for (const name of c.drop) out.splice(at(name, c), 1)
    else throw new Error(`pass-changes: ${JSON.stringify(c)} is none of after/add, drop, replace/with`)
  }
  return out
}

/** stops for an order that cannot work: an unknown pass, one named twice, one that takes what no pass before it left */
export function checkOrder(order: string[]): void {
  const left = new Map<Field, string>(Object.keys(startState()).map((f) => [f as Field, 'the start'])), wrong: string[] = []
  const later = (f: Field, i: number): string => {
    const by = order.slice(i).find((n) => PASSES[n]?.leaves.includes(f)) ?? Object.keys(PASSES).find((n) => PASSES[n].leaves.includes(f))
    return by ? ` (${by} leaves it)` : ''
  }
  const find = (who: string, takes: Field[], i: number): void => {
    for (const f of takes) if (!left.has(f)) wrong.push(`${who} takes ${f}, which no pass before it leaves${later(f, i)}`)
  }
  order.forEach((name, i) => {
    if (!Object.hasOwn(PASSES, name)) { wrong.push(`there is no pass ${name}`); return }
    if (order.indexOf(name) < i) { wrong.push(`${name} is named twice`); return }
    find(name, PASSES[name].takes, i)
    for (const f of PASSES[name].leaves) {
      if (left.has(f)) wrong.push(`${name} leaves ${f}, which ${left.get(f)} has left already`)
      left.set(f, name)
    }
  })
  find('the finished city', RESULT, order.length)
  if (wrong.length) throw new Error(`the passes of the city do not fit together:\n  ${wrong.join('\n  ')}`)
}
