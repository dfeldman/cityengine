// pathmap.gdshader -- default variant of src/render/pathmap.ts (route-map overlay, flat colour (vertex rgb))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;
#include "./pathmap.gdshaderinc"
