// under.gdshaderinc -- decks, piers and retaining walls as met from the street below (cartoon-material-static.gdshaderinc, materials cartoonDeck and cartoonBridge). Port only: they were one flat colour.
// Cast concrete with its form boards and tie holes, water run down from the deck's edge, rust under the joints, lime, splash at the foot; stone in coursed blocks, each its own tone, over a smooth base.
#define UL_COURSE 0.42     // metres: a course's height, a block's length
#define UL_BLOCK 0.95
float ulLine(float d, float w, float fw) { float k = max(fw, 0.0015); return (1.0 - smoothstep(w, w + k, abs(d))) * min(1.0, 2.0 * w / k + 0.12); }
void ulLook(vec3 c, vec3 p, vec3 n, vec3 gx, vec3 gy, inout TrMat m, inout vec3 nb) {
  float px = max(length(gx), length(gy)), big = tr_noise(p.xz * 0.23 + p.y * 0.31), mid = tr_noise(p.xz * 1.1 + vec2(p.y * 0.9, 3.0)), sat = max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b)), lum = dot(c, vec3(0.3, 0.59, 0.11)); vec3 alb = tr_lin(c); float rough = 0.9;
  if (n.y > 0.6) { if (lum < 0.27) { alb = vec3(0.05) * (0.85 + 0.3 * big); tr_scan(5, 2.2, 0.6, 0.6, p, gx, gy, n, alb, nb, rough); } else { tr_scan(6, 2.4, 0.6, 0.4, p, gx, gy, n, alb, nb, rough); alb *= 0.85 + 0.25 * big; } m.alb = alb; m.rough = rough; return; }
  if (n.y < -0.5) {   // from below: soot in the middle, water stains and lime where it came through
    tr_scan(6, 3.1, 0.9, 0.7, p, gx, gy, n, alb, nb, rough); float wet_ = smoothstep(0.55, 0.78, tr_noise(p.xz * 0.45 + 9.0)), rim = smoothstep(0.08, 0.0, abs(tr_noise(p.xz * 0.45 + 9.0) - 0.6)); alb *= 0.78 + 0.34 * big; alb *= 1.0 - 0.30 * wet_; alb = mix(alb, vec3(0.46, 0.44, 0.40), 0.30 * rim * mid); alb = mix(alb, vec3(0.17, 0.08, 0.04), 0.45 * rim * smoothstep(0.55, 0.8, mid)); m.alb = alb; m.rough = rough; return; }
  float foot = tr_ground(p.xz + n.xz * 0.8, p.y - 3.0), h = p.y - foot; vec2 T = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0)); float u = dot(p.xz, T), fu = abs(dot(gx.xz, T)) + abs(dot(gy.xz, T)), fy = abs(gx.y) + abs(gy.y);
  bool stoneIt = c.r > c.b * 1.10 && lum > 0.42;   // warm and pale: stone; grey: concrete
  if (stoneIt) {
    float row = floor(p.y / UL_COURSE), x = u / UL_BLOCK + 0.5 * mod(row, 2.0) + 0.23 * tr_hash(vec2(row, 5.0)), near_ = 1.0 - smoothstep(0.05, 0.3, px); vec2 id = vec2(floor(x), row), f = vec2(fract(x) * UL_BLOCK, fract(p.y / UL_COURSE) * UL_COURSE); bool base = h < 0.9;
    float k = tr_hash(mod(id, 509.0)), k2 = tr_hash(mod(id, 509.0) + 31.0); if (!base) alb *= mix(vec3(1.0), (0.74 + 0.42 * k) * mix(vec3(1.05, 1.0, 0.92), vec3(0.95, 1.0, 1.05), k2), 0.35 + 0.65 * near_); tr_scan(base ? 6 : 0, 1.7, 0.75, 0.9, p + (base ? vec3(0.0) : vec3(k, k2, k) * 3.0), gx, gy, n, alb, nb, rough);
    if (!base) { float jx = min(f.x, UL_BLOCK - f.x), jy = min(f.y, UL_COURSE - f.y), j = max(ulLine(jx, 0.006, fu), ulLine(jy, 0.006, fy)); alb *= 1.0 - 0.55 * j; float soft = (1.0 - smoothstep(0.004, 0.02, px)); nb = normalize(nb + soft * (vec3(T.x, 0.0, T.y) * (smoothstep(0.03, 0.0, UL_BLOCK - f.x) - smoothstep(0.03, 0.0, f.x)) + vec3(0.0, smoothstep(0.03, 0.0, UL_COURSE - f.y) - smoothstep(0.03, 0.0, f.y), 0.0)) * 0.45); }
  } else {
    tr_scan(6, 2.8, 0.9, 0.8, p, gx, gy, n, alb, nb, rough); float b = floor(p.y / 0.18), line_ = ulLine(fract(p.y / 0.18) * 0.18 - 0.09, 0.0025, fy), lift = ulLine((fract(h / 1.25) - 0.5) * 1.25, 0.008, fy); float near_ = 1.0 - smoothstep(0.02, 0.12, px); alb *= mix(1.0, 0.93 + 0.12 * tr_hash(vec2(mod(b, 509.0), 1.0)), near_) * (1.0 - 0.12 * line_ * near_) * (1.0 - 0.3 * lift);
    vec2 hole = vec2((fract(u / 1.25) - 0.5) * 1.25, (fract(h / 1.25 + 0.5) - 0.5) * 1.25); if (h > 0.4) alb *= 1.0 - 0.6 * smoothstep(0.02 + px, 0.012, length(hole)) * near_; }
  // what the water does: streaks from above, narrow and long; rust in some, lime in others; dark and green at the foot
  float s1 = tr_noise(vec2(u * 2.1, p.y * 0.10)), s2 = tr_noise(vec2(u * 7.0 + 3.0, p.y * 0.22)), run = smoothstep(0.42, 0.75, s1 * 0.6 + s2 * 0.45); alb *= 1.0 - 0.42 * run; alb = mix(alb, vec3(0.19, 0.085, 0.04), 0.5 * smoothstep(0.62, 0.8, s2) * smoothstep(0.5, 0.75, tr_noise(vec2(u * 0.5, 7.0)))); alb = mix(alb, vec3(0.5, 0.48, 0.44), 0.35 * smoothstep(0.66, 0.85, tr_noise(vec2(u * 4.0 + 40.0, p.y * 0.15))));
  alb *= mix(vec3(0.50, 0.50, 0.44), vec3(1.0), smoothstep(0.0, 1.1, h + 0.5 * (mid - 0.5))); alb *= 0.86 + 0.26 * big; m.alb = alb; m.rough = rough;
}
