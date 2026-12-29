// Shared body of the near-grass port (src/render/grass-near.ts COMMON + GRASS_FIELD_GLSL from render/grass-glsl.ts), Godot 4.
// Babylon coords are kept inside the shaders (planar p = (x, z_babylon)); the final world position is (x, y, -z).
// SUBSTITUTES (the dump has no mask / height textures): maskType() is a hash-noise of the 1 m cell (or forceType),
// groundY() is the camera's height minus eyeH (or baseY when it is set above -500).
uniform vec3 sunDir = vec3(-0.42, -0.72, -0.55);   // light travel direction, Babylon z (the game passes its negation, as here)
uniform vec3 sunColour = vec3(1.16, 1.05, 0.87);
uniform vec3 skyColour = vec3(0.42, 0.47, 0.58);
uniform vec3 fogColour = vec3(0.72, 0.76, 0.82);
uniform float fogDensity = 0.0012;
uniform float expo = 1.0;
uniform float forceType : hint_range(0, 4) = 0.0;  // 0 = noise mask; 1..4 = that grass type everywhere
uniform float maskScale = 45.0;                    // metres per noise cell of the stand-in mask
uniform float baseY = -1000.0;
uniform float eyeH = 1.8;
uniform vec4 uCH = vec4(0.045, 0.07, 0.16, 0.55);
uniform vec4 uCW = vec4(0.16, 0.2, 0.3, 0.55);
uniform vec4 uCWind = vec4(0.0, 0.15, 0.35, 0.8);
uniform vec4 uStraw = vec4(0.0, 0.02, 0.22, 0.4);
const float HMIN = 0.35;

float hash12(vec2 p) { vec3 p3 = fract(vec3(p.xyx) * 0.1031); p3 += dot(p3, p3.yzx + 33.33); return fract((p3.x + p3.y) * p3.z); }
float hash13(vec3 p3) { p3 = fract(p3 * 0.1031); p3 += dot(p3, p3.zyx + 31.32); return fract((p3.x + p3.y) * p3.z); }
vec2 hash22(vec2 p) { vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973)); p3 += dot(p3, p3.yzx + 33.33); return fract((p3.xx + p3.yz) * p3.zy); }
float vnoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash12(i), hash12(i + vec2(1.0, 0.0)), f.x), mix(hash12(i + vec2(0.0, 1.0)), hash12(i + vec2(1.0, 1.0)), f.x), f.y);
}
// the real grass mask (render/grass-mask.ts rasters, one byte per 1 m cell, 0..4) and ground heights, when the bench
// gives them (Babylon x, z; origin x0, z0 and size in metres)
uniform sampler2D uMask : filter_nearest;
uniform vec4 uMaskO = vec4(0.0);   // x0, z0, width, depth (m)
uniform sampler2D uHeight : filter_linear;
uniform vec4 uHeightO = vec4(0.0);
float maskType(vec2 p) {
  if (forceType > 0.5) return floor(forceType + 0.5);
  if (uMaskO.z > 0.0) { vec2 m = (p - uMaskO.xy) / uMaskO.zw; return any(lessThan(m, vec2(0.0))) || any(greaterThan(m, vec2(1.0))) ? 0.0 : floor(texture(uMask, m).r * 255.0 + 0.5); }
  float n = vnoise((floor(p) + 0.5) / maskScale + 3.1);
  return n < 0.3 ? 0.0 : n < 0.42 ? 2.0 : n < 0.56 ? 3.0 : 4.0;
}
float pick(vec4 v, float t) { return t < 1.5 ? v.x : t < 2.5 ? v.y : t < 3.5 ? v.z : v.w; }
float groundY(vec2 p, vec3 cam) { if (uHeightO.z > 0.0) return texture(uHeight, clamp((p - uHeightO.xy) / uHeightO.zw, 0.0, 1.0)).r; return baseY > -500.0 ? baseY : cam.y - eyeH; }
vec3 lightUp(vec3 n) {
  float ndl = dot(n, -sunDir * vec3(1.0, 1.0, 1.0));
  return skyColour * (0.5 + 0.5 * n.y) + sunColour * max(ndl, 0.0);
}
vec3 applyFog(vec3 c, float d) { return mix(c, fogColour, clamp(1.0 - exp(-d * fogDensity), 0.0, 1.0)); }
vec2 windAt(vec2 p, float t) {
  float g = sin(dot(p, vec2(0.55, 0.35)) - t * 1.4) * 0.5 + 0.5;
  float n = vnoise(p * 0.09 + vec2(t * 0.25, 0.0));
  return vec2(0.8, 0.6) * (0.25 + 0.75 * g) * (0.5 + 0.8 * n);
}

// ---- GRASS_FIELD_GLSL (render/grass-glsl.ts) with GR constants inlined
float gHash(vec2 p) { p = mod(p, 997.0); vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float gNoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(gHash(i), gHash(i + vec2(1.0, 0.0)), f.x), mix(gHash(i + vec2(0.0, 1.0)), gHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
vec4 grassField(vec2 p, float t) {
  float amt = pick(vec4(0.0, 0.0, 0.32, 0.50), t);
  float m1 = gNoise(p / 57.0);
  float m2 = gNoise(p / 19.0 + 7.3);
  float mm = m1 * 0.6 + m2 * 0.4;
  float dry = smoothstep(0.80 - amt * 0.8, 1.0 - amt * 0.8, mm) * step(0.001, amt);
  vec3 greenC = t > 3.5 ? vec3(0.30, 0.32, 0.13) : vec3(0.22, 0.26, 0.12);
  vec3 dryC = t > 3.5 ? vec3(0.47, 0.41, 0.25) : vec3(0.40, 0.34, 0.19);
  greenC = mix(greenC, vec3(0.28, 0.29, 0.17), smoothstep(0.45, 0.8, m2) * pick(vec4(0.0, 0.22, 0.7, 0.7), t));
  vec3 c = mix(greenC, dryC, dry);
  float m3 = gNoise(p / 5.5 + 13.1);
  float calm = pick(vec4(0.12, 0.28, 1.0, 1.0), t);
  float lum = (1.0 + (m1 - 0.5) * 0.40 * pick(vec4(0.25, 0.55, 1.0, 1.0), t)) * (1.0 + (m2 - 0.5) * 0.34 * calm) * (1.0 + (m3 - 0.5) * 0.42 * calm);
  float wearOdds = pick(vec4(0.0, 0.04, 1.0, 0.2), t);
  float wear = smoothstep(0.72, 0.9, gNoise(p / 7.0 + 21.7) * 0.7 + m3 * 0.3) * wearOdds;
  float tall = t < 2.5 ? 0.85 + 0.15 * m3 : t < 3.5 ? mix(0.45, 1.0, m2) : 0.3 + 0.7 * smoothstep(0.2, 0.7, m3);
  return vec4(c * lum, tall * (1.0 - 0.9 * wear));
}
