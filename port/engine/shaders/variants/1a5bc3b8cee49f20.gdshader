#define ENGINE_SHADOW
shader_type spatial;
render_mode cull_disabled;
varying vec3 tint;
void vertex() { tint = INSTANCE_CUSTOM.rgb; }
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void fragment() { ALBEDO = lin(mix(COLOR.rgb, tint, COLOR.a)); ROUGHNESS = 0.55; METALLIC = 0.1; }