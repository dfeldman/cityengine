// cartoon-material-static.gdshader -- default variant of src/render/cartoon-material.ts (landmarks, un-instanced (a mesh with its own world and uv))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;
#include "./cartoon-material-static.gdshaderinc"
