// eiffel-dot.gdshader -- default variant of src/render/paris/eiffel-night.ts (Eiffel Tower sparkle bulbs (additive, screen-size billboards))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled;
#include "./eiffel-dot.gdshaderinc"
