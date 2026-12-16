// road-material-corridor-paris.gdshader -- variant "corridor-paris" of src/render/road-material.ts (roads, kerbs, pavements, trails and the base ground)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define PAVE 2
#include "./road-material.gdshaderinc"
