#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_back, fog_disabled;
void fragment() { vec3 c = clamp(COLOR.rgb, 0.0, 1.0); ALBEDO = c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }
