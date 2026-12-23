// lawn.gdshaderinc — grass on the ground itself: every lawn, meadow and verge that is a painted surface. Included after traced.gdshaderinc.
// Near: the eye's ray is walked through a coat of standing blades (two families of upright planes, a row of blades on each), so blades hide one another, the root is dark, the tip light, the wind moves
// them. The blades widen with the pixel, an octave at a time. Middle: the same colours, the ray walked over the tufts' own height field, so tufts stand up from the ground. Far: the patches alone.
// All that is broader than a blade comes out of pictures drawn by tools/lawn-bake.py (layer 8 of the scanned materials; its blue = the clumps), which the card filters along the view: noise reckoned
// here cannot be filtered so, and that was the smear. Colours are linear, R/G and B/G after photographs of the Invalides and Buttes-Chaumont lawns and of a dry one in Lille.
// tr_grass (settings "grass", "grassNear"): 2 all of it, 1 no blades (phones), 0 no tufts either.
// one column a kind: 1 formal lawn, 2 park lawn, 3 verge and tree pit, 4 meadow (dry where the builder's colour is: San Francisco's hills)
const vec4 LW_H = vec4(0.030, 0.050, 0.085, 0.200);         // height of the blades, m
const vec4 LW_CELL = vec4(0.0062, 0.0075, 0.0095, 0.0130);  // room of a blade, m
const vec4 LW_UNEVEN = vec4(0.25, 0.55, 0.85, 0.80);        // how much the tufts differ in height
const vec4 LW_TUFT = vec4(0.012, 0.035, 0.060, 0.120);      // height of a tuft over its hollow, m
const vec4 LW_LEAN = vec4(0.16, 0.24, 0.32, 0.36);          // lean of a blade, in its room
const vec4 LW_WIND = vec4(0.02, 0.05, 0.09, 0.22);
const vec4 LW_DRY = vec4(0.06, 0.24, 0.34, 0.45);           // share of dry patches
const vec4 LW_CLOVER = vec4(0.00, 0.22, 0.34, 0.12);        // ... of clover
const vec4 LW_BARE = vec4(0.00, 0.05, 0.16, 0.04);          // ... of bare spots
const vec4 LW_DAISY = vec4(0.00, 0.16, 0.10, 0.10);         // daisies, in the cells of a daisied patch
const vec4 LW_STRAW = vec4(0.01, 0.025, 0.08, 0.20);         // blades gone dry, one by one
const vec4 LW_PATCH = vec4(0.10, 0.22, 0.30, 0.30);         // light and dark of the broad patches, ±
const vec3 LW_G1 = vec3(0.080, 0.122, 0.029), LW_G2 = vec3(0.112, 0.152, 0.038);   // green, and the yellower green of thin or sunny places
const vec3 LW_DRYC = vec3(0.215, 0.172, 0.082), LW_CLOVERC = vec3(0.058, 0.106, 0.028), LW_SOIL = vec3(0.120, 0.090, 0.060), LW_GOLD = vec3(0.330, 0.245, 0.110);
const float LW_SIZE = 1.1;          // metres the blade picture covers
const float LW_MEAN = 0.100;       // its mean, linear of c*c
const float LW_FILL = 0.63;         // light a lawn keeps, seen as a whole: far and middle meet the blades here
const float LW_PIXELS = 1.9;        // a blade's room is never less than this many pixels
const float LW_NEAR0 = 0.011, LW_NEAR1 = 0.022;   // pixel size (m) over which the blades hand over to the tufts
const float LW_MID0 = 0.045, LW_MID1 = 0.090;     // ... the tufts to the patches
const float LW_ROOT = 0.30;         // light left at the root
const float LW_THROUGH = 0.55;      // sun through the tips
const float LW_STRIPE = 0.045, LW_STRIPE_W = 1.8; // mowing stripes, ± and width in m: formal lawns only
const float LW_PLAIN = 0.65;         // without blades, near the eye: how much of the tufts' and the picture's contrast is taken away
const float LW_RELIEF = 0.55;       // how much the tufts turn the light
const int LW_STEPS = 14, LW_TUFT_STEPS = 5;

