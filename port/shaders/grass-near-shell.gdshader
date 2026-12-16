// grass-near-shell.gdshader -- default variant of src/render/grass-near.ts (near grass: stacked shells)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#include "./grass-near-shell.gdshaderinc"
