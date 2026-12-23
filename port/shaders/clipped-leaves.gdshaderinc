// clipped-leaves.gdshaderinc — box, yew and pleached lime under the shears (surface id 16, "clipped"): the smooth solid of geo/topiary_cone.hpp and the hedges becomes the outside of a coat of small
// leaves. The eye's ray is walked into the coat until it meets a leaf; where the solid curves away and it meets none, the pixel is left out, so the outline is leaves too, not a smooth edge.
// The leaves grow with the pixel (an octave at a time, dithered), so far ones neither shimmer nor turn into paint. Included after traced.gdshaderinc.
const float CL_LEAF = 0.030;        // a leaf's cell, m
const float CL_COAT = 1.9;          // the coat's depth, in leaves
const float CL_COAT_MOST = 0.13;    // ... m
const float CL_PIXELS = 3.6;        // a leaf is never smaller than this many pixels
const float CL_FAR = 0.26;          // the biggest "leaf" (a tuft), m
const float CL_TILT = 0.85;         // how much the leaves lie about
const float CL_TONE = 0.42;         // a leaf's own tone, ±half
const float CL_TIPS = 0.20;         // the share of pale new leaves
const float CL_DARK = 0.16;         // what is left of the light down between the leaves
const float CL_LUMP = 0.35;         // the unevenness the shears leave
const vec3 CL_GREEN = vec3(0.046, 0.088, 0.020);
const vec3 CL_NEW = vec3(0.125, 0.185, 0.035);
const int CL_STEPS = 9;
// loose bushes (geo/garden_plant.hpp shrub(): uv.x -30, uv.y the kind): the same coat, deeper and unshorn
const float CL_LOOSE_LEAF0 = 0.85, CL_LOOSE_LEAF1 = 1.45;   // leaf, in clipped leaves: small kinds, large kinds
const float CL_LOOSE_COAT = 2.0;                           // depth of the coat
const float CL_LOOSE_LUMP = 2.6;                           // unevenness
const vec3 CL_LOOSE_WARM = vec3(1.10, 0.82, 0.85);          // its colour, duller
const float CL_LOOSE_HUE = 0.80;                           // how much the builder's own colour counts

