// rain.gdshaderinc — falling drops, by hand for the traced renderer (rain_port.h; notes: build/live/notes/rain.md). Every drop stands still in the city's air and falls through a box that wraps round the eye,
// so riding draws the streaks out toward the rider by itself. Light: the sky's, and the lamps and headlights it passes (their cones show). Nothing under a roof: the height grid says so.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./traced.gdshaderinc"
uniform vec3 shift;        // how far the drops have come against the eye, modulo 72 m (all boxes divide it)
uniform vec3 vel;          // their way against the eye, m/s
uniform float open_s;      // s: how long the eye holds a drop: the streak's length
uniform float gain;        // how bright against the sky
uniform float dense;       // alpha of all
varying vec3 vP;
varying vec4 vS;           // across -1..1, along 0..1, alpha, distance
void vertex() {
  vec3 box = vec3(CUSTOM0.x, CUSTOM0.x * 0.5, CUSTOM0.x), p = mod(VERTEX * box + shift, box) - box * 0.5; p.y += box.y * 0.12;
  vec3 eye = (bjs_F * MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz, q = p - vel * open_s * CUSTOM0.w * UV.y;
  mat4 V = VIEW_MATRIX * bjs_F; vec3 a = (V * vec4(eye + p, 1.0)).xyz, b = (V * vec4(eye + p - vel * open_s * CUSTOM0.w, 1.0)).xyz, c = mix(a, b, UV.y);
  float d = length(c), px = 2.0 * d / (PROJECTION_MATRIX[1][1] * 800.0), w = max(CUSTOM0.y, px * 0.8); vec3 s = cross(b - a, c); s /= max(length(s), 1e-5);
  vec3 e = 1.0 - abs(p - vec3(0.0, box.y * 0.12, 0.0)) / (box * 0.5);
  float k = CUSTOM0.z * dense * min(1.0, CUSTOM0.y / w * 1.6) * smoothstep(0.0, 0.2, min(e.x, e.z)) * smoothstep(0.0, 0.1, e.y) * smoothstep(0.7, 2.2, d);
  vP = eye + q; vS = vec4(UV.x, UV.y, k, d); POSITION = PROJECTION_MATRIX * vec4(c + s * UV.x * w * 0.5, 1.0);
}
void fragment() {
  if (vS.z < 0.004) discard;
  uvec4 h, v; ivec3 at; if (tr_on && tr_at(vP.xz, h, v, at) < 2) { if ((h.z > 0u && tr_y(h.w) > vP.y - 0.2) || (h.y > 0u && tr_y(h.y) > vP.y)) discard; }
  vec3 c = tr_skyUp * gain; int N = int(tr_lampN);
  for (int i = 0; i < N; i++) { vec4 L = tr_lamp(i); vec3 l = L.xyz - vP; float d2 = dot(l, l), r2 = L.w * L.w; if (d2 > r2) continue; float k = 1.0 - d2 / r2; c += tr_lampC(i).rgb * k * k * 0.9 / (1.0 + d2 * 0.06); }
  ALBEDO = tr_air(c, vP); ALPHA = clamp(vS.z * (1.0 - vS.x * vS.x) * sin(vS.y * 3.14159), 0.0, 1.0);
}
