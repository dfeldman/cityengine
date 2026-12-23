// flags-port.gdshaderinc -- src/render/flags.ts flagMaterial (flags.ts:589), HAND-PORTED (the TS is a Babylon StandardMaterial: the atlas as diffuseTexture, emissive 0.6,
// disableLighting, backFaceCulling off, fog). With lighting off Babylon's colour is clamp(diffuse + emissive) * texture = the texture, then fog; so: the atlas, unlit,
// both faces, mixed to the fog by depth like the other ported unlit materials. The TS cloth is still (its wave is baked in the geometry); the port adds a gust sway:
// CUSTOM0.r is the metres this vertex may move along its (horizontal) normal, 0 at the hoist, flags_port.cpp. Used by godot/src/ground_port.h for the "flags" parts.
// The atlas is loaded flipped (the TS DynamicTexture's invertY), so UV is the TS's own.

#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"

varying vec2 vUV;
varying vec3 tW;
const float CLOTH_THROUGH = 0.45;
uniform sampler2D atlas : filter_linear_mipmap, repeat_disable;
uniform vec3 fogColour;
uniform float fogDensity;
uniform float gust = 1.0;      // 0 = a still cloth (the TS's)

const float FLAG_PACE = 4.6;   // radians a second (3.1 looked slow: owner)
void vertex() {
  vec3 p = VERTEX;
  float sway = CUSTOM0.r;
  if (sway > 0.0) {
    // a wave running down the cloth, out of step from one pole to the next (the world position seeds it)
    float ph = TIME * FLAG_PACE - (p.x + p.z) * 1.7;
    p += NORMAL * sway * gust * (0.6 * sin(ph) + 0.4 * sin(ph * 1.9 + 1.3));
  }
  mat4 world = bjs_F * MODEL_MATRIX;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F;
  vec4 q = viewProjection * world * vec4(p, 1.0);
  vUV = UV;
  tW = (world * vec4(p, 1.0)).xyz;
  POSITION = q;
}

void fragment() {
  vec3 fn = normalize(cross(dFdy(tW), dFdx(tW))); if (dot(fn, tr_eye - tW) < 0.0) fn = -fn; vec3 v = normalize(tr_eye - tW);
  vec3 c = tr_lin(texture(atlas, vUV).rgb); vec3 lit = tr_lit(tr_mat(c * 0.9, 0.8), tW, fn, fn, v);
  lit += c * tr_sun * tr_sunSeen(tW, tr_sunDir, true) * CLOTH_THROUGH * max(-dot(fn, tr_sunDir), 0.0);   // thin cloth against the sun
  ALBEDO = tr_air(lit, tW);
}
