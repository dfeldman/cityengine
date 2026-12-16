// lamp-glow.gdshader -- default variant of src/render/lamp-glow.ts (street-lamp light after dark: additive pool fans and camera-facing halos (colour a = halo half-size m))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled;
#include "./lamp-glow.gdshaderinc"
