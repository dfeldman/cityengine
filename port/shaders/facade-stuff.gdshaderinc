// facade-stuff.gdshaderinc — what an ordinary house's wall is made of near by: a table from the kind of wall (wallStuff, set per style by geo's wallStuffOf) to several scans, chosen by the house's own seed.
// 1 cut stone, 2 render, 3 brick, 4 boards, 5 shingles, 6 concrete, 7 smooth panels. Two neighbours of one style so differ in stuff, not only in tint.
const float FS_TO_RENDER = 0.20;    // cut stone houses whose front is rendered after all, rendered ones that show old stone
const float FS_TO_STONE = 0.08;
const float FS_COURSE = 0.34;       // a course, a stone, their joint, m
const float FS_BLOCK = 0.86;
const float FS_JOINT = 0.007;
const float FS_BASE_H = 3.6;        // the ground storey's heavier stones: up to here, their size, their open joint
const float FS_BASE_COURSE = 0.48;
const float FS_BASE_BLOCK = 1.25;
const float FS_BASE_JOINT = 0.022;
const float FS_BASE_ODDS = 0.65;
const float FS_AMOUNT = 0.6;        // strength of the marks, of the relief
const float FS_BUMP = 0.8;
const float FS_SOFT_OWN = 0.22;     // render: how much of the scan's own colour
const float FS_TONE = 0.18;         // a house's own tone and warmth, ±half
const float FS_WARM = 0.10;
const vec3 FS_CREAM = vec3(1.20, 1.15, 1.05);   // cleaned limestone and pale render: lifted and warmed (owner: the natural Haussmann cream); dark or coloured fronts keep theirs
const float FS_CLEAN = 0.05;        // dirt on the cleanest house
const float FS_STAIN = 0.28;        // broad stains: an old wall's picture laid many metres wide, taller than wide; its size, m
const float FS_STAIN_W = 6.5;
const float FS_STAIN_H = 11.0;
const float FS_FOOT = 0.30;         // splashed and damp at the foot: how dark, how high, m
const float FS_FOOT_H = 0.75;
const float FS_MOSSY = 0.25;        // share of houses whose damp foot is green
const float FS_SILL = 0.38;         // the runs below a window
const float FS_RUNS = 0.12;         // rain runs
const float FS_OWN = 0.38;          // brick, tile, bare wood: how much of the scan's own colour
const int FS_STONE[8] = int[8](M_LIME, M_LIME_WORN, M_LIME, M_LIME_BEDDED, M_LIME, M_LIME, M_LIME_WORN, M_LIME_CRACK);
const int FS_RENDER[8] = int[8](M_PLASTER, M_STUCCO, M_PLASTER, M_PLASTER_PATCH, M_PLASTER, M_PLASTER_CRACK, M_PLASTER_OLD, M_PLASTER_DIRTY);   // from clean to old: the house's age picks
const int FS_BRICK[8] = int[8](M_BRICK_RED, M_BRICK_OLD, M_BRICK_MIXED, M_BRICK_BROWN, M_BRICK_RED, M_BRICK_MIXED, M_BRICK_OLD, M_BRICK_RED);
const int FS_CONC[4] = int[4](M_CONCRETE, M_CONC_FORM, M_CONC_STAIN, M_CONC_BOARD);
float fs_age(float seed) { float a = fract(seed * 311.7); return mix(FS_CLEAN, 1.0, a * a); }   // how long since the last cleaning: most are fairly clean, a few black
// what the years leave on any wall: broad stains, runs, the foot. q: metres along and up from the foot
vec3 fs_years(vec2 q, vec2 qx, vec2 qy, float seed) {
  float how = fs_age(seed); vec3 c = vec3(1.0); vec2 s = vec2(FS_STAIN_W, FS_STAIN_H), u = q / s + vec2(fract(seed * 37.1), 0.0); vec3 t = textureGrad(tr_matC, vec3(u, float(M_PLASTER_OLD)), qx / s, qy / s).rgb; t = t * t * (0.3 + 0.7 * t) / TR_M[M_PLASTER_OLD].rgb;
  c *= mix(vec3(1.0), clamp(t, 0.45, 1.35), FS_STAIN * how); float px = max(length(qx), length(qy)), fine = 1.0 - smoothstep(0.05, 0.25, px);
  float r = tr_noise(vec2(q.x * 3.1 + seed * 90.0, q.y * 0.16)) * tr_noise(vec2(q.x * 9.0, q.y * 0.35 + 5.0)); c *= 1.0 - FS_RUNS * how * smoothstep(0.30, 0.62, r) * fine;
  float h = FS_FOOT_H * (0.35 + 1.1 * tr_noise(vec2(q.x * 0.9 + seed * 50.0, 2.0)) + 0.25 * tr_noise(vec2(q.x * 7.0, 9.0))), f = (1.0 - smoothstep(0.0, h, q.y)) * step(-1.5, q.y); vec3 wet = fract(seed * 77.7) < FS_MOSSY ? vec3(0.80, 1.0, 0.70) : vec3(0.98, 0.95, 0.90); c *= mix(vec3(1.0), wet * (1.0 - FS_FOOT), f * how);
  return c;
}
// the dark and rusty runs below a window: much 0..1 as sampled from the drawn cell
float fs_sill(float much, vec3 p, vec3 ng, float high, float seed) {
  vec3 T, B; tr_face(ng, T, B); float x = dot(p, T), r = 0.35 * tr_noise(vec2(x * 2.3, seed * 40.0)) + 0.65 * smoothstep(0.35, 0.75, tr_noise(vec2(x * 8.0 + seed * 9.0, high * 0.25)));
  return 1.0 - FS_SILL * clamp(much, 0.0, 1.0) * r * (0.25 + 0.75 * fs_age(seed));
}
// high: metres above the house's foot; seed 0..1; tint: the wall's colour as painted
#define FS_MARIN_Z (-5600.0)   // m: 37.8437 north, in San Francisco's frame
#define FS_BATTEN 0.38         // m from batten to batten
void fs_wall(float stuff, float high, float seed, vec3 tint, vec3 p, vec3 gx, vec3 gy, vec3 ng, inout vec3 alb, inout vec3 n, inout float rough) {
  float a = fract(seed * 57.31), b = fract(seed * 191.7), hi = max(tint.r, max(tint.g, tint.b)), sat = (hi - min(tint.r, min(tint.g, tint.b))) / max(hi, 0.01), lum = dot(tint, vec3(0.3, 0.59, 0.11)); int i = int(a * 7.99);
  vec3 T, B; tr_face(ng, T, B); vec2 q = vec2(dot(p, T), high), qx = vec2(dot(gx, T), gx.y), qy = vec2(dot(gy, T), gy.y); alb *= (1.0 + FS_TONE * (fract(seed * 23.9) - 0.5)) * (1.0 + vec3(1.0, 0.1, -1.0) * (FS_WARM * (fract(seed * 143.3) - 0.5)));
  if (stuff < 2.5) alb *= mix(vec3(1.0), FS_CREAM, smoothstep(0.35, 0.6, lum));
  if (tr_scans) alb *= stuff > 3.5 ? mix(vec3(1.0), fs_years(q, qx, qy, seed), 0.6) : fs_years(q, qx, qy, seed);
  if (stuff < 1.5 && b < FS_TO_RENDER) stuff = 2.0; else if (stuff > 1.5 && stuff < 2.5 && b < FS_TO_STONE) stuff = 1.0;
  if (stuff < 1.5) {
    bool low = high < FS_BASE_H && fract(b * 13.7) < FS_BASE_ODDS;
    TrGround g = tr_blocks(FS_STONE[i], low ? vec2(FS_BASE_BLOCK, FS_BASE_COURSE) : vec2(FS_BLOCK, FS_COURSE), low ? 0 : 1, low ? FS_BASE_JOINT : FS_JOINT, q, qx, qy, seed); tr_onto(g, FS_AMOUNT, FS_BUMP, T, B, alb, n, rough); return;
  }
  int k = M_CONCRETE; float own = 0.0, size = 0.0, much = FS_AMOUNT;
  if (stuff < 2.5) { k = fract(b * 29.3) < 0.05 ? M_PLASTER_PEEL : FS_RENDER[int(fract(seed * 311.7) * 7.99)]; own = lum > 0.5 ? FS_SOFT_OWN * fs_age(seed) : 0.0; much *= 0.55 + 0.45 * fs_age(seed); }
  else if (stuff < 3.5) { if (sat < 0.2 && lum > 0.6) k = a < 0.5 ? M_BRICK_PAINTED : M_BRICK_WHITEWASH; else { own = FS_OWN; if (lum < 0.28) k = M_BRICK_DARK; else if (tint.g > 0.76 * tint.r) k = a < 0.6 ? M_BRICK_YELLOW : M_BRICK_BROWN; else k = FS_BRICK[i]; } }
  else if (stuff < 4.5) { k = a < 0.7 ? M_CLAPBOARD : M_CLAPBOARD_OLD; size = 1.15; if (p.z < FS_MARIN_Z && b < 0.55) much *= 0.12; }
  else if (stuff < 5.5) { k = M_SHINGLE; own = 0.2; size = 1.7; }
  else if (stuff < 6.5) k = FS_CONC[int(a * 3.99)];
  else { k = M_METAL_PAINT; much = 0.35; }
  tr_lay(k, size, much, FS_BUMP, own, seed, p, gx, gy, ng, alb, n, rough);
  if (stuff > 3.5 && stuff < 4.5 && p.z < FS_MARIN_Z && b < 0.55) {   // north of the Golden Gate: boards upright, a batten over each joint (they fade before they are finer than a pixel)
    float u = fract(q.x / FS_BATTEN), w = max(length(vec2(qx.x, qy.x)) / FS_BATTEN, 0.02), on = 1.0 - smoothstep(0.12, 0.4, w), e = 0.06, m = smoothstep(e + w, e, abs(u - 0.5)), sh = smoothstep(e + 0.05 + w, e + 0.05, abs(u - 0.5 - 0.04)) * (1.0 - m);
    alb *= 1.0 + on * (0.10 * m - 0.42 * sh); n = normalize(n + T * (on * 0.5 * m * clamp((u - 0.5) / e, -1.0, 1.0)));
  }
}
