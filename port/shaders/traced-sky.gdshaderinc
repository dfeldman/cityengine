// traced-sky.gdshaderinc — the sky of the hour, linear, toward d (TS frame). b_tr: engine/src/trace.inl
#define sk_sun b_tr[0].xyz
#define sk_sunCol b_tr[1].rgb
#define sk_night b_tr[1].w
float sk_hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float sk_noise(vec2 p) { vec2 i = floor(p), f = fract(p); vec2 u = f * f * (3.0 - 2.0 * f); return mix(mix(sk_hash(i), sk_hash(i + vec2(1.0, 0.0)), u.x), mix(sk_hash(i + vec2(0.0, 1.0)), sk_hash(i + 1.0), u.x), u.y); }
float sk_fbm(vec2 p) { float v = 0.0, a = 0.5; for (int k = 0; k < 6; k++) { v += a * sk_noise(p); p = mat2(vec2(1.6, 1.2), vec2(-1.2, 1.6)) * p + vec2(17.1, 9.2); a *= 0.5; } return v; }
vec3 tr_skyFn(vec3 d) {
  float up = max(d.y, 0.0), c = dot(d, sk_sun), cp = max(c, 0.0);
  // air: deeper blue overhead, paler and warmer toward the horizon, brightest round the sun
  vec3 col = mix(b_tr[85].rgb, b_tr[84].rgb, 1.0 - exp(-up * 3.4)); float side = dot(normalize(d.xz + 1e-4), normalize(sk_sun.xz + 1e-4)) * 0.5 + 0.5, lowSun = 1.0 - smoothstep(0.05, 0.55, sk_sun.y);
  col *= mix(1.0, 0.55 + 0.75 * side, lowSun * exp(-up * 1.6)); col += b_tr[85].rgb * vec3(1.0, 0.55, 0.28) * lowSun * pow(side, 5.0) * exp(-up * 7.0) * 0.9 * (1.0 - sk_night);
  vec3 halo = sk_sunCol * (pow(cp, 9.0) * 0.045 + pow(cp, 70.0) * 0.12 + pow(cp, 900.0) * 0.9); col += halo;
  if (b_tr[84].w > 0.0 && d.y > 0.01) {
    vec2 q = d.xz / (d.y + 0.06) * 1.35 + vec2(b_tr[85].w * 0.004, b_tr[85].w * 0.0013); float n = sk_fbm(q + 0.6 * vec2(sk_noise(q * 0.7), sk_noise(q * 0.7 + 9.0))), e = mix(0.66, 0.30, b_tr[84].w), dens = smoothstep(e, e + 0.20, n);
    if (dens > 0.0) { vec2 s = normalize(sk_sun.xz + 1e-4) * 0.11; float n2 = sk_fbm(q + s + 0.6 * vec2(sk_noise(q * 0.7), sk_noise(q * 0.7 + 9.0))), lit = clamp(0.55 + (n - n2) * 4.5, 0.0, 1.0) * (1.0 - 0.45 * smoothstep(0.35, 1.0, dens)); vec3 body = mix(mix(b_tr[84].rgb, b_tr[85].rgb, 0.7) * 0.75, sk_sunCol * 0.42 + b_tr[85].rgb * 0.45, lit) + sk_sunCol * pow(cp, 24.0) * (1.0 - dens) * 0.6; col = mix(col, body, dens * 0.93 * smoothstep(0.01, 0.16, d.y)); }
  }
  if (sk_night > 0.5 && d.y > 0.0) { vec2 g = d.xz / (0.25 + d.y) * 90.0, k = floor(g); float r = sk_hash(k), s = smoothstep(0.35, 0.0, length(fract(g) - 0.5)); col += vec3(0.10, 0.11, 0.13) * step(0.992, r) * s * d.y; }
  col = mix(col, b_tr[86].rgb, smoothstep(0.0, -0.06, d.y)); return max(col, vec3(0.0));
}
