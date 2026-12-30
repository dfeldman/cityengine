// lmT15: the Paris termini (paris/stations/**) and paris/minor/stations.ts (runtime/geo/landmarks/paris_lmt15.hpp).
// Rows: key -> [fn, fit set]. 'one': the builder ignores its fit (one fit is enough); 'nord': rings for gareDuNord; 'ground': frame fits
// with a sloping ground for the builders that read fit.grade / fit.groundAt. landmarks.ts turns the set names into fits.
import { gareDeBercy } from '../../src/render/landmarks/paris/stations/bercy.ts'
import { gareDuNord, gareDuNordShed } from '../../src/render/landmarks/paris/stations/gare-du-nord.ts'
import { gareDeLyon } from '../../src/render/landmarks/paris/stations/gare-de-lyon.ts'
import { gareDAusterlitz } from '../../src/render/landmarks/paris/stations/austerlitz.ts'
import { gareDeLest } from '../../src/render/landmarks/paris/stations/gare-de-lest.ts'
import { gareSaintLazare } from '../../src/render/landmarks/paris/stations/saint-lazare.ts'
import { gareMontparnasse } from '../../src/render/landmarks/paris/stations/montparnasse.ts'
import { nanterreUniversite, pontCardinet } from '../../src/render/landmarks/paris/minor/stations.ts'

export const LT15: Record<string, [Function, 'one' | 'nord' | 'ground']> = {
  gareDeBercy: [gareDeBercy, 'one'],
  gareDuNordShed: [gareDuNordShed, 'one'],
  gareDuNord: [gareDuNord, 'nord'],
  gareDeLyon: [gareDeLyon, 'one'],
  gareDAusterlitz: [gareDAusterlitz, 'one'],
  gareDeLest: [gareDeLest, 'one'],
  gareSaintLazare: [gareSaintLazare, 'one'],
  gareMontparnasse: [gareMontparnasse, 'one'],
  nanterreUniversite: [nanterreUniversite, 'ground'],
  pontCardinet: [pontCardinet, 'ground'],
}
