/** Single places that need a word of their own: heights, courts, water, cobbles, mistakes of the survey. To become data files of their cities (plans/bake-refactor/SPLIT.md). */

/**
 * Heights (m) for untagged buildings whose neighbour guess is badly wrong, by OSM way id. Read off aerials.
 * The Boulogne tennis club by the A13 (48.8479, 2.2297, owner 2026-11-04): two low sheds guessed at 28 m.
 */
export const HEIGHT_FIXES: Record<number, number> = {
  72055805: 6, // the long white hall along the courts' east end
  72056047: 4.5, // the grey shed at the loop's east end
}

/** Pitches whose courts are red clay though OSM gives no surface: the same club's bank of four. */
export const CLAY_PITCHES = new Set<number>([24732817,
  // Centre sportif Henry de Montherlant (16e, owner 2026-12-11): red courts in the aerial, OSM says asphalt
  233359197, 233359198, 233359199, 233359200, 233359201, 233359202, 233359203])

/** Street classes whose `paving_stones` is Paris pavés (bake's edge surface): every carriageway and pedestrian street, not footways or paths. */
// Streets the owner named as cobbled, by city: the Montmartre hill round Sacré-Cœur (owner, 2026-12-07). Keyed by city id, so the
// same name elsewhere in Paris keeps its OSM surface.
/** natural=water ways a landmark draws itself, draped (Square Louise-Michel's basin: sacre-coeur-terraces.ts) */
export const LANDMARK_WATER = new Set<number>([570241111])
export const COBBLED_STREETS: Record<string, string[]> = {
  'montmartre-mini': ['Rue du Chevalier de la Barre', 'Rue de la Bonne'],
}

/**
 * Spots where the lidar took something with no big footprint for ground (a moored balloon, a marquee…): within `r` metres a bump
 * over the 48 m opening of the ground goes back to it, as at a big building (the "lidar's relief kept" pass).
 */
export const SURVEY_MISTAKES: { lat: number; lon: number; r: number; why: string }[] = [
  { lat: 48.841329, lon: 2.273955, r: 20, why: 'the Ballon de Paris on its pad, Parc André-Citroën (owner, 2026-11-18)' },
  // (the terre-plein is flat; the lidar read a 5 m pit on its north-west and a 1 m hump round the arch's feet off the vents and
  //  roofs of the visitor centre and the metro under it — owner, 2026-12-10. r to just inside the roundabout's inner kerb)
  { lat: 48.873792, lon: 2.295028, r: 58, why: "the Étoile's terre-plein round the Arc de Triomphe (owner, 2026-12-10)" },
  // (the MNT keeps the street end of an 8-storey block, way 162442156 (301 m², under the big-building pass's 800 m²), as ground 3–11 m over
  //  the kerb; the corridor maximum lifted Rue de Longchamp onto its foot in a 2 m hump — owner, 2026-12-11, longchamp-mini)
  { lat: 48.866640, lon: 2.279520, r: 22, why: 'an apartment block on Rue de Longchamp by Rue de la Pompe (owner, 2026-12-11)' },
]
