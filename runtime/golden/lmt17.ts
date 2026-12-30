// lmT17: SF long tail (sf/minor/**, sf/m..z leftovers). Rows: key -> builder; landmarks.ts supplies the fit set (runtime/geo/landmarks/sf_lmt17.hpp).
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
import { peacePagoda } from '../../src/render/landmarks/sf/peace-pagoda.ts'
import { loveBlocks, wheresTheBall } from '../../src/render/landmarks/sf/misfit-toys.ts'
import { parkTowerTransbay } from '../../src/render/landmarks/sf/park-tower.ts'
import { aquariumOfTheBay } from '../../src/render/landmarks/sf/waterfront-2.ts'
import { tiBuildingOne, tiHangar } from '../../src/render/landmarks/sf/treasure-island.ts'
import { seaLionFloats } from '../../src/render/landmarks/sf/sea-lions.ts'
import { theMargot } from '../../src/render/landmarks/sf/margot.ts'
import { metreon_135_fourth } from '../../src/render/landmarks/sf/metreon.ts'
import { pier27Plaza } from '../../src/render/landmarks/sf/pier27.ts'
import { saintIgnatiusChurch } from '../../src/render/landmarks/sf/st-ignatius.ts'
import { mission1390 } from '../../src/render/landmarks/sf/mission-tenth.ts'
import { musicConcourse } from '../../src/render/landmarks/sf/strawberry-hill.ts'
import { portsmouthSquareDeck, empressOfChina } from '../../src/render/landmarks/sf/portsmouth.ts'

export const LT17: Record<string, Function> = {
  admissionDayColumn, bolivarPedestal, volunteersPedestal, diSuveroSeaChange, eliassonSeeingSpheres, goetheSchillerPedestal, halleckPedestal,
  holocaustMemorial, dancingSpritesFountain, tartarugheFountain, pioneerMonumentPedestal, prayerbookCross, rickeyDoubleL, rickeyTwoOpenRectangles,
  serraBallast, doughboyRock, hearstFountain, pinkTriangleMemorial, sugimotoPointOfInfinity,
  peacePagoda, loveBlocks, wheresTheBall, parkTowerTransbay, aquariumOfTheBay, tiBuildingOne, tiHangar, seaLionFloats, theMargot, metreon_135_fourth,
  pier27Plaza, saintIgnatiusChurch, mission1390, musicConcourse, portsmouthSquareDeck, empressOfChina,
}
