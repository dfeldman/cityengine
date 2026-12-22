// affiches-port.gdshaderinc -- src/render/affiches.ts afficheMaterial, HAND-PORTED (StandardMaterial: the set's page, unlit, its own glow, both faces, fog, zOffset -2).
// Used by godot/src/ground_port.h for the "affiche:lit" and "affiche:paper" parts (affiches_port.h).

#include "./bjs-common.gdshaderinc"

varying float vDepth;
uniform sampler2D page : filter_linear_mipmap_anisotropic, repeat_disable;
uniform float glow = 0.9;
uniform vec3 fogColour;
uniform float fogDensity;

void vertex() {
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F;
  vec4 q = viewProjection * (bjs_F * MODEL_MATRIX) * vec4(VERTEX, 1.0);
  vDepth = q.w;
  q.z += PROJECTION_MATRIX[3].z * 0.0006;   // the TS's polygon offset: the paper lies on its board (depth alone, never xy or w)
  POSITION = q;
}

void fragment() {
  vec3 c = texture(page, UV).rgb * glow * vec3(1.0, 1.0, 0.97);
  float d = vDepth * fogDensity;
  ALBEDO = bjs_lin(mix(c, fogColour, clamp(1.0 - exp(-d), 0.0, 1.0)));
}
