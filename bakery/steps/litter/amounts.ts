/** How much litter, how many tags and how many leaves there are, by district, month and kind of tree: the numbers of litter.json. */
/** a round zone: centre, radius (m), and its amounts (any left out keep what is under it) */
export interface LitterZone { lat: number; lon: number; name: string; r: number; litter?: number; tags?: number; leaves?: number }
export interface LitterPlace { litter: number; tags: number; leaves: number; zones: LitterZone[] }

/**
 * WHERE. Rough districts, not surveyed: tune by riding. Later zones win where they overlap, so the small dirty pockets come
 * after the big clean ones. At most LT_ZONES zones a city.
 */
export const LITTER_PLACES: Record<string, LitterPlace> = {
  'san-francisco': {
    litter: 0.6, tags: 0.6, leaves: 0.45,
    zones: [
      { name: 'Presidio and Sea Cliff', lat: 37.7890, lon: -122.4660, r: 1600, litter: 0.2, tags: 0.05 },
      { name: 'Pacific Heights', lat: 37.7925, lon: -122.4350, r: 900, litter: 0.25, tags: 0.1 },
      { name: 'Golden Gate Park', lat: 37.7694, lon: -122.4862, r: 1700, litter: 0.45, tags: 0.1, leaves: 1.2 },
      { name: 'SoMa', lat: 37.7765, lon: -122.4050, r: 700, litter: 1.2, tags: 1.5 },
      { name: 'Mission', lat: 37.7600, lon: -122.4190, r: 800, litter: 1.3, tags: 2.0 },
      { name: 'Haight', lat: 37.7700, lon: -122.4470, r: 350, litter: 1.0, tags: 1.3 },
      { name: 'Chinatown', lat: 37.7940, lon: -122.4070, r: 300, litter: 1.3, tags: 0.6 },
      { name: 'Tenderloin', lat: 37.7840, lon: -122.4140, r: 450, litter: 1.8, tags: 1.6 },
    ],
  },
  paris: {
    litter: 0.5, tags: 0.5, leaves: 1.0,
    zones: [
      { name: '7e and 16e', lat: 48.8580, lon: 2.2900, r: 1500, litter: 0.25, tags: 0.12 },
      { name: 'La Défense', lat: 48.8920, lon: 2.2380, r: 700, litter: 0.3, tags: 0.1 },
      { name: 'Louvre, Concorde, Opéra', lat: 48.8650, lon: 2.3300, r: 1100, litter: 0.22, tags: 0.06 },
      { name: 'Île de la Cité', lat: 48.8550, lon: 2.3470, r: 400, litter: 0.2, tags: 0.02 },
      { name: 'Châtelet–Les Halles', lat: 48.8620, lon: 2.3470, r: 300, litter: 1.2, tags: 1.0 },
      { name: 'Pigalle', lat: 48.8820, lon: 2.3370, r: 350, litter: 1.3, tags: 1.4 },
      { name: 'Gare du Nord and Barbès', lat: 48.8820, lon: 2.3520, r: 600, litter: 1.7, tags: 1.8 },
      { name: 'Canal Saint-Martin', lat: 48.8710, lon: 2.3640, r: 500, litter: 1.2, tags: 2.0 },
    ],
  },
}
/** a city without its own */
export const DEFAULT_PLACE: LitterPlace = { litter: 0.5, tags: 0.4, leaves: 0.6, zones: [] }

/** leaves through the year, January to December (northern hemisphere) */
export const season = [0.45, 0.35, 0.2, 0.15, 0.12, 0.12, 0.15, 0.2, 0.45, 0.8, 1.0, 0.85]

export const LM = {
  /** texels a side, and the metres they cover (so 0.875 m a texel) */
  cells: 128, size: 112,
  /** rebuild once the eye is this far (m) from the last build's centre */
  move: 14,
  /** leaves fall out to reach × the crown's radius, all of it inside core × that */
  reach: 1.35, core: 0.45,
  /** the prevailing wind carries the fall this far downwind, as a share of the radius (x, z) */
  wind: [0.22, 0.12] as [number, number],
  /** the fall stored as white (overlapping crowns add up to it) */
  full: 2,
}

/** how much each form drops, a deciduous street tree 1 (palms almost nothing; evergreens a little all year) */
export const FALL: Record<string, number> = {
  plane: 1.1, deciduous: 1, oak: 0.9, flowering: 0.8, plum: 0.7, blossom: 0.7, pear: 0.7, columnar: 0.6, weeping: 0.6,
  eucalyptus: 0.5, '': 0.6, evergreen: 0.35, laurel: 0.3, ficus: 0.25, ficusGiant: 0.35, myrtle: 0.3, olive: 0.25,
  bottlebrush: 0.2, pine: 0.3, cypress: 0.2, canary: 0.06, fan: 0.04, queen: 0.05, spiky: 0.02, windmill: 0.03, treefern: 0.05,
}
