// a level of the sky picture from the one before
shader_type canvas_item;
uniform sampler2D src : filter_linear, repeat_enable;
uniform vec4 px;   // the source's texel; how wide
void fragment() { vec2 uv = vec2(FRAGCOORD.x, b_clip.z > 0.5 ? b_vp.y - FRAGCOORD.y : FRAGCOORD.y) * b_vp.zw; vec3 s = vec3(0.0); for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { vec2 q = uv + (vec2(float(i), float(j)) - 1.5) * px.xy * px.z; q.y = clamp(q.y, 0.0, 1.0); s += textureLod(src, q, 0.0).rgb; } COLOR = vec4(s / 16.0, 1.0); }
