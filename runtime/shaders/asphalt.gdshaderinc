// asphalt.gdshaderinc — an ordinary street's tar from the saddle (road-material.gdshaderinc, ASPHALT): stones in their binder, wheel tracks, oil, thin cracks that wander, cracks poured shut, trenches dug and filled, dirt in the
// gutter. LOOK-NOTES.md says what it must look like. All by formula in metres; each part thins out by the pixel it is seen through. Strengths: tune/shaders.conf, shader.asphalt.NAME.
const float AS_TONE = 0.112;      // linear: a worn street; a new one
const float AS_TONE_NEW = 0.066;
const float AS_STONE = 0.0085;    // m: the stones
const float AS_GRAIN = 0.52;      // how far they stand out
const float AS_LEAN = 0.20;       // how much each leans the light
const float AS_CLOUD = 0.20;
const float AS_TRACK = 0.16;      // wheel tracks: paler and smoother
const float AS_OIL = 0.58;        // how dark a stain is; its cell, m; the share of cells with one
const float AS_OIL_M = 5.5;
const float AS_OIL_ODDS = 0.58;
const float AS_OIL_BIG = 0.80;    // m: the radius of the largest stain
const float AS_CRACK_W = 0.014;   // m
const float AS_CRACK = 0.88;
const float AS_POUR_W = 0.095;    // a crack poured shut, m wide
const float AS_POUR = 0.52;
const float AS_RUN = 0.78;        // the share of 26 m of street with a poured seam that wanders along the lane; its width, m
const float AS_RUN_W = 0.10;
const float AS_CRAZE = 0.52;      // crazed areas: the share of 7 m squares with one; the size of a piece, m
const float AS_CRAZE_M = 0.17;
const float AS_SPRAY = 0.14;      // the share of 9 m squares with a sprayed mark
const float AS_TRENCH_M = 23.0;   // m of street a trench may lie in; the share that have one
const float AS_TRENCH = 0.40;
const float AS_SCAN = 0.60;       // how much of the scanned grain, and of the broad scanned stains
const float AS_SCAN_BROAD = 0.55;
const float AS_DIRT = 0.55;       // the gutter's
const float AS_SKID = 0.30;       // the share of 28 m of street with a skid mark; how dark
const float AS_SKID_DARK = 0.62;
const float AS_GRATE_M = 24.0;    // m from one drain to the next, each side
const vec3 AS_TINT = vec3(1.0, 0.985, 0.955), AS_SOIL = vec3(0.105, 0.085, 0.060);

