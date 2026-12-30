// furniture.gdshaderinc: the port's street and park furniture (geo/furniture_fine.hpp, drawn by godot/src/furniture_port.h), lit by traced.gdshaderinc.
// COLOR.r: the surface (furniture_fine.hpp Surface) / 255, gba: its colour as painted. custom: rgb the piece's own colour (TINT), w its second one (TINT2), 5-6-5 bits as a number
// Paint, iron, wood and stone take their marks from the scans (scan.gdshaderinc tr_lay), laid in the piece's own frame: each piece its own place in the picture and its own age, new to neglected.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float FU_NEAR0 = 9.0;       // m: the scans in full, and gone
const float FU_NEAR1 = 26.0;
const float FU_FLAKE = 0.62;      // old iron (OLD_IRON: bollards, skips) older than this (0 new .. 1) has lost paint in sheets
const float FU_RUST = 0.62;       // how much noise it takes old iron to rust; lower: more rust. All other paint is sound: satin, chipped only at edges and foot
const float FU_CHIP = 0.80;       // how much noise it takes to chip sound paint; lower: more chips
const float FU_SATIN = 0.30;      // how much of the paint scan's marks sound paint shows
const float FU_WEAR = 0.60;       // how bare the edges of old pieces are, 0 .. 1
const float FU_STICK = 0.26;      // the share of the sticker places on a cabinet, news box or big bin that are taken, on the most used ones
const float FU_FILL = 0.68;       // how high a clear bag is full, m, give or take
const float FU_NUM_W = 0.030;     // a house number's digit, m wide
varying vec4 vA;    // local place, surface
varying vec4 vB;    // colour, a number of its own for every piece
varying vec3 vP; varying vec3 vN; varying vec3 vC;   // vC: the second colour (CANE)
varying vec3 vL; varying vec4 vX;                    // the local normal; the piece's x and z axes in the world (their x and z)
vec3 bits565(float w) { return vec3(floor(w / 2048.0) / 31.0, mod(floor(w / 32.0), 64.0) / 63.0, mod(w, 32.0) / 31.0); }
void vertex() {
  float k = floor(COLOR.r * 255.0 + 0.5); vA = vec4(VERTEX, k); vC = bits565(INSTANCE_CUSTOM.w);
  vec3 c = COLOR.gba; bool gone = false; if (k == 29.0) { gone = floor(COLOR.g * 4.0) != floor(fract(sin(dot(floor(MODEL_MATRIX[3].xz * 4.0), vec2(12.9898, 78.233))) * 43758.5453 * 3.0) * 4.0); c = vec3(COLOR.b, COLOR.a, COLOR.a); vA.w = gone ? 31.0 : 27.0; }   // SOME: on one piece in four
  if (k == 1.0 || k == 12.0 || k == 14.0 || k == 17.0 || k == 18.0 || k == 26.0 || k == 28.0 || k == 30.0 || k > 31.5) c = INSTANCE_CUSTOM.rgb; if (k == 30.0) vC = COLOR.gba; if (k == 2.0) c = vC;
  vec3 o = MODEL_MATRIX[3].xyz; vB = vec4(c, fract(sin(dot(floor(o.xz * 4.0), vec2(12.9898, 78.233))) * 43758.5453));
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL; vL = NORMAL; vec3 x = normalize(w[0].xyz), z = normalize(w[2].xyz); vX = vec4(x.x, x.z, z.x, z.z);
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q; if (gone) POSITION = vec4(0.0, 0.0, 0.0, 1.0);
}
float fu_bar(vec2 p, vec2 a, vec2 b) { vec2 d = b - a, q = p - a; return length(q - d * clamp(dot(q, d) / max(dot(d, d), 1e-6), 0.0, 1.0)); }
float fu_digit(vec2 p, int n) {   // distance to a digit's strokes; it stands 1 wide and 1.7 high about the origin
  const float H = 0.72; float d = 9.0;
  if (n == 0) { vec2 q = vec2(p.x / 0.40, p.y / H); return abs(length(q) - 1.0) * 0.40 / max(0.55, length(q)); }
  if (n == 1) { d = fu_bar(p, vec2(0.05, -H), vec2(0.05, H)); return min(d, fu_bar(p, vec2(0.05, H), vec2(-0.22, 0.42))); }
  if (n == 4) { d = fu_bar(p, vec2(0.18, -H), vec2(0.18, H)); d = min(d, fu_bar(p, vec2(0.18, H), vec2(-0.40, -0.22))); return min(d, fu_bar(p, vec2(-0.40, -0.22), vec2(0.42, -0.22))); }
  if (n == 7) { d = fu_bar(p, vec2(-0.38, H), vec2(0.38, H)); return min(d, fu_bar(p, vec2(0.38, H), vec2(-0.12, -H))); }
  vec2 up = p - vec2(0.0, 0.35), lo = p + vec2(0.0, 0.33); float r = 0.37, cu = abs(length(up) - r), cl = abs(length(lo) - (r + 0.02));
  if (n == 8) return min(abs(length(up) - 0.33), abs(length(lo) - 0.39)); if (n == 6) { d = cl; return min(d, fu_bar(p, vec2(-0.38, -0.28), vec2(0.14, H))); } if (n == 9) { d = cu; return min(d, fu_bar(p, vec2(0.38, 0.30), vec2(-0.14, -H))); }
  if (n == 2) { d = up.y > -0.12 || up.x > 0.0 ? (up.y < -0.12 && up.x < 0.2 ? 9.0 : cu) : 9.0; d = min(d, fu_bar(p, vec2(0.33, 0.20), vec2(-0.38, -H))); return min(d, fu_bar(p, vec2(-0.38, -H), vec2(0.40, -H))); }
  if (n == 3) { d = up.x > -0.05 || up.y > 0.12 ? cu : 9.0; return min(d, lo.x > -0.05 || lo.y < -0.12 ? cl : 9.0); }
  d = lo.x > -0.12 || lo.y < -0.16 ? cl : 9.0; d = min(d, fu_bar(p, vec2(-0.28, H), vec2(0.34, H))); return min(d, fu_bar(p, vec2(-0.28, H), vec2(-0.32, 0.02)));   // 5
}
float fu_number(vec2 p, int v, float w) {   // the share of the pixel a number covers, its middle at the origin
  int n = v > 999 ? 4 : v > 99 ? 3 : v > 9 ? 2 : 1; float step_ = w * 1.18, x = p.x / step_ + float(n) * 0.5; int i = int(floor(x)); if (i < 0 || i >= n) return 0.0; int q = v; for (int j = i; j < n - 1; j++) q /= 10; q -= (q / 10) * 10; float d = fu_digit(vec2((fract(x) - 0.5) * step_, p.y) / w, q) * w, e = max(fwidth(p.y), 1e-5); return clamp((w * 0.115 - d) / e + 0.5, 0.0, 1.0);
}
// a railing's field (30, geo/fence_parts.hpp): how much of the pixel its bars, rails and heads cover. Exact shares (a box filter), so nothing crawls: sharp near by, an even veil from afar. t: how oblique it is seen (round bars keep their breadth)
float fw_bars(float x, float n, float r, float t) { float w = max(fwidth(x * n), 1e-4), d = min(1.0, 2.0 * r * n / t), a = x * n + 0.5 * d - 0.5 * w + 0.5, b = a + w; return clamp((floor(b) * d + min(fract(b), d) - floor(a) * d - min(fract(a), d)) / w, 0.0, 1.0); }
float fw_line(float y, float at, float h) { float w = max(fwidth(y), 1e-5); return clamp((min(y + 0.5 * w, at + h) - max(y - 0.5 * w, at - h)) / w, 0.0, 1.0); }
float fw_rings(vec2 p) { vec2 q = vec2((fract(p.x * 3.5) - 0.5) / 3.5, p.y - 1.09); float w = max(max(fwidth(p.x), fwidth(p.y)), 1e-5); return mix(clamp((0.007 - abs(length(q) - 0.052)) / w + 0.5, 0.0, 1.0), 0.13, smoothstep(0.02, 0.06, w)); }
float fw_cover(vec2 p, int f, float t) {
  if (f == 4) { vec2 g = vec2(p.x + p.y, p.x - p.y) * 14.0; return min(1.0, 1.0 - (1.0 - fw_bars(g.x, 1.0, 0.026, 1.0)) * (1.0 - fw_bars(g.y, 1.0, 0.026, 1.0))); }
  if (f == 3) return fw_rings(p);
  float x = p.x, bar = fw_bars(x, 7.0, f == 0 ? 0.011 : 0.0098, t), top = f == 0 ? 1.67 : f == 1 ? 1.16 : 0.93, up = clamp((p.y - top) / (f == 0 ? 0.13 : 0.10), 0.0, 1.0), e = max(fwidth(p.y), 1e-5);
  if (f != 1 && p.y > top) bar = fw_bars(x, 7.0, (f == 0 ? 0.024 : 0.021) * (1.0 - up), t);
  float rail = f == 0 ? max(fw_line(p.y, 0.40, 0.018), fw_line(p.y, 1.52, 0.018)) : f == 2 ? max(fw_line(p.y, 0.12, 0.018), fw_line(p.y, 0.92, 0.018)) : max(fw_line(p.y, 0.14, 0.015), max(fw_line(p.y, 1.02, 0.015), fw_line(p.y, 1.16, 0.015)));
  if (f == 1) { bar = max(bar, p.y > 1.02 ? fw_rings(p) : 0.0); }
  return 1.0 - (1.0 - bar) * (1.0 - rail);
}
// where sound paint has lost a chip: a few millimetres to a centimetre, nearly all of them in the lowest hand's breadths
float fu_chip(vec2 q, float old, float y) { float h = tr_noise(q * 46.0) * 0.62 + tr_noise(q * 131.0 + 9.0) * 0.38, at = FU_CHIP - 0.10 * old * smoothstep(0.45, 0.02, y) + 0.05 * (1.0 - old); return smoothstep(at, at + 0.03, h); }
void fragment() {
  if (vA.w > 30.5 && vA.w < 31.5) discard;
  float k = floor(vA.w + 0.5); bool rusty = k == 32.0; if (rusty) k = 14.0; if (k == 33.0) k = 25.0;   // OLD_IRON, TINT_BOARD
  vec3 ng = normalize(vN), v = normalize(tr_eye - vP), nl = normalize(vL); if (dot(ng, v) < 0.0) { ng = -ng; nl = -nl; }
  float dist = length(tr_eye - vP), near = 1.0 - smoothstep(12.0, 40.0, dist), scan = 1.0 - smoothstep(FU_NEAR0, FU_NEAR1, dist), blot = tr_noise(vA.xz * 9.0 + vA.y * 7.0 + vB.w * 50.0), foot = smoothstep(0.35, 0.0, vA.y) * (0.4 + 0.6 * blot), old = fract(vB.w * 7.31);
  vec3 p = vA.xyz, gx = dFdx(p), gy = dFdy(p), a = abs(nl), ax = a.y > max(a.x, a.z) ? vec3(0.0, sign(nl.y), 0.0) : a.x > a.z ? vec3(sign(nl.x), 0.0, 0.0) : vec3(0.0, 0.0, sign(nl.z)), n = nl; vec2 flat_ = a.y > max(a.x, a.z) ? p.xz : a.x > a.z ? p.zy : p.xy;
  float bend = length(fwidth(normalize(vL))) / max(length(fwidth(p)), 1e-5), worn = (k == 28.0 ? 0.7 * smoothstep(9.0, 48.0, bend) : smoothstep(45.0, 130.0, bend)) * scan * smoothstep(rusty ? 0.30 : 0.58, rusty ? 0.62 : 0.68, tr_noise(p.xz * 31.0 + p.y * 23.0 + vB.w * 40.0) * 0.6 + 0.25 * old + 0.12 * smoothstep(0.5, 0.0, p.y)) * FU_WEAR;   // 1/m: only small roundings bend so; there paint goes first
  vec3 c = tr_lin(vB.rgb); TrMat m = tr_mat(c, 0.6);
  if (k == 30.0) { int f = int(vC.r * 255.0 + 0.5); float h = fw_cover(vA.xy, f, max(abs(dot(ng, v)), 0.12)); if (h < fract(52.9829189 * fract(dot(floor(FRAGCOORD.xy), vec2(0.06711056, 0.00583715)))) * 0.98 + 0.01) discard; }
  if (k < 2.5 || k > 29.5 || k == 14.0 || k == 5.0 || k == 28.0) {   // paint baked on steel, or thick on cast iron: sound and satin, small chips at edges and foot, dust near the ground; only old iron (32) flakes and rusts
    bool cast = k > 2.5 && k < 27.0; m.alb = c * (0.96 + 0.08 * blot); m.rough = (cast ? 0.46 : 0.38) + 0.08 * blot; m.metal = k == 5.0 ? 0.1 : 0.0; float r = m.rough; vec3 b = m.alb;
    if (scan > 0.01) {
      tr_lay(M_METAL_PAINT, 0.7, FU_SATIN * scan, (cast ? 0.35 : 0.12) * scan, 0.0, vB.w, p, gx, gy, ax, b, n, r);
      if (rusty) { float f = smoothstep(FU_FLAKE, 1.0, old); if (f > 0.02) tr_lay(M_METAL_FLAKE, 0.8, 0.6 * f * scan, 0.5 * f * scan, 0.0, vB.w + 0.3, p, gx, gy, ax, b, n, r);
        float rust = smoothstep(FU_RUST, FU_RUST + 0.10, tr_noise(flat_ * 17.0 + vB.w * 90.0) * 0.5 + tr_noise(flat_ * 61.0) * 0.22 + 0.34 * foot * old + 0.10 * old) * scan; if (rust > 0.01) tr_lay(M_RUST, 0.6, 0.9 * rust, 0.6 * rust, rust, vB.w, p, gx, gy, ax, b, n, r);
        float run = tr_noise(vec2(flat_.x * 70.0, flat_.y * 2.6) + vB.w * 30.0); b = mix(b, b * vec3(0.72, 0.52, 0.36), smoothstep(0.66, 0.95, run) * 0.55 * old * scan * step(a.y, 0.6)); }
      else b = mix(b, vec3(0.15, 0.14, 0.13), fu_chip(flat_ + vB.w * 60.0, old, p.y) * scan);
    }
    b = mix(b, mix(vec3(0.20, 0.19, 0.18), vec3(0.11, 0.045, 0.02), smoothstep(0.45, 0.7, tr_noise(p.xy * 40.0 + p.z * 40.0)) * (rusty ? 0.7 : 0.15)), worn); r = mix(r, 0.5, worn); m.metal = max(m.metal, 0.5 * worn);
    if (k == 28.0 && a.y < 0.6 && scan > 0.01) {   // stickers, some torn, some bleached
      vec2 g = flat_ / 0.19 + vec2(vB.w * 37.0, a.x > a.z ? 9.0 : 0.0) + sign(nl.x + nl.z * 2.0) * 5.0, i = floor(g), q = (fract(g) - 0.5) * 0.19; float h = tr_hash(i), h1 = tr_hash(i + 17.3), h2 = tr_hash(i + 41.9), h3 = tr_hash(i + 73.1);
      if (h < FU_STICK * (0.25 + old) && p.y > 0.35) { q += (vec2(h1, h2) - 0.5) * 0.05; float t = (h3 - 0.5) * 0.8; q = mat2(vec2(cos(t), sin(t)), vec2(-sin(t), cos(t))) * q; vec2 s = vec2(mix(0.020, 0.046, h2), mix(0.016, 0.036, h1)), e = s - abs(q); float d = h1 > 0.6 ? s.y - length(q) : min(e.x, e.y), px = max(fwidth(p.y) + fwidth(p.x) + fwidth(p.z), 1e-5), torn = smoothstep(0.62, 0.66, tr_noise(q * 60.0 + h * 90.0) * 0.8 + 0.25 * h3), on = clamp(d / px + 0.5, 0.0, 1.0) * scan;
        vec3 ink = 0.04 + 0.62 * pow(0.5 + 0.5 * cos(6.2832 * (vec3(h3) + vec3(0.0, 0.33, 0.67))), vec3(2.0)); ink = mix(ink, vec3(dot(ink, vec3(0.333))), 0.35 + 0.4 * h2); float mark_ = step(0.55, tr_noise(q * vec2(70.0, 160.0) + h1 * 50.0)) * step(0.005, d); vec3 s_ = mix(vec3(0.60, 0.59, 0.55), mix(ink, vec3(0.55), mark_ * 0.8), step(0.003, d)); s_ = mix(s_, vec3(0.50, 0.48, 0.43), torn); b = mix(b, s_ * (0.75 + 0.25 * blot), on * (1.0 - torn * step(0.5, h2))); r = mix(r, 0.55, on); }
    }
    m.alb = mix(b, vec3(0.13, 0.115, 0.09), (k == 28.0 ? 0.6 : 0.30) * foot); m.rough = r; m.coat = 0.35 * (1.0 - (rusty ? 0.6 : 0.3) * old);
  } else if (k < 3.5 || (k > 24.5 && k < 26.5)) {   // boards: bare and oiled (3), painted (25), a door in its own paint (26). The grain runs along x (a bench), up a door
    bool up = k == 26.0; vec3 b = c * (0.92 + 0.14 * blot), q = up ? p : p.yxz, qx = up ? gx : gx.yxz, qy = up ? gy : gy.yxz, qn = up ? ax : ax.yxz, nn = up ? n : n.yxz; float r = k < 3.5 ? 0.6 : 0.42;
    if (k < 3.5) { vec2 g = a.x > 0.7 ? vec2(vA.z, vA.y) : vec2(vA.x, vA.y + vA.z * 0.9); float e = tr_noise(vec2(g.x * 3.0, g.y * 95.0) + vB.w * 30.0); b *= mix(1.0, 0.78 + 0.40 * e, 0.35 + 0.65 * near * (1.0 - scan * 0.5)); if (scan > 0.01) tr_lay(M_WOOD_GREY, 0.8, 0.8 * scan, 0.5 * scan, 0.25 * old * scan, vB.w, q, qx, qy, qn, b, nn, r); }
    else if (scan > 0.01) { tr_lay(M_WOOD_PAINT, 0.9, 0.5 * scan, 0.30 * scan, 0.0, vB.w, q, qx, qy, qn, b, nn, r); b = mix(b, up ? mix(c, vec3(0.20, 0.16, 0.12), 0.35) : vec3(0.30, 0.27, 0.22), fu_chip(q.yx * vec2(1.0, 0.35) + vB.w * 60.0, old, p.y) * scan * (up ? smoothstep(0.7, 0.2, p.y) : 1.0)); }   // (a door loses its paint at the foot only, and the wood under it is dull: pale chips all over a black one were white dots)
    if (k > 24.5) b = mix(b, vec3(0.23, 0.20, 0.165), worn * 0.8); n = up ? nn : nn.yxz; m.alb = b * (1.0 - 0.25 * foot); m.rough = r; m.coat = k < 3.5 ? 0.15 : up ? 0.45 : 0.25;
  } else if (k < 4.5) { m.alb = c * (0.9 + 0.2 * blot) * (1.0 - 0.3 * foot); m.rough = 0.34 + 0.12 * blot + 0.10 * near * tr_noise(flat_ * vec2(40.0, 260.0)); m.metal = 0.85; m.mirror = 0.12; }   // steel, brass
  else if (k < 6.5) {   // granite and cast stone
    vec3 b = c * (0.90 + 0.16 * blot); float r = 0.8; if (scan > 0.01) tr_lay(M_GRANITE, 0.7, 0.85 * scan, 0.5 * scan, 0.0, vB.w, p, gx, gy, ax, b, n, r); vec3 q = floor(vA.xyz * 420.0); float s = tr_hash(q.xy + q.z * 17.0); m.alb = b * mix(1.0, 0.80 + 0.40 * s, 0.5 * near) * (1.0 - 0.30 * foot); m.rough = r;
  } else if (k < 7.5) { m.alb = c; m.rough = 0.08; m.coat = 1.0; }                                         // a screen, a solar cell, a dark pane
  else if (k < 8.5) { m.alb = c * (0.6 + 0.8 * tr_noise(vA.xz * 70.0)); m.rough = 0.95; float r = 0.95; if (scan > 0.01) tr_lay(M_SOIL, 0.5, 0.9 * scan, 0.7 * scan, 0.0, vB.w, p, gx, gy, ax, m.alb, n, r); }   // soil
  else if (k < 9.5) { m.alb = c * mix(0.75 + 0.5 * tr_noise(vA.xz * 26.0 + vA.y * 31.0), 0.8 + 0.4 * tr_noise(vA.xy * 60.0 + vA.z * 40.0), near); m.rough = 0.55; m.ao = mix(0.45, 1.0, smoothstep(0.55, 0.95, vA.y)); }   // leaves
  else if (k < 10.5) { m.alb = c * (0.94 + 0.12 * blot) + vec3(0.02) * foot; m.rough = 0.5 + 0.12 * tr_noise(flat_ * 130.0) * near; }   // plastic, rubber
  else if (k < 11.5) {   // clear film in folds, pressed against what is in it; empty above that
    float fill = FU_FILL + 0.18 * (vB.w - 0.5) + 0.05 * sin(atan(p.z, p.x) * 2.0 + vB.w * 20.0), t = atan(p.z, p.x) * 0.19; vec2 g = vec2(t, p.y) / 0.062 + vB.w * 31.0, i = floor(g), at = i; float d0 = 9.0, d1 = 9.0;
    for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { vec2 o = i + vec2(float(x), float(y)), q = o + vec2(tr_hash(o), tr_hash(o + 5.7)) - g; q.y *= 0.6 + tr_hash(o + 9.1); float d = dot(q, q); if (d < d0) { d1 = d0; d0 = d; at = o; } else d1 = min(d1, d); }
    float h = tr_hash(at + 3.3), h1 = tr_hash(at + 21.0), gap = smoothstep(0.0, 0.16, d1 - d0); vec3 it = h < 0.34 ? vec3(0.42, 0.40, 0.36) : h < 0.56 ? vec3(0.22, 0.13, 0.065) : h < 0.68 ? vec3(0.34, 0.03, 0.025) : h < 0.78 ? vec3(0.03, 0.10, 0.24) : h < 0.88 ? vec3(0.05, 0.17, 0.05) : vec3(0.36, 0.25, 0.04);
    it *= (0.6 + 0.6 * h1) * mix(0.18, 1.0, gap); float in_ = smoothstep(fill + 0.012, fill - 0.012, p.y), rim = smoothstep(0.895, 0.925, p.y); vec3 film = c * mix(0.20, 0.38, rim); m.alb = mix(film, it * mix(vec3(1.0), c, 0.35) + c * 0.035, in_);
    vec2 cr = vec2(tr_noise(vec2(t * 95.0, p.y * 9.0) + vB.w * 9.0), tr_noise(vec2(t * 60.0, p.y * 26.0) + 17.0)) - 0.5; m.alb += c * 0.16 * smoothstep(0.24, 0.42, abs(cr.x)) * near; n = normalize(n + vec3(cr.x, cr.y * 0.5, cr.y) * 0.9 * near); m.rough = 0.22; m.coat = 0.8; }
  else if (k < 12.5) {   // woven cane: strands over and under, the second colour in every third
    vec2 g = vec2(vA.x, a.y > 0.6 ? vA.z : vA.y) * 90.0, i = floor(g), f = fract(g) - 0.5; float over = mod(i.x + i.y, 2.0), e = over > 0.5 ? abs(f.y) : abs(f.x); bool two = mod(i.x, 3.0) < 0.5 && mod(i.y, 3.0) < 0.5;
    vec3 b = two ? tr_lin(vC) : c; m.alb = mix(mix(c, tr_lin(vC), 0.111), b * (1.15 - 0.75 * smoothstep(0.25, 0.5, e)), near); m.rough = 0.45; m.coat = 0.25;
  } else if (k < 13.5) { m.alb = c * 0.6; m.rough = 0.05; m.coat = 1.0; }   // (glass has a mesh and a shader of its own: street-glass.gdshader)
  else if (k < 15.5) { m.alb = c * (0.85 + 0.3 * tr_noise(vA.xz * 80.0)); m.rough = 0.6; }                 // petals
  else if (k < 16.5) {   // a goal's net: cords 12 cm apart, the holes let through; from far a scatter of points as thick as the cords
    vec2 g = (a.x > 0.7 ? vec2(vA.z, vA.y) : a.y > 0.8 ? vA.xz : vA.xy) / 0.12; vec2 f = abs(fract(g + 0.5) - 0.5), w = max(fwidth(g), vec2(0.0001)), q = clamp((vec2(0.035) - f) / w + 0.5, 0.0, 1.0); float far = smoothstep(0.35, 0.9, max(w.x, w.y)), h = mix(max(q.x, q.y), 0.14, far);
    if (h < fract(52.9829189 * fract(dot(floor(FRAGCOORD.xy), vec2(0.06711056, 0.00583715)))) * 0.98 + 0.01) discard; m.alb = c; m.rough = 0.8;
  } else if (k < 18.5) {   // a house number: white on blue enamel (17), raised brass on black (18). The number is the red of its colour, in thousandths
    bool fr = k < 17.5; float w = fr ? FU_NUM_W : 0.052, num = a.z > 0.7 ? fu_number(vec2(-vA.x, vA.y), int(vB.r * 1000.0 + 0.5), w) : 0.0; vec2 e = vec2(fr ? 0.098 : 0.15, fr ? 0.066 : 0.075) - abs(vA.xy); float px = max(fwidth(vA.y), 1e-5), edge = min(e.x, e.y), rim = fr ? clamp((0.0022 - abs(edge - 0.008)) / px + 0.5, 0.0, 1.0) : 0.0, on = max(num, rim);
    m.alb = fr ? mix(vec3(0.010, 0.035, 0.16), vec3(0.62), on) : mix(vec3(0.012), vec3(0.46, 0.30, 0.10), on); m.metal = fr ? 0.0 : 0.85 * on; m.rough = fr ? 0.18 : 0.4; m.coat = fr ? 0.9 : 0.1; float chip = smoothstep(0.80, 0.84, tr_noise(flat_ * 90.0 + vB.w * 70.0) * 0.6 + 0.4 * smoothstep(0.02, 0.0, edge)) * step(0.35, old); m.alb = mix(m.alb, vec3(0.05, 0.022, 0.012), chip); m.coat *= 1.0 - chip;
  } else if (k < 19.5) { m.alb = c * 0.35; m.shine = tr_show(vB.rgb) * (0.10 + 1.1 * tr_night) * (0.7 + 0.5 * smoothstep(0.12, 0.0, abs(vA.x))); m.rough = 0.2; m.coat = 0.6; }   // a lantern's milky pane
  else if (k < 20.5) {   // a cast cover in the road: dark and rusty in its hollows, worn bright where wheels and shoes pass
    vec3 b = c; float r = 0.55, top = smoothstep(0.0075, 0.0115, vA.y) * smoothstep(0.6, 0.95, nl.y); if (scan > 0.01) { tr_lay(M_IRON, 0.5, 0.9 * scan, 0.6 * scan, 0.0, vB.w, p, gx, gy, ax, b, n, r); tr_lay(M_RUST, 0.5, 0.8 * scan, 0.3 * scan, 0.42 * (1.0 - top) * (0.5 + 0.5 * old), vB.w, p, gx, gy, ax, b, n, r); } m.alb = b * mix(0.55, 1.5, top); m.metal = 0.75 * top; m.rough = mix(0.8, 0.38, top) + 0.12 * blot;
  } else if (k < 21.5) {   // a signal's glass, not lit: small prisms under a clear coat
    vec2 g = (a.x > 0.7 ? vA.zy : vA.xy) * 105.0; g = fract(vec2(g.x + g.y, g.x - g.y) * 0.5) - 0.5; float px = max(fwidth(vA.y), fwidth(vA.x) + fwidth(vA.z)) * 105.0, q = clamp(1.3 - px, 0.0, 1.0); m.alb = c * mix(1.0, 1.7 - 3.2 * dot(g, g), q); n = normalize(n + vec3(a.x > 0.7 ? 0.0 : g.x, g.y, a.x > 0.7 ? g.x : 0.0) * 0.5 * q); m.rough = 0.22; m.coat = 1.0;
  } else if (k < 22.5) {   // galvanised steel: dull zinc in crystals, white runs, rust at the foot
    vec2 g = flat_ * 55.0, i = floor(g + tr_noise(g * 0.9) * 1.6); float s = tr_hash(i + vB.w * 7.0); vec3 b = c * mix(1.0, 0.82 + 0.34 * s, 0.8 * near) * (0.9 + 0.2 * blot); float r = 0.48 + 0.16 * s; if (scan > 0.01) { tr_lay(M_METAL_PAINT, 0.9, 0.5 * scan, 0.25 * scan, 0.0, vB.w, p, gx, gy, ax, b, n, r); float rust = smoothstep(0.60, 0.72, tr_noise(flat_ * 23.0) * 0.6 + 0.5 * smoothstep(0.30, 0.0, vA.y) * old) * scan; if (rust > 0.01) tr_lay(M_RUST, 0.6, 0.9 * rust, 0.5 * rust, rust, vB.w, p, gx, gy, ax, b, n, r); }
    m.alb = b * (1.0 - 0.25 * foot); m.metal = 0.45; m.rough = r;
  } else if (k < 23.5) {   // a line map behind glass, invented: a band on top, five lines with their stops, rows of small print
    vec2 g = vec2(a.x > 0.7 ? vA.z : vA.x, vA.y), s = g * 3.4 + vB.w * 11.0; float px = max(fwidth(g.y), 1e-5) * 3.4; vec3 b = vec3(0.60, 0.60, 0.56); const vec3 L[5] = vec3[5](vec3(0.45, 0.02, 0.03), vec3(0.01, 0.16, 0.42), vec3(0.02, 0.30, 0.08), vec3(0.62, 0.30, 0.01), vec3(0.28, 0.05, 0.32));
    for (int i = 0; i < 5; i++) { float f = float(i), h = tr_hash(vec2(f, vB.w)), slope = floor(h * 3.0) - 1.0, x0 = fract(h * 7.0) * 1.4; vec2 q = fract(s / vec2(1.6, 1.3)) * vec2(1.6, 1.3); float bend = x0 + slope * clamp(q.y - 0.4 - 0.4 * h, 0.0, 0.45), d = abs(q.x - bend) * (abs(slope) > 0.5 && q.y > 0.4 + 0.4 * h && q.y < 0.85 + 0.4 * h ? 0.71 : 1.0); if (i > 2) { float y0 = 0.25 + 0.4 * (f - 3.0) + 0.2 * h; d = abs(q.y - y0 - 0.2 * smoothstep(0.5, 0.9, q.x)); } b = mix(b, L[i], clamp((0.020 - d) / px + 0.5, 0.0, 1.0)); float along = i > 2 ? q.x : q.y, stop = length(vec2(d, (fract(along * 5.5) - 0.5) / 5.5)); b = mix(b, vec3(0.02), clamp((0.034 - stop) / px + 0.5, 0.0, 1.0)); b = mix(b, vec3(0.7), clamp((0.020 - stop) / px + 0.5, 0.0, 1.0)); }
    m.alb = b; m.rough = 0.5; m.coat = 0.8;
  } else if (k > 26.5 && k < 27.5) { m.alb = c * (0.95 + 0.06 * blot); m.rough = 0.5; m.coat = 0.8;   // print behind a pane
  } else {   // brushed steel: fine lines round the tube, scuffs low down
    float l = tr_noise(vec2(flat_.x * 4.0, vA.y * 1400.0)) * near, s = smoothstep(0.62, 0.9, tr_noise(flat_ * vec2(26.0, 60.0) + vB.w * 40.0)) * smoothstep(0.6, 0.05, vA.y); m.alb = c * (0.88 + 0.18 * l) * (1.0 - 0.35 * s) * (1.0 - 0.3 * foot); m.metal = 0.95; m.rough = 0.30 + 0.12 * l + 0.25 * s; m.mirror = 0.25;
  }
  if (k != 9.0) m.ao *= mix(0.6, 1.0, smoothstep(0.0, 0.45, vA.y));
  vec3 w = normalize(vec3(vX.x, 0.0, vX.y) * n.x + vec3(0.0, n.y, 0.0) + vec3(vX.z, 0.0, vX.w) * n.z); if (dot(w, ng) < 0.15) w = normalize(w + ng * 0.3);
  ALBEDO = tr_air(tr_lit(m, vP, ng, w, v), vP);
}
