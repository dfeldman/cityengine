// lmT23: SF long tail (tea garden family, oddities, mission-bay, ...). Rows: key -> builder; landmarks.ts supplies the fit set (runtime/geo/landmarks/sf_lmt23.hpp).
import { teaGardenPagoda, teaGardenMainGate, teaGardenTempleGate, teaGardenSouthGate, teaGardenTeaHouse, teaGardenGiftShop, teaGardenGrounds } from '../../src/render/landmarks/sf/tea-garden.ts'
import { teaGardenLandscape } from '../../src/render/landmarks/sf/tea-garden-landscape.ts'
import { ODDITIES } from '../../src/render/landmarks/sf/oddities.ts'
import { ccaMain, ccaExpanded } from '../../src/render/landmarks/sf/mission-bay.ts'
import { mosconeHallHoward, yerbaBuenaIceRink } from '../../src/render/landmarks/sf/moscone-south.ts'
import { pier39Footbridge, wharfMarinaPier39, wharfMarinaWest, wharfLagoon } from '../../src/render/landmarks/sf/wharf-carnival.ts'

export const LT23: Record<string, Function> = {
  teaGardenPagoda, teaGardenMainGate, teaGardenTempleGate, teaGardenSouthGate, teaGardenTeaHouse, teaGardenGiftShop, teaGardenGrounds, teaGardenLandscape,
  octagonHouse_243512313: ODDITIES.octagonHouse_243512313, feusierOctagonHouse_256993234: ODDITIES.feusierOctagonHouse_256993234, cameraObscura_168942987: ODDITIES.cameraObscura_168942987,
  ccaMain, ccaExpanded, mosconeHallHoward, yerbaBuenaIceRink,
  pier39Footbridge, wharfMarinaPier39, wharfMarinaWest, wharfLagoon,
}
