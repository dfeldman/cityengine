// lmT17: SF long tail (sf/minor/**, sf/m..z leftovers). Rows: key -> builder; landmarks.ts supplies the fit set (port/geo/landmarks/sf_lmt17.hpp).
import { admissionDayColumn } from '../../src/render/landmarks/sf/minor/admission-day.ts'
import { bolivarPedestal } from '../../src/render/landmarks/sf/minor/bolivar.ts'
import { volunteersPedestal } from '../../src/render/landmarks/sf/minor/california-volunteers.ts'
import { diSuveroSeaChange } from '../../src/render/landmarks/sf/minor/di-suvero-sea-change.ts'
import { eliassonSeeingSpheres } from '../../src/render/landmarks/sf/minor/eliasson-seeing-spheres.ts'
import { goetheSchillerPedestal } from '../../src/render/landmarks/sf/minor/goethe-schiller.ts'
import { halleckPedestal } from '../../src/render/landmarks/sf/minor/halleck.ts'
import { holocaustMemorial } from '../../src/render/landmarks/sf/minor/holocaust-memorial.ts'
import { dancingSpritesFountain, tartarugheFountain } from '../../src/render/landmarks/sf/minor/huntington-park.ts'
import { pioneerMonumentPedestal } from '../../src/render/landmarks/sf/minor/pioneer-monument.ts'
import { prayerbookCross } from '../../src/render/landmarks/sf/minor/prayerbook-cross.ts'
import { rickeyDoubleL, rickeyTwoOpenRectangles } from '../../src/render/landmarks/sf/minor/rickey.ts'
import { serraBallast } from '../../src/render/landmarks/sf/minor/serra-ballast.ts'
import { doughboyRock } from '../../src/render/landmarks/sf/minor/sf-figure-pedestals.ts'
import { hearstFountain, pinkTriangleMemorial } from '../../src/render/landmarks/sf/minor/sf-gap-pieces.ts'
import { sugimotoPointOfInfinity } from '../../src/render/landmarks/sf/minor/sugimoto-point-of-infinity.ts'

export const LT17: Record<string, Function> = {
  admissionDayColumn, bolivarPedestal, volunteersPedestal, diSuveroSeaChange, eliassonSeeingSpheres, goetheSchillerPedestal, halleckPedestal,
  holocaustMemorial, dancingSpritesFountain, tartarugheFountain, pioneerMonumentPedestal, prayerbookCross, rickeyDoubleL, rickeyTwoOpenRectangles,
  serraBallast, doughboyRock, hearstFountain, pinkTriangleMemorial, sugimotoPointOfInfinity,
}
