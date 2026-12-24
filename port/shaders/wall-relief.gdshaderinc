// wall-relief.gdshaderinc — the small ornament that stands on a wall, drawn: window surrounds, sills, keystones, string courses, dentils, rainwater pipes; and the dirt of the years on any wall.
// Custom buildings: geo/landmarks/relief.hpp lays thin carriers (uv.x = -(100 + 4 kind) + 0..1), landmark-surface.gdshaderinc's lmFace() has their size (lS) and the place in them (lQ).
// Any other wall may call wr_look() with the same coordinates. No pictures, no varyings. Near by the eye's and the sun's rays are walked through the relief, far off only its slope is left, then its mean.
//   kinds: 0 lintel and sill, 1 architrave with keystone, 2 ... with a hood, 3 string course, 4 dentils, 5 pipe      (relief::Kind)
const float WR_SIDE = 0.34;        // the carrier's margins round the pane, m (relief.hpp SIDE, HEAD, FOOT)
const float WR_HEAD = 0.52;
const float WR_FOOT = 0.42;
const float WR_DEPTH = 0.19;       // the highest any of it stands out, m
const float WR_ALB = 1.16;         // the ornament's stone against the wall's: harder, washed by the rain
const float WR_TOPS = 0.30;        // dirt on what lies open to the rain; in the corners
const float WR_CORNER = 0.34;
const float WR_RUN = 0.42;         // the black runs from the ends of a sill, and how far they go, m
const float WR_RUN_H = 0.9;
const float WR_SHADOW = 0.75;      // how much of the sun its own shadow takes
const float WR_NEAR = 0.030;       // metres a pixel up to which the rays are walked; up to which there is a slope at all
const float WR_FAR = 0.14;
const float WR_DENTIL = 0.21;      // from one dentil to the next, m

