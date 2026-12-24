// wet.gdshaderinc — a street in the rain (road-material, road-paint, facade-material's squares): a thin film in the grain throws back a soft, tall smear of what stands behind it; only where water stands is there a picture, and a tree in it
// is a dim green shade, never the ball the height grid holds. One ray a pixel, as the plain coat had (traced.gdshaderinc tr_lit), which these surfaces no longer use. Strengths: tune/shaders.conf, shader.wet.NAME.
const float WET_ON = 1.0;          // 0: the old mirror from side to side (to compare looks and cost)
const float WET_FILM = 0.42;       // how much the damp stone throws back at a flat angle, against still water
const float WET_TILT = 0.085;      // how far the film's grain tips the reflection up and down
const float WET_FAR = 38.0;        // m: things further off than this melt into the sky's light in the film
const float WET_LEAF = 0.62;       // how solid a crown looks in a puddle (close by); it thins out over WET_LEAF_M
const float WET_LEAF_M = 26.0;
const float WET_LAMP = 1.5;        // the streaks under lamps and headlights
const float WET_ROUGH = 0.30;      // the film's roughness, for those streaks; a puddle's
const float WET_ROUGH_PUD = 0.10;
const float WET_LAMP_MOST = 5.0;
const float WET_LOW = 0.65;        // where water stands: the height of the noise at which a puddle begins, and how soon it is full
const float WET_BANK = 0.09;

