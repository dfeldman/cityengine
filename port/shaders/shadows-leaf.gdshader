// shadows-leaf.gdshader -- default variant of src/render/shadows.ts (tree shadow with dappled leaves)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mul, cull_disabled, depth_draw_always, fog_disabled;
stencil_mode read, write, compare_not_equal, 2;   // = the TS material.stencil (shadows.ts SHADOW_STENCIL)
#include "./shadows-leaf.gdshaderinc"
