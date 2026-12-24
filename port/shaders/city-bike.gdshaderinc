// city-bike.gdshaderinc: lacquer with fine flakes and an orange-peel skin, brushed alloy, tyres with a tread and dusty walls, ribbed grips, a stitched saddle, road dirt where a wheel throws it. Lit by traced.gdshaderinc.
// COLOR: r the material (city_bike.hpp Mat) / 255, gba its colour (display values). UV: metres along and across. One part a mesh, each on a node of its own.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float LAMP_GAIN = 1.5;
const float DIRT = 0.55;        // how dirty it is: 0 fresh from the works
const float FOOT_M = 0.0011;    // metres a pixel covers, a metre away
uniform float lift = -1.0;      // what turns: how high over the street it is taken to be, whichever way up
uniform float front = 0.0;     // first person: 1, drawn before whatever stands in the bars (a bank, a kerb, a wall)
uniform float speed = 0.0;     // what the console shows
varying vec4 vA;    // place in its part, material
varying vec4 vB;    // colour, height over the street
varying vec4 vC;    // uv, the side in its own part (x, y)
varying vec3 vP; varying vec3 vN;
void vertex() {
  vA = vec4(VERTEX, COLOR.r * 255.0); mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL; vC = vec4(UV, NORMAL.xy);
  vB = vec4(COLOR.gba, lift < 0.0 ? VERTEX.y : lift);
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
#ifndef ENGINE_SHADOW
  if (front > 0.5) POSITION.z = 0.5 * (POSITION.z + POSITION.w);      // (nearest is 1: the nearer half of the depths)
#endif
}
vec3 cb_bump(vec3 p, vec3 N, float h) { vec3 dx = dFdx(p), dy = dFdy(p), a = cross(dy, N), b = cross(N, dx); float d = dot(dx, a); vec3 g = sign(d) * (dFdx(h) * a + dFdy(h) * b), o = abs(d) * N - g; return dot(o, o) > 1e-20 ? normalize(o) : N; }
float cb_digit(vec2 q, int d, float e) {      // seven strokes, q in mm from the middle
  const int ON[10] = int[10](63, 6, 91, 79, 102, 109, 125, 7, 127, 111); int m = ON[clamp(d, 0, 9)]; float o = 0.0; vec2 a = abs(q);
  for (int i = 0; i < 7; i++) if (((m >> i) & 1) > 0) { bool flat_ = i == 0 || i == 3 || i == 6; vec2 c = flat_ ? vec2(0.0, i == 0 ? 10.0 : i == 3 ? -10.0 : 0.0) : vec2(i < 3 ? 6.5 : -6.5, i == 1 || i == 5 ? 5.0 : -5.0), h = flat_ ? vec2(5.6, 1.7) : vec2(1.7, 4.4), b = abs(q - c) - h; o = max(o, 1.0 - smoothstep(-e, e, max(b.x, b.y))); }
  return o; }
