// affiches-port.gdshaderinc -- src/render/affiches.ts afficheMaterial, HAND-PORTED (StandardMaterial: the set's page, both faces, zOffset -2; lit by traced.gdshaderinc: paper by the street, the lit boxes by their own lamps).
// Used by godot/src/ground_port.h for the "affiche:lit" and "affiche:paper" parts (affiches_port.h).

#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float PAPER_ALB = 0.8;
const float BOX_NIGHT = 0.85;   // a lit box after dark, in what the eye sees as white
varying vec3 tW;
uniform sampler2D page : filter_linear_mipmap_anisotropic, repeat_disable;
uniform float glow = 0.9;   // (unused now; the caller still sets it)
uniform float litBox = 0.0;
void vertex() {
  vec4 w = (bjs_F * MODEL_MATRIX) * vec4(VERTEX, 1.0); tW = w.xyz;
  vec4 q = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * w;
  q.z += PROJECTION_MATRIX[3].z * 0.0006;   // the TS's polygon offset: the paper lies on its board (depth alone, never xy or w)
  POSITION = q;
}
void fragment() {
  vec3 c = tr_lin(texture(page, UV).rgb), v = normalize(tr_eye - tW), fn = normalize(cross(dFdy(tW), dFdx(tW))); if (dot(fn, v) < 0.0) fn = -fn;
  TrMat m = tr_mat(c * PAPER_ALB, mix(0.7, 0.12, litBox));   // (a box has glass before its paper)
  ALBEDO = tr_air(tr_lit(m, tW, fn, fn, v) + c * litBox * tr_night * BOX_NIGHT * tr_unexpose, tW);
}
