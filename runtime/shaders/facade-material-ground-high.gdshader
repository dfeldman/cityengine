// facade-material-ground-high.gdshader -- variant "ground-high" of src/render/facade-material.ts (every building, the ground areas mesh and pavements)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#define FACADE_DETAIL 2
#define GRASS_DETAIL 2
#define GRASS_AREAS 1
#define PLAZA_AREAS 1
#define LITTER 1
#define LITTER_SITE -1
#include "./facade-material.gdshaderinc"
