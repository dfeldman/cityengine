// road-material-high.gdshader -- variant "high" of src/render/road-material.ts (roads, kerbs, pavements, trails and the base ground)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define ROAD_DETAIL 2
#define GRASS_DETAIL 2
#define GRASS_GROUND 1
#define COBBLE 1
#define PAVE 2
#define KERB 2
#define LITTER 1
#define LITTER_SITE 2
#include "./road-material.gdshaderinc"
