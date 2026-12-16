// flags-port.gdshaderinc -- src/render/flags.ts flagMaterial (flags.ts:589), HAND-PORTED (the TS is a Babylon StandardMaterial: the atlas as diffuseTexture, emissive 0.6,
// disableLighting, backFaceCulling off, fog). With lighting off Babylon's colour is clamp(diffuse + emissive) * texture = the texture, then fog; so: the atlas, unlit,
// both faces, mixed to the fog by depth like the other ported unlit materials. The TS cloth is still (its wave is baked in the geometry); the port adds a gust sway:
// CUSTOM0.r is the metres this vertex may move along its (horizontal) normal, 0 at the hoist, flags_port.cpp. Used by godot/src/ground_port.h for the "flags" parts.
// The atlas is loaded flipped (the TS DynamicTexture's invertY), so UV is the TS's own.

#include "./bjs-common.gdshaderinc"

varying vec2 vUV;
varying float vDepth;
uniform sampler2D atlas : filter_linear_mipmap, repeat_disable;
uniform vec3 fogColour;
uniform float fogDensity;
uniform float gust = 1.0;      // 0 = a still cloth (the TS's)

void vertex() {
  vec3 p = VERTEX;
  float sway = CUSTOM0.r;
  if (sway > 0.0) {
    // a wave running down the cloth, out of step from one pole to the next (the world position seeds it)
    float ph = TIME * 3.1 - (p.x + p.z) * 1.7;
    p += NORMAL * sway * gust * (0.6 * sin(ph) + 0.4 * sin(ph * 1.9 + 1.3));
  }
  mat4 world = bjs_F * MODEL_MATRIX;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F;
  vec4 q = viewProjection * world * vec4(p, 1.0);
  vUV = UV;
  vDepth = q.w;
  POSITION = q;
}

void fragment() {
  vec3 c = texture(atlas, vUV).rgb;
  float fog = 1.0 - exp(-vDepth * fogDensity);
  ALBEDO = bjs_lin(mix(c, fogColour, clamp(fog, 0.0, 1.0)));
}
