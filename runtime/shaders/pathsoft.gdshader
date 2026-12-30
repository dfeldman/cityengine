// pathsoft.gdshader -- default variant of src/render/pathmap.ts (route-map overlay, translucent flat colour (uniform alpha))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#include "./pathsoft.gdshaderinc"
