// Per-shader settings for glsl2gd.mjs: where the GLSL came from, the quality-tier defines (mobile defaults), variants, sampler hints.
// `dump` names are tools/extract.ts files: <module>.<CONST>.  Defaults are [value, comment].
export const INCLUDES = {
  grass:  { dump: 'grass-glsl.GRASS_GLSL',          ts: 'grass-glsl.ts',     out: 'grass-glsl' },
  plaza:  { dump: 'plaza-glsl.PLAZA_GLSL',          ts: 'plaza-glsl.ts',     out: 'plaza-glsl' },
  litter: { dump: 'litter-glsl.LITTER_GLSL',        ts: 'litter-glsl.ts',    out: 'litter-glsl' },
  grassfield: { dump: 'grass-glsl.GRASS_FIELD_GLSL', ts: 'grass-glsl.ts', out: 'grass-glsl-field' },
  height: { dump: 'grass-mask.GRASS_HEIGHT_GLSL', ts: 'grass-mask.ts', out: 'grass-mask' },
  shop:   { dump: 'shop-interiors.SHOP_IM_GLSL',    ts: 'shop-interiors.ts', out: 'shop-interiors' },
}
const LITTER_DEF = {
  LITTER: ['0', 'litter-glsl.ts litterDefines: 0 off, 1 on, 2 debug tint. Game: High tier only (Medium/phone = 0)'],
  LITTER_SITE: ['0', 'SITE.* of the surface (litter-glsl.ts SITE), -1 = decided per fragment (areas mesh)'],
  LITTER_WALLS: ['0', '1 on near building walls (graffiti tags)'],
}
export const CONFIG = {
  facade: {
    out: 'facade-material', ts: 'facade-material.ts', vs: 'facade-material.VERTEX', fs: 'facade-material.FRAGMENT',
    what: 'every building, the ground areas mesh and pavements',
    vertexPost: '#if LAYER_PULL > 0\n  // port-only (city.ts:1206 setupGroundLayers): Babylon clears depth before the areas group, so a painted layer always covers the base ground under it;\n  // here the layer is depth-tested against the base ground, which stands a few cm over it in places. Its DEPTH alone is made nearer, by about\n  // LAYER_PULL_K x depth + LAYER_PULL_C m (clip z = a w + b, so b k / w more is k nearer). Never touch xy or w here: a scale that differs from corner to\n  // corner bends everything interpolated, wildly where a corner is behind the camera (the road near the rider crawled). It writes no depth.\n  bjs_pos.z += PROJECTION_MATRIX[3].z * (LAYER_PULL_K + LAYER_PULL_C / max(bjs_pos.w, 5.0));\n#endif',
        noRename: ['glassMix'],   // a local in the PAGE_ARRAY branch, the uniform in the other: never both
    includes: ['grass', 'plaza', 'litter', 'shop'],
    samplers: {
      wallTex: 'filter_linear_mipmap_anisotropic, repeat_enable', atlasTex: 'filter_linear_mipmap_anisotropic, repeat_disable',
      pageTex: 'filter_linear_mipmap_anisotropic, repeat_enable', tagTex: 'filter_linear_mipmap, repeat_disable',
      leafTex: 'filter_linear, repeat_enable', shopTex: 'filter_linear_mipmap, repeat_disable',
    },
    defaults: {
      FACADE_DETAIL: ['1', 'facade-material.ts FACADE_DETAIL: 0 plain, 1 arithmetic only (the phone tier; also game Auto on tier "ultra"), 2 adds crust/relief/interior mapping (game: Medium & High)'],
      GRASS_DETAIL: ['1', 'grass-glsl.ts getGrassDetail(): 0..2 (game Medium = 2, phone = 1)'],
      GRASS_AREAS: ['0', '1 in the "ground" variant when GRASS_DETAIL > 0'],
      PLAZA_AREAS: ['0', '1 in the "ground" variant when FACADE_DETAIL > 0 (paved squares)'],
      ...LITTER_DEF,
      PAGE_ARRAY: ['0', '1 = pageTex array + glassMixes[] (facadePagesMaterial, variant "pages")'],
      PAGE_LAYERS: ['8', 'pages in the set (pages.length)'],
      PAGE_STRIDE: ['8.0', 'facade-material.ts:1164 PAGE_STRIDE: color.a step per page layer'],
      SHOP_IM: ['0', '1 near walls at FACADE_DETAIL 2 (needs shopTex array; High only)'],
      LAYER_PULL: ['0', 'port-only: 1 on a painted ground layer (depth_draw_never), see vertexPost'],
      LAYER_PULL_K: ['0.02', 'port-only LAYER_PULL: the share of its view depth a layer is drawn nearer by'],
      LAYER_PULL_C: ['0.2', 'port-only LAYER_PULL: and metres on top'],
    },
    variants: {
      '': [],
      ground: { defines: ['GRASS_AREAS 1', 'PLAZA_AREAS 1', 'LITTER_SITE -1'], mode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled' },
      pavement: { defines: ['LITTER_SITE 2'], mode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled' },
      pages: { defines: ['PAGE_ARRAY 1'] },
      // everything on (compile coverage of the High tier: facade detail 2, grass 2, litter + tags, shop interiors)
      high: { defines: ['FACADE_DETAIL 2', 'GRASS_DETAIL 2', 'LITTER 1', 'LITTER_WALLS 1', 'SHOP_IM 1'] },
      'ground-high': { defines: ['FACADE_DETAIL 2', 'GRASS_DETAIL 2', 'GRASS_AREAS 1', 'PLAZA_AREAS 1', 'LITTER 1', 'LITTER_SITE -1'], mode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled' },
    },
  },
  road: {
    out: 'road-material', ts: 'road-material.ts', vs: 'road-material.VERTEX', fs: 'road-material.FRAGMENT',
    what: 'roads, kerbs, pavements, trails and the base ground',
    vertexPost: '#if LAYER_PULL > 0\n  // port-only (city.ts:1206 setupGroundLayers): Babylon clears depth before the areas group, so a painted layer always covers the base ground under it;\n  // here the layer is depth-tested against the base ground, which stands a few cm over it in places. Its DEPTH alone is made nearer, by about\n  // LAYER_PULL_K x depth + LAYER_PULL_C m (clip z = a w + b, so b k / w more is k nearer). Never touch xy or w here: a scale that differs from corner to\n  // corner bends everything interpolated, wildly where a corner is behind the camera (the road near the rider crawled). It writes no depth.\n  bjs_pos.z += PROJECTION_MATRIX[3].z * (LAYER_PULL_K + LAYER_PULL_C / max(bjs_pos.w, 5.0));\n#endif',
        includes: ['grass', 'litter'],
    samplers: { surfaceTex: 'filter_linear_mipmap_anisotropic, repeat_enable', leafTex: 'filter_linear, repeat_enable' },
    defaults: {
      ROAD_DETAIL: ['1', 'road-material.ts ROAD_DETAIL: 0 plain page, 1 cheap (phone tier), 2 full (game Medium & High)'],
      GRASS_DETAIL: ['1', 'grass-glsl.ts getGrassDetail()'],
      GRASS_GROUND: ['0', '1 on the base grass ground (surface grass, no variant)'],
      PAVE: ['0', '1/2 on layer:corridor (2 = Paris pavement)'], KERB: ['0', '1/2 on layer:carriage (2 = Paris kerbs)'], COBBLE: ['0', '1 for cobblestone'],
      TRAIL: ['0', 'road-material.ts trailDefines: 0 none, else TRAIL_LOOK kind 1 asphalt, 2 earth, 3 gravel, 4 sand; with the TR_* looks below'],
      TR_RAG: ['0.0', 'TRAIL_LOOK.rag'], TR_WORN: ['1.0', '.worn'], TR_SMOOTH: ['0.0', '.smooth'], TR_PEBBLES: ['0.0', '.pebbles'], TR_PEBBLE: ['0.05', '.pebble'],
      TR_LEAVES: ['0.0', '.leaves'], TR_RILLS: ['0.0', '.rills'], TR_SHEEN: ['0.0', '.sheen'],
      ...LITTER_DEF,
      LAYER_PULL: ['0', 'port-only: 1 on a painted ground layer (depth_draw_never), see vertexPost'],
      LAYER_PULL_K: ['0.02', 'port-only LAYER_PULL: the share of its view depth a layer is drawn nearer by'],
      LAYER_PULL_C: ['0.2', 'port-only LAYER_PULL: and metres on top'],
    },
    variants: {
      '': [], grass: ['GRASS_GROUND 1'], corridor: ['PAVE 1'], carriage: ['KERB 1'], cobblestone: ['COBBLE 1'],
      'corridor-paris': ['PAVE 2'], 'carriage-paris': ['KERB 2'],
      'trail-asphalt': ['TRAIL 1', 'TR_RAG 0.07', 'TR_WORN 1.0', 'TR_SMOOTH 0.0', 'TR_PEBBLES 0.0', 'TR_PEBBLE 0.05', 'TR_LEAVES 0.05', 'TR_RILLS 0.0', 'TR_SHEEN 0.6'],
      'trail-dirt': ['TRAIL 2', 'TR_RAG 0.36', 'TR_WORN 0.86', 'TR_SMOOTH 0.55', 'TR_PEBBLES 0.12', 'TR_PEBBLE 0.06', 'TR_LEAVES 0.16', 'TR_RILLS 0.35', 'TR_SHEEN 0.06'],
      'trail-gravel': ['TRAIL 3', 'TR_RAG 0.26', 'TR_WORN 1.08', 'TR_SMOOTH 0.45', 'TR_PEBBLES 0.5', 'TR_PEBBLE 0.045', 'TR_LEAVES 0.08', 'TR_RILLS 0.15', 'TR_SHEEN 0.05'],
      'trail-sand': ['TRAIL 4', 'TR_RAG 0.1', 'TR_WORN 0.93', 'TR_SMOOTH 0.5', 'TR_PEBBLES 0.28', 'TR_PEBBLE 0.035', 'TR_LEAVES 0.06', 'TR_RILLS 0.4', 'TR_SHEEN 0.1'],
      // High tier, every feature (compile coverage): road detail 2, grass 2, litter on, paris pavement
      high: ['ROAD_DETAIL 2', 'GRASS_DETAIL 2', 'GRASS_GROUND 1', 'COBBLE 1', 'PAVE 2', 'KERB 2', 'LITTER 1', 'LITTER_SITE 2'],
      'high-trail': ['ROAD_DETAIL 2', 'GRASS_DETAIL 2', 'TRAIL 2', 'TR_RAG 0.36', 'TR_WORN 0.86', 'TR_SMOOTH 0.55', 'TR_PEBBLES 0.12', 'TR_PEBBLE 0.06', 'TR_LEAVES 0.16', 'TR_RILLS 0.35', 'TR_SHEEN 0.06', 'LITTER 2', 'LITTER_SITE 3'],
    },
    renderMode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled',
  },
}

const FLAT = 'unshaded, cull_back, depth_draw_opaque, fog_disabled'
const GN_SAMPLERS = { uMask: 'filter_nearest, repeat_disable', uHeight: 'filter_linear, repeat_disable', uTex: 'filter_linear_mipmap, repeat_disable' }
const GN_COMMON = {
  ts: 'grass-near.ts', includes: ['grassfield', 'height'], samplers: GN_SAMPLERS, renderMode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled',
  // the game's GrassNear options: city fog (not the lab's squared one), the mask's height texture ground, the city's field
  subst: [['#GROUND#', '@height'], ['#FIELD#', '@grassfield'], ['float f=1.0-exp(-d*d*uFogD*uFogD*2.0);', 'float f=1.0-exp(-d*uFogD);']],
  attrMap: { world0: 'INSTANCE_CUSTOM' },   // NOT a matrix here: per-instance data (shell layer l / card cell + seed) in MultiMesh custom data
  colorAttr: 'COLOR',
}
Object.assign(CONFIG, {
  'grass-near-shell': { ...GN_COMMON, out: 'grass-near-shell', vs: 'grass-near.SHELL_VS', fs: 'grass-near.SHELL_FS', what: 'near grass: stacked shells' },
  'grass-near-card': { ...GN_COMMON, out: 'grass-near-card', vs: 'grass-near.CARD_VS', fs: 'grass-near.CARD_FS', what: 'near grass: blade cards' },
  cartoon: { out: 'cartoon-material', ts: 'cartoon-material.ts', vs: 'cartoon-material.VERTEX', fs: 'cartoon-material.FRAGMENT', what: 'landmarks, cars, boats (thin instances)',
    samplers: { rockTex: 'filter_linear_mipmap_anisotropic, repeat_enable' }, colorAttr: 'COLOR', attrMap: { instColor: 'INSTANCE_CUSTOM' }, renderMode: FLAT,
    defaults: { FACADE_DETAIL: ['1', 'facade-material.ts FACADE_DETAIL: 0/1/2 (game Medium 2, phone 1)'] }, variants: { '': [], high: ['FACADE_DETAIL 2'] } },
  'cartoon-static': { out: 'cartoon-material-static', ts: 'cartoon-material.ts', vs: 'cartoon-material.STATIC_VERTEX', fs: 'cartoon-material.FRAGMENT', what: 'landmarks, un-instanced (a mesh with its own world and uv)',
    samplers: { rockTex: 'filter_linear_mipmap_anisotropic, repeat_enable' }, colorAttr: 'COLOR', renderMode: FLAT,
    defaults: { FACADE_DETAIL: ['1', 'facade-material.ts FACADE_DETAIL: 0/1/2 (game Medium 2, phone 1)'] }, variants: { '': [], high: ['FACADE_DETAIL 2'] } },
  water: { out: 'water-material', ts: 'water-material.ts', vs: 'water-material.VERTEX', fs: 'water-material.FRAGMENT', what: 'rivers, lakes, sea', blend: true,
    renderMode: 'unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled' },
  sky: { out: 'sky', ts: 'sky.ts', vs: 'sky.DOME_VERTEX', fs: 'sky.DOME_FRAGMENT', what: 'sky dome (a box that follows the camera)', renderMode: 'unshaded, cull_disabled, depth_draw_never, fog_disabled',
    vertexPost: 'bjs_pos.z = 0.0;   // Godot (reverse-Z): the far plane. Babylon drew the dome first and cleared depth after; here it sits at infinity instead' },
  shadow: { out: 'shadows', ts: 'shadows.ts', vs: 'shadows.VERTEX', fs: 'shadows.FRAGMENT', what: 'hard blob/cast shadow, multiply blended', stencil: 'read, write, compare_not_equal, 2', colorAttr: 'COLOR', blend: true,
    renderMode: 'unshaded, blend_mul, cull_disabled, depth_draw_always, fog_disabled' },
  'shadow-soft': { out: 'shadows-soft', ts: 'shadows.ts', vs: 'shadows.SOFT_VERTEX', fs: 'shadows.SOFT_FRAGMENT', what: 'soft-edged cast shadow', stencil: 'read, compare_not_equal, 2', colorAttr: 'COLOR', blend: true,
    renderMode: 'unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled' },
  'shadow-leaf': { out: 'shadows-leaf', ts: 'shadows.ts', vs: 'shadows.LEAF_VERTEX', fs: 'shadows.LEAF_FRAGMENT', what: 'tree shadow with dappled leaves', stencil: 'read, write, compare_not_equal, 2', colorAttr: 'BJS_COLOR', blend: true,
    renderMode: 'unshaded, blend_mul, cull_disabled, depth_draw_always, fog_disabled' },
  'shadow-blob': { out: 'shadows-blob', ts: 'shadows.ts', vs: 'shadows.BLOB_VERTEX', fs: 'shadows.BLOB_FRAGMENT', what: 'instanced round blob under objects', blend: true,
    renderMode: 'unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled' },
})

// ---- the remaining shader modules (lower priority than geometry; see README "ported later")
const BLEND = (depth) => `unshaded, blend_mix, cull_disabled, ${depth}, fog_disabled`
const WATER = { ts: 'water.ts', vs: 'water.VERTEX', blend: true }
const SURF = { ts: 'beach-surf.ts', blend: true, colorAttr: 'COLOR', renderMode: BLEND('depth_draw_never') }
const SIGN_SAMPLER = 'filter_linear_mipmap, repeat_enable'
const ZB = '0.000005'
Object.assign(CONFIG, {
  'water-flow': { ...WATER, out: 'water-flow', fs: 'water.FLOW_FRAGMENT', what: 'fountain jets and sheets (one quad strip per flow; vertex colour = seed, life m, jet flag)', renderMode: BLEND('depth_draw_never') },
  'water-pool': { ...WATER, out: 'water-pool', fs: 'water.POOL_FRAGMENT', what: 'fountain basin water (writes depth: things stand in it)', renderMode: BLEND('depth_draw_always') },
  'water-splash': { ...WATER, out: 'water-splash', fs: 'water.SPLASH_FRAGMENT', what: 'splash rings where a jet lands', renderMode: BLEND('depth_draw_never') },
  rock: { out: 'rock-material', ts: 'rock-material.ts', vs: 'rock-material.VERTEX', fs: 'rock-material.FRAGMENT', what: 'sea cliffs and rock faces (triplanar greywacke)', colorAttr: 'COLOR',
    samplers: { greyTex: 'filter_linear_mipmap_anisotropic, repeat_enable', crackedTex: 'filter_linear_mipmap_anisotropic, repeat_enable', darkTex: 'filter_linear_mipmap_anisotropic, repeat_enable' }, renderMode: FLAT },
  'far-massing': { out: 'far-massing', ts: 'far-massing.ts', vs: 'far-massing.VERTEX', fs: 'far-massing.FRAGMENT', what: 'distant block massing beyond the tile ring (positions are TS world coordinates)', colorAttr: 'COLOR',
    renderMode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled', stencil: 'write, compare_always, 1', stencilNote: 'far-massing.ts: func ALWAYS, ref GROUND_STENCIL = 1 (city.ts), REPLACE on depth pass' },
  fountains: { out: 'fountains', ts: 'fountains.ts', vs: 'fountains.VERTEX', fs: 'fountains.FRAGMENT', what: 'moving water of fountains and boat wakes (colour r = kind, g = shimmer)', blend: true, renderMode: BLEND('depth_draw_never') },
  signs: { out: 'signs', ts: 'signs.ts', vs: 'signs.VERTEX', fs: 'signs.FRAGMENT', what: 'shop-sign boards, text atlas page', colorAttr: 'COLOR', zbias: ZB, zbiasWhy: 'signs.ts zOffset -2, zOffsetUnits -4',
    samplers: { signs: SIGN_SAMPLER }, renderMode: FLAT, variants: { '': [], twosided: { defines: [], mode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled' } } },
  'sign-plates': { out: 'sign-plates', ts: 'sign-plates.ts', vs: 'sign-plates.VERTEX', fs: 'sign-plates.FRAGMENT', what: 'one painted plate per street/place name (alpha cut, optional night glow)', blend: true,
    zbias: ZB, zbiasWhy: 'sign-plates.ts zOffset -2, zOffsetUnits -4', samplers: { plate: 'filter_linear_mipmap, repeat_disable', glow: 'filter_linear_mipmap, repeat_disable' },
    renderMode: 'unshaded, blend_mix, cull_back, depth_draw_always, fog_disabled', variants: { '': [], twosided: { defines: [], mode: BLEND('depth_draw_always') } } },
  'road-signs': { out: 'road-signs', ts: 'road-signs.ts', vs: 'road-signs.VERTEX', fs: 'road-signs.FRAGMENT', what: 'road sign plates and posts (one face atlas per catalogue)',
    samplers: { faces: SIGN_SAMPLER }, renderMode: FLAT },
  'street-mosaics': { out: 'street-mosaics', ts: 'street-mosaics.ts', vs: 'street-mosaics.VERTEX', fs: 'street-mosaics.FRAGMENT', what: 'pavement mosaic tiles (alpha cut)', zbias: ZB, zbiasWhy: 'street-mosaics.ts zOffset -3',
    samplers: { tiles: SIGN_SAMPLER }, renderMode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled' },
  'beach-surf': { ...SURF, out: 'beach-surf', vs: 'beach-surf.VERTEX', fs: 'beach-surf.FRAGMENT', what: 'surf, swash and foam strips along beaches and rocky shores' },
  'rock-spray': { ...SURF, out: 'rock-spray', vs: 'beach-surf.SPRAY_VERTEX', fs: 'beach-surf.SPRAY_FRAGMENT', what: 'spray plumes where the swell hits rocks' },
  rain: { out: 'rain', ts: 'rain.ts', vs: 'rain.VERTEX', fs: 'rain.FRAGMENT', what: 'rain streaks in a box around the camera', blend: true, colorAttr: 'COLOR', attrMap: { taper: 'CUSTOM0.x' },
    renderMode: BLEND('depth_draw_never') },
  'eiffel-beam': { out: 'eiffel-beam', ts: 'paris/eiffel-night.ts', vs: 'eiffel-night.BEAM_VS', fs: 'eiffel-night.BEAM_FS', what: 'Eiffel Tower searchlight beams (additive cones)', blend: true,
    renderMode: 'unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled' },
  'eiffel-dot': { out: 'eiffel-dot', ts: 'paris/eiffel-night.ts', vs: 'eiffel-night.DOT_VS', fs: 'eiffel-night.DOT_FS', what: 'Eiffel Tower sparkle bulbs (additive, screen-size billboards)', blend: true,
    renderMode: 'unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled' },
  pathmap: { out: 'pathmap', ts: 'pathmap.ts', vs: 'pathmap.pathmapVertexShader', fs: 'pathmap.pathmapFragmentShader', what: 'route-map overlay, flat colour (vertex rgb)', colorAttr: 'COLOR', zbias: ZB, zbiasWhy: 'pathmap.ts flatMaterial zOffset argument',
    renderMode: 'unshaded, cull_disabled, depth_draw_opaque, fog_disabled' },
  pathsoft: { out: 'pathsoft', ts: 'pathmap.ts', vs: 'pathmap.pathsoftVertexShader', fs: 'pathmap.pathsoftFragmentShader', what: 'route-map overlay, translucent flat colour (uniform alpha)', colorAttr: 'COLOR', blend: true,
    zbias: ZB, zbiasWhy: 'pathmap.ts softMaterial zOffset argument', renderMode: BLEND('depth_draw_never') },
  'lamp-glow': { out: 'lamp-glow', ts: 'lamp-glow.ts', vs: 'lamp-glow.VERTEX', fs: 'lamp-glow.FRAGMENT', what: 'street-lamp light after dark: additive pool fans and camera-facing halos (colour a = halo half-size m)', blend: true,
    renderMode: 'unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled' },
})
