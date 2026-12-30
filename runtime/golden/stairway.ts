/**
 * GOLDEN: runtime/geo/landmarks/stairway.hpp + sf_lyon_steps.hpp <- src/render/landmarks/stairway.ts, sf/lyon-steps.ts, sf/stairways.ts, and QUAY_STAIR_STYLE of stairs.ts.
 *
 *   npx vite-node runtime/golden/stairway.ts -- [out=runtime/golden/out/stairway.jsonl]
 *
 * One JSON object per line: { name, path:[{x,z,y}], width, style:'default'|'lyon'|'quay'|..., decorate:bool, mesh:{P,N,U,C,I}, res:{flights,landings} }
 * and the whole `lyonStreetSteps` showcase ({ name:'lyonStreetSteps', mesh }).
 */
import { mkdirSync, writeFileSync } from 'node:fs'
import { dirname } from 'node:path'
import { MeshBuilder } from '../../src/render/buildings.ts'
import { stairway, type StairPoint, type StairwayStyle } from '../../src/render/landmarks/stairway.ts'
import { LYON_STYLE, decorateLyon, lyonStreetSteps } from '../../src/render/landmarks/sf/lyon-steps.ts'
import { SF_STAIRWAYS } from '../../src/render/landmarks/sf/stairways.ts'
import { QUAY_STAIR_STYLE } from '../../src/render/stairs.ts'

const OUT = process.argv.find((a) => a.startsWith('out='))?.slice(4) ?? 'runtime/golden/out/stairway.jsonl'
const lines: string[] = []
const mesh = (m: MeshBuilder) => ({ P: m.positions, N: m.normals, U: m.uvs, C: m.colors, I: m.indices })
const STYLES: Record<string, StairwayStyle> = { default: {}, lyon: LYON_STYLE, quay: QUAY_STAIR_STYLE, centre: { riser: 0.15, maxRisers: 6, centreRail: true, cheek: 0, newels: true, landing: 2.4, material: 'granite' } }
const PATHS: Record<string, StairPoint[]> = {
  straightUp: [{ x: 0, z: 0, y: 0 }, { x: 0, z: -20, y: 4 }],
  straightDown: [{ x: 5, z: 5, y: 9 }, { x: 15, z: -3, y: 2.5 }],
  bent: [{ x: 0, z: 0, y: 0 }, { x: 10, z: 0, y: 1.5 }, { x: 14, z: 8, y: 3.6 }, { x: 14, z: 20, y: 6 }],
  tall: [{ x: -3, z: 2, y: 1 }, { x: -3, z: -34, y: 12.5 }],
  level: [{ x: 0, z: 0, y: 5 }, { x: 7.7, z: 0.1, y: 5.4 }],
  tiny: [{ x: 0, z: 0, y: 0 }, { x: 0.5, z: 0.4, y: 0.1 }],
  oneRiser: [{ x: 0, z: 0, y: 0 }, { x: 3, z: 0, y: 0.2 }],
  fortyDeg: [{ x: 0, z: 0, y: 0 }, { x: 6, z: 6, y: 1.2 }, { x: 18, z: 6.5, y: 7 }],
}
for (const [pn, path] of Object.entries(PATHS)) for (const [sn, style] of Object.entries(STYLES)) for (const width of [2.4, 4.4]) {
  const m = new MeshBuilder()
  const res = stairway(m, path, width, style)
  const dec = sn === 'lyon'
  if (dec) decorateLyon(m, res)
  lines.push(JSON.stringify({ name: pn + '/' + sn, path, width, style: sn, decorate: dec, mesh: mesh(m), res }))
}
{
  const spec = SF_STAIRWAYS['Lyon Street']
  lines.push(JSON.stringify({ name: 'sfTable', width: spec.width, hasDecorate: !!spec.decorate }))
}
{
  const m = new MeshBuilder()
  lyonStreetSteps(m)
  lines.push(JSON.stringify({ name: 'lyonStreetSteps', mesh: mesh(m) }))
}
mkdirSync(dirname(OUT), { recursive: true })
writeFileSync(OUT, lines.join('\n') + '\n')
console.log(`${lines.length} lines -> ${OUT}`)
