// how bright the picture is, on the whole, and what the eye has got used to: one texel
shader_type canvas_item;
uniform sampler2D src : filter_linear, repeat_disable;
uniform sampler2D was : filter_nearest, repeat_disable;
uniform vec4 k;   // key, least, most, share of the new
void fragment() { float s = 0.0, w = 0.0; for (int j = 0; j < 12; j++) for (int i = 0; i < 16; i++) { vec2 u = (vec2(float(i), float(j)) + 0.5) / vec2(16.0, 12.0); float c = 1.0 - 0.6 * length(u - vec2(0.5, 0.55)), l = dot(textureLod(src, u, 0.0).rgb, vec3(0.2126, 0.7152, 0.0722)); s += c * log2(clamp(l, 0.002, 6.0)); w += c; } float e = clamp(k.x / exp2(s / w), k.y, k.z), o = texelFetch(was, ivec2(0), 0).r; COLOR = vec4(o > 0.0 ? mix(o, e, k.w) : e, 0.0, 0.0, 1.0); }
