// scan.gdshaderinc — the scanned surfaces (part of traced.gdshaderinc; layers: materials.gdshaderinc, made by tools/materials-bake.py). Only in fragment().
//   tr_lay     one layer over a surface: marks, relief, roughness; no repeats to see
//   tr_blocks  a wall of cut stone or rubble: every block its own piece of the scan, turned and shifted, its own tone, joints between
//   tr_steel   riveted painted plates that rust from their edges
//   tr_scan    the older, shorter call of tr_lay
const float SC_HUE = 0.6;          // how much of the scan's own hue comes along (the rest: brightness alone)
const float SC_LEAST = 0.28;       // marks no darker, no lighter than this times the ground
const float SC_MOST = 1.8;
const float SC_FAR0 = 0.10;        // a pixel wider than this share of a picture sees less of it, wider than FAR1 nothing (its mean is 1)
const float SC_FAR1 = 0.34;
const float SC_BAND = 0.30;        // how wide the seam between two shifted samples is
const float SC_BL_TONE = 0.30;     // blocks: tone, warmth, how dark and how deep the joints are, a block's worn edge, m
const float SC_BL_WARM = 0.07;
const float SC_BL_DARK = 0.50;
const float SC_BL_EDGE = 0.022;
const float SC_BL_LEAN = 0.26;
const float SC_BL_HALO = 0.14;     // dirt along the joints
const float SC_ST_RIVET = 0.016;   // steel: a rivet's radius, their distance, m; how far the rust creeps in from a plate's edge, m
const float SC_ST_PITCH = 0.11;
const float SC_ST_CREEP = 0.16;

struct TrPic { vec3 rel; vec3 own; float bare; vec2 lean; float rough; };   // rel: times the ground's colour, mean 1; own: the scan's true colour (linear), bare: how much of it to show; lean: slope along T, B
struct TrGround { vec3 rel; vec2 lean; float rough; float joint; vec2 cell; vec2 at; vec3 own; float bare; };

float tr_h1(vec2 c) { return fract(sin(dot(c, vec2(127.1, 311.7))) * 43758.5453); }
vec2 tr_h2(vec2 c) { return fract(sin(vec2(dot(c, vec2(127.1, 311.7)), dot(c, vec2(269.5, 183.3)))) * 43758.5453); }
TrPic tr_pic(int k, vec2 u, vec2 ux, vec2 uy) {
  vec3 c = textureGrad(tr_matC, vec3(u, float(k)), ux, uy).rgb; vec4 r = textureGrad(tr_matN, vec3(u, float(k)), ux, uy); c = c * c * (0.3 + 0.7 * c); TrPic o; o.own = c; vec3 m = c / TR_M[k].rgb; o.rel = clamp(mix(vec3(dot(m, vec3(0.333))), m, SC_HUE), SC_LEAST, SC_MOST); o.bare = r.a; o.lean = (r.xy - 0.5) * 2.0; o.rough = clamp(r.z, 0.15, 1.0); return o;
}
TrPic tr_mixp(TrPic a, TrPic b, float t) { a.rel = mix(a.rel, b.rel, t); a.own = mix(a.own, b.own, t); a.bare = mix(a.bare, b.bare, t); a.lean = mix(a.lean, b.lean, t); a.rough = mix(a.rough, b.rough, t); return a; }
// a layer without courses: which of many shifts holds where is decided by slow noise; only the seams cost a second look
TrPic tr_picFree(int k, vec2 u, vec2 ux, vec2 uy) {
  float f = tr_noise(u * 0.47 + 7.3) * 6.0 + tr_noise(u * 1.31) * 0.8, i = floor(f), t = smoothstep(0.5 - SC_BAND * 0.5, 0.5 + SC_BAND * 0.5, f - i); vec2 a = tr_h2(vec2(i, 3.0)), b = tr_h2(vec2(i + 1.0, 3.0));
  if (t < 0.01) return tr_pic(k, u + a, ux, uy); if (t > 0.99) return tr_pic(k, u + b, ux, uy); return tr_mixp(tr_pic(k, u + a, ux, uy), tr_pic(k, u + b, ux, uy), t);
}
void tr_face(vec3 ng, out vec3 T, out vec3 B) { if (abs(ng.y) > 0.75) { T = vec3(1.0, 0.0, 0.0); B = vec3(0.0, 0.0, 1.0); } else { T = normalize(vec3(-ng.z, 0.0, ng.x)); B = normalize(cross(ng, T)); if (B.y < 0.0) B = -B; } }
float tr_seen(vec2 ux, vec2 uy) { return 1.0 - smoothstep(SC_FAR0, SC_FAR1, max(length(ux), length(uy))); }