float wr_e = 0.01;   // how soft an edge is: the pixel's width, m
float wr_box(float x, float a, float b) { return smoothstep(a - wr_e, a + wr_e, x) * (1.0 - smoothstep(b - wr_e, b + wr_e, x)); }
// how far the ornament stands out at p (metres from the carrier's lower left corner; size S), m
const float WR_BOLD = 1.45;        // all of it that much bolder than drawn: from the saddle the true sizes read as flat
float wr_h0(int k, vec2 p, vec2 S) {
  if (k == 3) { float h = 0.045 * wr_box(p.y, 0.05, 0.40) + 0.03 * wr_box(p.y, 0.16, 0.40) + 0.055 * wr_box(p.y, 0.29, 0.40); return h; }   // fascia, ovolo, corona
  if (k == 4) { float x = (fract(p.x / WR_DENTIL) - 0.5) * WR_DENTIL; return 0.03 * wr_box(p.y, 0.04, 0.60) + 0.03 * wr_box(p.y, 0.09, 0.60) + 0.07 * wr_box(p.y, 0.19, 0.35) * wr_box(x, -0.065, 0.065) + 0.07 * wr_box(p.y, 0.37, 0.60); }
  if (k == 7) {   // carved scrolls with leaves, one to a square, turning in turn: a frieze, or the spandrels of an arch (sf_temple_of_music.hpp)
    vec2 q = p / min(S.y, 1.75), f = fract(q) - 0.5, id = floor(q); f.x *= mod(id.x + id.y, 2.0) * 2.0 - 1.0; float r = length(f), a = atan(f.y, f.x), t = abs(fract(a / 6.28318 + r * 2.4) - 0.5) * 2.0, m = min(min(p.y, S.y - p.y), min(p.x, S.x - p.x));
    float h = 0.075 * smoothstep(0.45, 0.9, t) * (1.0 - smoothstep(0.42, 0.5, r)) + 0.055 * smoothstep(-0.1, 0.7, cos(a * 9.0 + r * 16.0)) * smoothstep(0.24, 0.34, r) * (1.0 - smoothstep(0.50, 0.62, r)) + 0.09 * (1.0 - smoothstep(0.05, 0.12, r));
    return max(h, 0.05 * smoothstep(0.55, 0.62, r) * abs(sin(f.x * 24.0))) * smoothstep(0.03, 0.09, m) + 0.05 * (1.0 - smoothstep(0.03, 0.05, m)); }
  if (k == 5) { float x = abs(p.x - 0.5 * S.x), v = fract(p.y / 2.1) * 2.1, r = v < 0.06 ? 0.075 : 0.055; return x < r ? 0.03 + sqrt(r * r - x * x) : 0.0; }
  float c = 0.5 * S.x, w = c - WR_SIDE, ax = abs(p.x - c), dx = ax - w, dy = p.y - (S.y - WR_HEAD), up = p.y - WR_FOOT, h = 0.0;   // half the pane's width; metres outside it, over its head, over its foot
  if (k == 0) h = 0.022 * wr_box(dy, -0.02, 0.24) * (1.0 - smoothstep(0.15, 0.15 + 2.0 * wr_e, dx));
  else {
    float o = max(dx, dy); h = (0.040 * wr_box(o, -0.03, 0.17) + 0.028 * wr_box(o, 0.12, 0.17) - 0.012 * wr_box(o, 0.05, 0.065)) * smoothstep(-wr_e, wr_e, up);
    if (k == 2) h = max(h, 0.03 * wr_box(dy, 0.17, 0.27) * (1.0 - smoothstep(0.17, 0.17 + 2.0 * wr_e, dx)) + 0.12 * wr_box(dy, 0.27, 0.37) * (1.0 - smoothstep(0.27, 0.27 + 2.0 * wr_e, dx)));
    else h = max(h, 0.095 * wr_box(dy, -0.03, 0.27) * (1.0 - smoothstep(-wr_e, wr_e, ax - 0.085 - 0.16 * max(dy, 0.0))));   // the keystone
    h = max(h, 0.07 * wr_box(p.y, WR_FOOT - 0.30, WR_FOOT - 0.10) * wr_box(ax - w, 0.02, 0.14) * smoothstep(WR_FOOT - 0.34, WR_FOOT - 0.14, p.y));   // two small consoles under the sill
  }
  return max(h, 0.105 * wr_box(p.y, WR_FOOT - 0.12, WR_FOOT + 0.005) * (1.0 - smoothstep(0.20, 0.20 + 2.0 * wr_e, dx)));   // the sill
}
float wr_h(int k, vec2 p, vec2 S) { return WR_BOLD * wr_h0(k, p, S); }
struct WrOut { vec2 shift; vec2 lean; float high; float sun; float ao; float dirt; };   // how far the eye's ray slid along the wall, m; slope along T, B; metres out; the sun let by; light in corners; dirt 0..1
// v: to the eye, l: to the sun, both along (T, B, N); px: metres a pixel
WrOut wr_look(int k, vec2 p, vec2 S, vec3 v, vec3 l, float px) {
  WrOut o; o.shift = vec2(0.0); o.lean = vec2(0.0); o.high = 0.0; o.sun = 1.0; o.ao = 1.0; o.dirt = 0.0; if (px > WR_FAR * 1.5) px = WR_FAR * 1.5; wr_e = max(0.006, 0.6 * px); float near_ = 1.0 - smoothstep(0.5 * WR_NEAR, WR_NEAR, px), far_ = 1.0 - smoothstep(0.4 * WR_FAR, WR_FAR, px);
  if (near_ > 0.01) {   // from the highest plane down to where the ray meets the relief; the carrier itself is its floor
    vec2 go = v.xy / max(v.z, 0.25) * near_; float z = WR_DEPTH, h = 0.0, z0 = z, h0 = 0.0; const int N = 9;
    for (int i = 0; i <= N; i++) { z = WR_DEPTH * (1.0 - float(i) / float(N)); h = wr_h(k, p + go * z, S); if (h >= z) break; z0 = z; h0 = h; }
    float a = max(z0 - h0, 1e-4), b = max(h - z, 0.0), z1 = mix(z0, z, a / (a + b)); if (z1 > 0.002) o.shift = go * z1;
  }
  vec2 q = p + o.shift; float h = wr_h(k, q, S), d = max(0.006, 0.7 * px); o.high = h; o.lean = -clamp(vec2(wr_h(k, q + vec2(d, 0.0), S) - wr_h(k, q - vec2(d, 0.0), S), wr_h(k, q + vec2(0.0, d), S) - wr_h(k, q - vec2(0.0, d), S)) / (2.0 * d), vec2(-1.3), vec2(1.3)) * far_;
  if (l.z > 0.02) { vec2 to = l.xy / max(l.z, 0.16); float dark = 0.0; for (int i = 1; i <= 7; i++) { float t = (float(i) - 0.35) / 7.0 * (WR_DEPTH - h); dark = max(dark, wr_h(k, q + to * t, S) - h - t); } o.sun = 1.0 - WR_SHADOW * far_ * smoothstep(0.002, 0.016, dark); }
  float round_ = 0.25 * (wr_h(k, q + vec2(0.05, 0.0), S) + wr_h(k, q - vec2(0.05, 0.0), S)) + 0.5 * wr_h(k, q + vec2(0.0, 0.06), S), hid = clamp((round_ - h) / 0.05, 0.0, 1.0); o.ao = 1.0 - 0.55 * hid * far_; o.dirt = WR_CORNER * hid + WR_TOPS * clamp(o.lean.y, 0.0, 1.0);
  if (k < 3) { float c = 0.5 * S.x, e = abs(abs(q.x - c) - (c - WR_SIDE) - 0.10), t = WR_FOOT - 0.12 - q.y; if (t > 0.0) o.dirt += WR_RUN * (0.5 + 0.8 * vnoise(vec2(q.x * 21.0, 3.0))) * exp(-t / (0.35 * WR_RUN_H)) * (1.0 - smoothstep(0.02, 0.13, e)) * step(h, 0.02); }
  o.dirt = clamp(o.dirt, 0.0, 0.8); return o;
}

// the years on a wall, for any house: p metres along and up (world), px metres a pixel, foot: metres over the pavement, ledge: metres under the ledge above (big: none), much 0..1. What the colour is multiplied by
const float WR_LEDGE = 0.26;       // soot right under a ledge, and its height, m; the runs from there; the splashes at the foot
const float WR_LEDGE_H = 0.38;
const float WR_DRIP = 0.34;
const float WR_DRIP_H = 1.5;
const float WR_FOOTDIRT = 0.34;
const float WR_FOOT_H = 1.1;
float wr_years(vec2 p, float px, float foot, float ledge, float soot, float runs) {
  float c = 1.0; if (ledge < 8.0) { c *= 1.0 - WR_LEDGE * soot * (1.0 - smoothstep(0.0, WR_LEDGE_H, ledge)); float x = vnoise(vec2(p.x * 3.7, 11.0)) * 0.6 + vnoise(vec2(p.x * 11.0, 4.0)) * 0.4, len = WR_DRIP_H * (0.3 + 1.6 * vnoise(vec2(p.x * 1.9, 7.0))); c *= 1.0 - WR_DRIP * runs * smoothstep(0.42, 0.72, x) * exp(-ledge / len) * (1.0 - smoothstep(0.10, 0.40, px)); }
  if (foot > -1.0 && foot < 4.0) c *= 1.0 - WR_FOOTDIRT * soot * (1.0 - smoothstep(0.0, WR_FOOT_H * (0.55 + 0.9 * vnoise(vec2(p.x * 1.4, 2.0))), foot));
  return c;
}
