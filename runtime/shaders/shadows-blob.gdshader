// shadows-blob.gdshader -- default variant of src/render/shadows.ts (instanced round blob under objects)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled;
#include "./shadows-blob.gdshaderinc"