// layer k over the surface at p (true side ng). size: metres a picture (0: as scanned); amount, bump: marks and relief 0..1; own: 0 the surface keeps its hue, 1 it takes the scan's; seed: another place in the picture for each building
void tr_lay(int k, float size, float amount, float bump, float own, float seed, vec3 p, vec3 gx, vec3 gy, vec3 ng, inout vec3 alb, inout vec3 n, inout float rough) {
  if (!tr_scans) return; float w = TR_M[k].a; if (size <= 0.0) size = abs(w); vec3 T, B; tr_face(ng, T, B); vec2 ux = vec2(dot(gx, T), dot(gx, B)) / size, uy = vec2(dot(gy, T), dot(gy, B)) / size; float see = tr_seen(ux, uy);
  if (own > 0.0) alb = mix(alb, TR_M[k].rgb, own); if (see < 0.01) return;
  vec2 u = vec2(dot(p, T), dot(p, B)) / size + vec2(fract(seed * 17.3), fract(seed * 71.9)); TrPic q; if (w < 0.0) q = tr_pic(k, u, ux, uy); else q = tr_picFree(k, u, ux, uy);
  alb *= mix(vec3(1.0), q.rel, amount * see); alb = mix(alb, q.own, q.bare * see * min(1.0, amount * 1.4)); n = normalize(n + (T * q.lean.x + B * q.lean.y) * (bump * see)); rough = mix(rough, q.rough, 0.6 * see);
}
void tr_scan(int k, float size, float amount, float bump, vec3 p, vec3 gx, vec3 gy, vec3 ng, inout vec3 alb, inout vec3 n, inout float rough) { tr_lay(k, size, amount, bump, 0.0, 0.0, p, gx, gy, ng, alb, n, rough); }

