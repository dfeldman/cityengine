shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define TRACED_DONE 1
varying vec3 tW; void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() { vec3 fn = normalize(cross(dFdy(tW), dFdx(tW))), v = normalize(tr_eye - tW); if (dot(fn, v) < 0.0) fn = -fn; float F = 0.05 + 0.95 * pow(1.0 - max(dot(fn, v), 0.0), 5.0); ALBEDO = tr_air(mix(tr_ambient(tW, fn) * 0.6, tr_mirror(tW + fn * 0.1, reflect(-v, fn)), F / max(F, 0.14)), tW); ALPHA = max(F, 0.14); }
