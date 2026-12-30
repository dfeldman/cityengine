shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
uniform vec3 glow = vec3(1.0);
uniform float alpha = 0.6;
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }
void fragment() { ALBEDO = lin(glow); ALPHA = alpha; }