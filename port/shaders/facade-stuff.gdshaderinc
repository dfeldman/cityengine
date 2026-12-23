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
const float FS_AMOUNT = 0.85;       // strength of the marks, of the relief
const float FS_BUMP = 0.8;
const float FS_OWN = 0.38;          // brick, tile, bare wood: how much of the scan's own colour
const int FS_STONE[8] = int[8](M_LIME, M_LIME_WORN, M_LIME, M_LIME_BEDDED, M_LIME_SOOT, M_LIME, M_LIME_WORN, M_LIME_CRACK);
const int FS_RENDER[8] = int[8](M_PLASTER, M_PLASTER_OLD, M_PLASTER_DIRTY, M_STUCCO, M_PLASTER_CRACK, M_PLASTER_PATCH, M_PLASTER, M_PAINT_PEEL);
const int FS_BRICK[8] = int[8](M_BRICK_RED, M_BRICK_OLD, M_BRICK_MIXED, M_BRICK_BROWN, M_BRICK_RED, M_BRICK_MIXED, M_BRICK_OLD, M_BRICK_RED);
const int FS_CONC[4] = int[4](M_CONCRETE, M_CONC_FORM, M_CONC_STAIN, M_CONC_BOARD);
// high: metres above the house's foot; seed 0..1; tint: the wall's colour as painted
void fs_wall(float stuff, float high, float seed, vec3 tint, vec3 p, vec3 gx, vec3 gy, vec3 ng, inout vec3 alb, inout vec3 n, inout float rough) {
  float a = fract(seed * 57.31), b = fract(seed * 191.7), hi = max(tint.r, max(tint.g, tint.b)), sat = (hi - min(tint.r, min(tint.g, tint.b))) / max(hi, 0.01), lum = dot(tint, vec3(0.3, 0.59, 0.11)); int i = int(a * 7.99);
  if (stuff < 1.5 && b < FS_TO_RENDER) stuff = 2.0; else if (stuff > 1.5 && stuff < 2.5 && b < FS_TO_STONE) stuff = 1.0;
  if (stuff < 1.5) {
    vec3 T, B; tr_face(ng, T, B); vec2 q = vec2(dot(p, T), high), qx = vec2(dot(gx, T), gx.y), qy = vec2(dot(gy, T), gy.y); bool low = high < FS_BASE_H && fract(b * 13.7) < FS_BASE_ODDS;
    TrGround g = tr_blocks(FS_STONE[i], low ? vec2(FS_BASE_BLOCK, FS_BASE_COURSE) : vec2(FS_BLOCK, FS_COURSE), low ? 0 : 1, low ? FS_BASE_JOINT : FS_JOINT, q, qx, qy, seed); tr_onto(g, FS_AMOUNT, FS_BUMP, T, B, alb, n, rough); return;
  }
  int k = M_CONCRETE; float own = 0.0, size = 0.0, much = FS_AMOUNT;
  if (stuff < 2.5) k = FS_RENDER[i];
  else if (stuff < 3.5) { if (sat < 0.2 && lum > 0.6) k = a < 0.5 ? M_BRICK_PAINTED : M_BRICK_WHITEWASH; else { own = FS_OWN; if (lum < 0.28) k = M_BRICK_DARK; else if (tint.g > 0.76 * tint.r) k = a < 0.6 ? M_BRICK_YELLOW : M_BRICK_BROWN; else k = FS_BRICK[i]; } }
  else if (stuff < 4.5) { k = a < 0.7 ? M_CLAPBOARD : M_CLAPBOARD_OLD; size = 1.15; }
  else if (stuff < 5.5) { k = M_SHINGLE; own = 0.2; size = 1.7; }
  else if (stuff < 6.5) k = FS_CONC[int(a * 3.99)];
  else { k = M_METAL_PAINT; much = 0.35; }
  tr_lay(k, size, much, FS_BUMP, own, seed, p, gx, gy, ng, alb, n, rough);
}
