// metrosign-port.gdshaderinc -- src/render/metrosigns.ts signMaterial, HAND-PORTED (StandardMaterial: the lettered pill texture as diffuse with its alpha, emissive
// 0.35,0.33,0.3, specular off, backFaceCulling off, fog). Painted by runtime/tools/metrosign-atlas.mjs; loaded flipped (the DynamicTexture's invertY), so UV is the TS's.
// The pill's corners are transparent so the model's oval rim shows round it. Used by godot/src/ground_port.h for the "metroSign" parts.

#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"

varying vec3 tW;
uniform sampler2D sign : filter_linear_mipmap, repeat_disable;
uniform vec3 fogColour;
uniform float fogDensity;

void vertex() {
  mat4 world = bjs_F * MODEL_MATRIX;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F;
  vec4 q = viewProjection * world * vec4(VERTEX, 1.0);
  tW = (world * vec4(VERTEX, 1.0)).xyz;
  POSITION = q;
}

void fragment() {
  vec4 t = texture(sign, UV); if (t.a < 0.5) discard;
  vec3 fn = normalize(cross(dFdy(tW), dFdx(tW))); if (dot(fn, tr_eye - tW) < 0.0) fn = -fn; vec3 v = normalize(tr_eye - tW);
  ALBEDO = tr_air(tr_lit(tr_mat(tr_lin(t.rgb) * 0.9, 0.25), tW, fn, fn, v), tW);   // enamel
}
