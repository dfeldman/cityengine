import { describe, expect, it } from 'vitest'
import { readFileSync, readdirSync } from 'node:fs'
import { MeshBuilder } from '../src/render/buildings.ts'
import {
  sciencesPoGuillaume, sciencesPoSaintThomas, SCIENCES_PO_GUILLAUME_REFS, SCIENCES_PO_SAINT_THOMAS_REFS,
} from '../src/render/landmarks/paris/schools/sciences-po.ts'

const cases = [
  { name: 'sciencesPoGuillaume', build: sciencesPoGuillaume, refs: SCIENCES_PO_GUILLAUME_REFS, reach: 75, top: [20, 24] },
  { name: 'sciencesPoSaintThomas', build: sciencesPoSaintThomas, refs: SCIENCES_PO_SAINT_THOMAS_REFS, reach: 85, top: [17.5, 21] },
]

describe('Sciences Po', () => {
  for (const c of cases) {
    it(`${c.name}: finite, affordable geometry on its block`, () => {
      const out = new MeshBuilder()
      c.build(out)
      console.log(c.name, 'triangles', out.triangles, 'signs', out.signs.length)
      expect(out.triangles).toBeGreaterThan(3_000)
      expect(out.triangles).toBeLessThan(25_000)
      for (const v of out.positions) expect(Number.isFinite(v)).toBe(true)
      let r = 0, top = 0
      for (let i = 0; i < out.positions.length; i += 3) { r = Math.max(r, Math.hypot(out.positions[i], out.positions[i + 2])); top = Math.max(top, out.positions[i + 1]) }
      expect(r).toBeLessThan(c.reach)
      expect(top).toBeGreaterThan(c.top[0])
      expect(top).toBeLessThan(c.top[1])
      expect(out.signs.length).toBeGreaterThan(0)
    })
    it(`${c.name}: its entry claims its OSM buildings, and nothing else claims them`, () => {
      const lm = JSON.parse(readFileSync('public/landmarks/paris.json', 'utf8')) as { procedural?: string; osm?: string[]; madeBy?: string }[]
      const e = lm.find((x) => x.procedural === c.name)
      expect(e).toBeTruthy()
      expect([...(e!.osm ?? [])].sort()).toEqual([...c.refs].sort())
      expect(e!.madeBy).toBeTruthy()
      for (const f of readdirSync('public/landmarks/paris').filter((n) => n.endsWith('.json'))) {
        const d = JSON.parse(readFileSync(`public/landmarks/paris/${f}`, 'utf8'))
        for (const x of (Array.isArray(d) ? d : d.landmarks ?? []) as { osm?: string | string[] }[]) {
          for (const ref of [x.osm ?? []].flat()) expect(c.refs.includes(ref), `${f}: ${ref}`).toBe(false)
        }
      }
    })
  }
})
