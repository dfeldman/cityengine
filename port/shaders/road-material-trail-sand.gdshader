// road-material-trail-sand.gdshader -- variant "trail-sand" of src/render/road-material.ts (roads, kerbs, pavements, trails and the base ground)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define TRAIL 4
#define TR_RAG 0.1
#define TR_WORN 0.93
#define TR_SMOOTH 0.5
#define TR_PEBBLES 0.28
#define TR_PEBBLE 0.035
#define TR_LEAVES 0.06
#define TR_RILLS 0.4
#define TR_SHEEN 0.1
#include "./road-material.gdshaderinc"
