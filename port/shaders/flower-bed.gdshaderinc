// flower-bed.gdshaderinc — bedding plants (surface id 17 with uv.x <= -30: -30 - planting; uv.y: metres over the soil; geo/garden_plant.hpp flowers()). The body is closed and low; the eye's ray is walked down
// into it: blossoms on stalks at their own heights, leaves under them, soil below. Beyond FB_FAR one mean of all that. Included after clipped-leaves.gdshaderinc.
// one column a planting: 0 mixed bedding, 1 low carpet, 2 tall and loose, 3 daisies
const vec4 FB_CELL = vec4(0.062, 0.042, 0.088, 0.055);   // room of a blossom, m
const vec4 FB_SHARE = vec4(0.62, 0.72, 0.50, 0.60);      // rooms with a blossom in it
const vec4 FB_PETALS = vec4(5.0, 4.0, 6.0, 11.0);
const vec4 FB_CUP = vec4(0.5, 0.2, 1.0, 0.1);            // flat .. deep cup
const float FB_DEEP = 0.17;                              // how far down the ray goes, m
const float FB_FAR0 = 0.010, FB_FAR1 = 0.022;            // pixel size (m) over which the walk hands over to the mean: some 10 to 20 m
const vec3 FB_LEAF = vec3(0.040, 0.078, 0.020), FB_SOIL = vec3(0.050, 0.036, 0.025), FB_EYE = vec3(0.42, 0.24, 0.02);
const int FB_STEPS = 9;
float fb_pick(vec4 v, float k) { return k < 0.5 ? v.x : k < 1.5 ? v.y : k < 2.5 ? v.z : v.w; }
// the blossom over a place: its height under the body's top (m), or 9; lie: how it leans; r: its numbers; e: place in it, 0..1 from the heart
float fb_bloom(vec2 xz, float k, float cell, out vec2 lie, out vec4 r, out vec2 e) {
  vec2 q = xz / cell, b = floor(q); float best = 9.0; lie = vec2(0.0); r = vec4(0.5); e = vec2(0.0);
  for (int j = 0; j < 4; j++) {
    vec2 c = b + vec2(float(j & 1), float(j >> 1)) - step(fract(q), vec2(0.5)); vec4 h = cl_h4(c + k * 31.0); if (h.x > fb_pick(FB_SHARE, k)) continue;
    vec2 d = q - c - 0.5 - (h.yz - 0.5) * 0.45; float R = 0.40 + 0.14 * h.w, l = length(d) / R, a = atan(d.y, d.x + 1e-5) + h.y * 6.28, edge = 0.80 + 0.20 * abs(cos(a * fb_pick(FB_PETALS, k) * 0.5)); if (l > edge) continue;
    float low = cell * (0.75 * h.z * 1.3 + fb_pick(FB_CUP, k) * 0.24 * (1.0 - l * l) + (1.0 - fb_pick(FB_CUP, k)) * 0.30 * l * l); if (low < best) { best = low; lie = d / R * mix(0.7, -0.8, fb_pick(FB_CUP, k)) + (h.zy - 0.5) * 0.5; r = h; e = vec2(l / edge, a); }
  }
  return best;
}
void fb_look(vec3 c, vec2 uv, vec3 p, vec3 n, vec3 v, vec3 gx, vec3 gy, float dither, inout TrMat m, out vec3 nb) {
  float k = floor(-uv.x - 30.0 + 0.5), px = max(min(length(gx), length(gy)), 0.0003), walk = 1.0 - smoothstep(FB_FAR0, FB_FAR1, px), cell = fb_pick(FB_CELL, k), share = fb_pick(FB_SHARE, k), broad = tr_noise(p.xz * 1.3), mid_ = tr_noise(p.xz * 7.0); vec3 bloom = tr_lin(c) * 1.35;
  float over = smoothstep(0.015, 0.05, uv.y + (tr_noise(p.xz * 23.0) - 0.5) * 0.06);   // leaves hang raggedly over the bank of soil
  vec3 leaf = FB_LEAF * (0.75 + 0.5 * mid_), g = mix(leaf * 0.75, bloom * 0.85, share * 0.72 * (0.75 + 0.5 * broad) * smoothstep(0.02, 0.08, uv.y)) * (0.75 + 0.5 * mid_); g = mix(FB_SOIL, g, over); float ao = 0.75; vec2 lie = (vec2(tr_noise(p.xz * 9.0), tr_noise(p.zx * 9.0 + 5.0)) - 0.5) * 0.7;
  if (walk > 0.0) {
    vec3 b = FB_SOIL * (0.7 + 0.6 * mid_); float bao = 0.35; vec2 bl = vec2(0.0); float nv = max(v.y, 0.12), base = max(0.0, uv.y);
    for (int i = 0; i < FB_STEPS; i++) {
      float d = FB_DEEP * (float(i) + dither) / float(FB_STEPS), y = base - d; if (y < 0.0) break; vec2 q = p.xz - v.xz / nv * d; vec2 t; vec4 r; vec2 e; float at = y > 0.035 ? fb_bloom(q, k, cell, t, r, e) : 9.0, step_ = FB_DEEP / float(FB_STEPS);
      if (d >= at && d < at + step_ + 0.014) { float eye_ = 1.0 - smoothstep(0.20, 0.27, e.x), vein = 0.90 + 0.14 * cos(e.y * fb_pick(FB_PETALS, k)); b = bloom * (0.78 + 0.5 * r.w) * mix(0.62, 1.08, smoothstep(0.1, 0.8, e.x)) * vein; b = mix(b, k > 2.5 ? FB_EYE : k > 1.5 ? b * 0.4 : FB_EYE * 0.8, eye_ * (k > 0.5 && k < 1.5 ? 0.5 : 0.9)); bl = t; bao = mix(1.0, 0.55, d / FB_DEEP); break; }
      vec4 L = cl_leaf(q / 0.034 + 17.0 * k); if (L.x > 0.0 && d > FB_DEEP * (0.95 - 0.75 * L.x)) { b = FB_LEAF * (0.7 + 0.8 * L.w) * vec3(0.9 + 0.35 * fract(L.w * 9.0), 1.0, 0.9); bl = L.yz * 0.8; bao = mix(0.85, 0.25, d / FB_DEEP); break; }
    }
    g = mix(g, b, walk); ao = mix(ao, bao, walk); lie = mix(lie, bl, walk);
  }
  m.alb = g * mix(1.0, ao, 0.5); m.ao = ao; m.rough = 0.7; m.f0 = 0.03; nb = normalize(n + vec3(lie.x, 0.0, lie.y) * 0.75); if (dot(nb, v) < 0.05) nb = normalize(nb + v * (0.06 - dot(nb, v)));
  m.shine = g * tr_sun * pow(max(dot(-v, tr_sunDir), 0.0), 3.0) * ao * 0.25;
}
