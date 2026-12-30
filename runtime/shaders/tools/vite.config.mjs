// vite-node config for extract.ts: appends `export const __GLSL = {...}` to the TS shader modules so their (unexported)
// template strings can be read after the interpolations (tunable tables) are evaluated by the real modules.
const NAMES = {
  'facade-material': ['VERTEX', 'FRAGMENT'], 'road-material': ['VERTEX', 'FRAGMENT'], 'cartoon-material': ['VERTEX', 'FRAGMENT', 'STATIC_VERTEX'],
  'grass-near': ['COMMON', 'SHELL_VS', 'SHELL_FS', 'CARD_VS', 'CARD_FS'], 'water-material': ['VERTEX', 'FRAGMENT'],
  'shadows': ['VERTEX', 'FRAGMENT', 'BLOB_VERTEX', 'BLOB_FRAGMENT', 'SOFT_VERTEX', 'SOFT_FRAGMENT', 'LEAF_VERTEX', 'LEAF_FRAGMENT'],
  'sky': ['DOME_VERTEX', 'DOME_FRAGMENT'], 'grass-mask': ['GRASS_HEIGHT_GLSL'],
  'water': ['COMMON', 'VERTEX', 'FLOW_FRAGMENT', 'POOL_FRAGMENT', 'SPLASH_FRAGMENT'], 'rock-material': ['VERTEX', 'FRAGMENT'], 'far-massing': ['VERTEX', 'FRAGMENT'],
  'fountains': ['VERTEX', 'FRAGMENT'], 'signs': ['VERTEX', 'FRAGMENT'], 'sign-plates': ['VERTEX', 'FRAGMENT'], 'road-signs': ['VERTEX', 'FRAGMENT'],
  'street-mosaics': ['VERTEX', 'FRAGMENT'], 'beach-surf': ['VERTEX', 'FRAGMENT', 'SPRAY_VERTEX', 'SPRAY_FRAGMENT'], 'rain': ['VERTEX', 'FRAGMENT'],
  'eiffel-night': ['BEAM_VS', 'BEAM_FS', 'DOT_VS', 'DOT_FS'], 'lamp-glow': ['VERTEX', 'FRAGMENT'],
}
// modules whose GLSL is written inline in `Effect.ShadersStore['x'] = \`...\``: captured by regex (no interpolation allowed)
const INLINE = ['pathmap']
export default {
  plugins: [{ name: 'glsl-export', enforce: 'post', transform(code, id) {
    const m = id.match(/src\/render\/(?:paris\/)?([\w-]+)\.ts$/)
    if (m && INLINE.includes(m[1])) {
      const got = [...code.matchAll(/ShadersStore\[['"](\w+)['"]\]\s*=\s*(`[^`$]*`)/g)]
      return code + `\nexport const __GLSL = { ${got.map((g) => g[1] + ': ' + g[2]).join(', ')} }\n`
    }
    if (!m || !NAMES[m[1]]) return null
    return code + `\nexport const __GLSL = { ${NAMES[m[1]].join(', ')} }\n`
  } }],
}
