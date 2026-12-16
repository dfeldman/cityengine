// metrosign-port.gdshaderinc -- src/render/metrosigns.ts signMaterial, HAND-PORTED (StandardMaterial: the lettered pill texture as diffuse with its alpha, emissive
// 0.35,0.33,0.3, specular off, backFaceCulling off, fog). Painted by port/tools/metrosign-atlas.mjs; loaded flipped (the DynamicTexture's invertY), so UV is the TS's.
// The pill's corners are transparent so the model's oval rim shows round it. Used by godot/src/ground_port.h for the "metroSign" parts.

#include "./bjs-common.gdshaderinc"

varying float vDepth;
uniform sampler2D sign : filter_linear_mipmap, repeat_disable;
uniform vec3 fogColour;
uniform float fogDensity;

void vertex() {
  mat4 world = bjs_F * MODEL_MATRIX;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F;
  vec4 q = viewProjection * world * vec4(VERTEX, 1.0);
  vDepth = q.w;
  POSITION = q;
}

void fragment() {
  vec4 t = texture(sign, UV);
  if (t.a < 0.5) discard;
  float fog = 1.0 - exp(-vDepth * fogDensity);
  ALBEDO = bjs_lin(mix(t.rgb, fogColour, clamp(fog, 0.0, 1.0)));
}
