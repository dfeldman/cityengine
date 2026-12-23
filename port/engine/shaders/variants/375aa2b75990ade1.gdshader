#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled;
uniform float lit = 0.0; uniform float glow = 5.0;
void fragment() { ALBEDO = COLOR.rgb * (COLOR.a > 0.5 ? mix(0.35, glow, lit) : 1.0); }