vec4 cl_h4(vec2 p) { vec4 q = fract(vec4(p.xyxy) * vec4(0.1031, 0.1030, 0.0973, 0.1099)); q += dot(q, q.wzxy + 33.33); return fract((q.xxyz + q.yzzw) * q.zywx); }
// the topmost leaf over a place (in cells): its height 0..1, how it lies, its number
vec4 cl_leaf(vec2 q) {
  vec2 b = floor(q); vec4 best = vec4(0.0, 0.0, 0.0, 0.5);
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    vec2 c = b + vec2(float(i), float(j)); vec4 r = cl_h4(c); vec2 d = q - c - r.xy; float a = r.z * 6.2831853, s = sin(a), k = cos(a); vec2 e = vec2(d.x * k + d.y * s, d.y * k - d.x * s);
    float w = 0.40 * (1.0 - 0.35 * e.x * e.x), g = e.x * e.x * 1.45 + e.y * e.y / (w * w); if (g > 1.0) continue;
    float h = 0.42 + 0.58 * r.w - 0.26 * g; if (h > best.x) { vec2 t = vec2(r.x - 0.5, r.y - 0.5) * 1.6 + vec2(-s, k) * e.y * 1.5 + vec2(k, s) * e.x * 0.5; best = vec4(h, t, fract(r.w * 17.0 + r.z)); }
  }
  return best;
}
// c: the builder's colour (display). gx, gy: how the place moves over a pixel; bend: how the side turns over it. False: nothing of the plant is in this pixel
bool cl_look(vec3 c, vec3 p, vec3 n, vec3 v, vec3 gx, vec3 gy, float bend, float dither, vec2 loose, inout TrMat m, out vec3 nb) {   // loose: 1 for a loose bush, its kind 0..1
  nb = n; if (dot(n, v) < 0.0) return false;   // (a far side, seen through the leaves left out)
  float leaf_ = CL_LEAF * mix(1.0, mix(CL_LOOSE_LEAF0, CL_LOOSE_LEAF1, loose.y), loose.x), px = max(length(gx), length(gy)) * max(abs(dot(n, v)), 0.25), oct = max(log2(px * CL_PIXELS / leaf_), 0.0); oct = floor(oct + dither); float cell = min(leaf_ * exp2(oct), CL_FAR), coat = min(cell * CL_COAT, CL_COAT_MOST) * mix(1.0, CL_LOOSE_COAT, loose.x);
  vec3 a = abs(n + (vec3(tr_noise(p.yz * 9.0), tr_noise(p.zx * 9.0), tr_noise(p.xy * 9.0)) - 0.5) * 0.25), U = vec3(1.0, 0.0, 0.0), W = vec3(0.0, 1.0, 0.0); float side = 7.0;
  if (a.x >= a.y && a.x >= a.z) { U = vec3(0.0, 0.0, 1.0); side = 31.0; } else if (a.y >= a.z) { W = vec3(0.0, 0.0, 1.0); side = 57.0; }
  float nv = clamp(dot(n, v), 0.02, 1.0), k = clamp(bend / max(length(gx) + length(gy), 1e-5), 0.0, 9.0), sink = 0.5 * k * (1.0 - nv * nv), far_ = coat / max(nv, 0.16); bool round_ = nv * nv < 4.0 * sink * coat; if (round_) far_ = min(far_ * 1.5, nv / max(sink, 1e-4));
  vec4 L = vec4(0.0, 0.0, 0.0, 0.5); float deep = 1.0; bool hit = false;
  for (int i = 0; i < CL_STEPS; i++) {
    float t = far_ * (float(i) + dither * 0.5) / float(CL_STEPS), d = (t * nv - sink * t * t) / coat; vec3 q = p - v * t; L = cl_leaf(vec2(dot(q, U), dot(q, W)) / cell + side);
    if (L.x > 0.0 && d >= 1.0 - L.x) { hit = true; deep = clamp(d, 0.0, 1.0); break; }
  }
  if (!hit && round_ && oct < 4.0) return false;
  float far01 = clamp(oct / 3.0, 0.0, 1.0), broad = tr_noise(p.xz * 1.7 + p.y * 1.3), mid = tr_noise(p.xz * 5.5 + p.y * vec2(4.1, -3.7)), lum = dot(c, vec3(0.3, 0.59, 0.11)), tone = clamp(lum / 0.068, 0.7, 1.5);
  vec3 g = CL_GREEN * tone * mix(vec3(1.0), c / max(lum, 1e-3) * mix(vec3(0.95, 0.72, 1.9), CL_LOOSE_WARM, loose.x), mix(0.25, CL_LOOSE_HUE, loose.x)); float young = step(1.0 - CL_TIPS * (0.4 + 1.2 * broad), fract(L.w * 7.3)) * smoothstep(0.7, 0.2, deep);
  g = mix(g, CL_NEW * tone, young * 0.75) * (1.0 + (L.w - 0.5) * 2.0 * CL_TONE * mix(1.0, 0.6, far01)) * (0.8 + 0.4 * mid);
  if (!hit) { g *= 0.35; deep = 1.0; }
  float open_ = mix(1.0, CL_DARK, smoothstep(0.1, 0.95, deep)); m.alb = g * mix(1.0, open_, 0.55); m.ao = open_; m.rough = mix(mix(0.42, 0.60, loose.x), 0.7, far01); m.f0 = 0.035;
  vec2 lump = vec2(tr_noise(p.xz * 3.1 + p.y * 2.3) - 0.5, tr_noise(p.zx * 3.4 - p.y * 2.9 + 19.0) - 0.5) * CL_LUMP * 2.0 * mix(1.0, CL_LOOSE_LUMP, loose.x); vec2 lie = L.yz * CL_TILT * mix(1.0, 0.6, far01) + lump;
  nb = normalize(n + U * lie.x + W * lie.y); if (dot(nb, v) < 0.05) nb = normalize(nb + v * (0.06 - dot(nb, v)));
  float back = pow(max(dot(-v, tr_sunDir), 0.0), 3.0) * (1.0 - deep); m.shine = g * vec3(1.3, 1.5, 0.5) * tr_sun * back * 0.35;   // the low sun through the outer leaves
  return true;
}
