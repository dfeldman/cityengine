#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, depth_draw_opaque, cull_disabled;
#define TRACED_DONE 1
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform bool has_tex = false;
uniform vec3 col = vec3(1.0);
uniform float gain = 1.0;
uniform float metal = 0.0;
uniform float rough = 0.8;
uniform float mirror = 0.0;
varying vec3 tW; varying vec3 tN;
void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);
  vec3 n = normalize(tN), v = normalize(tr_eye - tW); if (dot(n, v) < 0.0) n = -n;
  TrMat m = tr_mat(min(t.rgb * col * COLOR.rgb * gain, vec3(0.85)), rough); m.metal = metal; m.mirror = mirror * metal;
  ALBEDO = tr_air(tr_lit(m, tW, n, n, v), tW);
}
