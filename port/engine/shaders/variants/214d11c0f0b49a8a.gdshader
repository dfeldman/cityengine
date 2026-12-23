#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, depth_draw_opaque, cull_back;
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
  TrMat m = tr_mat(base, 0.9); vec3 nb = n; vec2 bu = UV * 1.3, bx = dFdx(bu), by = dFdy(bu); vec3 px = dFdx(tW), py = dFdy(tW);
  if (bark >= 0 && tr_scans) { float see = tr_seen(bx, by); if (see > 0.01) { TrPic q = tr_picFree(bark, bu, bx, by); vec3 a = cross(py, n), b = cross(n, px), T = a * bx.x + b * by.x, B = a * bx.y + b * by.y; float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-12));
    float dk = dot(q.rel, vec3(0.333)); m.alb *= mix(vec3(1.0), q.rel * mix(1.0, dk, 0.6), see); m.ao = mix(1.0, clamp(0.35 + 0.65 * dk, 0.3, 1.0), see); nb = normalize(n + (T * q.lean.x - B * q.lean.y) * k * 1.2 * see); m.rough = mix(m.rough, q.rough, see); } }
  ALBEDO = tr_air(tr_lit(m, tW, n, nb, v), tW);
}