#ifndef AS_GRATE_X
#define AS_GRATE_X 1.02   // m from the edge of the carriageway to the middle of a grate (past the kerb and the gutter stones)
#endif
struct AsOut { vec3 alb; float rough; vec2 lean; };
float as_cover(float d, float w, float px) { return (1.0 - smoothstep(0.5 * w - 0.5 * px, 0.5 * w + 0.5 * px + 0.0006, d)) * min(1.0, w / max(px, 1e-4)); }
// a line where a smooth hill of noise passes one height: it wanders and never repeats. How far off it, m
float as_line(vec2 p, float s, float seed) {
  vec2 q = p + 0.05 * vec2(tr_noise(p * 7.0 + seed), tr_noise(p * 7.0 + seed + 31.0)) + 0.35 * vec2(tr_noise(p * 0.9 + seed + 7.0), tr_noise(p * 0.9 + seed + 51.0)); float h = 0.12, a = tr_noise(q * s + seed), b = tr_noise((q + vec2(h, 0.0)) * s + seed), c = tr_noise((q + vec2(0.0, h)) * s + seed);
  return abs(a - 0.5) / max(length(vec2(b - a, c - a)) / h, 0.05);
}
// p: metres across (from the middle) and along; half_: the carriageway's half-width, 0 where it has none (a crossing); px: a pixel, m; track: in a wheel track; oily: where engines drip; w2: the place in the world
AsOut as_look(vec2 p, float half_, float px, float track, float oily, float kerb_, float edge_, vec2 w2) {
  AsOut o; o.lean = vec2(0.0); float old_ = smoothstep(0.25, 0.7, tr_noise(w2 * 0.011 + 3.0)), tone = mix(AS_TONE_NEW, AS_TONE, old_), rough = 0.90, fine = 1.0;
  // trenches: across the street, or along one side of it; filled darker (new) or paler (old), a poured seam round them
  float seam = 0.0, own = 0.0; if (half_ > 1.5) {
    float c = floor(p.y / AS_TRENCH_M), h = tr_hash(vec2(c, 19.0 + floor(half_ * 7.0))); if (h < AS_TRENCH) {
      float r1 = fract(h * 71.3), r2 = fract(h * 173.7), r3 = fract(h * 311.9), y = p.y - (c + 0.3 + 0.4 * r1) * AS_TRENCH_M; vec2 m_, s_; if (r2 < 0.55) { m_ = vec2((r3 - 0.5) * half_, y + p.x * (r1 - 0.5) * 0.25); s_ = vec2(half_ * (0.45 + 0.7 * r3), 0.32 + 0.35 * r1); m_.x = p.x - m_.x; } else { m_ = vec2(p.x - (r3 < 0.5 ? -1.0 : 1.0) * half_ * (0.25 + 0.4 * r1), y); s_ = vec2(0.38 + 0.4 * r3, 2.0 + 4.5 * r1); }
      float d = max(abs(m_.x) - s_.x, abs(m_.y) - s_.y) + 0.02 * (tr_noise(p * 9.0) - 0.5); own = 1.0 - smoothstep(-0.5 * px, 0.5 * px + 0.002, d); seam = as_cover(abs(d), 0.045, px); tone = mix(tone, r2 < 0.35 || r2 > 0.8 ? AS_TONE_NEW * 0.85 : AS_TONE * 1.12, own);
    }
  }
  // the stones
  float n1 = 1.0 - smoothstep(0.35, 1.0, px / AS_STONE), n2 = 1.0 - smoothstep(0.35, 1.0, px / (AS_STONE * 2.7)), n3 = 1.0 - smoothstep(0.3, 1.0, px / 0.09); vec2 q = w2 / AS_STONE; q += 0.45 * vec2(tr_hash(floor(q.yx) + 5.0), tr_hash(floor(q.yx) + 17.0)); float s1 = tr_hash(floor(q)), s2 = tr_noise(w2 / (AS_STONE * 2.7)), s3 = tr_noise(w2 / 0.045 + 9.0);
  vec2 f = fract(q) - 0.5; float dome = clamp(1.0 - 2.6 * dot(f, f), 0.0, 1.0), pale = s1 > 0.86 ? 1.5 : 0.0;
  float g = AS_GRAIN * ((s1 - 0.5 + pale * 0.5) * n1 + 0.8 * (s2 - 0.5) * n2 + 0.45 * (s3 - 0.5) * n3) - 0.30 * (1.0 - dome) * n1 + 0.10 * n1; o.lean = (f * 1.6 + (vec2(s1, fract(s1 * 57.0)) - 0.5)) * AS_LEAN * n1;
  float cl = tr_noise(w2 * 0.33 + 5.0) + 0.6 * tr_noise(w2 * 1.3 + 15.0) + 0.35 * tr_noise(w2 * 4.7 + 25.0) - 0.98; vec3 c = AS_TINT * tone * (1.0 + g) * (1.0 + AS_CLOUD * cl);
  c *= 1.0 + AS_TRACK * track * (0.5 + old_); rough -= 0.10 * track; c *= 1.0 - 0.22 * oily * smoothstep(0.3, 0.7, tr_noise(p * vec2(1.6, 0.35) + 77.0));
  if (half_ > 2.4) { float k = floor(p.y / 28.0), h = tr_hash(vec2(k, 211.0)); if (h < AS_SKID) { float y = p.y - (k + 0.15) * 28.0, L = 5.0 + 9.0 * fract(h * 77.0), t = y / L, x = p.x - (fract(h * 311.0) - 0.5) * half_ * 1.1 - (fract(h * 91.0) - 0.5) * 1.6 * t * t; float two = fract(h * 57.0) < 0.5 ? abs(abs(x) - 0.76) : abs(x), s = (1.0 - smoothstep(0.07, 0.10 + px, two)) * smoothstep(0.0, 0.25, t) * (1.0 - smoothstep(0.93, 1.0, t)) * (0.55 + 0.45 * tr_noise(vec2(p.x * 40.0, p.y * 1.2))); c *= 1.0 - AS_SKID_DARK * s; rough -= 0.12 * s; } }
  // stains: dark ragged spots with drips round them
  { vec2 k = floor(w2 / AS_OIL_M); float h = tr_hash(k + 3.0); if (h < AS_OIL_ODDS) { vec2 m_ = (k + 0.3 + 0.4 * vec2(fract(h * 37.0), fract(h * 91.0))) * AS_OIL_M, e = w2 - m_; float r = mix(0.10, AS_OIL_BIG, fract(h * 13.0) * fract(h * 29.0)), rag = tr_noise(w2 * 3.4 + 2.0) + 0.5 * tr_noise(w2 * 11.0), d = length(e * vec2(1.0, 0.75 + 0.5 * fract(h * 57.0))) + r * 0.9 * (rag - 0.75); float s = (1.0 - smoothstep(r * 0.72, r + px, d)) + 0.5 * (1.0 - smoothstep(0.55, 0.62, tr_noise(w2 * 9.0 + 40.0) * 0.6 + length(e) / (r * 5.0))) * 0.8; s = clamp(s, 0.0, 1.0); c *= 1.0 - AS_OIL * s; rough -= 0.22 * s; } }
  // cracks: thin ones where the tar is old, some poured shut
  if (px < 0.12) { float where_ = smoothstep(0.42, 0.54, tr_noise(w2 * 0.17 + 61.0)) * (0.35 + 0.65 * old_) * (1.0 - own); if (where_ > 0.01) { float d = as_line(w2, 0.42, 13.0), w = AS_CRACK_W * (0.5 + tr_noise(w2 * 2.1)), k = as_cover(d, w, px) * where_; c *= 1.0 - AS_CRACK * k; c *= 1.0 + 0.10 * where_ * as_cover(d, 0.05, px) * (1.0 - k); }
    float pw = smoothstep(0.47, 0.52, tr_noise(w2 * 0.09 + 7.0)) * smoothstep(0.10, 0.35, old_); if (pw > 0.01) seam = max(seam, pw * as_cover(as_line(w2 + 40.0, 0.19, 87.0), AS_POUR_W * (0.7 + 0.6 * tr_noise(w2 * 3.0)), px)); }
  if (half_ > 1.8) { float k = floor(p.y / 26.0), h = tr_hash(vec2(k, 307.0 + floor(half_ * 7.0))); if (h < AS_RUN * smoothstep(0.10, 0.5, old_)) {   // one long seam: it wanders, breaks off, begins anew
      float y = p.y - k * 26.0, x0 = (fract(h * 91.0) - 0.5) * half_ * 1.3 + 1.5 * (tr_noise(vec2(p.y * 0.17, h * 50.0)) - 0.5) + 0.30 * (tr_noise(vec2(p.y * 0.9, h * 70.0)) - 0.5) + 0.07 * (tr_noise(vec2(p.y * 5.0, h * 90.0)) - 0.5), ends = smoothstep(0.3, 0.8, y - 4.0 * fract(h * 37.0)) * (1.0 - smoothstep(-0.8, -0.3, y - 26.0 + 5.0 * fract(h * 53.0)));
      seam = max(seam, ends * (1.0 - own) * as_cover(abs(p.x - x0), AS_RUN_W * (0.6 + 0.8 * tr_noise(vec2(p.y * 2.3, h * 20.0))), px)); } }
  if (px < 0.05) { vec2 k = floor(w2 / 7.0); float h = tr_hash(k + 823.0); if (h < AS_CRAZE * smoothstep(0.35, 0.75, old_)) {   // crazed like a crocodile's back
      vec2 e = w2 - (k + 0.35 + 0.3 * vec2(fract(h * 77.0), fract(h * 191.0))) * 7.0; float on = 1.0 - smoothstep(0.75, 1.15, length(e * vec2(1.0, 0.62)) / 1.25 + 0.7 * (tr_noise(w2 * 1.7) - 0.5)); if (on > 0.01) {
        vec2 u = w2 / AS_CRAZE_M + 0.35 * vec2(tr_noise(w2 * 9.0), tr_noise(w2 * 9.0 + 40.0)), b = floor(u); float d1 = 9.0, d2 = 9.0, id = 0.0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec2 q_ = b + vec2(float(i), float(j)); float a = tr_hash(q_ + 5.0); float d = length(q_ + 0.15 + 0.7 * vec2(a, fract(a * 57.0)) - u); if (d < d1) { d2 = d1; d1 = d; id = a; } else if (d < d2) d2 = d; }
        float g_ = as_cover((d2 - d1) * 0.5 * AS_CRAZE_M, 0.011, px); c *= 1.0 + on * 0.16 * (id - 0.5); c *= 1.0 - 0.80 * on * g_; o.lean *= 1.0 - 0.5 * on * g_; } } }
  c = mix(c, vec3(0.036, 0.035, 0.036), seam * AS_POUR * 1.3); rough = mix(rough, 0.52, seam); o.lean *= 1.0 - seam;
  if (px < 0.06) { vec2 k = floor(w2 / 9.0); float h = tr_hash(k + 607.0); if (h < AS_SPRAY) {   // what the utilities spray: a loose ring, an arrow, a T, a dashed run
      float a = fract(h * 313.0) * 6.2832, ty = fract(h * 97.0) * 4.0; vec2 cs = vec2(cos(a), sin(a)), e = w2 - (k + 0.3 + 0.4 * vec2(fract(h * 77.0), fract(h * 191.0))) * 9.0, u = vec2(dot(e, cs), dot(e, vec2(-cs.y, cs.x))); u += 0.05 * (vec2(tr_noise(w2 * 5.0), tr_noise(w2 * 5.0 + 9.0)) - 0.5); vec2 v_ = abs(u); float d = 9.0;
      if (ty < 1.0) d = abs(length(u * vec2(1.0, 1.25)) - 0.30); else if (ty < 2.0) d = min(max(v_.y, v_.x - 0.42), max(abs(v_.y - (0.42 - u.x)) * 0.7, max(0.24 - u.x, u.x - 0.42))); else if (ty < 3.0) d = min(max(v_.y, v_.x - 0.30), max(abs(u.x - 0.30), v_.y - 0.22)); else d = v_.x < 2.2 ? max(v_.y, abs(fract(u.x / 0.7) - 0.5) * 0.7 - 0.20) : 9.0;
      float s = (1.0 - smoothstep(0.016, 0.038 + px, d)) * smoothstep(0.2, 0.55, tr_noise(w2 * 26.0) + 0.25), t = fract(h * 41.0) * 4.0; vec3 ink = t < 1.7 ? vec3(0.60, 0.13, 0.03) : t < 2.5 ? vec3(0.50, 0.03, 0.03) : t < 3.2 ? vec3(0.50) : vec3(0.05, 0.17, 0.45); c = mix(c, ink, 0.66 * s); } }
  // the gutter: soil, sand and black damp
  float dirt = kerb_ * smoothstep(0.15, 0.7, 0.55 * tr_noise(p * vec2(3.0, 0.8) + 9.0) + 0.6 * tr_noise(p * vec2(9.0, 5.0)) + 0.25 * kerb_ - 0.1); c = mix(c, AS_SOIL * (0.7 + 0.6 * s2), AS_DIRT * dirt); c *= 1.0 - 0.25 * kerb_ * kerb_;
  if (half_ > 2.0 && px < 0.10 && edge_ > 0.5) {   // an iron grate in the gutter (edge_: a real kerb stands here; two strips side by side have none between them)
    float sd = p.x > 0.0 ? 1.0 : 0.0, k = floor(p.y / AS_GRATE_M + 0.37 * sd), h = tr_hash(vec2(k, 57.0 + sd)), y = p.y - (k - 0.37 * sd + 0.2 + 0.6 * h) * AS_GRATE_M, x = half_ - abs(p.x) - AS_GRATE_X; vec2 e = vec2(0.20, 0.29) - abs(vec2(x, y)); float d = min(e.x, e.y); if (d > -0.05) { float in_ = smoothstep(-0.5 * px, 0.5 * px, d), n_ = 1.0 - smoothstep(0.008, 0.026, px), bar = abs(fract(y / 0.048) - 0.5) * 0.048, hole = (1.0 - smoothstep(0.010, 0.013 + px, bar)) * smoothstep(0.02, 0.03, d) * (1.0 - smoothstep(-0.012, -0.006, -abs(x))); c = mix(c * (1.0 - 0.4 * smoothstep(-0.05, 0.0, d)), vec3(0.070, 0.060, 0.052) * mix(0.62, 1.0 - 0.93 * hole, n_), in_); rough = mix(rough, 0.55, in_); o.lean *= 1.0 - in_; }
  }
  o.alb = max(c, vec3(0.008)); o.rough = clamp(rough, 0.35, 1.0); return o;
}
