// mural.gdshaderinc — a wall painting (geo/murals.hpp): matt paint on plaster, lit by traced.gdshaderinc like the wall it is on.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float MURAL_FADE = 0.86;    // sun-bleached a little
const float MURAL_SAT = 0.9;
varying vec3 tW; varying vec3 tN;
uniform sampler2D page : filter_linear_mipmap_anisotropic, repeat_disable;
void vertex() {
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); tW = q.xyz; tN = mat3(w) * NORMAL; UV = UV;
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
}
void fragment() {
  vec3 c = tr_lin(texture(page, UV).rgb), n = normalize(tN), v = normalize(tr_eye - tW);
  c = mix(vec3(dot(c, vec3(0.3, 0.59, 0.11))), c, MURAL_SAT) * MURAL_FADE;
  c *= 0.9 + 0.2 * tr_noise(vec2(dot(tW.xz, vec2(-n.z, n.x)), tW.y) * 9.0);   // the plaster under it
  ALBEDO = tr_air(tr_lit(tr_mat(c, 0.85), tW, n, n, v), tW);
}
