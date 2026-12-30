// rock-material.gdshader -- default variant of src/render/rock-material.ts (sea cliffs and rock faces (triplanar greywacke))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;
#include "./rock-material.gdshaderinc"
