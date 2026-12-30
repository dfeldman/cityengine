// lmT10: long-tail SF builders (runtime/geo/landmarks/sf_lmt10*.hpp). Keys looped over a fit set by landmarks.ts; ODD10 keys skip fits with odd rings.
export const LT10_KEYS: string[] = [
  'clementinaScallopedTower', 'uberHqCorner', 'uberHqWing', 'clementinaCurvedTurret',
  's1_presidio_theatre_32650566', 's1_sutro_baths_32776564', 'pier7Promenade',
  'sfArmory', 'woolfHouse', 'roundHouseCafe',
  'msThirdStreetEsplanade', 'msFolsomMonumentalStair', 'veranda', 'mosconeBallroom',
  'childrensCreativityMuseum', 'leRoyKingCarousel', 'southOfMarketChildCare',
  'glassAtrium_1340831358', 'oraclePark', 'chaseCenter',
  'mira', 'oneOhOneSecond', 'oneOhOneSecondAtrium', 'hiltonFinancialDistrict', 'interContinentalSF', 'earthworkBattery', 'fifteenHundredMissionRebuilt',
]
export const ODD10 = new Set<string>(['s1_presidio_theatre_32650566'])
