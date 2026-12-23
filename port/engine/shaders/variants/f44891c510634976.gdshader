#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, depth_draw_opaque, cull_disabled;
#define FOLIAGE_GAIN 1.6
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform bool has_tex = false;
uniform vec3 col = vec3(1.0);
uniform float metallic = 0.0;
uniform vec3 hemi_sky; uniform vec3 hemi_ground; uniform vec3 sun_col; uniform vec3 sun_to;
uniform int bark = -1;
#define TRACED_DONE 1
varying vec3 tW; varying vec3 tN;
void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);
  vec3 n = normalize(tN), v = normalize(tr_eye - tW), base = t.rgb * col * COLOR.rgb * (1.0 - metallic) * FOLIAGE_GAIN;
  float nl = dot(n, tr_sunDir), nv = max(dot(n, v), 0.0); vec3 sun = tr_sun * tr_sunSeen(tW, tr_sunDir, true), through = base * vec3(1.15, 1.3, 0.55);
  vec3 amb = tr_ambient(tW, normalize(n + vec3(0.0, 0.35, 0.0))) + tr_lamps(tW, n);
  ALBEDO = tr_air(base * (sun * (0.18 + 0.62 * max(nl, 0.0)) + amb) + through * sun * 0.42 * max(-nl * 0.5 + 0.5, 0.0) * (0.4 + 0.6 * max(dot(-v, tr_sunDir), 0.0)) + sun * 0.02 * pow(1.0 - nv, 3.0), tW);
  ALPHA = t.a;
  ALPHA_SCISSOR_THRESHOLD = 0.450000;
}
