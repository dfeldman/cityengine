shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled;
uniform float lit = 0.0; uniform float glow = 0.5;
varying float face;
void vertex() { vec3 n = (MODELVIEW_MATRIX * vec4(NORMAL, 0.0)).xyz, v = (MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz; face = max(-dot(normalize(n), normalize(v)), 0.0); }
void fragment() { float r = clamp(1.0 - length(UV * 2.0 - 1.0), 0.0, 1.0); ALBEDO = COLOR.rgb * (r * r * r * face * glow * lit); }
