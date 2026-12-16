// water-pool.gdshader -- default variant of src/render/water.ts (fountain basin water (writes depth: things stand in it))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_always, fog_disabled;
#include "./water-pool.gdshaderinc"
