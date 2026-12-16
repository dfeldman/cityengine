// far-massing.gdshader -- default variant of src/render/far-massing.ts (distant block massing beyond the tile ring (positions are TS world coordinates))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
stencil_mode write, compare_always, 1;   // = the TS material.stencil (far-massing.ts: func ALWAYS, ref GROUND_STENCIL = 1 (city.ts), REPLACE on depth pass)
#include "./far-massing.gdshaderinc"
