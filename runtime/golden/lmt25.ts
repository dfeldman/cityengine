// lmT25: Paris long tail (runtime/geo/landmarks/paris_lmt25.hpp). A key is added here in the same step as its dispatch row.
import { sciencesPoGuillaume, sciencesPoSaintThomas } from '../../src/render/landmarks/paris/schools/sciences-po.ts'
import { TUILERIES_KIOSKS } from '../../src/render/landmarks/paris/venues/gardens.ts'
import { pavilion1 } from '../../src/render/landmarks/paris/expo/pavilion1.ts'
import { pavilion4 } from '../../src/render/landmarks/paris/expo/pavilion4.ts'
import { pavilion5 } from '../../src/render/landmarks/paris/expo/pavilion5.ts'
import { pavilion6 } from '../../src/render/landmarks/paris/expo/pavilion6.ts'
import { pavilion7 } from '../../src/render/landmarks/paris/expo/pavilion7.ts'
import { damiersBretagne } from '../../src/render/landmarks/paris/defense2/damiersBretagne.ts'
import { damiersChampagne } from '../../src/render/landmarks/paris/defense2/damiersChampagne.ts'
import { damiersDauphine } from '../../src/render/landmarks/paris/defense2/damiersDauphine.ts'
import { damiersAnjou } from '../../src/render/landmarks/paris/defense2/damiersAnjou.ts'
import { tourVista } from '../../src/render/landmarks/paris/defense2/tourVista.ts'
import { orleansCurvedSlab } from '../../src/render/landmarks/paris/commercial1/orleansCurvedSlab.ts'
import { orleansJourdanSlab } from '../../src/render/landmarks/paris/commercial1/orleansJourdanSlab.ts'
import { orleansSlabHead } from '../../src/render/landmarks/paris/commercial1/orleansSlabHead.ts'
import { piscineBrule } from '../../src/render/landmarks/paris/commercial1/piscineBrule.ts'
import { acclimatationEntrance } from '../../src/render/landmarks/paris/venues/acclimatation.ts'
import { enclosSaintLazare } from '../../src/render/landmarks/paris/venues/enclos-saint-lazare.ts'
import { jeanSansPeur } from '../../src/render/landmarks/paris/monuments/tour-jean-sans-peur.ts'
import { europeanBusinessSchool } from '../../src/render/landmarks/paris/venues/ebs.ts'
import { halleCarpentier } from '../../src/render/landmarks/paris/venues/carpentier.ts'
import { bnfTower } from '../../src/render/landmarks/paris/museums/bnf-tower.ts'
import { zenith } from '../../src/render/landmarks/paris/museums/zenith.ts'
import { pagode } from '../../src/render/landmarks/paris/museums/pagode.ts'

