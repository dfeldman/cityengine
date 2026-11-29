/**
 * GTB music score data: the JM & Zoé love theme as note arrays, chord tables, and which mission plays which cue.
 * Pure data, no audio imports. The engine hooks MISSION_SCORE (see GtbAudio.score in ../audio.ts).
 */
export type Cue = 'love' | 'heist' | 'heartbreak' | 'chase' | 'finale' | 'zoe'

/** [midi, startBeat, durBeats]; 3/4, 8 bars = 24 beats, G major */
export type Note = [number, number, number]

export const LOVE_MELODY: Note[] = [
  [74, 0, 2], [71, 2, 1],                       // 1 G   : D5 . B4
  [67, 3, 2], [71, 5, 1],                       // 2 G   : G4 . B4
  [72, 6, 2], [76, 8, 1],                       // 3 C   : C5 . E5
  [74, 9, 1.5], [72, 10.5, 0.5], [71, 11, 1],   // 4 G   : D5 C5 B4
  [69, 12, 2], [72, 14, 1],                     // 5 Am/Dm: A4 . C5
  [74, 15, 1.5], [72, 16.5, 0.5], [69, 17, 1],  // 6 D7  : D5 C5 A4
  [71, 18, 1.5], [74, 19.5, 0.5], [79, 20, 1],  // 7 G   : B4 D5 G5 (peak)
  [78, 21, 2], [74, 23, 1],                     // 8 D   : F#5 . D5 (half cadence, loops)
]

export interface Chord { root: number; notes: number[] }
const C = (root: number, ...notes: number[]): Chord => ({ root, notes })
export const LOVE_CHORDS_MAJOR: Chord[] = [C(43, 55, 59, 62), C(43, 55, 59, 62), C(48, 55, 60, 64), C(43, 55, 59, 62), C(45, 57, 60, 64), C(50, 54, 57, 60), C(43, 55, 59, 62), C(50, 57, 62, 66)]
export const LOVE_CHORDS_MINOR: Chord[] = [C(43, 55, 58, 62), C(43, 55, 58, 62), C(48, 55, 60, 63), C(43, 55, 58, 62), C(50, 57, 62, 65), C(50, 54, 57, 60), C(43, 55, 58, 62), C(50, 57, 62, 66)]
/** parallel-minor flattening of the melody: B -> Bb, E -> Eb */
export const flatten = (m: number): number => { const pc = m % 12; return pc === 11 || pc === 4 ? m - 1 : m }

/** heist pizzicato line, 32 eighths (4 bars of 4/4), 0 = rest */
export const HEIST_LINE = [
  50, 0, 57, 0, 53, 0, 57, 0, 50, 0, 56, 0, 53, 0, 56, 0,
  49, 0, 56, 0, 52, 0, 56, 0, 50, 57, 53, 57, 51, 0, 0, 0,
]
/** chase bass roots per bar and octave-jump pattern per 8th */
export const CHASE_ROOTS = [40, 40, 43, 38]
export const CHASE_JUMP = [0, 0, 12, 0, 0, 12, 7, 0]

export const WANTED_CUE: Cue = 'chase'

/** start: on accepting/starting the mission; pass: when passed (null = silence the score; undefined = leave as is) */
export const MISSION_SCORE: Record<string, { start?: Cue | null; pass?: Cue | null }> = {
  story3: { start: 'heist', pass: null },
  story5: { start: 'love', pass: null },
  story6: { start: 'zoe', pass: null },
  story7: { start: 'chase', pass: null },
  story8: { start: 'heist', pass: 'heartbreak' },
  story9: { start: 'zoe', pass: null },
  story10: { start: 'finale', pass: 'finale' },
  'side2-couture': { start: 'zoe', pass: null },
  'side-delivery-rush': { start: 'zoe', pass: null },
  'side2-last-climb': { start: 'love', pass: null },
  'side2-accordion': { start: 'love', pass: null },
}

/**
 * The hour a mission plays at (world.setTimeOfDay, src/gtb/mood.ts): applied at mission start, the load-time hour back
 * at its end (pass, fail or abort). Zoé's dates are `date:<id>` (content/hangouts.ts sets them when the date is picked).
 */
export const MISSION_MOOD: Record<string, 'dawn' | 'day' | 'dusk' | 'night'> = {
  story5: 'dusk',          // the night ride along the quays
  story8: 'night',         // the heist
  story9: 'dusk',
  story10: 'dawn',         // the finale at sunrise
  'date:sunset': 'dusk',   // Sunset at Sacré-Cœur
  'date:picnic': 'night',  // Midnight Picnic
}
