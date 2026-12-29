/**
 * San Francisco's minor monuments and sculptures (docs/landmarks/SF_MINOR_MONUMENTS.md, 2026-12-12): one builder file per
 * work in this folder, each registered here with one import line and one line in SF_MINOR (keep both sorted by nothing:
 * append next to the others, never reorder). Manifest entries: public/landmarks/san-francisco/monuments-minor.json.
 */
import type { MeshBuilder } from '../../../buildings.ts'
import type { Fit } from '../../fit.ts'
// imports (one per builder)
import { serraBallast } from './serra-ballast.ts'
import { diSuveroSeaChange } from './di-suvero-sea-change.ts'
import { rickeyDoubleL, rickeyTwoOpenRectangles } from './rickey.ts'
import { sugimotoPointOfInfinity } from './sugimoto-point-of-infinity.ts'
import { eliassonSeeingSpheres } from './eliasson-seeing-spheres.ts'
import { pioneerMonumentPedestal } from './pioneer-monument.ts'
import { goetheSchillerPedestal } from './goethe-schiller.ts'
import { halleckPedestal } from './halleck.ts'
import { admissionDayColumn } from './admission-day.ts'
import { volunteersPedestal } from './california-volunteers.ts'
import { elCidPedestal, jeanneDarcPedestal } from './legion-equestrians.ts'
import { holocaustMemorial } from './holocaust-memorial.ts'
import { bolivarPedestal } from './bolivar.ts'
import { ussSanFranciscoMemorial, westCoastMemorial, amundsenStele, veteransMemorial, koreanWarMemorial, circleOfFriends, vigilanteBell, mexicoLibertyBell } from './sf-memorials.ts'
import { diSuveroPaxJerusalemme, stahlyFourSeasons, goldsworthyDrawnStone, goldsworthyWoodLine, hepworthPiercedMonolith, pepperIronColumns, zhanWangArtificialRock } from './sf-modern-pieces.ts'
import { tartarugheFountain, dancingSpritesFountain } from './huntington-park.ts'
import { burnsPedestal, emmetPedestal, mckinnonPedestal } from './ggp-pedestals.ts'
import { mcallisterPedestal, mariniPedestal, columbusPedestal, doughboyRock } from './sf-figure-pedestals.ts'
import { prayerbookCross } from './prayerbook-cross.ts'
import { hearstFountain, pinkTriangleMemorial } from './sf-gap-pieces.ts'

export const SF_MINOR: Record<string, (out: MeshBuilder, fit: Fit) => void> = {
  // builders (one per line)
  serraBallast,
  diSuveroSeaChange,
  rickeyDoubleL, rickeyTwoOpenRectangles,
  sugimotoPointOfInfinity,
  eliassonSeeingSpheres,
  pioneerMonumentPedestal,
  goetheSchillerPedestal,
  halleckPedestal,
  admissionDayColumn,
  volunteersPedestal,
  elCidPedestal, jeanneDarcPedestal,
  holocaustMemorial,
  bolivarPedestal,
  ussSanFranciscoMemorial, westCoastMemorial, amundsenStele, veteransMemorial, koreanWarMemorial, circleOfFriends, vigilanteBell, mexicoLibertyBell,
  diSuveroPaxJerusalemme, stahlyFourSeasons, goldsworthyDrawnStone, goldsworthyWoodLine, hepworthPiercedMonolith, pepperIronColumns, zhanWangArtificialRock,
  tartarugheFountain, dancingSpritesFountain,
  burnsPedestal, emmetPedestal, mckinnonPedestal,
  mcallisterPedestal, mariniPedestal, columbusPedestal, doughboyRock,
  prayerbookCross,
  hearstFountain, pinkTriangleMemorial,
}
