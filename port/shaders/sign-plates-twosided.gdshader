// sign-plates-twosided.gdshader -- variant "twosided" of src/render/sign-plates.ts (one painted plate per street/place name (alpha cut, optional night glow))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_always, fog_disabled;
#include "./sign-plates.gdshaderinc"
