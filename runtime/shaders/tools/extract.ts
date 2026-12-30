// node_modules/.bin/vite-node -r <repo> -c runtime/shaders/tools/vite.config.mjs runtime/shaders/tools/extract.ts <outdir>
// Dumps the evaluated GLSL of each module to <outdir>/<module>.<NAME>.glsl, plus the exported include chunks.
import { writeFileSync, mkdirSync } from 'node:fs'
const out = process.argv[process.argv.length - 1]
mkdirSync(out, { recursive: true })
const dump = (mod: string, o: Record<string, unknown>) => { for (const [k, v] of Object.entries(o)) if (typeof v === 'string') writeFileSync(`${out}/${mod}.${k}.glsl`, v) }
const mods: [string, string][] = [
  ['facade-material', '/src/render/facade-material.ts'], ['road-material', '/src/render/road-material.ts'], ['cartoon-material', '/src/render/cartoon-material.ts'],
  ['grass-near', '/src/render/grass-near.ts'], ['water-material', '/src/render/water-material.ts'], ['shadows', '/src/render/shadows.ts'], ['sky', '/src/render/sky.ts'],
  ['water', '/src/render/water.ts'], ['rock-material', '/src/render/rock-material.ts'], ['far-massing', '/src/render/far-massing.ts'], ['fountains', '/src/render/fountains.ts'],
  ['signs', '/src/render/signs.ts'], ['sign-plates', '/src/render/sign-plates.ts'], ['road-signs', '/src/render/road-signs.ts'], ['street-mosaics', '/src/render/street-mosaics.ts'],
  ['beach-surf', '/src/render/beach-surf.ts'], ['rain', '/src/render/rain.ts'], ['eiffel-night', '/src/render/paris/eiffel-night.ts'], ['pathmap', '/src/render/pathmap.ts'], ['lamp-glow', '/src/render/lamp-glow.ts'],
]
for (const [n, p] of mods) { try { const m: any = await import(/* @vite-ignore */ p); dump(n, m.__GLSL); console.log('ok', n) } catch (e) { console.log('FAIL', n, String(e).slice(0, 200)) } }
for (const [n, p, keys] of [['grass-glsl', '/src/render/grass-glsl.ts', ['GRASS_GLSL', 'GRASS_FIELD_GLSL']], ['litter-glsl', '/src/render/litter-glsl.ts', ['LITTER_GLSL']],
  ['plaza-glsl', '/src/render/plaza-glsl.ts', ['PLAZA_GLSL']], ['grass-mask', '/src/render/grass-mask.ts', ['GRASS_HEIGHT_GLSL']], ['shop-interiors', '/src/render/shop-interiors.ts', ['SHOP_IM_GLSL']]] as [string, string, string[]][]) {
  try { const m: any = await import(/* @vite-ignore */ p); dump(n, Object.fromEntries(keys.map((k) => [k, m[k]]))); console.log('ok', n) } catch (e) { console.log('FAIL', n, String(e).slice(0, 200)) }
}
