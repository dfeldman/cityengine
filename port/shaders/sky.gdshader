// sky.gdshader -- default variant of src/render/sky.ts (sky dome (a box that follows the camera))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, fog_disabled;
#include "./sky.gdshaderinc"
