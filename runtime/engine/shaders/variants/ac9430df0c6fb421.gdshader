#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
varying vec3 tint; varying vec3 tW; varying vec3 tN;
const float PLUME_ROUGH = 0.7;
void vertex() { tint = INSTANCE_CUSTOM.rgb; tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  vec3 v = normalize(tr_eye - tW), n = normalize(tN); if (dot(n, v) < 0.0) n = -n; vec3 c = tr_lin(COLOR.rgb * tint);
  ALBEDO = tr_air(tr_lit(tr_mat(c, PLUME_ROUGH), tW, n, n, v), tW);
}