float cb_n3(vec3 p) { return (tr_noise(p.xy + p.z * 0.71) + tr_noise(p.yz + p.x * 0.63 + 17.0) + tr_noise(p.zx + p.y * 0.57 + 41.0)) / 3.0; }
void fragment() {
  float k = floor(vA.w + 0.5), foot = distance(tr_eye, vP) * FOOT_M, near = 1.0 - smoothstep(0.0012, 0.005, foot), up = max(vB.w, 0.0); vec3 ng = normalize(vN), v = normalize(tr_eye - vP), n; if (dot(ng, v) < 0.0) ng = -ng; n = ng;
  vec3 a = tr_lin(vB.rgb), p = vA.xyz, shine = vec3(0.0); float grain = cb_n3(p * 34.0), big = smoothstep(0.25, 0.75, cb_n3(p * 9.0 + 3.0)), h = 0.0;
  TrMat m = tr_mat(a, 0.5);
  if (k < 1.5) {        // lacquer: flakes under a clear coat, a little orange peel, chips where stones hit
    float fl = near * tr_hash(floor(vec2(p.x + p.y, p.z - p.x) * 1500.0)); m.alb = a * (0.93 + 0.08 * big + 0.10 * (fl - 0.5)); m.rough = 0.28 + 0.10 * big; m.metal = 0.10; m.coat = 1.0; h += (grain - 0.5) * 0.00012;
    float chip = smoothstep(0.78, 0.81, cb_n3(p * 210.0)) * big; m.alb = mix(m.alb, vec3(0.16, 0.155, 0.15), chip * 0.7); m.coat *= 1.0 - chip; }
  else if (k < 2.5) {   // the tyre: blocks in the middle, a ribbed shoulder, a reflecting line and grey dust on the wall
    float y = vC.y - 0.0503, ay = abs(y), tr = smoothstep(0.0185, 0.0165, ay), x = vC.x, g = max(smoothstep(0.0016, 0.0008, abs(fract((x + ay * 0.9) / 0.016) - 0.5) * 0.016), smoothstep(0.0013, 0.0006, abs(ay - 0.0055))) * tr * near;
    m.alb = mix(vec3(0.020), vec3(0.006), g); h -= g * 0.0011; h += (0.5 + 0.5 * sin(x * 900.0)) * 0.0002 * (1.0 - tr); m.rough = 0.88; float dust = clamp(0.25 + 0.5 * big + 0.35 * (grain - 0.5), 0.0, 1.0); m.alb = mix(m.alb, vec3(0.105, 0.098, 0.088), dust * DIRT * mix(0.75, 0.5, tr) * (1.0 - 0.7 * g));
    m.alb = mix(m.alb, vec3(0.42, 0.43, 0.42) * (0.7 + 0.3 * grain), 0.8 * smoothstep(0.0022, 0.0016, abs(ay - 0.0300))); up = 0.4; }
  else if (k < 3.5) { float br = tr_noise(vec2(vC.x * 60.0, vC.y * 2600.0)); m.alb = a * (0.88 + 0.2 * br * near + 0.06 * big); m.rough = 0.34 + 0.16 * br * near + 0.1 * big; m.metal = 0.85; m.mirror = 0.12; }
  else if (k < 4.5) { m.alb = a * (0.94 + 0.08 * grain); m.rough = 0.16 + 0.12 * big; m.metal = 1.0; m.mirror = 0.55; }
  else if (k < 5.5) { float rib = sin(vC.x * 6.2831853 / 0.0048), dia = sin((vC.x * 0.6 + vC.y) * 6.2831853 / 0.0064) * sin((vC.x * 0.6 - vC.y) * 6.2831853 / 0.0064); h += max(dia, 0.0) * 0.0005 + rib * 0.0001; m.alb = a * (0.9 + 0.25 * grain); m.rough = 0.72; }
  else if (k < 6.5) {   // the saddle: grained skin, a seam round the edge, the middle worn smooth
    float ax = abs(p.x), t = clamp((-0.098 - p.z) / 0.272, 0.0, 1.0), w = 0.021 + 0.073 * smoothstep(0.28, 0.86, t), e = abs(ax - w * 0.80), top = step(0.4, vC.w), gr = cb_n3(p * 420.0), th = smoothstep(0.0010, 0.0005, e) * top * step(0.35, fract(p.z / 0.0052)); h += (gr - 0.5) * 0.00035 - smoothstep(0.003, 0.0, e) * 0.0009 * top;
    m.alb = mix(a * (0.85 + 0.35 * gr * near) * (1.0 + 0.4 * big * top), vec3(0.20, 0.19, 0.17), th * near); m.rough = mix(0.62, 0.40, top * smoothstep(0.75, 0.2, ax / w)); m.coat = 0.12; }
  else if (k < 7.5) { h += (cb_n3(p * 700.0) - 0.5) * 0.00018 * (1.0 - smoothstep(0.0002, 0.0006, foot)); m.alb = a * (0.92 + 0.2 * grain); m.rough = 0.58; }
  else if (k < 8.5) { m.alb = a * (0.95 + 0.06 * grain) * (1.0 - 0.35 * smoothstep(0.66, 0.74, cb_n3(p * 60.0 + 9.0))); m.rough = 0.35; m.coat = 0.9; }
  else if (k < 9.5) { vec2 q = abs(fract(vC.xy * 260.0) - 0.5); m.alb = a * (0.7 + 0.8 * max(q.x, q.y)); m.rough = 0.12; m.coat = 1.0; }
  else if (k < 10.5) { m.alb = vec3(0.62); m.rough = 0.08; m.coat = 1.0; m.metal = 0.3; m.mirror = 0.4; shine = vec3(1.0, 0.95, 0.84) * mix(0.35, 1.8, tr_night); }
  else if (k < 11.5) { vec2 q = abs(fract(vC.xy * 210.0) - 0.5); m.alb = vec3(0.34, 0.012, 0.012) * (0.7 + 0.8 * max(q.x, q.y)); m.rough = 0.12; m.coat = 1.0; shine = vec3(1.0, 0.03, 0.02) * mix(0.15, 1.1, tr_night); }
  else if (k < 13.5) { m.alb = a * (0.9 + 0.2 * grain); m.rough = 0.36 + 0.15 * big; m.metal = 0.35; m.coat = 0.35; }
  else if (k < 14.5) {   // the console's little screen: the ride's minutes, dim figures
    vec2 s = vec2(p.x, vC.x) * 1000.0; int n_ = int(clamp(speed, 0.0, 99.0) + 0.5); float e = max(0.25, foot * 600.0), dig = cb_digit(s - vec2(n_ > 9 ? 10.5 : 0.0, 0.0), n_ % 10, e); if (n_ > 9) dig = max(dig, cb_digit(s + vec2(10.5, 0.0), n_ / 10, e));
    m.alb = vec3(0.010, 0.016, 0.014); m.rough = 0.08; m.coat = 1.0; shine = vec3(0.55, 0.95, 0.80) * dig * mix(1.3, 0.45, tr_night); }
  else if (k > 15.5 && k < 16.5) {   // the rider's hands (geo/fpv_arms.hpp): the colour holds the joints and the shade between the fingers
    float fine = 1.0 - smoothstep(0.0006, 0.0016, foot), blot = cb_n3(p * 70.0); m.alb = a * mix(vec3(1.0), vec3(1.05, 0.90, 0.88), blot) * (0.95 + 0.10 * cb_n3(p * 240.0) * fine); m.rough = 0.52 + 0.10 * blot; m.f0 = 0.028; h += (cb_n3(p * 260.0) - 0.5) * 0.00022 * fine;
    shine = a * vec3(0.30, 0.07, 0.03) * tr_sun * (1.0 - abs(dot(ng, tr_sunDir))) * 0.25 / max(tr_unexpose * LAMP_GAIN, 1e-4); }      // (light that went under the skin)
  else if (k > 16.5 && k < 17.5) {   // his sleeves: soft folds; no weave, which at this distance is as fine as the pixels
    float f1 = cb_n3(p * vec3(26.0, 26.0, 48.0)), f2 = cb_n3(p * vec3(60.0, 60.0, 90.0) + 7.0); f1 = 1.0 - abs(2.0 * f1 - 1.0); h += f1 * f1 * 0.0040 + f2 * 0.0010; m.alb = a * (0.80 + 0.16 * f1 + 0.10 * f2); m.rough = 0.92; }
  else { m.alb = vec3(0.006); m.rough = 0.9; }
  // the street on it: a film of dust below, splashes thrown up behind the wheels
  if (k < 1.5 || (k > 2.5 && k < 8.5) || (k > 11.5 && k < 13.5)) { float low = smoothstep(0.78, 0.12, up), sp = smoothstep(0.64, 0.74, cb_n3(p * 290.0 + 5.0)) * smoothstep(0.85, 0.3, up), d = clamp((low * (0.12 + 0.5 * big) + sp * 0.4 + 0.06 * big) * DIRT, 0.0, 0.7); m.alb = mix(m.alb, vec3(0.12, 0.108, 0.09), d); m.rough = mix(m.rough, 0.85, d); m.metal *= 1.0 - d; m.mirror *= 1.0 - d; m.coat *= 1.0 - d; }
  if (near > 0.0) n = cb_bump(vP, ng, h * near);
  m.ao = mix(0.55, 1.0, smoothstep(0.0, 0.55, up)) * mix(0.75, 1.0, smoothstep(-0.7, 0.3, ng.y));
  vec3 lp = vP + (ng + tr_sunDir) * 0.012 * front;      // (so near, the shadow picture's own steps would show as rows of dots)
  ALBEDO = tr_air(tr_lit(m, lp, ng, n, v) + shine * tr_unexpose * LAMP_GAIN, vP);
}
