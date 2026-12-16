// water-flow.gdshader -- default variant of src/render/water.ts (fountain jets and sheets (one quad strip per flow; vertex colour = seed, life m, jet flag))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#include "./water-flow.gdshaderinc"
