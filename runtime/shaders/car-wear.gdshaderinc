// car-wear.gdshaderinc — what the street does to a vehicle: dull paint, dirt where it gathers, scratches, dents, rust. For car-real.gdshaderinc and van.gdshaderinc, in the vehicle's own frame
// (x across, y up from the road, z forward), so it sits right on every model. Everything comes from one wear number (0 washed .. 1 a wreck: cars_port.cpp wearOf()) and one seed a car. No triangles, no pictures.
// All numbers can be set in tune/shaders.conf as shader.car-wear.NAME. Fine things fade out by CW_NEAR to CW_NEAR2 metres, before the simpler body comes.
const float WEAR_ON = 1.0;          // the master switch: 0 = every car as from the shop (costs nothing then)
const float CW_NEAR = 9.0;
const float CW_NEAR2 = 17.0;
const float CW_MID = 24.0;
const float CW_MID2 = 46.0;
const float CW_SATIN = 0.74;        // how much of the clear coat's mirror an ordinary car has lost
const float CW_SATIN_ROUGH = 0.50;
const float CW_CHALK = 0.65;        // sun-faded roofs and bonnets
const float CW_DUST = 0.50;
const float CW_GRIME = 0.90;        // sills, doors' feet
const float CW_SPRAY = 0.75;        // behind the wheels
const float CW_REAR = 0.90;         // the tail
const float CW_STREAK = 0.34;
const float CW_SCRATCH = 0.70;
const float CW_DENT = 0.45;         // how far a dent bends the light
const float CW_SCUFF_PARIS = 0.42;  // the share of bumper corners that are scraped
const float CW_SCUFF_SF = 0.16;
const float CW_RUST = 0.85;
const float CW_PANEL = 0.06;        // the share with one panel of another colour
const float CW_BIRD = 0.22;         // the share of parked cars under a bird's perch or a tree
const float CW_GLASS = 0.42;
const float CW_BRAKE = 0.60;        // brake dust on the rims
const vec3 CW_DUST_C = vec3(0.25, 0.225, 0.185);
const vec3 CW_GRIME_C = vec3(0.115, 0.100, 0.080);
struct CwCar { vec4 ends; float r; float foot; float top; float seed; float wear; float paris; float parked; float care; };   // ends: front axle, rear axle, front end, rear end (z); r: a wheel's radius, 0 = not known; foot: the windscreen's (z); top: the glass's (y); care: looked after (taxis, police, firms)
float cw_h(CwCar c, float k) { return tr_hash(vec2(c.seed * 1.37 + 0.5, k * 17.3 + 0.25)); }
float cw_band(float x, float a, float b, float s) { return smoothstep(a - s, a + s, x) * (1.0 - smoothstep(b - s, b + s, x)); }
float cw_dull(float w) { return smoothstep(0.08, 0.32, w); }
// o, ln: place and side in the vehicle's frame; paint: 1 on lacquer; bare: 1 where nothing may lie thick (number plates, lettering); bend: what to add to the side (vehicle's frame)
void cw_skin(inout TrMat m, CwCar c, vec3 o, vec3 ln, float paint, float bare, float dist, out vec3 bend) {
  bend = vec3(0.0); float w = c.wear, near = 1.0 - smoothstep(CW_NEAR, CW_NEAR2, dist), mid = 1.0 - smoothstep(CW_MID, CW_MID2, dist), up = smoothstep(0.35, 0.85, ln.y), side = smoothstep(0.5, 0.85, abs(ln.x));
  vec2 uv = ln.y > 0.6 ? o.xz : abs(ln.z) > 0.7 ? o.xy : o.zy; vec2 off = vec2(c.seed * 0.73, c.seed * 0.31);
  float n0 = tr_noise(uv * 1.9 + off), n1 = mix(0.5, tr_noise(uv * vec2(4.0, 9.0) + off), mid), n2 = near > 0.0 ? mix(0.5, tr_noise(uv * 43.0 + off), near) : 0.5, age = clamp(0.55 * w + 0.6 * cw_h(c, 1.0), 0.0, 1.0) * (1.0 - 0.5 * c.care);
  // the lacquer: satin, uneven, chalky where the sun stands on it
  if (paint > 0.01) {
    if (cw_h(c, 2.0) < CW_PANEL && w > 0.2 && c.care < 0.5) { float bonnet = up * smoothstep(c.foot + 0.02, c.foot + 0.08, o.z), bump = c.r > 0.0 ? smoothstep(c.ends.z - 0.42, c.ends.z - 0.38, o.z) * (1.0 - smoothstep(0.60, 0.64, o.y)) : 0.0; m.alb = mix(m.alb, cw_h(c, 3.0) < 0.35 ? vec3(0.10) : m.alb * (cw_h(c, 3.0) < 0.7 ? 0.72 : 1.3) + 0.012, (cw_h(c, 4.0) < 0.5 ? bonnet : bump) * paint); }
    float sun = up * smoothstep(0.52, 0.92, age + 0.10 * (1.0 - c.paris)) * (0.45 + 0.75 * n0) * paint, g = dot(m.alb, vec3(0.25, 0.65, 0.10)), dull = cw_dull(w);
    m.alb = mix(m.alb, mix(vec3(g), m.alb, 0.65) * 0.85 + 0.055, min(sun, 1.0) * CW_CHALK); m.coat *= (1.0 - CW_SATIN * dull * (0.75 + 0.5 * n0)) * (1.0 - 0.8 * min(sun, 1.0)); m.rough = mix(m.rough, CW_SATIN_ROUGH + 0.16 * (n0 - 0.5) + 0.10 * (n2 - 0.5), dull * paint);
  }
  // dirt
  float dust = up * CW_DUST * (0.04 + 0.42 * w + 0.60 * w * w + 0.07 * (1.0 - c.paris) * cw_dull(w)) * (0.55 + 0.7 * n0 + 0.3 * (n2 - 0.5));
  float low = (1.0 - smoothstep(0.10, mix(0.40, 1.05, w) * max(1.0, c.top / 1.55), o.y + (n0 - 0.5) * 0.36)); low = low * mix(low, 1.0, 0.35 * w) * mix(0.16, 1.0, smoothstep(0.0, 0.68, w)) * (0.30 + 1.0 * n1) * CW_GRIME; float spray = 0.0;
  if (c.r > 0.0) { vec2 b = vec2(c.ends.x, c.ends.y) - c.r - o.z; b = clamp(b, vec2(-0.1), vec2(9.0)); vec2 s = smoothstep(vec2(-0.1), vec2(0.03), b) * exp(-max(b, 0.0) * 3.2); spray = max(s.x, s.y) * side * (1.0 - smoothstep(0.25, 0.45 + 0.55 * w, o.y + (n1 - 0.5) * 0.2)) * CW_SPRAY * smoothstep(0.0, 0.6, w) * (0.6 + 0.6 * n1); }
  float tail = smoothstep(0.6, 0.9, -ln.z) * (1.0 - smoothstep(0.35, max(1.25, c.top * 1.05), o.y)) * CW_REAR * smoothstep(0.0, 0.8, w) * (0.35 + 0.9 * n0);
  if (mid > 0.0 && side > 0.0) {   // rain runs down from the mirrors, the handles, the window's foot
    float run = smoothstep(0.66, 0.92, tr_noise(vec2(o.z * 47.0, o.y * 1.3) + off)) * smoothstep(0.35, 0.6, n0), mir = exp(-pow((o.z - c.foot + 0.42) / 0.035, 2.0)); tail += side * cw_band(o.y, 0.45, c.top - 0.40, 0.14) * max(run, mir * 0.9) * CW_STREAK * smoothstep(0.1, 0.7, w) * mid; }
  float grime = (1.0 - min(low, 1.0)) * (1.0 - min(spray, 1.0)) * (1.0 - min(tail, 1.0)); grime = (1.0 - grime) * (1.0 - 0.75 * bare); dust = min(dust, 0.9) * (1.0 - 0.6 * bare);
  m.alb = tr_stone(m.alb); m.alb = mix(m.alb, CW_DUST_C, dust); m.alb = mix(m.alb, mix(CW_GRIME_C, CW_DUST_C, 0.55 * cw_h(c, 5.0)), min(grime, 0.93)); m.alb = tr_unstone(m.alb);   // (laid on the squeezed tone, or white paint hides it)
  float d = 1.0 - (1.0 - dust) * (1.0 - grime); m.rough = mix(m.rough, 0.88, d); m.coat *= 1.0 - min(1.0, d * 1.5); m.metal *= 1.0 - d; m.mirror *= 1.0 - d;
  // knocks: seen from near only
  if (near <= 0.0 || w < 0.12) return;
  float hurt = near * (1.0 - bare) * (1.0 - 0.6 * c.care), px = 0.0009 * dist;
  if (side > 0.0) for (int i = 0; i < 2; i++) {   // on each side at most two scratches and two dents
    float k = 10.0 + float(i) * 6.0 + (o.x < 0.0 ? 40.0 : 0.0), y0 = mix(0.50, 0.86, cw_h(c, k)), z0 = c.foot - mix(-0.5, 2.6, cw_h(c, k + 1.0)), l = mix(0.12, 0.75, cw_h(c, k + 2.0) * cw_h(c, k + 2.0));
    if (cw_h(c, k + 3.0) < 0.08 + 0.5 * w) { float q = abs(o.y - y0 - (o.z - z0) * (cw_h(c, k + 4.0) - 0.5) * 0.12 - 0.006 * n0), t = 0.0016 + px; m.alb = mix(m.alb, vec3(0.30), (1.0 - smoothstep(t * 0.5, t * 1.5, q)) * min(1.0, 0.0022 / t) * (1.0 - smoothstep(l * 0.6, l, abs(o.z - z0))) * (0.4 + 0.6 * n2) * CW_SCRATCH * hurt * side * paint); }
    if (cw_h(c, k + 5.0) < 0.06 + 0.42 * w) { float big = i == 0 ? 0.045 : mix(0.09, 0.20, cw_h(c, k + 4.0)); vec2 q = (o.zy - vec2(z0 + 0.3, y0 - 0.06)) / vec2(big * 1.3, big); float e = dot(q, q); if (e < 9.0) bend += vec3(0.0, q.y, q.x) * exp(-e) * CW_DENT * hurt * paint * side; }
  }
  if (c.r > 0.0) {
    float fr = c.ends.z - o.z, bk = o.z - c.ends.w, e = min(fr, bk), cor = (1.0 - smoothstep(0.22, 0.42, e)) * smoothstep(0.42, 0.62, abs(o.x)) * cw_band(o.y, 0.30, 0.62, 0.05);   // a bumper's corner
    if (cor > 0.0 && cw_h(c, 60.0 + (fr < bk ? 1.0 : 0.0) + (o.x < 0.0 ? 2.0 : 0.0)) < mix(CW_SCUFF_SF, CW_SCUFF_PARIS, c.paris) * (0.5 + w)) { float s = tr_noise(vec2((abs(o.x) + e) * 7.0, o.y * 95.0) + off) * 0.6 + tr_noise(vec2((abs(o.x) + e) * 3.0, o.y * 11.0) + off) * 0.55; s = smoothstep(0.62, 0.78, s) * cor * hurt; m.alb = mix(m.alb, paint > 0.5 ? vec3(0.17) : vec3(0.13), s * 0.85); m.rough = mix(m.rough, 0.8, s); m.coat *= 1.0 - s; }
    if (age > 0.74 && paint > 0.5) { float a = min(length(o.zy - vec2(c.ends.x, c.r)), length(o.zy - vec2(c.ends.y, c.r))) - c.r, s = side * (1.0 - smoothstep(0.05, 0.16, a)) * smoothstep(0.50, 0.66, tr_noise(uv * 13.0 + off) * 0.7 + n2 * 0.4) * smoothstep(0.74, 0.88, age) * CW_RUST * hurt; m.alb = mix(m.alb, vec3(0.13, 0.045, 0.016), s); m.rough = mix(m.rough, 0.9, s); m.coat *= 1.0 - s; }
  }
  if (c.parked > 0.5 && up > 0.3 && cw_h(c, 7.0) < CW_BIRD) {   // droppings and what falls from trees
    vec2 g = o.xz / 0.34, i = floor(g), f = (fract(g) - 0.5) * 0.34; float r = mix(0.010, 0.026, tr_hash(i + off + 3.0)), q = length(f - (vec2(tr_hash(i + off), tr_hash(i.yx + off)) - 0.5) * 0.2) + (n2 - 0.5) * 0.018;
    if (tr_hash(i + off + 9.0) < 0.14) m.alb = mix(m.alb, mix(vec3(0.50, 0.50, 0.46), vec3(0.12, 0.12, 0.09), 1.0 - smoothstep(r * 0.25, r * 0.4, q)), (1.0 - smoothstep(r, r + 0.004 + px, q)) * near);
    g = o.xz / 0.045; i = floor(g); f = fract(g) - 0.5; m.alb *= 1.0 - 0.7 * near * near * step(tr_hash(i + off), 0.10) * (1.0 - smoothstep(0.05, 0.13, length(f)));
  }
}
// a wheel: the same all round it, for it turns. shiny: 1 on the rim
void cw_wheel(inout TrMat m, CwCar c, float shiny, float front) {
  float d = (0.12 + 0.88 * smoothstep(0.1, 0.9, c.wear)) * (1.0 - 0.3 * c.care), b = shiny * CW_BRAKE * d * mix(0.75, 1.15, front); m.alb = mix(m.alb, shiny > 0.5 ? vec3(0.060, 0.046, 0.036) : vec3(0.095, 0.085, 0.070), shiny > 0.5 ? min(b * 1.2, 0.9) : 0.65 * d); m.mirror *= 1.0 - min(1.0, d * 1.6 * shiny); m.metal *= 1.0 - 0.75 * d; m.rough = mix(m.rough, 0.75, d);
}
// dust on a pane, wiped by the wipers
vec3 cw_pane(vec3 col, CwCar c, vec3 o, vec3 ln, vec3 amb, float dist) {
  float w = c.wear, sill = c.top - 0.42, a = 0.02 + 0.16 * w + 0.45 * w * w; vec2 off = vec2(c.seed * 0.73, c.seed * 0.31); vec2 uv = abs(ln.x) > 0.6 ? o.zy : o.xy;
  a *= 0.45 + 0.6 * tr_noise(uv * 4.0 + off) + 1.1 * (1.0 - smoothstep(sill, sill + 0.13, o.y)) + 0.6 * smoothstep(c.top - 0.07, c.top, o.y);
  if (ln.z > 0.25 && o.z > c.foot - 1.2) { float l = (c.foot - o.z) / max(ln.y, 0.25), soft = 0.012 + 0.002 * dist; vec2 p = vec2(o.x, l); float q = min(length(p - vec2(-0.12, -0.02)), length(p - vec2(0.52, -0.02))); a = a * 1.5 * mix(0.18, 1.0, smoothstep(0.55 - soft, 0.55 + soft, q)) + 0.25 * w * a * (1.0 - smoothstep(0.0, 0.03, abs(q - 0.56))); }
  return mix(col, CW_DUST_C * amb * 1.25, min(a * CW_GLASS * 2.0, 0.6));
}
