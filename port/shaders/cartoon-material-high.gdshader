// cartoon-material-high.gdshader -- variant "high" of src/render/cartoon-material.ts (landmarks, cars, boats (thin instances))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;
#define FACADE_DETAIL 2
#include "./cartoon-material.gdshaderinc"
