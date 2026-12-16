// fountains.gdshader -- default variant of src/render/fountains.ts (moving water of fountains and boat wakes (colour r = kind, g = shimmer))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#include "./fountains.gdshaderinc"
