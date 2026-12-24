// pots.gdshaderinc: few triangles, the detail here. COLOR.r: the surface (furniture_fine.hpp Surface) / 255, gba its colour; custom: rgb the piece's own (TINT, ENAMEL).
// UV (pots_fine.hpp mark, card): x < 0 an aged pot (-1 - height share; y: lime * 10 + moss * .9); 2 * Cut + u, 2 * seed + v on a card; 41 staves, 42 planks, 60 .. 61 the stain on the ground; 0 plain
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float PO_WIND = 0.010;   // m
const float PO_THRU = 0.45;    // sun through a leaf
varying vec4 vA; varying vec4 vB; varying vec3 vP; varying vec3 vN; varying vec3 vL; varying vec2 vU;   // local place, surface; colour, the piece's number; world; normals; UV
void vertex() {
  float k = floor(COLOR.r * 255.0 + 0.5); vA = vec4(VERTEX, k); vU = UV; vec3 c = k == 1.0 || k == 17.0 ? INSTANCE_CUSTOM.rgb : COLOR.gba, o = MODEL_MATRIX[3].xyz; vB = vec4(c, fract(sin(dot(floor(o.xz * 4.0), vec2(12.9898, 78.233))) * 43758.5453));
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); if (UV.x > 1.5 && UV.x < 40.0) { float t = TIME * 1.3 + dot(o.xz, vec2(0.7, 1.1)), s = PO_WIND * clamp(VERTEX.y * 2.0, 0.0, 1.5); q.x += s * (sin(t) + 0.5 * sin(t * 2.7 + VERTEX.x * 9.0)); q.z += s * cos(t * 0.83 + VERTEX.z * 7.0); }
  vP = q.xyz; vN = mat3(w) * NORMAL; vL = NORMAL; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
}
// how far inside a leaf of half length l and half width w (about its middle, along x) p lies, m of the card
float po_leaf(vec2 p, float l, float w) { float t = p.x / l; return w * max(1.0 - t * t, 0.0) - abs(p.y) - max(abs(t) - 1.0, 0.0); }
// leaves strewn over a card, g to a side: distance inside, tone, tilt
vec4 po_strew(vec2 p, float g, float l, float w, float seed) {
  vec4 best = vec4(-1.0, 1.0, 0.0, 0.0); float top = -1.0; vec2 c = floor(p * g);
  for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) { vec2 e = c + vec2(float(i), float(j)); float h = tr_hash(e + seed * 7.3), h1 = tr_hash(e + seed * 3.1 + 19.7), h2 = tr_hash(e + seed + 53.1); vec2 m = (e + 0.5 + 0.7 * (vec2(h, h1) - 0.5)) / g; if (length(m - 0.5) > 0.5 - 0.55 * l / g) continue;
    float a = h2 * 6.2832; vec2 r = vec2(cos(a), sin(a)), q = p - m; q = vec2(dot(q, r), dot(q, vec2(-r.y, r.x))) * g; float d = po_leaf(q, l * (0.8 + 0.3 * h), w * (0.8 + 0.3 * h1)); float o = tr_hash(e + seed * 5.0 + 91.0); if (d > 0.0 ? o > top : top < 0.0 && d > best.x) { best = vec4(d, 0.68 + 0.72 * o * o + (abs(q.y) < 0.035 ? 0.12 : 0.0), (vec2(h, h2) - 0.5) * 1.1 + vec2(-r.y, r.x) * sign(q.y) * 0.22); if (d > 0.0) top = o; } }
  best.x /= g; return best;
}
vec4 po_cut(int c, vec2 p, float seed) {   // u across, v from the foot to the tip
  float x = p.x - 0.5, s = sign(x);
  if (c == 1) return po_strew(p, 7.0, 0.72, 0.42, seed); if (c == 2) return po_strew(p, 3.6, 0.80, 0.32, seed); if (c == 3) return po_strew(p, 4.2, 0.85, 0.17, seed); if (c == 4) return po_strew(p, 3.0, 0.72, 0.56, seed);
  if (c == 5 || c == 6) { float n = c == 5 ? 17.0 : 15.0, y = p.y * n - abs(x) * (c == 5 ? 3.0 : 7.0), i = floor(y), f = fract(y) - 0.5, reach = c == 5 ? 0.5 * sin(3.1416 * min(1.0, 0.16 + 0.84 * p.y)) : 0.5 * sqrt(max(sin(3.1416 * clamp(0.12 + 0.88 * p.y, 0.0, 1.0)), 0.0)), t = abs(x) / max(reach, 0.01); if (c == 6 && p.y < 0.17) t = 2.0; float d = ((c == 5 ? 0.40 : 0.33) * (1.0 - t * t) - abs(f)) / n; d = max(d, (c == 5 ? 0.018 : 0.014) * (1.1 - p.y) - abs(x)); return vec4(d, 0.82 + 0.36 * tr_hash(vec2(i, s + seed)), s * 0.35, f * 0.7); }
  if (c == 7 || c == 8 || c == 12) {   // blades from the foot; spikes on stems; needles on twigs
    vec4 b = vec4(-1.0, 1.0, 0.0, 0.0); int n = c == 7 ? 9 : c == 8 ? 4 : 3; for (int i = 0; i < n; i++) { float h = tr_hash(vec2(float(i), seed)), h1 = tr_hash(vec2(float(i) + 31.0, seed)), a = (float(i) + 0.5 + 0.6 * (h - 0.5)) / float(n) - 0.5, top = 0.62 + 0.36 * h1, y = p.y / top, q = x - a * (0.35 + 0.6 * p.y), d;
      if (y > 1.0) d = -0.1; else if (c == 7) d = 0.045 * (1.0 - y * y) - abs(q); else if (c == 8) { float e = (p.y - top + 0.24) / 0.24; d = max(0.012 - abs(q), e > 0.0 ? 0.075 * sqrt(max(e * (1.0 - e), 0.0)) * (1.5 + 0.7 * sin(e * 32.0)) - abs(q) : -1.0); } else { float k = p.y * 26.0 - abs(q) * 40.0; d = max(0.014 - abs(q), y > 0.12 ? min(0.17 * (1.1 - y * 0.6) - abs(q), (0.30 - abs(fract(k) - 0.5)) / 26.0) : -1.0); }
      if (d > b.x) b = vec4(d, 0.7 + 0.6 * h, (h1 - 0.5) * 0.8 + q * 6.0, 0.0); if (c == 8 && p.y < top - 0.24 && d > 0.0) b.y = -1.0; } return b; }
  vec2 q = p - 0.5; float r = length(q), a = atan(q.y, q.x);
  if (c == 9) { vec4 b = po_strew(p, 6.5, 0.62, 0.52, seed); b.x = min(b.x, 0.47 - r + 0.03 * sin(a * 7.0 + seed)); return b; }
  if (c == 10) { float w = 0.36 + 0.13 * abs(cos(a * 2.5 + seed)); return vec4(w - r, r < 0.07 ? 1.5 : r < 0.18 ? 0.55 : 1.0, q * 1.2); }
  float n = 9.0, f = a / 6.2832 * n + seed * 0.37, t = abs(fract(f) - 0.5); float e = 0.49 - 0.55 * t * t * 2.0; return vec4(e - r, (0.55 + 0.75 * smoothstep(0.08, 0.45, r)) * (1.0 - 0.45 * smoothstep(0.40, 0.5, t)) * (r > e - 0.03 ? 1.25 : 1.0), q * 0.6);   // 11: a rosette
}
void fragment() {
  float k = floor(vA.w + 0.5); vec3 ng = normalize(vN), v = normalize(tr_eye - vP), n = ng, c = tr_lin(vB.rgb), p = vA.xyz, gx = dFdx(p), gy = dFdy(p); float dist = length(tr_eye - vP), scan = 1.0 - smoothstep(7.0, 20.0, dist), dith = fract(52.9829189 * fract(dot(floor(FRAGCOORD.xy), vec2(0.06711056, 0.00583715)))); TrMat m = tr_mat(c, 0.6);
  vec2 cell = floor(vU * 0.5), uv = vU - cell * 2.0, dx = dFdx(vU), dy = dFdy(vU);
  if (vU.x > 1.5 && vU.x < 40.0) {
    vec4 q = po_cut(int(cell.x), uv, cell.y); float px = max(length(dx) + length(dy), 1e-5) * 0.6; if (q.x / px + 0.5 + 0.35 * smoothstep(0.01, 0.05, px) < 0.15 + 0.7 * dith) discard;
    vec3 T = normalize(cross(dy.y * dFdx(vP) - dx.y * dFdy(vP), ng) + vec3(1e-5)); n = normalize(ng + (T * q.z + cross(ng, T) * q.w) * scan); if (q.y < 0.0) { c = vec3(0.06, 0.10, 0.03); q.y = 1.0; } m.alb = c * mix(1.0, q.y, 0.35 + 0.65 * scan) * (k == 15.0 ? 1.0 : mix(0.9, 1.1, vB.w)); m.rough = k == 15.0 ? 0.65 : 0.46; m.ao = mix(0.55, 1.0, smoothstep(0.0, 0.22, p.y));
    vec3 rad = tr_lit(m, vP, ng, n, v); float thru = max(-dot(n, tr_sunDir), 0.0); if (thru > 0.02 && dot(tr_sun, vec3(1.0)) > 0.003) rad += m.alb * vec3(1.1, 1.05, 0.5) * tr_sun * thru * PO_THRU * tr_sunSeen(vP, -ng, false); ALBEDO = tr_air(rad, vP);
  } else {
    if (dot(ng, v) < 0.0) { ng = -ng; n = ng; } vec3 nl = normalize(vL), a = abs(nl), ax = a.y > max(a.x, a.z) ? vec3(0.0, sign(nl.y), 0.0) : a.x > a.z ? vec3(sign(nl.x), 0.0, 0.0) : vec3(0.0, 0.0, sign(nl.z)); float turn = atan(p.z, p.x), blot = tr_noise(vec2(turn * 3.0 + vB.w * 50.0, p.y * 14.0)) * 0.6 + tr_noise(p.xz * 40.0 + p.y * 33.0) * 0.4, r = 0.6; vec3 b = c * (0.88 + 0.24 * blot);
    if (vU.x > 59.0) { vec2 e = vec2(vU.x - 60.0, vU.y) - 0.5; float d = length(e) * 2.0 + 0.45 * (tr_noise(e * 7.0 + vB.w * 60.0) - 0.5); if (smoothstep(1.0, 0.62, d) * 0.62 < dith + 0.02) discard; m.alb = c * 0.55; m.rough = 0.5; }
    else {
      if (k == 6.0 && scan > 0.01) tr_lay(M_GRANITE, 0.5, 0.45 * scan, 0.35 * scan, 0.0, vB.w, p, gx, gy, ax, b, n, r); if (k == 6.0) r = 0.86;
      if (k == 3.0) { if (scan > 0.01) tr_lay(M_WOOD_GREY, 0.7, 0.75 * scan, 0.5 * scan, 0.2, vB.w, p, gx, gy, ax, b, n, r); r = 0.75; }
      if (k == 8.0) { b *= 0.6 + 0.8 * tr_noise(p.xz * 90.0); r = 0.95; if (scan > 0.01) tr_lay(M_SOIL, 0.35, 0.9 * scan, 0.9 * scan, 0.0, vB.w, p, gx, gy, ax, b, n, r); vec2 g = p.xz * 34.0, i = floor(g), q = fract(g) - 0.5; float h = tr_hash(i + vB.w * 90.0); if (h > 0.93) b = mix(b, h > 0.985 ? vec3(0.62, 0.55, 0.42) : vec3(0.23, 0.20, 0.17), scan * smoothstep(0.03, -0.03, length(q * (h > 0.985 ? vec2(0.7, 2.6) : vec2(1.0, 1.3))) - 0.27)); }
      if (k == 5.0) { r = 0.6; m.metal = 0.2; b = mix(b, vec3(0.13, 0.05, 0.022), 0.6 * smoothstep(0.45, 0.7, blot)); }
      if (k == 22.0) { r = 0.42 + 0.2 * blot; m.metal = 0.55; b *= 0.85 + 0.3 * tr_noise(floor(vec2(turn * 6.0, p.y * 30.0) + 2.0 * blot)); }
      if (k == 1.0) { r = 0.45 + 0.15 * blot; m.coat = 0.25; }
      if (k == 17.0) { float run = tr_noise(vec2(turn * 9.0, p.y * 3.0) + vB.w * 20.0); b = c * (0.62 + 0.55 * run + 0.25 * blot); b = mix(b, b * 0.5 + vec3(0.05, 0.035, 0.02), 0.6 * smoothstep(0.55, 0.9, run)); r = 0.24 + 0.12 * blot; m.coat = 0.55; }
      if (vU.x > 40.5) { float s = vU.x < 41.5 ? turn / 6.2832 * 20.0 : (abs(p.x) > abs(p.z) ? p.z : p.x) / 0.084 + 0.5, f = abs(fract(s) - 0.5), e = max(fwidth(s), 1e-3); if (e > 0.5) e = 0.05; float gap = smoothstep(0.47 - e, 0.485, f) * (1.0 - smoothstep(0.2, 0.5, fwidth(s))); b *= mix(0.85 + 0.3 * tr_hash(vec2(floor(s), 3.0)), 0.25, gap); }
      if (vU.x < -0.5) { float y = -1.0 - vU.x, lime = floor(vU.y) * 0.1, moss = fract(vU.y) / 0.9, w = tr_noise(vec2(turn * 2.2 + vB.w * 40.0, y * 3.0)) - 0.5, fine_ = tr_noise(vec2(turn * 14.0, y * 26.0) + vB.w * 9.0);
        float li = max(0.0, 1.0 - abs(y - 0.70 - 0.3 * w) / 0.24) * (0.35 + 0.9 * fine_) + smoothstep(0.62, 0.85, tr_noise(vec2(turn * 11.0, y * 1.7) + vB.w * 30.0)) * 0.6 * y, mo = max(0.0, 1.0 - (y + 0.25 * w) / 0.30) * (0.4 + 0.9 * fine_);
        b = mix(b, vec3(0.50, 0.46, 0.38), clamp(li * lime, 0.0, 0.8) * step(a.y, 0.98)); b = mix(b, vec3(0.055, 0.075, 0.022), clamp(mo * moss, 0.0, 0.8)); if (k == 6.0) n = normalize(n + vec3(0.0, 0.10 * scan * sin(p.y * 520.0 + 6.0 * w), 0.0)); }
      m.alb = b; m.rough = r; m.ao = mix(0.6, 1.0, smoothstep(0.0, 0.07, p.y));
    }
    ALBEDO = tr_air(tr_lit(m, vP, ng, n, v), vP);
  }
}
