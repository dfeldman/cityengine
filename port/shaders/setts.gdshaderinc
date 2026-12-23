// setts.gdshaderinc — cobbled ground: streets, squares, courts (road-material.gdshaderinc, COBBLE). Every stone is worked out where it is seen: which stone of which row, how far to its edge, its worn crown,
// its own colour; near by the eye's ray and the sun's are walked through the heights, so a joint is deep and a crown shades the next. No picture, so no repeat. Each part fades to its own mean once a pixel
// covers it (across and along apart: rows blur long before columns do), and what is lost of the relief goes into the roughness, so nothing crawls far off.
// What kind of paving a place has: colour blue of the ground's mesh (geo/setts.hpp picks it). Strengths: tune/shaders.conf, shader.setts.NAME.
#ifndef SETTS
#define SETTS 2   // quality.h `setts`: 0 colour, joints and leaning light only, 2 real depth and own shadows near by
#endif
// (the code: blue = 0.46 + 0.004 x kind)
//                              0 street 16x10, 1 old street 20x14, 2 arcs, 3 slantwise, 4 the king's courts, 5 basalt blocks (SF), 6 brick, 7 fans
const vec4 ST_SIZE[8] = vec4[8](vec4(0.165, 0.105, 0.012, 0.015), vec4(0.205, 0.145, 0.019, 0.024), vec4(0.098, 0.098, 0.012, 0.013), vec4(0.145, 0.145, 0.013, 0.015), vec4(0.245, 0.195, 0.026, 0.030), vec4(0.250, 0.115, 0.016, 0.015), vec4(0.205, 0.102, 0.008, 0.005), vec4(0.098, 0.098, 0.012, 0.013));   // m: length, depth of a row, joint, how deep a joint is
const vec4 ST_WAY[8] = vec4[8](vec4(0.22, 0.0022, 0.016, 0.026), vec4(0.34, 0.0045, 0.028, 0.044), vec4(0.24, 0.0026, 0.016, 0.022), vec4(0.14, 0.0022, 0.016, 0.026), vec4(0.42, 0.0080, 0.042, 0.060), vec4(0.24, 0.0030, 0.018, 0.026), vec4(0.03, 0.0008, 0.006, 0.009), vec4(0.24, 0.0026, 0.016, 0.022));   // how unlike in size; ragged outline, m; corner, m; the rounded edge, m
const vec4 ST_TONE[8] = vec4[8](vec4(0.205, 0.202, 0.196, 0.42), vec4(0.212, 0.202, 0.184, 0.46), vec4(0.218, 0.212, 0.202, 0.38), vec4(0.225, 0.217, 0.203, 0.36), vec4(0.275, 0.246, 0.200, 0.40), vec4(0.120, 0.119, 0.122, 0.40), vec4(0.245, 0.105, 0.070, 0.36), vec4(0.218, 0.212, 0.202, 0.38));   // the mean stone (linear), how far they differ
const vec4 ST_HUES[8] = vec4[8](vec4(0.26, 0.13, 0.17, 0.35), vec4(0.18, 0.12, 0.30, 0.75), vec4(0.22, 0.14, 0.20, 0.30), vec4(0.18, 0.16, 0.20, 0.30), vec4(0.08, 0.14, 0.42, 0.55), vec4(0.30, 0.03, 0.10, 0.25), vec4(0.05, 0.10, 0.12, 0.35), vec4(0.22, 0.14, 0.20, 0.30));   // shares of blue, pink, tan stones; how much moss
const float ST_DEEP = 1.0;        // the relief against the table
const float ST_CROWN = 0.34;      // how much lower a stone's rim is than its middle
const float ST_TILT = 0.055;      // no two lie level
const float ST_LEVEL = 0.20;      // nor at one height
const float ST_CROOK = 0.016;     // rows wander, m
const float ST_WORN = 0.5;        // what a wheel track takes off the relief
const float ST_ROUGH = 0.80;      // a stone
const float ST_SHINE = 0.44;      // ... polished by wheels
const float ST_HOLLOW = 0.62;     // how dark a joint's foot is
const float ST_DIP = 0.016;       // the street's own waves, slope
const float ST_NEW = 0.13;        // share of 4 x 5 m pieces with a mend laid anew; with tar
const float ST_TAR = 0.035;
const float ST_EYE_STEPS = 4.0;
const float ST_SUN_STEPS = 2.0;
const float ST_ARC = 1.42;        // a band of arcs, a fan: m wide
const float ST_FAN = 1.30;
const float ST_HUE = 0.50;       // how strong the blue, pink and tan are
const float ST_FAR = 0.76;       // the whole, where single stones are no longer seen (joints and shaded flanks go into it) ...
const float ST_CLOUD = 0.9;      // ... and how much more its dark and light places show there
const float ST_CLUMP = 1.1;      // clumps of stones far off: against the pixel; how unlike
const float ST_CLUMPS = 0.42;
const float ST_FACE = 0.55;       // the scan on a stone's face: how much, m a picture
const float ST_FACE_M = 0.60;
const vec3 ST_SAND = vec3(0.150, 0.128, 0.096), ST_PITCH = vec3(0.040, 0.039, 0.038), ST_MOSS = vec3(0.060, 0.078, 0.026);

