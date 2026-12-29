/**
 * Modules of tools/ and src/ that have a city in their names, under names that say what they do. They ask nowhere which city it is.
 * The one file of the passes that knows such a name: it goes when these modules move here (the old bake still uses them there).
 */
export { bandDeckZones, type BandBridgeShape } from '../../../tools/seine-band.ts'
export { bedPosts, footWaysOnTracks, levelParisRails as levelRailsByGround, parisRailRecord as railRecord, railFineTiles, roofedBy, stationShells, straightDeck } from '../../../tools/rail-levels.ts'
export { apurIndex as planOfficeIndex, fetchApur as planOfficeRecords, fetchApurRings as planOfficeFootprints } from '../../../tools/paris-apur.ts'
export { fetchTopoFor as nationalMapRecords, topoIndex as nationalMapIndex } from '../../../tools/paris-bdtopo.ts'
export { ROOF_RGB, roofKind } from '../../../src/city/paris/materials.ts'