// how much water stands at a place, 0..1; gutter: 1 at the kerb
float wet_puddle(vec2 w, float gutter) { float h = tr_noise(w * 0.21 + 3.0) * 0.72 + tr_noise(w * 0.93 + 11.0) * 0.20 + tr_noise(w * 4.1) * 0.08 + 0.13 * gutter; float low = WET_LOW - WET_POUR * max(tr_pour - 0.12, 0.0); return smoothstep(low, low + WET_BANK, h); }
const float WET_POUR = 0.10;       // how much lower the banks of the puddles lie in a downpour
const float WET_RING = 0.10, WET_RING_CELL = 0.34;   // the rings of falling drops: how steep, and how far apart (m)
vec2 wet_rings(vec2 w, float px) {   // the lean of the water where drops have just fallen
  vec2 s = vec2(0.0); float far_ = 1.0 - smoothstep(0.01, 0.05, px); if (tr_pour < 0.01 || far_ <= 0.0) return s; float many = mix(0.25, 1.0, tr_pour);
  for (int k = 0; k < 2; k++) { vec2 g = w / WET_RING_CELL + float(k) * 7.37, c = floor(g); float h = tr_hash(c + 3.1), t = tr_time * 1.6 + h, n = floor(t), a = t - n; vec2 q = vec2(tr_hash(c + n * 1.7), tr_hash(c.yx + n * 2.3 + 5.0)); if (tr_hash(c + n * 0.61 + 9.0) > many) continue;
    vec2 d = g - c - 0.35 - 0.3 * q; float l = length(d), r = a * 0.34, b = (l - r) / 0.045; s += d / max(l, 1e-3) * sin(b * 2.2) * exp(-b * b * 0.5) * (1.0 - a); }
  return s * WET_RING * far_;
}
// what is seen in the water along d. soft: 1 a film, 0 a puddle
vec3 wet_see(vec3 p, vec3 d, float soft) {
  vec3 sky = tr_skyAt(d, mix(1.5, 5.0, soft)), dull = tr_ambient(p, d) * (1.0 / TR_FILL); if (tr_mirrors < 0.5 || !tr_on || length(p - tr_eye) > tr_reach) return mix(dull, sky, 0.2);   // (no mirrors: the light of the street, not a bright sky between houses)
  TrHit h = tr_march(p, d, 160.0); vec3 c = sky;
  if ((h.kind == 1 || h.kind == 2 || h.kind == 3) && h.thru >= 0.02) { c = tr_hitLight(p, d, h, soft < 0.5, mix(0.02, TR_WIDE_MAX, soft)); c = mix(c, tr_fogOf(d), 1.0 - exp(-h.t * tr_fogD)); c = mix(c, dull, soft * (0.35 + 0.65 * smoothstep(0.0, WET_FAR, h.t))); }
  else c = mix(sky, dull, 0.5 * soft);
  if (h.thru < 0.99) { vec3 q = p + d * h.leaf; float k = (1.0 - h.thru) * WET_LEAF * exp(-h.leaf / WET_LEAF_M) * mix(1.0, 0.55, soft) * (0.6 + 0.8 * tr_noise(q.xz * 1.3 + q.y * 1.7)); c = mix(c, vec3(0.050, 0.072, 0.030) * (tr_sun * 0.4 + tr_ambient(q, vec3(0.0, 1.0, 0.0))) + 0.25 * dull, clamp(k, 0.0, 1.0)); }
  return c;
}
// a surface with water on it. film: how damp (0..1); pud: how much of it lies under water; px: a pixel, m
vec3 wet_lit(TrMat m, vec3 p, vec3 ng, vec3 n, vec3 v, float film, float pud, float px) {
  if (WET_ON < 0.5) { m.coat = clamp(film * mix(0.3, 1.0, pud), 0.0, 1.0); return tr_lit(m, p, ng, n, v); }
  if (film < 0.01) return tr_lit(m, p, ng, n, v);
  m.coat = 0.0; m.rough = mix(m.rough, 0.9, film); vec3 rad = tr_lit(m, p, ng, n, v);
  // the film follows the stones a little, water is level; the tilt runs toward the eye, so what stands tall stays upright and is drawn out
  vec2 w = p.xz; float n1 = 1.0 - smoothstep(0.3, 1.0, px / 0.05), n2 = 1.0 - smoothstep(0.3, 1.0, px / 0.30), dry = 1.0 - pud, t = WET_TILT * dry * (1.3 * (tr_noise(w / 0.05) - 0.5) * n1 + 1.0 * (tr_noise(w / 0.30 + 7.0) - 0.5) * n2) + 0.004 * pud * (tr_noise(w * 6.0 + tr_time * 0.7) - 0.5) * n2;
  vec3 e = v - ng * dot(v, ng); e /= max(length(e), 1e-3); vec2 rings = wet_rings(w, px) * (0.15 + 0.85 * pud); vec3 nw = normalize(mix(ng, n, 0.18 * dry) + e * t + vec3(rings.x, 0.0, rings.y)); float nv = max(dot(nw, v), 0.02);
  float F = film * mix(WET_FILM * (0.03 + 0.97 * pow(1.0 - nv, 5.0)), 0.02 + 0.98 * pow(1.0 - nv, 5.0), pud); vec3 r = reflect(-v, nw); if (r.y < 0.03) r = normalize(r + vec3(0.0, 0.04 - r.y, 0.0));
  rad = rad * (1.0 - F) + wet_see(p + ng * 0.12, r, dry) * F;
  // lamps and headlights: the grid does not hold them. A flat angle draws each into a streak by itself
  if (tr_lampN > 0.5) {
    float ro = mix(WET_ROUGH, WET_ROUGH_PUD, pud), a = ro * ro, a2 = a * a; vec3 s = vec3(0.0); int N = int(tr_lampN);
    for (int i = 0; i < N; i++) { vec4 L = tr_lamp(i); vec3 l = L.xyz - p; float d2 = dot(l, l); if (d2 > L.w * L.w) continue; l /= sqrt(d2); float nl = dot(nw, l); if (nl < 0.01) continue; vec3 h = normalize(l + v); float nh = max(dot(nw, h), 0.0), q = nh * nh * (a2 - 1.0) + 1.0, k = 1.0 - d2 / (L.w * L.w), D = a2 / (q * q), f = 0.02 + 0.98 * pow(1.0 - max(dot(v, h), 0.0), 5.0);
      s += tr_lampC(i).rgb * (min(D * f * nl * 0.25 / mix(2.0 * nl * nv + 1e-3, nl + nv, a), WET_LAMP_MOST) * k * k / (1.0 + d2 * TR_LAMPFALL)); }
    rad += s * WET_LAMP * film;
  }
  return rad;
}
