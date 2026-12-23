#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, depth_draw_opaque, cull_disabled;
#define FOLIAGE_GAIN 1.6
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform bool has_tex = false;
uniform vec3 col = vec3(1.0);
uniform float metallic = 0.0;
uniform vec3 hemi_sky; uniform vec3 hemi_ground; uniform vec3 sun_col; uniform vec3 sun_to;
#define TRACED_DONE 1
varying vec3 tW; varying vec3 tN;
void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);
  vec3 n = normalize(tN), v = normalize(tr_eye - tW), base = t.rgb * col * COLOR.rgb * (1.0 - metallic) * FOLIAGE_GAIN;
  ALBEDO = tr_air(tr_lit(tr_mat(base, 0.9), tW, n, n, v), tW);
}