struct StS { vec2 id; vec2 q; vec2 a; vec2 ax; };   // the stone; from its middle, m, in its own two ways; half its size; its long way in p
// u in cells whose bounds are shifted by a hash: which cell, how far from its middle, half its width
vec3 st_split(float u, float j, float s) {
  float i = floor(u), f = u - i, a = (tr_hash(vec2(i, s)) - 0.5) * j, b = 1.0 + (tr_hash(vec2(i + 1.0, s)) - 0.5) * j;
  if (f < a) { b = a; i -= 1.0; a = -1.0 + (tr_hash(vec2(i, s)) - 0.5) * j; } else if (f > b) { a = b; i += 1.0; b = 2.0 + (tr_hash(vec2(i + 1.0, s)) - 0.5) * j; }
  return vec3(i, f - 0.5 * (a + b), 0.5 * (b - a));
}
StS st_cell(int K, vec2 p) {
  vec4 z = ST_SIZE[K]; float j = ST_WAY[K].x; StS s; s.ax = vec2(1.0, 0.0); float sq = 1.0, bd = 0.0;
  if (K == 2) { float w = ST_ARC, R = w * 0.72; bd = floor(p.x / w); float x = p.x - (bd + 0.5) * w, c = sqrt(R * R - x * x); p.y -= c - R; p.x = R * asin(x / R); s.ax = vec2(c, -x) / R; sq = c / R; }   // the same arc again and again up the band: its flanks take smaller stones
  else if (K == 7) {   // fans: scales, rings round the middle of each, the next row over its foot
    float w = ST_FAN, hh = w * 0.5, r0 = floor(p.y / hh); vec2 c = vec2(0.0);
    for (int k = 0; k < 2; k++) { float r1 = r0 + float(k), o1 = 0.5 * mod(r1, 2.0); c = vec2((floor(p.x / w - o1) + o1 + 0.5) * w, r1 * hh); if (k == 0 && distance(p, c) < hh) break; }
    vec2 e = p - c; float r = max(length(e), 1e-3), n = floor(r / z.y), rm = (n + 0.5) * z.y; bd = floor(tr_hash(floor(c * 7.0)) * 90.0); s.ax = vec2(e.y, -e.x) / r; p = vec2(atan(e.x, e.y) * rm, r);
  }
  else if (K == 3) { p = vec2(p.x + p.y, p.y - p.x) * 0.70710678; s.ax = vec2(0.70710678); }
  if (K != 7) p.y += ST_CROOK * (sin(p.x * 1.7 + 2.0 * sin(p.y * 0.31)) + 0.5 * sin(p.x * 4.9 + p.y * 1.3)) * (K == 6 ? 0.25 : K == 2 ? 0.3 : 1.0);
  vec3 r = st_split(p.y / z.y, j * 0.7, 7.0 + bd), c = st_split(p.x / z.x + 0.5 * mod(r.x, 2.0) + (K == 6 ? 0.0 : 0.45 * tr_hash(vec2(r.x, 91.0 + bd))), j, r.x * 1.7 + 31.0 + bd);
  s.id = vec2(c.x, r.x) + bd * 17.0; s.q = vec2(c.y * z.x, r.y * z.y * sq); s.a = vec2(c.z * z.x, r.z * z.y * sq); return s;
}
// the stone's height here, 0 (a joint's foot) .. 1; e: metres to its rim (less than 0: on it), g: the height's slope in q, a metre
float st_high(int K, StS s, float h4, out float e, out vec2 g) {
  vec4 w = ST_WAY[K]; vec2 q = s.q + w.y * sin(s.q.yx * 61.0 + h4 * vec2(40.0, 70.0)), a = max(s.a - 0.5 * ST_SIZE[K].z, vec2(0.01)), si = vec2(q.x < 0.0 ? -1.0 : 1.0, q.y < 0.0 ? -1.0 : 1.0); float r = min(w.z, min(a.x, a.y) * 0.9), bv = min(w.w, min(a.x, a.y));
  vec2 k = abs(q) - (a - r), o = max(k, vec2(0.0)); float l = length(o); e = l + min(max(k.x, k.y), 0.0) - r; vec2 ge = l > 1e-4 ? o / l * si : k.x > k.y ? vec2(si.x, 0.0) : vec2(0.0, si.y);
  float t = clamp(-e / bv, 0.0, 1.0), rim = 1.0 - (1.0 - t) * (1.0 - t); vec2 tilt = (vec2(fract(h4 * 17.3), fract(h4 * 41.9)) - 0.5) * ST_TILT * 2.0 / ST_SIZE[K].w, u = q / a; float dome = 1.0 - ST_CROWN * 0.5 * dot(u, u), top = 1.0 - ST_LEVEL * fract(h4 * 7.7), lv = dome * top + dot(tilt, q);
  g = e < 0.0 ? -ge * 2.0 * (1.0 - t) / bv * lv + rim * (tilt - ST_CROWN * q / (a * a) * top) : vec2(0.0); return clamp(rim * lv, 0.0, 1.0);
}
// a step further on: the stone known already unless the step leaves it (finding a stone is most of the work)
struct StHere { StS s; vec2 p; float h4; };
StHere st_first(int K, vec2 p) { StHere w; w.s = st_cell(K, p); w.p = p; w.h4 = tr_hash(w.s.id); return w; }
void st_step(int K, inout StHere w, vec2 p) { vec2 d = p - w.p, q = w.s.q + vec2(dot(d, w.s.ax), dot(d, vec2(-w.s.ax.y, w.s.ax.x))); if (abs(q.x) > w.s.a.x || abs(q.y) > w.s.a.y) { w.s = st_cell(K, p); w.h4 = tr_hash(w.s.id); } else w.s.q = q; w.p = p; }
float st_only(int K, StHere w) { float e; vec2 g; return st_high(K, w.s, w.h4, e, g); }

