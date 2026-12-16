// road-material-trail-asphalt.gdshader -- variant "trail-asphalt" of src/render/road-material.ts (roads, kerbs, pavements, trails and the base ground)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define TRAIL 1
#define TR_RAG 0.07
#define TR_WORN 1.0
#define TR_SMOOTH 0.0
#define TR_PEBBLES 0.0
#define TR_PEBBLE 0.05
#define TR_LEAVES 0.05
#define TR_RILLS 0.0
#define TR_SHEEN 0.6
#include "./road-material.gdshaderinc"
