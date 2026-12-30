/**
 * The passes of the step `city`, and what each takes from the state and leaves there (state.ts). Their order is the parameter `passes`
 * of the step; how a recipe changes it, and what is checked, stands in ../passes.ts.
 */
import type { Kit, Passes } from '../passes.ts'

export const PASSES: Passes = {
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
    takes: ['lidRoadIds', 'lidDeckIds', 'proj', 'river', 'bandAt', 'bandAny', 'streetRegion', 'kept', 'groundFine', 'lidSlabsOut'],
    leaves: [],
  },
  'sunk-tunnel-mouths': {
    load: () => import('./sunk-tunnel-mouths.ts'),
    takes: ['proj', 'bandAt', 'streetRegion', 'kept'],
    leaves: [],
  },
  'short-underpasses': {
    load: () => import('./short-underpasses.ts'),
    takes: ['kept'],
    leaves: [],
    after: ['tunnels', 'lids-over-underpasses', 'sunk-tunnel-mouths'],
  },
  'false-links': {
    load: () => import('./false-links.ts'),
    takes: ['kept'],
    leaves: [],
    after: ['sunk-tunnel-mouths', 'short-underpasses'],
  },
  'bridge-models': {
    load: () => import('./bridge-models.ts'),
    takes: ['bandAny', 'kept', 'groundAt'],
    leaves: [],
  },
  cuts: {
    load: () => import('./cuts.ts'),
    takes: ['lidRoadIds', 'lidDeckIds', 'kept', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'preBridge'],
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
  'laid-streets': {
    load: () => import('./laid-streets.ts'),
    takes: ['kept'],
    leaves: ['laidStreets'],
  },
  fringe: {
    load: () => import('./fringe.ts'),
    takes: ['proj', 'reg', 'ext', 'withLevels', 'buildings'],
    leaves: ['fringe'],
  },
  'mapped-trees': {
    load: () => import('./mapped-trees.ts'),
    takes: ['nodes', 'proj', 'areas'],
    leaves: ['trees'],
  },
  'park-roads': {
    load: () => import('./park-roads.ts'),
    takes: ['reg', 'kept', 'areas'],
    leaves: [],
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
    takes: ['lidRoadIds', 'proj', 'streetRegion', 'kept', 'rails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'datumRaw', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped'],
    leaves: ['deckZones'],
  },
  multilevel: {
    load: () => import('./multilevel.ts'),
    takes: ['proj', 'river', 'kept', 'boatWays', 'areas', 'rails', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'datumRaw', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'lidSlabsOut', 'earlyRamps'],
    leaves: [],
  },
  'tunnel-room': {
    load: () => import('./tunnel-room.ts'),
    takes: ['kept', 'bandAt', 'streetRegion', 'proj', 'shipped'],
    leaves: [],
    after: ['tunnels', 'deck-zones', 'multilevel'],
  },
  'trench-walls': {
    load: () => import('./trench-walls.ts'),
    takes: ['lidRoadIds', 'kept', 'lidSlabsOut'],
    leaves: [],
  },
  'buildings-under-decks': {
    load: () => import('./buildings-under-decks.ts'),
    takes: ['kept', 'buildings', 'groundAt', 'layerCaps'],
    leaves: [],
  },
  package: {
    load: () => import('./package.ts'),
    takes: ['copyright', 'timestamp', 'proj', 'ext', 'kept', 'roundabouts', 'start', 'boatWays', 'buildings', 'areas', 'islands', 'rails', 'skylineGround', 'terrainCredit', 'datumRaw', 'seaLevel', 'terrain', 'shipped', 'quayWallsOf', 'deckZones', 'fringe'],
    leaves: ['quayWalls', 'pkg'],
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
  'last-edits': {
    load: () => import('./last-edits.ts'),
    takes: ['proj', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'ground', 'fineGround', 'terrain', 'terrainFine', 'blockTiles', 'fineTiles', 'quayDetail', 'shipped', 'earlyRamps', 'pkg'],
    leaves: [],
  },
}

/** given: the ground as measured (../ground-measured/files.ts); result: what the files are made of (steps/city/main.ts) */
export const KIT: Kit = {
  what: 'the finished city', passes: PASSES,
  given: ['ext', 'fineBox', 'tx0', 'tz0', 'cols', 'rows', 'fx0', 'fz0', 'fcols', 'frows', 'inFineGrid', 'heights', 'fine', 'lidarPosts', 'skylineGround', 'terrainCredit'],
  result: ['ways', 'nodes', 'areaWays', 'streetRegion', 'datumRaw', 'zones', 'shipped', 'named', 'waterBodies', 'laidStreets', 'trees', 'quayWalls', 'pkg'],
}
