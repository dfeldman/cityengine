// road-signs.gdshader -- default variant of src/render/road-signs.ts (road sign plates and posts (one face atlas per catalogue))
// Generated (tools/glsl2gd.mjs + tools/config.mjs). The whole shader is in the .gdshaderinc: Godot cannot include a .gdshader, so a variant is a few #defines then the include.
shader_type spatial;
render_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;
#include "./road-signs.gdshaderinc"
