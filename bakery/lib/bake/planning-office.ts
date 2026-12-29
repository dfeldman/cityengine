/**
 * the old city's buildings by AGE, from APUR (Atelier of the city d'urbanisme), for the bake (owner,
 * 2026-10-29: "There is some variation between modern cream hausmann-ish facades and real original ones" — "We can get
 * that from construction date" — "Most of the others are brick with a cream first floor"). OSM dates 4,804 of the box's
 * 130,970 buildings; APUR's "emprise bâtie" layer dates every one of the old city's ~128,000 by a field survey of its front
 * (ODbL, © Apur), and says which are public facilities (`b_ee`: the schools, hospitals, libraries, the ministries —
 * the city's real exceptions to its cream).
 *
 *   node --experimental-strip-types planning-office.ts          # fetch (cached) and summarise
 *
 * Writes tools/cache/apur/emprise-city.json: one row a footprint — [lon, lat, c_perconst, an_const, b_ee, h_med,
 * roof material, morphology] at the footprint's centroid. The bake reads it (`apurFor`) and gives each OSM building the
 * row whose centroid is nearest its own, within its footprint's reach.
 */
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { ROOT } from './root.ts'

/** an ArcGIS layer of footprints, and the name of its two files: <name>.json, <name>-rings.json */
export interface Register { layer: string; name: string }
const DIR = resolve(ROOT, 'tools', 'cache', 'apur')
const FIELDS = ['n_sq_eb', 'c_perconst', 'an_const', 'b_ee', 'h_med', 'c_toiture_mat', 'c_morpho']

type OfficeRow = [lon: number, lat: number, period: number, year: number, facility: 0 | 1, height: number, roof: string, morpho: number]

async function page(from: Register, offset: number): Promise<{ rows: OfficeRow[]; more: boolean }> {
  const q = new URLSearchParams({
    where: '1=1', outFields: FIELDS.join(','), returnGeometry: 'true', outSR: '4326', geometryPrecision: '6',
    maxAllowableOffset: '0.00002', orderByFields: 'OBJECTID', resultOffset: String(offset), resultRecordCount: '3000', f: 'json',
  })
  for (let attempt = 0; ; attempt++) {
    try {
      const r = await fetch(`${from.layer}/query?${q}`)
      if (!r.ok) throw new Error(`${r.status}`)
      const d = await r.json() as { features?: { attributes: Record<string, unknown>; geometry?: { rings?: number[][][] } }[]; exceededTransferLimit?: boolean; error?: unknown }
      if (d.error || !d.features) throw new Error(JSON.stringify(d.error ?? 'no features'))
      const rows: OfficeRow[] = []
      for (const f of d.features) {
        const ring = f.geometry?.rings?.[0]
        if (!ring || ring.length < 3) continue
        // the outer ring's area centroid
        let a = 0, cx = 0, cy = 0
        for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
          const k = ring[j][0] * ring[i][1] - ring[i][0] * ring[j][1]
          a += k; cx += (ring[j][0] + ring[i][0]) * k; cy += (ring[j][1] + ring[i][1]) * k
        }
        if (Math.abs(a) < 1e-14) { cx = ring[0][0]; cy = ring[0][1] } else { cx /= 3 * a; cy /= 3 * a }
        const t = f.attributes
        rows.push([+cx.toFixed(6), +cy.toFixed(6), Number(t.c_perconst ?? 99), Number(t.an_const ?? 0), t.b_ee === 'O' || t.b_ee === '1' || t.b_ee === 'oui' ? 1 : 0,
          Math.round(Number(t.h_med ?? 0) * 10) / 10, String(t.c_toiture_mat ?? ''), Number(t.c_morpho ?? 0)])
      }
      return { rows, more: d.features.length > 0 && (d.exceededTransferLimit ?? d.features.length === 3000) }
    } catch (e) {
      if (attempt >= 4) throw e
      await new Promise((ok) => setTimeout(ok, 2000 * (attempt + 1)))
    }
  }
}

/*
 * THE FOOTPRINTS THEMSELVES (owner, 2026-10-30: "try … APUR footprints and heights for the old city"): 13,548 of APUR's 128,206
 * have no OSM building at their centre, 9,780 of them 6 m or taller (median 15.8 m) — the gaps in the street wall. Kept
 * apart from the rows: [period, height, facility, ring as lon,lat pairs], the ring as the layer gives it (simplified to
 * 2 m by the query's maxAllowableOffset).
 */
type OfficeFootprint = [period: number, height: number, facility: 0 | 1, ring: number[]]

