// beach-surf.gdshader -- default variant of src/render/beach-surf.ts (surf, swash and foam strips along beaches and rocky shores)
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#include "./beach-surf.gdshaderinc"
