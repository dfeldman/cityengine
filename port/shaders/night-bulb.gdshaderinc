// night-bulb.gdshaderinc — geo/night_lights.hpp: fairy-light bulbs, the lenses of path lights and one soft glow a lit tree. A corner: position = the bulb's middle, uv +-1, CUSTOM0 = colour, half its size in m.
// A bulb is never smaller than NB_DOTS and as much paler instead (no shimmer); it goes between NB_FAR.x and .y m while its tree's glow comes. Night: additive. NB_DAY (night-bulb-day): small pale glass, near only.
#ifdef NB_DAY
#define TRACED_DONE 1
#endif
#include "./bjs-common.gdshaderinc"
const float NB_DOTS = 2.0;               // half the least width, dots; so small a bulb has a flat top (below), or its light would jump from dot to dot
const vec2 NB_FAR = vec2(38.0, 85.0);    // m
const vec2 NB_LENS = vec2(120.0, 180.0); // m: path lights go
const float NB_GAIN = 7.0;               // a small bulb's light at night, over a street lamp's halo
const float NB_GLASS = 0.62;             // by day: size against the glow at night
varying vec4 vC; varying vec3 vS; varying vec3 vP;
uniform float night;
uniform float fogDensity;
void vertex() {
  vec4 c = BJS_COLOR; mat4 w = bjs_F * MODEL_MATRIX; vec3 p = (w * vec4(VERTEX, 1.0)).xyz; mat4 view = VIEW_MATRIX * bjs_F; float d = length((view * vec4(p, 1.0)).xyz);
  float dot_ = 2.0 * d / (abs(PROJECTION_MATRIX[1][1]) * VIEWPORT_SIZE.y), a = c.a, k = 1.0;
#ifdef NB_DAY
  a *= NB_GLASS;
#endif
  if (c.a > 0.3) k = smoothstep(NB_FAR.x, NB_FAR.y, d); else if (c.a > 0.1) k = 1.0 - smoothstep(NB_LENS.x, NB_LENS.y, d); else k = 1.0 - smoothstep(NB_FAR.x, NB_FAR.y, d);
  float h = max(a, NB_DOTS * dot_); k *= a * a / (h * h); if (k <= 0.002) h = 0.0;
  if (c.a < 0.1) k *= NB_GAIN;
  vec3 right = vec3(view[0][0], view[1][0], view[2][0]), up = vec3(view[0][1], view[1][1], view[2][1]); p += (right * UV.x + up * UV.y) * h;
  vC = vec4(c.rgb, k); vS = vec3(UV, a / max(h, 1e-4)); vP = p; POSITION = PROJECTION_MATRIX * view * vec4(p, 1.0);
}
void fragment() {
  float r = length(vS.xy), d = length(vP - tr_eye);
#ifdef NB_DAY
  vec3 n = normalize(tr_eye - vP); float in_ = 1.0 - smoothstep(0.75, 1.0, r);
  ALBEDO = tr_air(mix(vec3(0.42), vC.rgb * 0.4, 0.3) * tr_ambient(vP, n), vP); ALPHA = in_ * min(1.0, vC.a / NB_GAIN) * 0.8;
#else
  float q = max(0.0, 1.0 - r * r), k = mix(q * q * 0.6, pow(max(0.0, 1.0 - r), 2.2), smoothstep(0.6, 1.0, vS.z)) * vC.a * night * exp(-d * fogDensity);
  ALBEDO = bjs_lin(vC.rgb) * k * EMIT_GAIN_POOL; ALPHA = 1.0;
#endif
}
