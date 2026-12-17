// lmT25: Paris long tail (port/geo/landmarks/paris_lmt25.hpp). A key is added here in the same step as its dispatch row.
import { sciencesPoGuillaume, sciencesPoSaintThomas } from '../../src/render/landmarks/paris/schools/sciences-po.ts'

type Entry = [string, (m: any, fit?: any) => void, any[]]
// fits with a ground slope (gk) exercise the seat() lift and the groves' y; the plain ones the flat case
export function lt25(h: { frameFit: (f: any) => any }): Entry[] {
  const G = [{ hx: 20, hz: 20, height: 20 }, h.frameFit({ hx: 30, hz: 25, height: 25, grade: 0.5, gk: [0.5, 0.01, 0.02] }), h.frameFit({ hx: 30, hz: 30, height: 12, grade: 0.5, gk: [-3, 0.03, 0.04] })]
  return [
    ['sciencesPoGuillaume', sciencesPoGuillaume, G],
    ['sciencesPoSaintThomas', sciencesPoSaintThomas, G],
  ]
}
