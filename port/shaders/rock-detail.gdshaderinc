// rock-detail.gdshaderinc -- (port, G9) what the low rock shapes leave out, for rock-material and surface 12 of the cartoon materials.
// Broken faces: the stone is cut into uneven lumps (nearest of 8 to 27 jittered points in a warped, leaning space), each lump's face tilted its own way;
// no lines on levels, no even spacing: those read as masonry (rounds 2 and 3). NOTE no semicolons in comments here.
#define RK_LUMP vec3(2.1, 0.7, 1.5)
#define RK_TILT 0.55
#define RK_FINE 0.3
#define RK_ROUND 0.5
#define RK_FACET 0.12
#define RK_GRAIN 0.022
vec3 rk_h3(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return fract((p.xxy + p.yxx) * p.zyx); }
float rk_n3(vec3 p) {
  vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
  vec4 a = vec4(rk_h3(i).x, rk_h3(i + vec3(1.0, 0.0, 0.0)).x, rk_h3(i + vec3(0.0, 1.0, 0.0)).x, rk_h3(i + vec3(1.0, 1.0, 0.0)).x);
  vec4 b = vec4(rk_h3(i + vec3(0.0, 0.0, 1.0)).x, rk_h3(i + vec3(1.0, 0.0, 1.0)).x, rk_h3(i + vec3(0.0, 1.0, 1.0)).x, rk_h3(i + vec3(1.0)).x);
  vec4 c = mix(a, b, f.z); return mix(mix(c.x, c.y, f.x), mix(c.z, c.w, f.x), f.y);
}
// the lump p lies in: xyz its own three numbers, w how near its edge (0 on it)
vec4 rk_lump(vec3 p) {
  vec3 i = floor(p - 0.5), id = vec3(0.0); float d1 = 9.0, d2 = 9.0;
  for (int k = 0; k < 8; k++) { vec3 c = i + vec3(float(k & 1), float((k >> 1) & 1), float(k >> 2)), r = rk_h3(c), d = c + 0.15 + 0.7 * r - p; float l = dot(d, d); if (l < d1) { d2 = d1; d1 = l; id = c; } else if (l < d2) d2 = l; }
  return vec4(rk_h3(id + 71.0), sqrt(d2) - sqrt(d1));
}
// p world metres, n the smooth normal, near 1 close by to 0 far, grain a photograph's brightness. bend: add to the normal. Gives x a tone, y how much moss
vec2 rk_detail(vec3 p, vec3 n, float near, float grain, out vec3 bend) {
  bend = vec3(0.0); float big = rk_n3(p * 0.45), tone = 0.86 + 0.28 * big;
  float moss = 0.0;   // (tops in the sun stay bare: rk_skin lays the moss)
  float px = 1.5 * length(fwidth(p)); vec3 sx = dFdx(p), sy = dFdy(p); float hx = dFdx(grain) * RK_GRAIN, hy = dFdy(grain) * RK_GRAIN;
  if (near > 0.01) {
    vec3 w = p + (vec3(rk_n3(p * 0.7 + 3.0), big, rk_n3(p * 0.7 + 31.0)) - 0.5) * 1.5; w.y += w.x * 0.38 + w.z * 0.22;   // the beds lean and bend
    vec4 a = rk_lump(w / RK_LUMP), b = rk_lump((w.zxy + a.xyz * 5.0) / (RK_LUMP.zxy * 0.36));
    vec3 e1 = vec3(0.35, 0.0, 0.0); float s0 = rk_n3(p * 1.1);   // worn smooth: swellings a metre across bend the light, no edges in them
    bend = -RK_ROUND * near * (vec3(rk_n3(p * 1.1 + e1), rk_n3(p * 1.1 + e1.yxy), rk_n3(p * 1.1 + e1.yyx)) - s0) / 0.35;
    float some = smoothstep(0.52, 0.74, rk_n3(p * 1.3 + 50.0));   // a crack opens here and there only: closed outlines all round read as dry stone or a giraffe (round 1 of the third job)
    float ca = 1.0 - smoothstep(0.0, 0.05 + 0.05 * a.x + px, a.w), cb = 1.0 - smoothstep(0.0, 0.10 + px * 2.5, b.w);
    bend += ((a.xyz - 0.5) * RK_TILT + (b.xyz - 0.5) * RK_FINE * (0.4 + 0.6 * some)) * near;
    vec3 r1 = cross(sy, n), r2 = cross(n, sx); float det = dot(sx, r1);   // the photograph's grain as relief
    vec3 g = sign(det) * (hx * r1 + hy * r2) / max(abs(det), 1e-9); g *= min(1.0, 0.5 / max(length(g), 1e-5)); bend -= g * near;
    bend -= n * dot(bend, n);
    tone *= mix(1.0, (0.9 + 0.2 * a.y) * (0.95 + 0.1 * b.y) * (1.0 - 0.36 * ca * some) * (1.0 - 0.05 * cb), near);
    moss = 0.6 * ca * some * smoothstep(0.1, 0.5, n.y) * near;
  }
  return vec2(tone, moss);
}
// what lies on the stone: beds a little lighter and darker, faint lichen, moss only where the sun does not reach, in cracks and hollows. One main colour a place: rock's own, all else is a tint of it, with wide soft borders.
// rock: its lit colour, rd: rk_detail's answer
#define RK_BEDS 0.26
#define RK_WARM 0.3
#define RK_LICHEN 0.24
#define RK_MOSS 0.5
#define RK_SOIL 0.35
vec3 rk_skin(vec3 rock, vec3 p, vec3 n, float near, float grain, vec2 rd) {
  if (tr_lean) return rock * rd.x * (1.0 + RK_BEDS * (rk_n3(vec3(p.y * 1.9 + p.x * 0.7 + p.z * 0.4, p.xz * 0.3)) - 0.5));   // LOW: the beds only, no more looks than before
  float bed = p.y * 1.9 + p.x * 0.7 + p.z * 0.4 + 2.2 * rk_n3(p * 0.35 + 5.0), layer = rk_n3(vec3(bed, bed * 0.31, 7.0)), wide = rk_n3(p * 0.8 + 21.0), fine = near > 0.01 ? mix(0.5, rk_n3(p * 5.0 + 13.0), near) : 0.5;
  vec3 c = rock * rd.x * (1.0 + RK_BEDS * (layer - 0.5) * (0.6 + 0.4 * near));
  c *= mix(vec3(1.0), vec3(1.10, 0.99, 0.84), smoothstep(0.35, 0.85, layer * 0.5 + wide * 0.5) * RK_WARM);
  float mean = dot(c, vec3(0.333)), ragged = wide * 0.5 + fine * 0.3 + clamp(grain, 0.0, 1.0) * 0.4;
  c = mix(c, mean * mix(vec3(1.22, 1.24, 1.14), vec3(1.26, 1.12, 0.78), smoothstep(0.4, 0.75, layer)), smoothstep(0.55, 0.85, wide * 0.4 + fine * 0.6) * RK_LICHEN * near);
  float shade = smoothstep(0.0, 0.9, -n.z) * smoothstep(-0.4, 0.4, n.y), damp = clamp(0.7 * shade + rd.y, 0.0, 1.0);
  c = mix(c, mean * vec3(0.80, 0.93, 0.52), damp * smoothstep(0.3, 0.8, ragged) * RK_MOSS);
  return mix(c, mean * vec3(0.98, 0.82, 0.62), smoothstep(0.86, 1.0, n.y) * smoothstep(0.4, 0.8, 1.1 - ragged) * RK_SOIL);
}
