/**
 * The passes of a city's bake, and what each takes from the state and leaves there (state.ts). Their order is no matter of this file:
 * it is the parameter `passes` of the step `city`, which a recipe changes with `pass-changes`:
 *
 *     {"after": "bridges", "add": ["my-pass"]}   puts passes in after another
 *     {"drop": ["trees"]}                        leaves passes out
 *     {"replace": "fringe", "with": ["other"]}   puts others in its place
 *
 * A new pass is a file beside this one with one function `pass`, and an entry here. `tests/split.ts` compares `takes` and `leaves`
 * with the code. The order is checked before anything runs: a pass must find all it takes. It cannot be checked that a list has
 * already been changed in the way a pass expects; that stands on top of each pass.
 */
import type { Pass, State } from './state.ts'

type Field = keyof State
type Entry = { load: () => Promise<{ pass: Pass }>; takes: Field[]; leaves: Field[] }
export type Change = { after: string; add: string[] } | { drop: string[] } | { replace: string; with: string[] }

export const PASSES: Record<string, Entry> = {
  osm: {
    load: () => import('./osm.ts'),
    takes: [],
    leaves: ['wholeBox', 'ways', 'nodes', 'relations', 'copyright', 'timestamp', 'campusWays', 'authored'],
  },
  'river-band': {
    load: () => import('./river-band.ts'),
    takes: ['ways'],
    leaves: ['proj', 'river', 'bandAt', 'bandAny', 'streetRegion'],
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
  'building-records': {
    load: () => import('./building-records.ts'),
    takes: ['relations', 'proj', 'outlines', 'parts', 'ownerOf'],
    leaves: ['reg', 'classify', 'recordOf', 'ringOfWay', 'withLevels', 'tallest', 'inferredCount', 'audit'],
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
    takes: ['ways', 'proj', 'buildings', 'inferredCount', 'areas'],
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
  survey: {
    load: () => import('./survey.ts'),
    takes: ['proj'],
    leaves: ['ext', 'elevation', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inFineGrid', 'heights', 'fine'],
  },
  lidar: {
    load: () => import('./lidar.ts'),
    takes: ['proj', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'heights', 'fine'],
    leaves: ['lidarPosts', 'structMask'],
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
    takes: ['bandAt', 'streetRegion', 'kept', 'fx0', 'fz0', 'fcols', 'frows', 'wetIndex', 'fineGround'],
    leaves: ['shelfPosts'],
  },
  'water-beds': {
    load: () => import('./water-beds.ts'),
    takes: ['areas', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inRing', 'lidarPosts', 'wetMask', 'fineWet', 'ground', 'fineGround'],
    leaves: ['shoreRaw'],
  },
  datum: {
    load: () => import('./datum.ts'),
    takes: ['ways', 'relations', 'proj', 'streetRegion', 'buildings', 'areas', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inFineGrid', 'ground', 'fineGround', 'shoreRaw'],
    leaves: ['datumRaw'],
  },
  'coarse-ground': {
    load: () => import('./coarse-ground.ts'),
    takes: ['proj', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inFineGrid', 'ground', 'fineGround', 'datumRaw', 'shoreRaw'],
    leaves: ['seaLevel', 'terrain', 'terrainFine'],
  },
  'fine-tiles': {
    load: () => import('./fine-tiles.ts'),
    takes: ['proj', 'rails', 'sunkRails', 'fx0', 'fz0', 'fcols', 'frows', 'shelfPosts'],
    leaves: ['zones', 'blockTiles', 'fineTiles'],
  },
  'quay-detail': {
    load: () => import('./quay-detail.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'boatWays', 'buildings', 'areas', 'fx0', 'fz0', 'fcols', 'frows', 'inRing', 'wetIndex', 'fineGround', 'datumRaw', 'blockTiles', 'fineTiles'],
    leaves: ['quayDetail', 'lowKeys', 'quayNodeKey', 'quayWallsOf'],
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
  bridgeheads: {
    load: () => import('./bridgeheads.ts'),
    takes: ['proj', 'bandAt', 'streetRegion', 'kept', 'lowKeys', 'quayNodeKey'],
    leaves: ['layerCaps', 'plateWays', 'plateEnds'],
  },
  overpasses: {
    load: () => import('./overpasses.ts'),
    takes: ['kept', 'groundFine'],
    leaves: [],
  },
  bridges: {
    load: () => import('./bridges.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'buried', 'waterBodies', 'rails', 'groundAt', 'layerCaps'],
    leaves: ['preBridge', 'decks'],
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
    takes: ['proj', 'river', 'bandAt', 'bandAny', 'streetRegion', 'kept', 'fx0', 'fz0', 'fcols', 'frows', 'fineGround', 'zones', 'groundFine', 'groundAt'],
    leaves: ['lidSlabsOut'],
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
    takes: ['proj', 'streetRegion', 'kept', 'buildings', 'rails', 'sunkRails', 'buriedRails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'groundFine', 'groundAt', 'decks'],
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
    takes: ['ways', 'nodes', 'proj', 'streetRegion', 'reg', 'kept', 'roundabouts', 'areas', 'waterBodies'],
    leaves: ['furniture', 'trees'],
  },
  'surface-ways': {
    load: () => import('./surface-ways.ts'),
    takes: ['bandAny', 'kept', 'underground', 'rails', 'shipped'],
    leaves: [],
  },
  start: {
    load: () => import('./start.ts'),
    takes: ['proj', 'streetRegion', 'kept'],
    leaves: ['start'],
  },
  'buildings-finished': {
    load: () => import('./buildings-finished.ts'),
    takes: ['proj', 'kept', 'recordOf', 'buildings', 'audit', 'raisedOutlines'],
    leaves: [],
  },
  'deck-zones': {
    load: () => import('./deck-zones.ts'),
    takes: ['proj', 'streetRegion', 'kept', 'rails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'datumRaw', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped'],
    leaves: ['deckZones'],
  },
  multilevel: {
    load: () => import('./multilevel.ts'),
    takes: ['proj', 'river', 'kept', 'boatWays', 'areas', 'rails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'datumRaw', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'lidSlabsOut'],
    leaves: ['stepSkipRings', 'earlyRamps'],
  },
  'trench-walls': {
    load: () => import('./trench-walls.ts'),
    takes: ['kept', 'buildings', 'groundAt', 'layerCaps', 'lidSlabsOut'],
    leaves: [],
  },
  package: {
    load: () => import('./package.ts'),
    takes: ['copyright', 'timestamp', 'proj', 'ext', 'kept', 'roundabouts', 'start', 'boatWays', 'buildings', 'areas', 'islands', 'sportsCourts', 'rails', 'elevation', 'datumRaw', 'seaLevel', 'terrain', 'shipped', 'quayWallsOf', 'lidSlabsOut', 'stepSkipRings', 'deckZones', 'landmarks', 'fringe', 'furniture', 'trees'],
    leaves: ['pkg'],
  },
  walls: {
    load: () => import('./walls.ts'),
    takes: ['proj', 'areas', 'pkg'],
    leaves: [],
  },
  gardens: {
    load: () => import('./gardens.ts'),
    takes: ['proj', 'pkg'],
    leaves: ['gardenRows', 'gardenClears'],
  },
  'bridge-outlines': {
    load: () => import('./bridge-outlines.ts'),
    takes: ['proj', 'groundFine', 'lidSlabsOut', 'pkg'],
    leaves: [],
  },
  trees: {
    load: () => import('./trees.ts'),
    takes: ['proj', 'zones', 'gardenRows', 'gardenClears', 'pkg'],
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

/** the order with a recipe's changes, one after another; a change that does not fit is an error */
export function changed(order: string[], changes: Change[]): string[] {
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
  const left = new Map<Field, string>(), wrong: string[] = []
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