float lw_dither(vec2 f) { return fract(52.9829189 * fract(dot(f, vec2(0.06711056, 0.00583715)))); }
float lw_pick(vec4 v, float k) { return k < 1.5 ? v.x : k < 2.5 ? v.y : k < 3.5 ? v.z : v.w; }
vec4 lw_h4(vec3 p) { vec4 q = fract(vec4(p.xyzx) * vec4(0.1031, 0.1030, 0.0973, 0.1099)); q += dot(q, q.wzxy + 33.33); return fract((q.xxyz + q.yzzw) * q.zywx); }
const mat2 LW_R1 = mat2(vec2(0.829, 0.559), vec2(-0.559, 0.829)), LW_R2 = mat2(vec2(0.454, -0.891), vec2(0.891, 0.454));
// the clumps, 0..1 around 0.5, one picture every `size` m. gx, gy: the pixel on the ground; its long side is cut to LW_ASPECT of the short one, or the far lawn would go flat
float lw_clump(vec2 p, float size, vec2 gx, vec2 gy) { return textureGrad(tr_matN, vec3(p / size, 8.0), gx / size, gy / size).b; }
void lw_cut(inout vec2 gx, inout vec2 gy) { float a = max(length(gx), 1e-6), b = max(length(gy), 1e-6), m = min(a, b) * 7.0; gx *= min(1.0, m / a); gy *= min(1.0, m / b); }

