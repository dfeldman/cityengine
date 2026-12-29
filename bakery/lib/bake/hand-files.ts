/** Reads the hand-written data of a region: where its landmarks stand and what they claim, zones, trees planted by hand. */
import { existsSync, readFileSync, readdirSync } from 'node:fs'
import { resolve } from 'node:path'
import { type Planting, handTrees } from '../../../src/city/plantings.ts'
import { type LocalZone, type ZoneFile, localZones } from '../../../src/map/zones.ts'
import type { CitySpec } from '../../../tools/cities.ts'
import { ROOT } from './root.ts'

/** the trees a city plants by hand (data/trees/<city>.json: the Japanese Tea Garden's lanes), local metres */
export function handTreesOf(id: string, toLocal: (lat: number, lon: number) => { x: number; z: number }): Planting[] {
  const f = resolve(ROOT, 'data', 'trees', `${id}.json`)
  if (!existsSync(f)) return []
  const out = handTrees(JSON.parse(readFileSync(f, 'utf8')) as Parameters<typeof handTrees>[0], toLocal)
  console.log(`  ${out.length} trees planted by hand (${f})`)
  return out
}

/** Where a region's landmark entries stand by point (lat, lon and a size): each one's centre and the half of its larger side. */
export function landmarkSpots(region: string): { lat: number; lon: number; r: number; waterOnly?: { hx: number; hz: number; rot: number } }[] {
  const out: { lat: number; lon: number; r: number; waterOnly?: { hx: number; hz: number; rot: number } }[] = []
  const dir = resolve(ROOT, 'public', 'landmarks')
  const files = [resolve(dir, `${region}.json`)]
  const sub = resolve(dir, region)
  if (existsSync(sub)) for (const f of readdirSync(sub)) if (f.endsWith('.json')) files.push(resolve(sub, f))
  for (const f of files) {
    if (!existsSync(f)) continue
    type E = { lat?: number; lon?: number; size?: number[]; waterOnly?: boolean; deckAbove?: number; rotateDeg?: number }
    const d = JSON.parse(readFileSync(f, 'utf8')) as E[] | { landmarks?: E[] }
    for (const e of Array.isArray(d) ? d : d.landmarks ?? []) {
      if (typeof e.lat !== 'number' || typeof e.lon !== 'number') continue
      const s = e.size ?? [12, 12]
      // (a `waterOnly` entry on the water's level — a marina's slips and boats — draws only over the water: its rectangle, for the sea bed)
      const wo = e.waterOnly && e.deckAbove !== undefined ? { hx: s[0] / 2, hz: (s[1] ?? s[0]) / 2, rot: ((e.rotateDeg ?? 0) * Math.PI) / 180 } : undefined
      out.push({ lat: e.lat, lon: e.lon, r: Math.max(6, ...s) / 2, ...(wo ? { waterOnly: wo } : {}) })
    }
  }
  return out
}

/** The OSM ways a region's landmark manifests claim (public/landmarks/<region>/*.json and <region>.json), packed ids. */
export function landmarkClaims(region: string): Set<number> {
  const out = new Set<number>()
  const dir = resolve(ROOT, 'public', 'landmarks')
  const files = [resolve(dir, `${region}.json`)]
  const sub = resolve(dir, region)
  if (existsSync(sub)) for (const f of readdirSync(sub)) if (f.endsWith('.json')) files.push(resolve(sub, f))
  for (const f of files) {
    if (!existsSync(f)) continue
    const d = JSON.parse(readFileSync(f, 'utf8')) as { osm?: string | string[] }[] | { landmarks?: { osm?: string | string[] }[] }
    for (const e of Array.isArray(d) ? d : d.landmarks ?? []) {
      for (const ref of e.osm ? (Array.isArray(e.osm) ? e.osm : [e.osm]) : []) {
        const [kind, n] = ref.split('/')
        if (kind === 'way') out.add(Number(n))
      }
    }
  }
  return out
}

/**
 * The city's zones (src/map/zones.ts): `data/zones/<region>.json` then `data/zones/<city>.json`, both optional,
 * in local metres. A test area cut from a city (sf-mini) gets its region's zones exactly as the city does.
 */
export function loadZones(spec: CitySpec, toLocal: (lat: number, lon: number) => { x: number; z: number }): LocalZone[] {
  const out: LocalZone[] = []
  const seen = new Set<string>()
  for (const name of [...(spec.region && spec.region !== spec.id ? [spec.region] : []), spec.id]) {
    const f = resolve(ROOT, 'data', 'zones', `${name}.json`)
    if (!existsSync(f)) continue
    const file = JSON.parse(readFileSync(f, 'utf8')) as ZoneFile
    for (const zn of localZones(file.zones, toLocal)) {
      // a city's zone of the same ref replaces its region's
      if (seen.has(zn.ref)) out.splice(out.findIndex((q) => q.ref === zn.ref), 1)
      seen.add(zn.ref)
      out.push(zn)
    }
  }
  return out
}
