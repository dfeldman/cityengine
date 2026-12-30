/**
 * Regional building-type classifiers, run at bake time (tools/bake.ts): where OSM says only `building=yes`, a
 * region that knows its own city says what the building is and which style it wears. Each lives in its
 * region's own files (lib/city-model/buildings/btype-sf.ts); a region without one keeps the shared `chooseStyle`.
 */
import type { StyleId } from './facade.ts'
import { classifySF } from './btype-sf.ts'
import { classifyParis } from './btype-paris.ts'

export interface BuildingFacts {
  tags: Record<string, string>
  /** local metres */
  ring: { x: number; z: number }[]
  height?: number
  levels?: number
  lat: number
  lon: number
  id: number
  area: number
  /** the region's own records of the building, where it has them (SF's Assessor rolls: tools/sf-parcels.ts) */
  record?: { year?: number; stories?: number; units: number; use?: string; construction?: string; parcels: number
    /** Paris: BD TOPO's wall and roof material codes (tools/paris-bdtopo.ts) */
    walls?: string; roofMat?: string
    /** Paris: who lives there (BD TOPO usage_1, nombre_de_logements, nature): one dwelling is a house */
    usage?: string; dwellings?: number; nature?: string }
}
export type Classifier = (b: BuildingFacts) => { archetype: string; style: StyleId; district: string; rule: string
  /** a house's wall (lib/city-model/buildings/house-paris.ts): 'brick', 'millstone', 'render' or 'stone' */
  wall?: string } | null

const CLASSIFIERS: Record<string, Classifier> = { 'san-francisco': classifySF, paris: classifyParis }

export const classifierFor = (region: string | undefined): Classifier | null => CLASSIFIERS[region ?? ''] ?? null