type Entry = [string, (m: any, fit?: any) => void, any[]]
type H = { frameFit: (f: any) => any; rr: (hx: number, hz: number) => any[]; rrAt: (hx: number, hz: number, k: number, dx: number, dz: number) => any[] }
// fits with a ground slope (gk) exercise the seat() lift and the groves' y; the plain ones the flat case
export function lt25(h: H): Entry[] {
  const G = [{ hx: 20, hz: 20, height: 20 }, h.frameFit({ hx: 30, hz: 25, height: 25, grade: 0.5, gk: [0.5, 0.01, 0.02] }), h.frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [-3, 0.03, 0.04] })]
  // a hall's footprint: boxes, a turned box, a concave L (the roof scan cuts it in two intervals)
  const L = [{ x: -40, z: -20 }, { x: 40, z: -20 }, { x: 40, z: 5 }, { x: 10, z: 5 }, { x: 10, z: 22 }, { x: -40, z: 22 }]
  const HALL = [{ hx: 47, hz: 124, height: 14 }, { hx: 60, hz: 30, height: 14, ring: h.rr(60, 30) }, { hx: 50, hz: 40, height: 20, ring: h.rrAt(50, 40, 0.4, 2, -1) },
    { hx: 40, hz: 22, height: 16, ring: L }, { hx: 40, hz: 22, height: 16, ring: [...L].reverse() }]
  // registered rings (registerRing hull-moment fit) with and without ground, and a toLocal frame
  const REG = [{ hx: 30, hz: 20, height: 30 }, { hx: 40, hz: 25, height: 40, ring: h.rr(40, 25) }, { hx: 40, hz: 25, height: 40, ring: h.rrAt(40, 25, 0.5, 3, -2) },
    h.frameFit({ hx: 40, hz: 25, height: 40, ring: h.rrAt(40, 25, -0.3, 0, 0), grade: 1.2, gk: [0.5, 0.01, 0.02] }),
    h.frameFit({ hx: 40, hz: 25, height: 36, rot: 0.3, cx: -400, cz: -4100 }), h.frameFit({ hx: 40, hz: 25, height: 36, rot: -0.7, cx: -330, cz: -4170, gk: [0.2, 0.01, 0.01] })]
  const KIOSK = [{ hx: 4, hz: 4, height: 5 }, { hx: 6, hz: 6.5, height: 5 }, h.frameFit({ hx: 9, hz: 2, height: 5, gk: [0.3, 0.02, -0.01] })]
  const SMALL = [{ hx: 9, hz: 4.5, height: 12 }, { hx: 4.5, hz: 4.5, height: 25 }, h.frameFit({ hx: 20, hz: 6, height: 8, gk: [0.3, 0.02, -0.01] }), h.frameFit({ hx: 3, hz: 7, height: 25, grade: 0.4, gk: [-1, 0.05, 0.03] })]
  const SH = [{ hx: 20, hz: 14, height: 40 }, { hx: 25, hz: 18, height: 0 }, { hx: 40, hz: 30, height: 30, ring: h.rr(40, 30) }, { hx: 30, hz: 22, height: 90, ring: h.rrAt(30, 22, 0.5, 3, -2) },
    { hx: 20, hz: 20, height: 20, ring: L.map((p) => ({ x: p.x / 2, z: p.z / 2 })) }, h.frameFit({ hx: 40, hz: 30, height: 70, gk: [0.3, 0.02, 0.01] }), h.frameFit({ hx: 14.85, hz: 11.6, height: 16, gk: [-0.5, 0.01, 0.02] }), { hx: 7, hz: 6, height: 15 }]
  return [
    ['acclimatationEntrance', acclimatationEntrance, SMALL], ['enclosSaintLazare', enclosSaintLazare, SMALL], ['jeanSansPeur', jeanSansPeur, SMALL],
    ['europeanBusinessSchool', europeanBusinessSchool, SH], ['halleCarpentier', halleCarpentier, SH], ['bnfTower', bnfTower, SH], ['zenith', zenith, SH], ['pagode', pagode, SH],
    ['sciencesPoGuillaume', sciencesPoGuillaume, G],
    ['sciencesPoSaintThomas', sciencesPoSaintThomas, G],
    ...Object.entries(TUILERIES_KIOSKS).map(([k, f]) => [k, f, KIOSK] as Entry),
    ['pavilion1', pavilion1, HALL], ['pavilion4', pavilion4, HALL], ['pavilion5', pavilion5, HALL], ['pavilion6', pavilion6, HALL], ['pavilion7', pavilion7, HALL],
    ['damiersBretagne', damiersBretagne, REG], ['damiersChampagne', damiersChampagne, REG], ['damiersDauphine', damiersDauphine, REG], ['damiersAnjou', damiersAnjou, REG], ['tourVista', tourVista, REG],
    ['orleansCurvedSlab', orleansCurvedSlab, REG], ['orleansJourdanSlab', orleansJourdanSlab, REG], ['orleansSlabHead', orleansSlabHead, REG], ['piscineBrule', piscineBrule, REG],
  ]
}