float tr_line(float d, float w, float px) { return clamp((w * 0.5 + px * 0.5 - d) / max(px, 1e-4), 0.0, 1.0) * min(1.0, w / max(px, 1e-4)); }   // a line of width w at distance d, as much of the pixel as it covers
// bond 0 half shifted, 1 random lengths (dressed stone), 2 stacked, 3 rubble. q: metres along and up; qx, qy: dFdx(q), dFdy(q); joint: its width, m
TrGround tr_blocks(int k, vec2 size, int bond, float joint, vec2 q, vec2 qx, vec2 qy, float seed) {
  TrGround g; g.rel = vec3(1.0); g.lean = vec2(0.0); g.rough = 0.85; g.joint = 0.0; g.own = TR_M[k].rgb; g.bare = 0.0; g.cell = vec2(0.0); g.at = vec2(0.0); vec2 px = max(abs(qx) + abs(qy), vec2(1e-4)); float see = 1.0 - smoothstep(0.3, 0.9, max(px.x / size.x, px.y / size.y)); if (see < 0.01) return g;
  if (bond == 3) q += (vec2(tr_noise(q * 3.1 + seed * 9.0), tr_noise(q * 3.3 + 31.0)) - 0.5) * size * 0.55;
  float row = floor(q.y / size.y), L = size.x, sh = bond == 0 ? 0.5 * row : 0.0, r1 = tr_h1(vec2(row, seed * 53.0 + 3.7)); if (bond == 1 || bond == 3) { L *= 0.8 + 0.5 * r1; sh = r1 * 7.3 + 0.45 * row; }
  float x = q.x / L + sh, col = floor(x); vec2 at = vec2(fract(x) * L, q.y - row * size.y), sz = vec2(L, size.y); g.cell = vec2(col, row);
  if ((bond == 1 || bond == 3) && tr_h1(g.cell + 0.37) < 0.34) { float cut = L * (0.36 + 0.28 * tr_h1(g.cell + 5.1)); if (at.x > cut) { at.x -= cut; sz.x = L - cut; g.cell.x += 0.5; } else sz.x = cut; }   // some stones are two
  g.at = at; vec2 e = min(at, sz - at), h = tr_h2(g.cell + seed * 31.0); float jx = tr_line(e.x, joint, px.x), jy = tr_line(e.y, joint, px.y); g.joint = max(jx, jy);
  float s = abs(TR_M[k].a); vec2 fl = vec2(h.x < 0.5 ? -1.0 : 1.0, h.y < 0.5 && bond == 3 ? -1.0 : 1.0), ux = qx * fl / s, uy = qy * fl / s; float near_ = tr_seen(ux, uy);
  if (near_ > 0.01 && tr_scans) { TrPic c = tr_pic(k, at * fl / s + h * 7.0, ux, uy); g.rel = mix(vec3(1.0), c.rel, near_); g.lean = c.lean * fl * near_; g.rough = mix(g.rough, c.rough, 0.7 * near_); g.bare = c.bare * near_; g.own = c.own; }
  float tone = (fract(h.x * 17.0) + fract(h.y * 23.0)) - 1.0, warm = fract(h.x * 41.0) - 0.5; g.rel *= mix(vec3(1.0), (1.0 + SC_BL_TONE * tone) * (1.0 + vec3(1.0, 0.1, -1.0) * (SC_BL_WARM * 2.0 * warm)), see);
  float soft = 1.0 - smoothstep(SC_BL_EDGE * 0.35, SC_BL_EDGE * 1.3, max(px.x, px.y)); vec2 d = vec2(at.x < sz.x * 0.5 ? -1.0 : 1.0, at.y < sz.y * 0.5 ? -1.0 : 1.0); g.lean += d * (1.0 - smoothstep(vec2(joint * 0.4), vec2(joint * 0.5 + SC_BL_EDGE), e)) * SC_BL_LEAN * soft;
  g.rel *= 1.0 - SC_BL_HALO * see * (1.0 - smoothstep(0.0, 0.07, min(e.x, e.y))); g.rel *= 1.0 - SC_BL_DARK * g.joint * see; g.rough = mix(g.rough, 0.95, g.joint); return g;
}
// plate: a plate's width and height, m. The paint keeps the caller's colour (grey-green, grey-blue …); g.bare of g.own is rust. rust: 0 fresh paint, 1 long neglected
TrGround tr_steel(vec2 plate, float rust, vec2 q, vec2 qx, vec2 qy, float seed) {
  TrGround g; g.rel = vec3(1.0); g.lean = vec2(0.0); g.rough = 0.42; g.joint = 0.0; g.own = TR_M[M_RUST].rgb; g.bare = 0.0; vec2 px = max(abs(qx) + abs(qy), vec2(1e-4)); g.cell = floor(q / plate); g.at = q - g.cell * plate; vec2 e = min(g.at, plate - g.at); float d = min(e.x, e.y), far_ = max(px.x, px.y), s = abs(TR_M[M_METAL_PAINT].a);
  g.rel *= 1.0 + 0.10 * (tr_h1(g.cell + seed * 9.0) - 0.5); if (tr_scans && tr_seen(qx / s, qy / s) > 0.01) { TrPic c = tr_picFree(M_METAL_PAINT, q / s + tr_h2(g.cell), qx / s, qy / s); g.rel *= mix(vec3(1.0), c.rel, 0.7); g.lean = c.lean * 0.5; g.rough = mix(g.rough, c.rough, 0.5); }
  float seam = tr_line(d, 0.006, far_); g.joint = seam; g.rel *= 1.0 - 0.6 * seam;
  float near_ = 1.0 - smoothstep(SC_ST_RIVET * 0.5, SC_ST_RIVET * 2.0, far_); vec2 r = e.x < e.y ? vec2(e.x - 0.045, (fract(g.at.y / SC_ST_PITCH) - 0.5) * SC_ST_PITCH) : vec2((fract(g.at.x / SC_ST_PITCH) - 0.5) * SC_ST_PITCH, e.y - 0.045); float l = length(r), cap = 1.0 - smoothstep(SC_ST_RIVET * 0.85, SC_ST_RIVET * 1.05, l); vec2 rr = e.x < e.y ? vec2(g.at.x < plate.x * 0.5 ? r.x : -r.x, r.y) : vec2(r.x, g.at.y < plate.y * 0.5 ? r.y : -r.y);
  g.lean += rr / SC_ST_RIVET * cap * 0.9 * near_; g.rel *= 1.0 - 0.35 * near_ * (1.0 - cap) * (1.0 - smoothstep(SC_ST_RIVET, SC_ST_RIVET * 1.7, l));
  float n1 = tr_noise(q * 5.3 + seed * 40.0), n2 = tr_noise(q * vec2(9.0, 1.3) + 11.0), b = rust * (exp(-d / SC_ST_CREEP) * 0.75 + 0.35 * n2 * exp(-(plate.y - g.at.y) / 0.5) + 0.3 * cap * near_) + 0.55 * n1 * (0.35 + 0.65 * rust); g.bare = smoothstep(0.62, 0.78, b);
  float w = abs(TR_M[M_RUST].a); if (g.bare > 0.01 && tr_scans) { TrPic c = tr_pic(M_RUST, q / w, qx / w, qy / w); g.own = c.own; g.lean += c.lean * 0.5 * g.bare; } g.rough = mix(g.rough, 0.9, g.bare); return g;
}
// a ground laid on a surface: amount 0..1. T, B as tr_face() gives them
void tr_onto(TrGround g, float amount, float bump, vec3 T, vec3 B, inout vec3 alb, inout vec3 n, inout float rough) { alb = mix(alb * mix(vec3(1.0), g.rel, amount), g.own, g.bare * amount); n = normalize(n + (T * g.lean.x + B * g.lean.y) * bump); rough = mix(rough, g.rough, 0.8); }
