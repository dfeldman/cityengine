// rain-splash.gdshaderinc — where the drops land (rain_port.h Splash): 0 a crown, 1 a drip from an edge, 2 a puff of spray behind a wheel. One quad an instance; the place is the transform's origin, its first column the way it goes (m/s),
// its second: size (m), life (s), fall (m); its third: x 0 open air, 1 under a deck, 2 in a tube.
// splash_port.h (wheels and feet in puddles): 3 a ring on the water, 4 a piece of the curling sheet a wheel throws aside (first column: the way the wheel came since the last piece; size: how wide for its height; fall: the rim's speed up; third column y: seconds since the last piece, its sign the side; z: metres run; seed: strength at the older end), 5 a drop on its arc, 6 the wet track behind it. INSTANCE_CUSTOM: born (s, the clock of `now`), kind, seed, strength.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
uniform float now;
uniform float gain;
const float SHEET_A = 1.0, SHEET_RIM = 1.3, DROP_LIGHT = 1.9, PUFF_A = 0.13, RING_A = 0.2;   // how thick the water looks, its bright rim, the drops, the mist, the rings
const float SPLASH_TUBE = 1.0;   // the light on drops in a tunnel, from its own lamps
varying vec3 vP;
varying vec4 vS;    // x, y, age 0..1, kind
varying float vIn;
varying vec3 vK;    // seed, alpha, -
void vertex() {
  mat4 M = bjs_F * MODEL_MATRIX; vec3 o = M[3].xyz, go = M[0].xyz, z = MODEL_MATRIX[1].xyz; float age = (now - INSTANCE_CUSTOM.x) / max(z.y, 0.01), t = age * z.y, kind = INSTANCE_CUSTOM.y, s = z.x;
  mat4 V = VIEW_MATRIX * bjs_F; vec3 up = (V * vec4(0.0, 1.0, 0.0, 0.0)).xyz, ey = (V * vec4(o, 1.0)).xyz, rt = normalize(cross(up, -ey)); vec2 q = UV;
  vec3 c = o + go * t; float k = INSTANCE_CUSTOM.w * step(0.0, age) * step(age, 1.0);
  if (kind < 0.5) c.y += s * 0.42; else if (kind < 1.5) { c.y -= min(4.9 * t * t, z.z); rt *= 0.010 / s; } else { s *= 0.35 + 1.1 * sqrt(clamp(age, 0.0, 1.0)); c.y += s * 0.25 - 0.8 * t * t; vec3 n = normalize(ey); up = normalize(cross(n, rt)) * -1.0; if (up.y < 0.0) up = -up; }
  vec3 e = (V * vec4(c, 1.0)).xyz + (rt * q.x + up * q.y) * s * 0.5; if (kind > 3.5 && kind < 4.5) k = max(INSTANCE_CUSTOM.w, INSTANCE_CUSTOM.z) * step(0.0, age); if (k <= 0.0) e = vec3(0.0, 0.0, 10.0);
  if (kind > 2.5 && k > 0.0) {
    s = z.x; vec3 vel = go, side; up = (V * vec4(0.0, 1.0, 0.0, 0.0)).xyz;
    if (kind < 3.5) { e = (V * vec4(o + vec3(q.x, 0.0, q.y) * s, 1.0)).xyz * 0.993; }
    else if (kind < 4.5) {   // every point flies as a drop thrown from the wheel when it was there: low ones flat and wide, the rim steep and high
      vec3 x3 = MODEL_MATRIX[2].xyz; float old = q.x < 0.0 ? 1.0 : 0.0, sd = sign(x3.y), T = t + old * abs(x3.y), L = length(go.xz), ks = mix(INSTANCE_CUSTOM.w, INSTANCE_CUSTOM.z, old), run = x3.z - L * old, p = q.y * 0.5 + 0.5;
      vec3 dir = vec3(go.x, 0.0, go.z) / max(L, 1e-4); side = vec3(dir.z, 0.0, -dir.x) * sd; float th = mix(0.10, 1.10, p), v = z.z * 1.13 * sqrt(max(ks, 0.0)) * (1.0 + 0.13 * sin(run * 7.3 + sd) + 0.09 * sin(run * 17.1 + sd * 2.0));
      c = o - dir * L * old + side * (0.04 + v * cos(th) * z.x * T) + dir * min(L / max(abs(x3.y), 0.001), 14.0) * 0.9 * T; c.y += max(v * sin(th) * T - 4.9 * T * T, 0.0); e = (V * vec4(c, 1.0)).xyz;
      age = T / max(z.y * sqrt(max(ks, 0.05)), 0.05); q = vec2(run, p); k = smoothstep(0.0, 0.35, ks) * step(age, 1.4); }
    else if (kind < 5.5) { c.y -= 4.9 * t * t; vel.y -= 9.8 * t; e = (V * vec4(c, 1.0)).xyz; float w = max(s, -e.z * 0.0032); vec3 ax = (V * vec4(vel, 0.0)).xyz; k *= sqrt(s / w); float run = max(w, length(ax) * 0.013); ax = normalize(ax + 1e-5); e += normalize(cross(ax, -e) + 1e-6) * q.x * w * 0.5 + ax * q.y * run * 0.5; }
    else { side = normalize(vec3(go.z, 0.0, -go.x) + 1e-5); c = o; e = (V * vec4(o + go * q.y * 0.5 + side * q.x * s * 0.5, 1.0)).xyz * 0.993; }
  }
  vIn = MODEL_MATRIX[2].x;
  float d = length(ey); vP = c; vS = vec4(q, age, kind); vK = vec3(INSTANCE_CUSTOM.z, k * smoothstep(0.35, 0.9, d + (kind < 0.5 ? 0.4 : 0.0)), d); POSITION = PROJECTION_MATRIX * vec4(e, 1.0);
}
void fragment() {
  float dark = 1.0, a = 0.0, t = clamp(vS.z, 0.0, 1.0); vec2 q = vS.xy;
  if (vS.w < 0.5) {   // a ring that opens on the ground, and drops thrown up on arcs
    vec2 r = vec2(q.x, (q.y + 0.84) * 3.4); float R = 0.15 + 0.75 * t; a = 0.55 * smoothstep(0.16, 0.0, abs(length(r) - R)) * (1.0 - t);
    for (int i = 0; i < 6; i++) { float f = float(i), h = fract(vK.x * 7.13 + f * 0.381), g = fract(vK.x * 3.7 + f * 0.617), x = (f - 2.5) / 2.5 * (0.45 + 0.5 * h) * t, y = -0.8 + (2.2 + 2.4 * g) * t - (3.4 + 1.2 * h) * t * t; a = max(a, smoothstep(0.13, 0.03, length(q - vec2(x, y))) * (1.0 - t * 0.6)); }
    a = max(a, 0.5 * smoothstep(0.30, 0.0, length((q - vec2(0.0, -0.62)) * vec2(1.0, 0.7))) * smoothstep(0.35, 0.0, t));
  } else if (vS.w < 1.5) a = (1.0 - q.x * q.x) * (1.0 - q.y * q.y);
  else if (vS.w > 2.5) {
    if (vS.w < 3.5) { float r = length(q), R = 0.12 + 0.8 * t, b = (r - R) / 0.09, b2 = (r - R * 0.55) / 0.07; dark = sin(b * 2.4) * exp(-b * b) + 0.6 * sin(b2 * 2.4) * exp(-b2 * b2); vec3 to = normalize(tr_eye - vP); a = RING_A * abs(dark) * (1.0 - t) * smoothstep(0.0, 0.1, t) * step(r, 1.0) * (0.25 + 0.75 * abs(dot(q / max(r, 0.01), normalize(to.xz + 1e-4)))) * (0.5 + tr_noise(vP.xz * 3.0)); dark = max(dark, 0.12) * 1.3; }
    else if (vS.w < 4.5) {   // threads of water up the sheet, torn into holes from the rim down as it ages
      float n = tr_noise(vec2(q.x * 9.0, q.y * 2.4 - vS.z * 1.6)), f = tr_noise(vec2(q.x * 31.0, q.y * 7.0 - vS.z * 4.0)), g = tr_noise(vec2(q.x * 70.0, q.y * 22.0 - vS.z * 7.0)), top = 0.74 + 0.26 * tr_noise(vec2(q.x * 6.5, 3.0)), m = n * 0.55 + f * 0.45, cut = mix(-0.05, 0.72, t) + 0.16 * q.y;
      float body = smoothstep(cut, cut + 0.13, m) * smoothstep(top + 0.03, top - 0.03, q.y), rim = smoothstep(0.17, 0.0, abs(q.y - top + 0.07)); a = SHEET_A * body * (0.42 + 0.55 * f + 0.6 * rim) * smoothstep(1.4, 0.7, vS.z); dark = 0.3 + 1.0 * n * f * 2.0 + SHEET_RIM * rim + 2.2 * smoothstep(0.66, 0.9, g) + 0.7 * smoothstep(0.6, 0.85, f); }
    else if (vS.w < 5.5) { float r = length(q); a = smoothstep(1.0, 0.4, r); dark = 0.55 + DROP_LIGHT * smoothstep(0.7, 0.1, length(q - vec2(-0.25, 0.3))) + 0.5 * step(0.75, vK.x); }
    else { a = 0.5 * smoothstep(1.0, 0.5, abs(q.x)) * smoothstep(1.0, 0.8, abs(q.y)) * (1.0 - t) * (0.6 + 0.6 * tr_noise(vP.xz * 9.0 + q * 2.0)); dark = 0.05 + 0.9 * pow(1.0 - clamp(normalize(tr_eye - vP).y, 0.0, 1.0), 3.0); }
  }
  else { float n = tr_noise(q * 2.3 + vK.x * 40.0 + vec2(0.0, -t * 2.0)), f = tr_noise(q * 9.0 + vK.x * 90.0); a = smoothstep(1.0, 0.0, length(q)) * smoothstep(0.25, 0.8, 0.6 * n + 0.45 * f) * 1.6 * (1.0 - t) * smoothstep(0.0, 0.08, t) * PUFF_A; dark = 1.5; }
  a *= vK.y; if (a < 0.01) discard;
  vec3 c = tr_skyUp * gain; if (vIn > 1.5) c = vec3(1.0, 0.88, 0.68) * SPLASH_TUBE * tr_unexpose; else if (vS.w > 2.5 || vIn > 0.5) c = tr_ambient(vP + vec3(0.0, 0.3, 0.0), vec3(0.0, 1.0, 0.0)) * 0.8; int N = int(tr_lampN);
  for (int i = 0; i < N; i++) { vec4 L = tr_lamp(i); vec3 l = L.xyz - vP; float d2 = dot(l, l), r2 = L.w * L.w; if (d2 > r2) continue; float k = 1.0 - d2 / r2; c += tr_lampC(i).rgb * k * k * 0.5 / (1.0 + d2 * 0.06); }
  if (vS.w > 1.5) c *= max(dark, 0.02);
  ALBEDO = tr_air(c, vP); ALPHA = clamp(a, 0.0, 1.0);
}
