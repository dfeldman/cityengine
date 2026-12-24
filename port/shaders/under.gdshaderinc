// under.gdshaderinc -- bridges, decks and their piers as met from the street below (cartoon-material-static.gdshaderinc, uniform deckLook). Port only: they were one flat colour.
// Iron: riveted plates (tr_steel). Warm and pale: cut stone, every block its own tone, over a smooth foot (tr_blocks); a vault's stones follow its curve: uv = (100 + metres round the arch, metres across). Grey: cast concrete. Then what the water did.
#define UL_BLOCK vec2(1.15, 0.52)
#define UL_FOOT 0.85        // the smooth course at the foot, m
#define UL_JOINT 0.014
#define UL_CONC vec3(0.53, 0.52, 0.49)   // cast concrete is never darker than this (the builder's piers are nearly as dark as tar)
#define UL_CONC_STREAK 0.45 // cast concrete: the streaks at this share (at full strength a freeway's piers looked like brown planks)
float up_grey(vec3 n) { return smoothstep(-0.2, 0.9, n.y); }
void ulLook(float kind_, vec3 c, vec3 p, vec3 n, vec2 uv, vec2 ux, vec2 uy, vec3 gx, vec3 gy, inout TrMat m, inout vec3 nb) {
  float lum = dot(c, vec3(0.3, 0.59, 0.11)), big = tr_noise(p.xz * 0.23 + p.y * 0.31), mid = tr_noise(p.xz * 1.1 + vec2(p.y * 0.9, 3.0)), rough = 0.9; vec3 alb = tr_lin(c), T, B; tr_face(n, T, B);
  if (uv.x < -50.0) {   // wood (geo/foot_bridges.hpp): under -500 planks across, -(1000 + metres along); -100 rails and beams, -200 posts
    bool lay = uv.x < -500.0, post = uv.x < -150.0 && !lay; float a = lay ? -uv.x - 1000.0 : post ? dot(p, T) : dot(p, B), w = lay ? 0.145 : 0.16, fw = lay ? abs(ux.x) + abs(uy.x) : max(length(gx), length(gy)), id = floor(a / w), see = 1.0 - smoothstep(0.03, 0.12, fw);
    float along = lay ? uv.y : post ? p.y : dot(p, T), grain = tr_noise(vec2(along * 1.7 + id * 5.3, a * 46.0)), tone = tr_noise(vec2(id * 7.31, 2.7)); rough = 0.93;
    alb *= mix(0.92, 0.66 + 0.5 * tone, see) * mix(0.93, 0.8 + 0.3 * grain, see) * (0.84 + 0.28 * big);
    if (lay) alb *= 1.0 - 0.75 * see * tr_line(abs(fract(a / w) - 0.5) * -w + 0.5 * w, 0.006, max(fw, 1e-4));   // the gaps between planks: gone where a plank is under a few pixels
    alb = mix(alb, vec3(0.20, 0.195, 0.18), up_grey(n) * (0.35 + 0.3 * mid)); alb = mix(alb, vec3(0.055, 0.075, 0.028), 0.5 * smoothstep(0.55, 0.8, tr_noise(p.xz * 0.9 + p.y * 1.3)) * (lay ? 0.4 : 1.0));   // silvered by the sun on top, moss in patches
    if (n.y < -0.5) alb *= 0.7; m.alb = alb; m.rough = rough; return; }
  bool vault = uv.x > 50.0, up = n.y > 0.6, iron = !up && c.b > c.r * 1.03 && lum < 0.62, under_ = n.y < -0.5 || vault, pale = !iron && c.r > c.b * 1.08 && (lum > 0.44 || vault);
  bool big_ = kind_ > 1.5; float hue = max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b)), rust_ = under_ ? 0.55 : 0.4;   // a landmark bridge: every colour is paint on steel (Golden Gate orange, the Bay Bridge's silver, green footbridges), its warm grey is cast concrete
  if (big_) { pale = false; iron = !up && (hue > 0.16 || c.b > c.r * 1.03); rust_ = c.r > c.b * 1.5 && lum < 0.42 ? 0.75 : under_ ? 0.3 : 0.14; }
  vec2 q = vec2(dot(p, T), dot(p, B)), qx = vec2(dot(gx, T), dot(gx, B)), qy = vec2(dot(gy, T), dot(gy, B));
  if (iron) { TrGround g = tr_steel(under_ ? vec2(2.4, 1.6) : vec2(2.4, 1.1), rust_, q, qx, qy, 0.3); tr_onto(g, 1.0, 1.0, T, B, alb, nb, rough); m.alb = alb * (0.85 + 0.25 * big); m.rough = rough; return; }
  if (up) { bool tar = lum < 0.27; tr_lay(tar ? M_ASPHALT_COARSE : M_CONC_STAIN, 0.0, 0.8, 0.5, 0.0, 0.0, p, gx, gy, n, alb, nb, rough); m.alb = alb * (0.85 + 0.25 * big); m.rough = rough; return; }
  if (under_) {   // from below: soot, water marks with a rim of lime, rust under them
    if (vault) { vec2 v = vec2(uv.y, uv.x - 100.0); TrGround g = tr_blocks(M_LIME_WORN, UL_BLOCK, 1, UL_JOINT, v, vec2(ux.y, ux.x), vec2(uy.y, uy.x), 0.7); vec3 side = normalize(cross(n, vec3(0.0, 1.0, 0.0)) + vec3(1e-4, 0.0, 0.0)); tr_onto(g, 1.0, 0.9, side, normalize(cross(side, n)), alb, nb, rough); }
    else tr_lay(M_CONC_FORM, 0.0, 1.0, 0.8, 0.0, 0.0, p, gx, gy, n, alb, nb, rough);
    float w = tr_noise(p.xz * 0.45 + 9.0), rim = smoothstep(0.08, 0.0, abs(w - 0.6)); alb *= (0.80 + 0.34 * big) * (1.0 - 0.28 * smoothstep(0.55, 0.78, w)); alb = mix(alb, vec3(0.42, 0.40, 0.36), 0.28 * rim * mid); alb = mix(alb, vec3(0.17, 0.08, 0.04), 0.45 * rim * smoothstep(0.55, 0.8, mid)); m.alb = alb; m.rough = rough; return; }
  float h = p.y - tr_ground(p.xz + n.xz * 0.8, p.y - 3.0), near_ = 1.0 - smoothstep(0.02, 0.12, max(length(gx), length(gy)));
  if (pale && h > UL_FOOT) { TrGround g = tr_blocks(M_LIME_WORN, UL_BLOCK, 1, UL_JOINT, q, qx, qy, 0.2); tr_onto(g, 1.0, 1.0, T, B, alb, nb, rough); }
  else if (pale) { tr_lay(M_LIME, 0.0, 0.8, 0.5, 0.0, 0.4, p, gx, gy, n, alb, nb, rough); alb *= 1.0 - 0.5 * tr_line(abs(UL_FOOT - h), 0.02, fwidth(h)); }
  else { alb = tr_lin(max(c, UL_CONC)); tr_lay(M_CONC_FORM, 0.0, 1.0, 0.9, 0.0, 0.2, p, gx, gy, n, alb, nb, rough); alb *= 1.0 - 0.3 * tr_line(abs((fract(q.y / 1.25) - 0.5) * 1.25), 0.012, max(abs(qx.y) + abs(qy.y), 1e-4)); vec2 hole = (fract(q / 1.25) - 0.5) * 1.25 - vec2(0.3, 0.3); alb *= 1.0 - 0.6 * near_ * smoothstep(0.026, 0.014, length(hole)); }
  float s1 = tr_noise(vec2(q.x * 2.1, p.y * 0.10)), s2 = tr_noise(vec2(q.x * 7.0 + 3.0, p.y * 0.22)); float str_ = pale ? 1.0 : UL_CONC_STREAK; alb *= 1.0 - 0.40 * str_ * smoothstep(0.42, 0.75, s1 * 0.6 + s2 * 0.45);   // streaks from above: dark, some of rust, some of lime
  alb = mix(alb, vec3(0.19, 0.085, 0.04), 0.5 * str_ * smoothstep(0.62, 0.8, s2) * smoothstep(0.5, 0.75, tr_noise(vec2(q.x * 0.5, 7.0)))); alb = mix(alb, vec3(0.44, 0.42, 0.38), 0.3 * smoothstep(0.66, 0.85, tr_noise(vec2(q.x * 4.0 + 40.0, p.y * 0.15))));
  alb *= mix(vec3(0.52, 0.52, 0.46), vec3(1.0), smoothstep(0.0, 1.0, h + 0.5 * (mid - 0.5))); m.alb = alb * (0.86 + 0.26 * big); m.rough = rough;
}
