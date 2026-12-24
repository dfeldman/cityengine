// rain-splash.gdshaderinc — where the drops land (rain_port.h Splash): 0 a crown, 1 a drip from an edge, 2 a puff of spray behind a wheel. One quad an instance; the place is the transform's origin, its first column the way it goes (m/s),
// its second: size (m), life (s), fall (m). INSTANCE_CUSTOM: born (s, the clock of `now`), kind, seed, strength.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./traced.gdshaderinc"
uniform float now;
uniform float gain;
varying vec3 vP;
varying vec4 vS;    // x, y, age 0..1, kind
varying vec3 vK;    // seed, alpha, -
void vertex() {
  mat4 M = bjs_F * MODEL_MATRIX; vec3 o = M[3].xyz, go = M[0].xyz, z = MODEL_MATRIX[1].xyz; float age = (now - INSTANCE_CUSTOM.x) / max(z.y, 0.01), t = age * z.y, kind = INSTANCE_CUSTOM.y, s = z.x;
  mat4 V = VIEW_MATRIX * bjs_F; vec3 up = (V * vec4(0.0, 1.0, 0.0, 0.0)).xyz, ey = (V * vec4(o, 1.0)).xyz, rt = normalize(cross(up, -ey)); vec2 q = UV;
  vec3 c = o + go * t; float k = INSTANCE_CUSTOM.w * step(0.0, age) * step(age, 1.0);
  if (kind < 0.5) c.y += s * 0.42; else if (kind < 1.5) { c.y -= min(4.9 * t * t, z.z); rt *= 0.010 / s; } else { s *= 0.35 + 1.1 * sqrt(clamp(age, 0.0, 1.0)); c.y += s * 0.25 - 0.8 * t * t; vec3 n = normalize(ey); up = normalize(cross(n, rt)) * -1.0; if (up.y < 0.0) up = -up; }
  vec3 e = (V * vec4(c, 1.0)).xyz + (rt * q.x + up * q.y) * s * 0.5; if (k <= 0.0) e = vec3(0.0, 0.0, 10.0);
  float d = length(ey); vP = c; vS = vec4(q, age, kind); vK = vec3(INSTANCE_CUSTOM.z, k * smoothstep(0.35, 0.9, d + (kind < 0.5 ? 0.4 : 0.0)), d); POSITION = PROJECTION_MATRIX * vec4(e, 1.0);
}
void fragment() {
  float a = 0.0, t = clamp(vS.z, 0.0, 1.0); vec2 q = vS.xy;
  if (vS.w < 0.5) {   // a ring that opens on the ground, and drops thrown up on arcs
    vec2 r = vec2(q.x, (q.y + 0.84) * 3.4); float R = 0.15 + 0.75 * t; a = 0.55 * smoothstep(0.16, 0.0, abs(length(r) - R)) * (1.0 - t);
    for (int i = 0; i < 6; i++) { float f = float(i), h = fract(vK.x * 7.13 + f * 0.381), g = fract(vK.x * 3.7 + f * 0.617), x = (f - 2.5) / 2.5 * (0.45 + 0.5 * h) * t, y = -0.8 + (2.2 + 2.4 * g) * t - (3.4 + 1.2 * h) * t * t; a = max(a, smoothstep(0.13, 0.03, length(q - vec2(x, y))) * (1.0 - t * 0.6)); }
    a = max(a, 0.5 * smoothstep(0.30, 0.0, length((q - vec2(0.0, -0.62)) * vec2(1.0, 0.7))) * smoothstep(0.35, 0.0, t));
  } else if (vS.w < 1.5) a = (1.0 - q.x * q.x) * (1.0 - q.y * q.y);
  else { float n = tr_noise(q * 2.3 + vK.x * 40.0 + vec2(0.0, -t * 2.0)), f = tr_noise(q * 9.0 + vK.x * 90.0); a = smoothstep(1.0, 0.1, length(q)) * (0.25 + 0.6 * n + 0.45 * f) * (1.0 - t) * smoothstep(0.0, 0.08, t); }
  a *= vK.y; if (a < 0.01) discard;
  vec3 c = tr_skyUp * gain; int N = int(tr_lampN);
  for (int i = 0; i < N; i++) { vec4 L = tr_lamp(i); vec3 l = L.xyz - vP; float d2 = dot(l, l), r2 = L.w * L.w; if (d2 > r2) continue; float k = 1.0 - d2 / r2; c += tr_lampC(i).rgb * k * k * 0.5 / (1.0 + d2 * 0.06); }
  ALBEDO = tr_air(c, vP); ALPHA = clamp(a, 0.0, 1.0);
}