struct StOut { vec3 alb; vec2 lean; float rough; float ao; float sun; float high; vec2 off; float tar; float near_; };   // lean: in p's two ways; high: the height met; off: a place of its own in the scan for each stone
// p: metres across and along; px, py: its change from pixel to pixel; ve, vs: toward the eye and the sun, in p's two ways and up; worn: a wheel track; kerb_: how near the kerb
StOut st_look(int K, vec2 p, vec2 px, vec2 py, vec3 ve, vec3 vs, float worn, float kerb_) {
  vec4 z = ST_SIZE[K], tone = ST_TONE[K], hues = ST_HUES[K]; StOut o; vec2 f = abs(px) + abs(py), fs = K == 2 || K == 3 || K == 7 ? vec2(max(f.x, f.y) * 0.8 + 0.2 * min(f.x, f.y)) : f;
  // pieces laid anew; mended with tar
  vec2 pc = p / vec2(3.7, 5.3) + 0.13 * sin(p.yx * 0.9), pe = abs(fract(pc) - 0.5) * vec2(3.7, 5.3); float ph = tr_hash(floor(pc) + 57.0), fm = max(f.x, f.y), rag = ph < ST_NEW || ph > 1.0 - ST_TAR ? tr_noise(p * 6.0) - 0.5 : 0.0; vec2 hs = vec2(0.55 + 0.9 * fract(ph * 91.0), 0.5 + 1.3 * fract(ph * 37.0)); float mend = max(pe.x - hs.x, pe.y - hs.y), fresh = ph < ST_NEW ? 1.0 - smoothstep(-0.05, 0.05 + fm, mend + 0.2 * rag) : 0.0;
  float tar = ph > 1.0 - ST_TAR && K != 4 && K != 6 ? 1.0 - smoothstep(-0.5 * fm - 0.004, 0.5 * fm + 0.004, mend + 0.10 * rag) : 0.0;
  worn = clamp(worn, 0.0, 1.0) * (1.0 - 0.7 * fresh); float deep = z.w * ST_DEEP * (1.0 - ST_WORN * worn);
  // what is still wider than a pixel: rows; columns (they stand staggered, so they go when the rows are gone for good)
  float nr = 1.0 - smoothstep(0.35, 1.35, fs.y / z.y), nc = (1.0 - smoothstep(0.35, 1.2, fs.x / z.x)) * (1.0 - smoothstep(0.8, 1.8, fs.y / z.y)), nb = min(nc, nr), near_ = SETTS > 1 ? (1.0 - smoothstep(0.08, 0.26, max(fs.x, fs.y) / z.y)) * step(tar, 0.99) : 0.0;
  vec2 q = p; float sun = 1.0, h = 0.0; StHere w_ = st_first(K, p);
  if (near_ > 0.01) {   // the eye's ray
    vec2 go = -ve.xy * deep * near_ / max(ve.z, 0.22); float t0 = 0.0, t = 0.0; h = st_only(K, w_); float h0 = h;
    for (float i = 1.0; i <= ST_EYE_STEPS; i += 1.0) { if (1.0 - h <= t) break; t0 = t; h0 = h; t = i / ST_EYE_STEPS; st_step(K, w_, p + go * t); h = st_only(K, w_); }
    float a = max(1.0 - h0 - t0, 0.0), b = max(t - 1.0 + h, 0.0); q = p + go * mix(t0, t, a / max(a + b, 1e-4));
  }
  st_step(K, w_, q); StS s = w_.s; float h4 = w_.h4, h5 = tr_hash(s.id + 113.0), e; vec2 g; h = st_high(K, s, h4, e, g);
  float share = clamp(z.z * (1.0 / z.x + 1.0 / z.y) * 1.15, 0.0, 0.6), w = max(0.5 * (f.x + f.y) * 0.7, 0.0015), stone_ = mix(1.0 - share, 1.0 - smoothstep(-w, w, e), nb);
  if (near_ > 0.01 && vs.z > 0.02) { vec2 to = vs.xy * deep / max(vs.z, 0.10); float dark = 0.0; for (float i = 1.0; i <= ST_SUN_STEPS; i += 1.0) { float k = (i - 0.35) / ST_SUN_STEPS * (1.0 - h); st_step(K, w_, q + to * k); dark = max(dark, st_only(K, w_) - h - k); } sun = 1.0 - smoothstep(0.02, 0.22, dark); }
  float cast_ = vs.z > 0.0 ? clamp(length(vs.xy) * deep * 0.5 / max(vs.z, 0.08) / z.y, 0.0, 0.34) : 0.0; sun = mix(1.0 - cast_ * (0.6 + 0.4 * share), sun, near_);   // (further off: what the crowns hide on the whole)
  // its colour: grey, some blue, pink, tan; what lies in the joints
  vec3 hue = h5 < hues.x ? vec3(0.88, 0.99, 1.16) : h5 < hues.x + hues.y ? vec3(1.18, 0.96, 0.90) : h5 < hues.x + hues.y + hues.z ? vec3(1.16, 1.01, 0.76) : vec3(1.0);
  float spread = h4 - 0.5; spread *= 1.0 + 0.9 * abs(spread); vec3 c = tone.rgb * mix(vec3(1.02, 1.0, 0.97), (1.0 + tone.w * 1.5 * spread) * mix(vec3(1.0), hue, ST_HUE), nb); float cl = 1.0 + ST_CLOUD * (1.0 - nb); c *= mix(ST_FAR, 1.0, nb);
  float m1 = tr_noise(p * 0.21 + 3.0), m2 = tr_noise(p * 0.9 + 11.0), m3 = tr_noise(p * vec2(2.7, 1.9) + 29.0); c *= 1.0 + cl * (0.30 * (m1 - 0.5) + 0.22 * (m2 - 0.5) + 0.24 * (m3 - 0.5) * (1.0 - 0.6 * nb) * (1.0 - smoothstep(0.3, 1.2, f.y)));
  if (nb < 0.99) {   // where single stones blur, clumps of them still differ: each doubling of the pixel shows clumps twice as big, less unlike
    float l = max(log2(fm * ST_CLUMP / z.y), 0.0), l0 = floor(l), a = tr_noise(p / (z.xy * exp2(l0)) + 17.0 * l0), b = tr_noise(p / (z.xy * exp2(l0 + 1.0)) + 17.0 * (l0 + 1.0)); c *= 1.0 + (mix(a, b, l - l0) - 0.5) * 2.0 * ST_CLUMPS * exp2(-0.38 * l) * (1.0 - nb);
  }
  c *= (1.0 + 0.16 * fresh) * (1.0 - 0.13 * worn);
  float grime = smoothstep(0.35, 0.75, tr_noise(p * 0.37 + 71.0)), moss = hues.w * smoothstep(0.45, 0.75, tr_noise(p * 0.55 + 43.0) + 0.25 * kerb_) * (1.0 - worn) * (1.0 - fresh); vec3 low = mix(mix(ST_SAND, ST_PITCH, grime * 0.8), ST_MOSS, moss * 0.85);
  float hollow = mix(1.0 - ST_HOLLOW * 0.30, 1.0 - ST_HOLLOW * (1.0 - smoothstep(0.0, 0.75, h)), nb); c = mix(low, c * mix(1.0, 0.80 + 0.28 * h, nb), stone_); c *= mix(vec3(1.0), vec3(0.86, 0.90, 0.75), moss * (1.0 - 0.5 * h) * 0.6);
  vec2 l = -g * deep * nb; o.lean = clamp(vec2(l.x * s.ax.x - l.y * s.ax.y, l.x * s.ax.y + l.y * s.ax.x), vec2(-1.3), vec2(1.3)) + ST_DIP * vec2(cos(p.x * 1.1 + 2.0 * m1) + 0.6 * cos(p.x * 2.9 + p.y), cos(p.y * 0.8 + 3.0 * m1) + 0.6 * cos(p.y * 2.3 - p.x));
  float pol = clamp(worn + 0.22 * smoothstep(0.5, 0.95, h) + 0.25 * (h5 - 0.5), 0.0, 1.0); o.rough = mix(0.95, mix(ST_ROUGH, ST_SHINE, pol), stone_); o.rough = clamp(mix(sqrt(o.rough * o.rough + 0.10 * deep / 0.015), o.rough, nb), 0.2, 1.0);
  o.ao = hollow; o.sun = sun; o.high = mix(0.62, h * stone_, nb); o.off = nb > 0.01 ? vec2(fract(h4 * 37.0), fract(h5 * 53.0)) : vec2(0.0); o.near_ = nb * (1.0 - tar);
  if (tar > 0.0) { o.lean = mix(o.lean, vec2(0.0), tar); o.ao = mix(o.ao, 1.0, tar); o.sun = mix(o.sun, 1.0, tar); o.rough = mix(o.rough, 0.86, tar); c = mix(c, vec3(0.062, 0.061, 0.060) * (0.85 + 0.3 * m2), tar); o.high = mix(o.high, 0.9, tar); }
  o.alb = c; o.tar = tar; return o;
}