export async function planOfficeFootprints(from: Register): Promise<OfficeFootprint[]> {
  const file = resolve(DIR, `${from.name}-rings.json`)
  if (existsSync(file)) return JSON.parse(readFileSync(file, 'utf8')) as OfficeFootprint[]
  mkdirSync(DIR, { recursive: true })
  const all: OfficeFootprint[] = []
  for (let off = 0; ; off += 3000) {
    const q = new URLSearchParams({
      where: '1=1', outFields: 'c_perconst,h_med,b_ee', returnGeometry: 'true', outSR: '4326', geometryPrecision: '6',
      maxAllowableOffset: '0.00002', orderByFields: 'OBJECTID', resultOffset: String(off), resultRecordCount: '3000', f: 'json',
    })
    type Page = { features?: { attributes: Record<string, unknown>; geometry?: { rings?: number[][][] } }[]; exceededTransferLimit?: boolean }
    let d = null as Page | null
    for (let attempt = 0; attempt < 5 && !d; attempt++) {
      try {
        const r = await fetch(`${from.layer}/query?${q}`)
        if (!r.ok) throw new Error(String(r.status))
        d = await r.json() as Page
        if (!d?.features) throw new Error('no features')
      } catch { d = null; await new Promise((ok) => setTimeout(ok, 2000 * (attempt + 1))) }
    }
    if (!d?.features) throw new Error(`apur rings: page at ${off} not fetched`)
    for (const f of d.features) {
      const ring = f.geometry?.rings?.[0]
      if (!ring || ring.length < 4) continue
      const t = f.attributes
      all.push([Number(t.c_perconst ?? 99), Math.round(Number(t.h_med ?? 0) * 10) / 10, t.b_ee === 'O' || t.b_ee === '1' || t.b_ee === 'oui' ? 1 : 0,
        ring.slice(0, -1).flatMap(([lon, lat]) => [+lon.toFixed(6), +lat.toFixed(6)])])
    }
    process.stdout.write(`\r  apur rings: ${all.length}`)
    if (!(d.features.length > 0 && (d.exceededTransferLimit ?? d.features.length === 3000))) break
  }
  process.stdout.write('\n')
  writeFileSync(file, JSON.stringify(all))
  return all
}

export async function planOfficeRecords(from: Register): Promise<OfficeRow[]> {
  const file = resolve(DIR, `${from.name}.json`)
  if (existsSync(file)) return JSON.parse(readFileSync(file, 'utf8')) as OfficeRow[]
  mkdirSync(DIR, { recursive: true })
  const all: OfficeRow[] = []
  for (let off = 0; ; off += 3000) {
    const { rows, more } = await page(from, off)
    all.push(...rows.slice(0))
    process.stdout.write(`\r  apur: ${all.length} footprints`)
    if (!more) break
  }
  process.stdout.write('\n')
  writeFileSync(file, JSON.stringify(all))
  return all
}

/**
 * A building's APUR record, by its outline (lat/lon): the footprints whose centroids fall inside it — the commonest
 * period among them, a facility if any is — else the nearest centroid within ~15 m of its own. The record's shape is
 * the bake's (BuildingFacts.record).
 */
export function planOfficeIndex(rows: OfficeRow[]): (ring: { lat: number; lon: number }[]) => { year?: number; stories?: number; construction?: string; use?: string; units: number; parcels: number; height?: number } | null {
  const C = 0.0005
  const key = (lon: number, lat: number): number => Math.floor(lon / C) * 1e6 + Math.floor(lat / C)
  const cells = new Map<number, OfficeRow[]>()
  for (const r of rows) { const k = key(r[0], r[1]); const l = cells.get(k); if (l) l.push(r); else cells.set(k, [r]) }
  const inside = (ring: { lat: number; lon: number }[], x: number, y: number): boolean => {
    let hit = false
    for (let i = 0, j = ring.length - 1; i < ring.length; j = i++) {
      const a = ring[i], b = ring[j]
      if ((a.lat > y) !== (b.lat > y) && x < ((b.lon - a.lon) * (y - a.lat)) / (b.lat - a.lat) + a.lon) hit = !hit
    }
    return hit
  }
  return (ring) => {
    if (ring.length < 3) return null
    let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity, cx = 0, cy = 0
    for (const p of ring) { x0 = Math.min(x0, p.lon); x1 = Math.max(x1, p.lon); y0 = Math.min(y0, p.lat); y1 = Math.max(y1, p.lat); cx += p.lon; cy += p.lat }
    cx /= ring.length; cy /= ring.length
    const pad = 0.0002
    const hits: OfficeRow[] = []
    let near: OfficeRow | null = null, best = pad * pad
    for (let i = Math.floor((x0 - pad) / C); i <= Math.floor((x1 + pad) / C); i++) {
      for (let j = Math.floor((y0 - pad) / C); j <= Math.floor((y1 + pad) / C); j++) {
        for (const r of cells.get(i * 1e6 + j) ?? []) {
          if (inside(ring, r[0], r[1])) hits.push(r)
          const d = ((r[0] - cx) * 0.66) ** 2 + (r[1] - cy) ** 2
          if (d < best) { best = d; near = r }
        }
      }
    }
    const pool = hits.length ? hits : near ? [near] : []
    if (!pool.length) return null
    const votes = new Map<number, number>()
    for (const r of pool) if (r[2] !== 99) votes.set(r[2], (votes.get(r[2]) ?? 0) + 1)
    const period = [...votes.entries()].sort((a, b) => b[1] - a[1])[0]?.[0] ?? 99
    const year = pool.find((r) => r[2] === period && r[3] > 0)?.[3]
    // its height: the median of the footprints' own (h_med, the survey's median roof height) — the measured building, where
    // OSM mostly has none and the bake guessed seven storeys for all of the old city
    const hs = pool.map((r) => r[5]).filter((h) => h >= 3 && h <= 120).sort((a, b) => a - b)
    const height = hs.length ? hs[hs.length >> 1] : undefined
    return { construction: String(period), ...(year ? { year } : {}), ...(pool.some((r) => r[4] === 1) ? { use: 'facility' } : {}), units: 0, parcels: 1,
      ...(height ? { height } : {}) }
  }
}
