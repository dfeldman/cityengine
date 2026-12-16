// road-material-high-trail.gdshader -- variant "high-trail" of src/render/road-material.ts (roads, kerbs, pavements, trails and the base ground)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define ROAD_DETAIL 2
#define GRASS_DETAIL 2
#define TRAIL 2
#define TR_RAG 0.36
#define TR_WORN 0.86
#define TR_SMOOTH 0.55
#define TR_PEBBLES 0.12
#define TR_PEBBLE 0.06
#define TR_LEAVES 0.16
#define TR_RILLS 0.35
#define TR_SHEEN 0.06
#define LITTER 2
#define LITTER_SITE 3
#include "./road-material.gdshaderinc"