struct LwPlace { vec3 col; float dry; float thin; float daisy; };
// what grows at a place: the same for blades, tufts and far lawn
LwPlace lw_place(float k, float gold, vec2 p, vec2 gx, vec2 gy) {
  LwPlace o; float a = lw_clump(LW_R1 * p, 24.0, LW_R1 * gx, LW_R1 * gy), b = lw_clump(LW_R2 * p + 37.0, 101.0, LW_R2 * gx, LW_R2 * gy), c = lw_clump(p + 11.0, 7.3, gx, gy);
  float broad = b * 0.62 + a * 0.38, fine = a * 0.5 + c * 0.5; float d = lw_pick(LW_DRY, k);
  o.dry = smoothstep(0.70 - d * 0.55, 0.84 - d * 0.45, broad * 0.7 + fine * 0.3); float clover = smoothstep(0.42, 0.34, broad * 0.45 + a * 0.55 - (lw_pick(LW_CLOVER, k) - 0.2) * 0.25) * step(0.001, lw_pick(LW_CLOVER, k)) * smoothstep(0.38, 0.52, c);
  o.thin = smoothstep(0.80 - lw_pick(LW_BARE, k), 0.86 - lw_pick(LW_BARE, k) * 0.6, fine) * step(0.001, lw_pick(LW_BARE, k));
  vec3 g = mix(LW_G1, LW_G2, smoothstep(0.30, 0.72, a * 0.6 + b * 0.4)); g = mix(g, LW_CLOVERC, clover * 0.75); g = mix(g, LW_DRYC, o.dry * 0.62); g = mix(g, LW_GOLD * (0.75 + 0.5 * a), gold * (1.0 - 0.35 * clover));
  g *= 1.0 + (broad - 0.5) * 2.0 * lw_pick(LW_PATCH, k) + (c - 0.5) * 0.35; o.col = mix(g, LW_SOIL, o.thin * 0.6); o.daisy = smoothstep(0.50, 0.62, c * 0.5 + b * 0.5) * (1.0 - o.dry) * (1.0 - gold); return o;
}
// one row of blades: x along it (m), up 0..1 of the coat, `row` which. True: a blade; r: its numbers, tall: its height
bool lw_blade(float x, float up, float cell, float row, float lean, float even, out vec4 r, out float tall) {
  float q = x / cell, c = floor(q); r = lw_h4(vec3(c, row, 7.0)); tall = mix(1.0, 0.30 + 0.70 * r.x, 0.9) * even; if (up >= tall) return false;
  float s = up / tall, at = 0.5 + (r.y - 0.5) * 0.45 + (r.z - 0.5) * 2.0 * lean * s * s; return abs(q - c - at) < 0.30 * (1.0 - s * s) + 0.03;
}
// k: the kind; tint: the builder's colour (display). gx, gy: dFdx, dFdy of p. Gives the matter, the side with its relief and what the sun sends through (to be shadowed by the caller)
void lw_look(float k, vec3 tint, vec3 p, vec3 n, vec3 v, vec3 gx3, vec3 gy3, float dither, inout TrMat m, out vec3 nb, out vec3 through) {
  vec2 gx = gx3.xz, gy = gy3.xz; float px = max(min(length(gx), length(gy)), 0.0004), gold = k > 3.5 ? smoothstep(0.80, 0.92, tint.r / max(tint.g, 0.01)) : 0.0; lw_cut(gx, gy);
  LwPlace w = lw_place(k, gold, p.xz, gx, gy); float nv = clamp(v.y, 0.05, 1.0); vec2 run = -v.xz / nv;   // metres along the ground for a metre down
  float near = tr_grass > 1.5 ? 1.0 - smoothstep(LW_NEAR0, LW_NEAR1, px) : 0.0, mid = 1.0 - smoothstep(LW_MID0, LW_MID1, px), rise = lw_pick(LW_TUFT, k); vec2 q = p.xz; float tuft = 0.5, slope = 0.0; vec2 bend = vec2(0.0);
  if (mid > 0.0) {   // over the tufts: from their tops down until the ray is under one
    if (tr_grass > 0.5 && near < 1.0) { float dt = rise / float(LW_TUFT_STEPS); for (int i = 0; i < LW_TUFT_STEPS; i++) { float down = (float(i) + dither) * dt; q = p.xz + run * down; tuft = lw_clump(LW_R1 * q, 3.1, LW_R1 * gx, LW_R1 * gy); if (1.0 - down / rise < clamp((tuft - 0.5) * 1.7 + 0.5, 0.0, 1.0)) break; } }
    else tuft = lw_clump(LW_R1 * q, 3.1, LW_R1 * gx, LW_R1 * gy);
    if (near < 1.0) { float e = max(0.05, px * 1.5); bend = vec2(lw_clump(LW_R1 * (q + vec2(e, 0.0)), 3.1, LW_R1 * gx, LW_R1 * gy), lw_clump(LW_R1 * (q + vec2(0.0, e)), 3.1, LW_R1 * gx, LW_R1 * gy)) - tuft; bend *= rise * 3.0 / e; }
  }
  vec3 pic = textureGrad(tr_matC, vec3(LW_R2 * q / LW_SIZE, 8.0), LW_R2 * gx / LW_SIZE, LW_R2 * gy / LW_SIZE).rgb, pic2 = pic; float plain = tr_grass > 1.5 ? 0.0 : LW_PLAIN * (1.0 - smoothstep(LW_NEAR0 * 0.6, LW_NEAR1 * 1.4, px)), z2 = LW_SIZE * (plain > 0.0 ? 0.43 : 2.7); if (near < 1.0) pic2 = textureGrad(tr_matC, vec3(q / z2, 8.0), gx / z2, gy / z2).rgb;
  float grain = dot(pic * pic + pic2 * pic2, vec3(0.1667)) / LW_MEAN; vec3 g = w.col * mix(1.0, clamp(grain, 0.35, 1.8), 0.85 * (1.0 - plain * 0.6)) * (1.0 + (tuft - 0.5) * 1.9 * (1.0 - plain) * mid * (0.5 + lw_pick(LW_UNEVEN, k))); float ao = LW_FILL * mix(1.0, 0.72 + 0.56 * tuft, mid * (1.0 - plain)), tip = 0.55; vec2 lie = -bend * LW_RELIEF * mid * (1.0 - plain);
  if (near > 0.0) {
    float cell = lw_pick(LW_CELL, k), oct = floor(max(log2(px * LW_PIXELS / cell), 0.0) + dither), H = lw_pick(LW_H, k) * (1.0 - 0.75 * w.thin); cell *= exp2(oct); float s = cell * 2.6, lean = lw_pick(LW_LEAN, k), rows = 0.0;
    float even = mix(1.0, clamp(0.25 + 1.4 * tuft, 0.3, 1.0), lw_pick(LW_UNEVEN, k)), gust = tr_noise(p.xz * 0.35 + tr_time * vec2(0.9, 0.5)); vec2 sway = vec2(0.8, 0.6) * lw_pick(LW_WIND, k) * H * (gust * 2.0 - 0.6 + 0.35 * sin(tr_time * 5.0 + p.x * 3.0 + p.z * 2.3));
    vec2 a = LW_R1 * p.xz, d = LW_R1 * run * H, sw = LW_R1 * sway; a += (vec2(tr_noise(p.xz * 5.0), tr_noise(p.zx * 5.0 + 9.0)) - 0.5) * s * 1.5; d += vec2(1e-5, 1.3e-5); vec2 cellAt = floor(a / s), st = sign(d), tm = ((cellAt + max(st, 0.0)) * s - a) / d, td = abs(s / d);
    bool hit = false; vec4 r = vec4(0.5); float up = 0.0, tall = 1.0; vec2 face = vec2(0.0);
    for (int i = 0; i < LW_STEPS; i++) {
      bool u = tm.x < tm.y; float t = u ? tm.x : tm.y; if (t > 1.0) break; vec2 c = a + d * t; float h = 1.0 - t; c -= sw * h * h;
      float row = u ? cellAt.x + max(st.x, 0.0) : cellAt.y + max(st.y, 0.0) + 0.5; if (u) { tm.x += td.x; cellAt.x += st.x; } else { tm.y += td.y; cellAt.y += st.y; }
      if (lw_blade(u ? c.y : c.x, h, cell, row * 2.0, lean, even, r, tall)) { hit = true; up = h; face = u ? vec2(-st.x, 0.0) : vec2(0.0, -st.y); break; }
    }
    vec3 b; float bao, btip, s1 = up / max(tall, 0.05);
    if (hit) {
      b = w.col * (0.85 + 0.55 * r.w) * vec3(0.92 + 0.22 * r.y, 1.0, 0.85 + 0.3 * r.z); b = mix(b, LW_DRYC * (0.8 + 0.7 * r.w), step(1.0 - lw_pick(LW_STRAW, k) * (1.0 + 2.0 * w.dry), fract(r.x * 31.7 + r.z * 9.1)) * 0.85); b *= 0.85 + 0.55 * s1; bao = mix(mix(LW_ROOT, 0.62, gold), 1.12, smoothstep(0.0, 0.85, up / max(even, 0.2))); btip = s1 * up;
    } else { b = mix(w.col * mix(0.62, 0.80, gold), LW_SOIL * mix(0.7, 1.1, gold), 0.12 + 0.8 * w.thin) * clamp(grain, 0.4, 1.6); bao = mix(mix(LW_ROOT * 1.3, 0.72, gold), 0.8, w.thin); btip = 0.0; face = vec2(0.0); }
    vec2 dc = p.xz + run * H * 0.15, di = floor(dc / 0.13); vec4 dr = lw_h4(vec3(di, 3.0)); vec2 df = dc - (di + 0.2 + dr.xy * 0.6) * 0.13; float rad = 0.0085 + 0.004 * dr.z, dd = length(df);   // a daisy: white rays, a yellow eye
    if (dr.w < lw_pick(LW_DAISY, k) * w.daisy * 2.0 && dd < max(rad, px * 0.6)) { b = dd < rad * 0.36 && px < 0.004 ? vec3(0.62, 0.42, 0.03) : vec3(0.62, 0.63, 0.58); bao = 1.0; btip = 0.0; face = vec2(0.0); }
    vec2 bl = transpose(LW_R1) * (face * 0.42 + vec2(r.z - 0.5, r.y - 0.5) * 0.7); g = mix(g, b, near); ao = mix(ao, bao, near); tip = mix(tip, btip * 1.5, near); lie = mix(lie, bl * (hit ? 1.0 : 0.0) + lie * 0.6, near);
  }
  if (k < 1.5) g *= 1.0 + LW_STRIPE * smoothstep(-0.15, 0.15, sin(dot(p.xz, vec2(0.94, 0.34)) * 3.14159265 / LW_STRIPE_W)) * 2.0 - LW_STRIPE;
  m.alb = g * mix(1.0, ao, 0.5); m.ao = ao; m.rough = mix(0.90, 0.62, near); m.f0 = 0.022; nb = normalize(n + vec3(lie.x, 0.0, lie.y)); if (dot(nb, v) < 0.04) nb = normalize(nb + v * (0.05 - dot(nb, v)));
  float low = 1.0 - clamp(tr_sunDir.y, 0.0, 1.0), back = dot(-v.xz, tr_sunDir.xz) * (1.0 - nv * 0.5); through = m.alb * vec3(1.15, 1.30, 0.55) * tr_sun * LW_THROUGH * tip * low * (0.35 + 0.65 * back) * step(0.0, back + 0.5);   // against the sun the tips shine, with it they do not
  if (tr_wet > 0.01) { m.alb *= 1.0 - 0.3 * tr_wet; m.rough -= 0.2 * tr_wet; }
}
