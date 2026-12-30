// shadows-soft.gdshader -- default variant of src/render/shadows.ts (soft-edged cast shadow)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled;
stencil_mode read, compare_not_equal, 2;   // = the TS material.stencil (shadows.ts SHADOW_STENCIL)
#include "./shadows-soft.gdshaderinc"
