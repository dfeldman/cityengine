// quay.gdshaderinc -- quay walls, retaining walls, their parapets and copings (cartoon-material-static.gdshaderinc). Port only: they were one flat colour.
// The builder says what a face is in uv.x and how high it stands over the wall's foot in uv.y (geo/quays.hpp boxAt, geo/city_retaining.hpp):
//   200 a wall that stands on dry ground, 260 one whose foot is in the water, 320 dressed stone (parapet, coping, string course), 380 cast concrete.
#define QW_BLOCK vec2(1.30, 0.58)
#define QW_JOINT 0.016
#define QW_DRAIN 11.0       // m from drain to drain, and from ring to ring
#define QW_ALGAE 0.75       // m of green over the water, then the tide line
void qwLook(vec3 c, vec3 p, vec3 n, vec2 uv, vec3 gx, vec3 gy, inout TrMat m, inout vec3 nb) {
  vec3 alb = tr_lin(c), T, B; tr_face(n, T, B); float rough = 0.9, h = uv.y, big = tr_noise(p.xz * 0.21 + p.y * 0.3), mid = tr_noise(p.xz * 1.3 + vec2(p.y * 1.1, 5.0)), px = max(length(gx), length(gy));
  bool dressed = uv.x > 300.0 && uv.x < 350.0, cast_ = uv.x > 350.0, wet = uv.x > 230.0 && uv.x < 300.0;
  vec2 q = vec2(dot(p, T), dot(p, B)), qx = vec2(dot(gx, T), dot(gx, B)), qy = vec2(dot(gy, T), dot(gy, B));
  if (n.y > 0.6) { tr_lay(M_LIME_WORN, 0.0, 0.9, 0.6, 0.0, 0.3, p, gx, gy, n, alb, nb, rough); m.alb = alb * (0.72 + 0.3 * big) * mix(vec3(1.0), vec3(0.78, 0.84, 0.70), 0.6 * smoothstep(0.5, 0.8, mid)); m.rough = rough; return; }   // tops: grey with lichen
  if (dressed) { tr_lay(M_LIME, 0.0, 0.9, 0.7, 0.0, 0.4, p, gx, gy, n, alb, nb, rough); float cell = floor(q.x / 1.6); alb *= (0.84 + 0.24 * tr_hash(vec2(cell, 3.0))) * (1.0 - 0.6 * tr_line((0.5 - abs(fract(q.x / 1.6) - 0.5)) * 1.6, 0.014, max(abs(qx.x) + abs(qy.x), 1e-4)));
    alb *= 1.0 - 0.34 * smoothstep(0.45, 0.8, tr_noise(vec2(q.x * 2.3, p.y * 0.5)) * 0.7 + mid * 0.35); m.alb = alb * (0.86 + 0.24 * big); m.rough = rough; return; }
  if (cast_) { tr_lay(M_CONC_FORM, 0.0, 1.0, 0.9, 0.0, 0.2, p, gx, gy, n, alb, nb, rough); alb *= 1.0 - 0.3 * tr_line((0.5 - abs(fract(q.x / 2.5) - 0.5)) * 2.5, 0.014, max(abs(qx.x) + abs(qy.x), 1e-4)); }
  else { TrGround g = tr_blocks(M_LIME_WORN, QW_BLOCK, 1, QW_JOINT, q, qx, qy, 0.35); tr_onto(g, 1.0, 1.25, T, B, alb, nb, rough); alb *= 0.90; }
  float s1 = tr_noise(vec2(q.x * 1.9, p.y * 0.09)), s2 = tr_noise(vec2(q.x * 6.0 + 3.0, p.y * 0.2)); alb *= 1.0 - 0.42 * smoothstep(0.42, 0.78, s1 * 0.6 + s2 * 0.45);   // what runs down from the coping
  alb = mix(alb, vec3(0.42, 0.40, 0.36), 0.28 * smoothstep(0.68, 0.86, tr_noise(vec2(q.x * 3.6 + 40.0, p.y * 0.16))));
  float cell = floor(q.x / QW_DRAIN), at = (cell + 0.25 + 0.5 * tr_hash(vec2(cell, 1.0))) * QW_DRAIN, dx = q.x - at, hd = 1.7 + 1.1 * tr_hash(vec2(cell, 2.0)), dn = hd - h;   // a drain: a hole, its dark streak with a rim of lime
  if (dn > -0.4) { float w = 0.10 + 0.16 * smoothstep(0.0, 1.6, dn) + 0.05 * (mid - 0.5), run = dn > 0.0 ? 1.0 : 0.0; alb *= 1.0 - 0.62 * run * smoothstep(w, w * 0.4, abs(dx)); alb = mix(alb, vec3(0.44, 0.42, 0.38), 0.35 * run * smoothstep(0.05, 0.0, abs(abs(dx) - w))); float r = length(vec2(dx, dn)); alb = mix(alb, vec3(0.015), smoothstep(0.075 + px, 0.075, r)); alb *= 1.0 - 0.35 * smoothstep(0.03 + px, 0.03, abs(r - 0.10)); }
  if (wet) {   // green and black where the river comes and goes, a pale line where it stood, a mooring ring over it
    float e = h + 0.35 * (tr_noise(vec2(q.x * 0.7, 2.0)) - 0.5) + 0.25 * (mid - 0.5), a = 1.0 - smoothstep(QW_ALGAE, QW_ALGAE + 0.45, e); vec3 al = mix(vec3(0.030, 0.034, 0.018), vec3(0.060, 0.082, 0.028), smoothstep(0.3, 0.7, tr_noise(p.xz * 3.1 + p.y * 2.7))); alb = mix(alb, al * (0.7 + 0.6 * big), 0.88 * a); rough = mix(rough, 0.35, a);
    alb = mix(alb, vec3(0.46, 0.44, 0.38), 0.35 * smoothstep(0.10, 0.0, abs(e - QW_ALGAE - 0.62))); alb *= mix(0.72, 1.0, smoothstep(QW_ALGAE, QW_ALGAE + 1.3, e));
    float rx = q.x - (cell + 0.86) * QW_DRAIN, ry = h - 1.75, r = length(vec2(rx, ry)); alb = mix(alb, vec3(0.15, 0.06, 0.028), 0.6 * smoothstep(0.09, 0.02, abs(rx)) * smoothstep(-1.1, -0.1, ry) * (ry < 0.0 ? 1.0 : 0.0)); float ring = max(smoothstep(0.022 + px, 0.022, abs(r - 0.17)), smoothstep(0.05 + px, 0.05, length(vec2(rx, ry - 0.19)))); alb = mix(alb, vec3(0.045, 0.034, 0.028), ring); rough = mix(rough, 0.5, ring); nb = normalize(nb + T * ring * clamp(rx * 4.0, -0.6, 0.6) + B * ring * clamp(ry * 4.0, -0.6, 0.6)); }
  else { alb *= mix(vec3(0.50, 0.53, 0.44), vec3(1.0), smoothstep(0.0, 0.9, h + 0.6 * (mid - 0.5))); }
  m.alb = alb * (0.84 + 0.3 * big); m.rough = rough;
}
