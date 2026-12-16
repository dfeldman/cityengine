// road-material-trail-gravel.gdshader -- variant "trail-gravel" of src/render/road-material.ts (roads, kerbs, pavements, trails and the base ground)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define TRAIL 3
#define TR_RAG 0.26
#define TR_WORN 1.08
#define TR_SMOOTH 0.45
#define TR_PEBBLES 0.5
#define TR_PEBBLE 0.045
#define TR_LEAVES 0.08
#define TR_RILLS 0.15
#define TR_SHEEN 0.05
#include "./road-material.gdshaderinc"
