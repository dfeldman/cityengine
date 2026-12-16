// Generates the uniform tables of README.md: node tools/readme.mjs > /tmp/tables.md  (the prose head is tools/readme-head.md)
import { readFileSync, readdirSync } from 'node:fs'
const SRC = new URL('../../../src/', import.meta.url).pathname
const U = JSON.parse(readFileSync(new URL('../.uniforms.json', import.meta.url), 'utf8'))
const files = ['render/facade-material.ts', 'render/road-material.ts', 'render/cartoon-material.ts', 'render/water-material.ts', 'render/shadows.ts', 'render/sky.ts', 'render/grass-near.ts',
  'render/litter-glsl.ts', 'render/grass-glsl.ts', 'render/shop-interiors.ts', 'render/camera-relative.ts', 'render/grass-mask.ts', 'render/plaza-glsl.ts',
  'render/water.ts', 'render/rock-material.ts', 'render/far-massing.ts', 'render/fountains.ts', 'render/signs.ts', 'render/sign-plates.ts', 'render/road-signs.ts', 'render/street-mosaics.ts',
  'render/beach-surf.ts', 'render/rain.ts', 'render/paris/eiffel-night.ts', 'render/pathmap.ts', 'render/lamp-glow.ts']
const lines = Object.fromEntries(files.map((f) => [f, readFileSync(SRC + f, 'utf8').split('\n')]))
const BUILTIN = new Set(['world', 'worldViewProjection', 'viewProjection', 'vpRel', 'view', 'projection'])
function setters(name, prefer) {
  const out = []
  const re = new RegExp('(set\\w+|setArray\\w*)\\(\\s*[\'"`]' + name + '[\'"`]\\s*,\\s*(.*)$')
  const order = [prefer, ...files.filter((f) => f !== prefer)]
  for (const f of order) lines[f].forEach((l, i) => { const m = l.match(re); if (m && out.length < 2) out.push(`${f.replace('render/', '')}:${i + 1} \`${m[2].replace(/\)\s*$/, '').replace(/\|/g, '/').slice(0, 64)}\``) })
  return out.join('<br>') || '(see note)'
}
let md = ''
for (const [k, v] of Object.entries(U)) {
  md += `\n### ${v.out}  (src/render/${v.ts})\n\n| uniform | type | TS sets it to (file:line) |\n|---|---|---|\n`
  for (const [n, t] of v.uniforms) {
    if (BUILTIN.has(n)) continue
    md += `| \`${n}\` | ${t} | ${t.startsWith('sampler') ? 'texture: ' : ''}${setters(n, 'render/' + v.ts)} |\n`
  }
}
process.stdout.write(md)
