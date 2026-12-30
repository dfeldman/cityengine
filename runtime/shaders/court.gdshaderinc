// court.gdshaderinc — the ground nobody mapped, where houses stand close (the base ground's grass, road-material GRASS_GROUND): yards and the strips at house feet. Which city: COURTS 1 Paris, 2 San Francisco
// (godot/src/ground_port.h). Read from the traced height grid: the coarse layer (4 m, two km round), so it changes nowhere with distance. Included after lawn.gdshaderinc.
const float CT_LOW = 2.2;                       // what stands this far over the ground is a house, m
const float CT_R0 = 5.5, CT_R1 = 13.0;          // the two rings looked at, m
const float CT_FROM = 0.16, CT_FULL = 0.26;     // share of the rings that is house: from here the grass goes, here it is gone
const float CT_GREEN = 0.42;                    // San Francisco: share of a yard that stays green
const float CT_GRAVEL = 0.22, CT_ASPHALT = 0.24;// Paris: share of the courts that are gravel, asphalt (the rest: worn setts)
const float CT_DRAIN = 11.0, CT_MOSS = 0.55;    // a drain every so many metres; moss at the wall foot

float ct_house(vec2 xz, float g, int l) { ivec2 c = ivec2(floor(xz / tr_cell(l))); return tr_in(l, c) ? step(g + CT_LOW, tr_y(texelFetch(tr_H, ivec3(c & 1023, l), 0).y)) : 0.0; }
// how much of a yard a place is, 0..1; street: a pavement or carriageway is near
float ct_yard(vec3 p, out float street) {
  street = 0.0; if (!tr_on) return 0.0; float a = 0.0, j = (tr_noise(p.xz * 0.8) - 0.5) * 2.0;
  for (int i = 0; i < 8; i++) { float w = (float(i) + 0.5) * 0.7853982; vec2 d = vec2(cos(w), sin(w)); a += tr_occ(p.xz + d * (CT_R0 + j), 1, p.y + CT_LOW) * 0.075 + tr_occ(p.xz + d.yx * (CT_R1 + j), 1, p.y + CT_LOW) * 0.05;
    ivec2 c = ivec2(floor((p.xz + d * 4.0) / 0.5)); if (tr_in(0, c)) { uint k = texelFetch(tr_V, ivec3(c & 1023, 0), 0).z & 15u; if (k == 1u || k == 2u) street += 0.25; } }
  street = min(street, 1.0); return smoothstep(CT_FROM, CT_FULL, a + (tr_noise(p.xz * 2.3 + 5.0) - 0.5) * 0.05);
}
// the yard's ground instead of the lawn's, by `yard`
void ct_look(float yard, float street, vec3 p, vec3 n, vec3 gx, vec3 gy, inout TrMat m, inout vec3 nb, inout vec3 through) {
  float px = max(length(gx), length(gy)), which = tr_noise(p.xz / 34.0 + 3.7), broad = tr_noise(p.xz * 0.23), fine = tr_noise(p.xz * 1.9 + 7.0); vec3 alb, N = n; float rough = 0.85, keep = 0.0;
  float wall = 0.0; { ivec2 c = ivec2(floor(p.xz / 0.5)); if (tr_in(0, c)) for (int i = 0; i < 4; i++) wall = max(wall, tr_occ(p.xz + vec2(float(i & 1) * 2.0 - 1.0, float(i >> 1) * 2.0 - 1.0) * 0.22, 0, p.y + CT_LOW)); }
#if COURTS == 1
  if (which < CT_GRAVEL + 0.12) { alb = vec3(0.300, 0.262, 0.190); vec2 u = p.xz / 0.8; vec3 c = textureGrad(tr_matC, vec3(u, 9.0), gx.xz / 0.8, gy.xz / 0.8).rgb; alb *= dot(c * c, vec3(0.333)) / 0.330; vec2 r = textureGrad(tr_matN, vec3(u, 9.0), gx.xz / 0.8, gy.xz / 0.8).xy - 0.5; N = normalize(n + vec3(r.x, 0.0, r.y)); }
  else if (which > 1.0 - CT_ASPHALT) { alb = vec3(0.085, 0.084, 0.082); tr_scan(5, 2.6, 0.6, 0.6, p, gx, gy, n, alb, N, rough); alb *= 1.0 + 0.25 * step(0.66, tr_noise(p.xz * 0.4 + 31.0)); }
  else {   // setts: rows of worn stones, joints with earth and moss in them
    vec2 q = LW_R1 * p.xz / vec2(0.17, 0.125); float row = floor(q.y); q.x += 0.5 * mod(row, 2.0); vec2 c = floor(q), f = fract(q) - 0.5; vec4 r = lw_h4(vec3(c, 2.0)); float sharp = 1.0 - smoothstep(0.03, 0.09, px), e = max(abs(f.x) * 1.0, abs(f.y)) + 0.05 * (r.z - 0.5), joint = smoothstep(0.39, 0.47, e);
    alb = mix(vec3(0.175, 0.165, 0.150), vec3(0.235, 0.215, 0.185), broad) * (1.0 + (r.x - 0.5) * 0.55 * sharp); alb = mix(alb, mix(vec3(0.060, 0.052, 0.040), vec3(0.045, 0.070, 0.022), smoothstep(0.45, 0.7, fine)), mix(0.22, joint, sharp) * 0.85); vec2 lie = f * abs(f) * 1.1 * sharp + (r.yw - 0.5) * 0.10 * sharp; N = normalize(n + vec3(transpose(LW_R1) * lie, 0.0).xzy); rough = 0.75;
  }
#else
  float sort = tr_noise(p.xz / 7.5 + 13.0) * 0.7 + which * 0.3; keep = (1.0 - street) * smoothstep(0.03, -0.03, sort - CT_GREEN - 0.08);   // the front strip is concrete, the yard behind green in part
  if (street > 0.5 || sort > 0.62) { alb = vec3(0.330, 0.320, 0.300); tr_scan(6, 2.4, 0.6, 0.5, p, gx, gy, n, alb, N, rough); vec2 f = abs(fract(p.xz / 1.5) - 0.5); alb *= 1.0 - 0.45 * smoothstep(0.012 + px, 0.0, 0.5 - max(f.x, f.y)) * (1.0 - smoothstep(0.02, 0.08, px)); }
  else if (sort > 0.56) { float b = p.x / 0.14, i = floor(b), f = abs(fract(b) - 0.5), s = 1.0 - smoothstep(0.03, 0.08, px); alb = vec3(0.215, 0.140, 0.085) * (1.0 + (tr_hash(vec2(i, 3.0)) - 0.5) * 0.5 * s) * (0.85 + 0.3 * tr_noise(vec2(p.x * 60.0, p.z * 2.0))); alb *= 1.0 - 0.8 * smoothstep(0.44, 0.49, f) * s; }
  else { alb = vec3(0.150, 0.112, 0.075) * (0.75 + 0.5 * fine); vec3 c = textureGrad(tr_matC, vec3(p.xz / 1.3, 9.0), gx.xz / 1.3, gy.xz / 1.3).rgb; alb *= mix(1.0, dot(c * c, vec3(0.333)) / 0.330, 0.6); }
#endif
  wall *= 1.0 - tr_occ(p.xz, 0, p.y + CT_LOW);   // (the foot of a wall, not what lies under a house)
  alb *= 0.82 + 0.36 * broad; alb = mix(alb, vec3(0.040, 0.062, 0.020), CT_MOSS * wall * smoothstep(0.40, 0.70, 0.35 * fine + 0.65 * tr_noise(p.xz * 9.0))); float foot = 1.0 - 0.35 * wall; alb *= foot;
  vec2 d = p.xz / CT_DRAIN, dc = floor(d), at = (dc + 0.3 + 0.4 * vec2(tr_hash(dc), tr_hash(dc + 17.0))) * CT_DRAIN, q = abs(p.xz - at); if (keep < 0.5 && max(q.x, q.y) < 0.20) { bool rim = max(q.x, q.y) > 0.17; alb = rim ? vec3(0.09) : vec3(0.05) * mix(step(0.5, fract(q.x / 0.036)), 0.5, smoothstep(0.006, 0.02, px)); rough = 0.55; }   // an iron drain
  float k = yard * (1.0 - keep); k = smoothstep(0.35, 0.65, k + (fine - 0.5) * 0.35); m.alb = mix(m.alb, alb, k); m.ao = mix(m.ao, 1.0, k); m.rough = mix(m.rough, clamp(rough, 0.3, 1.0), k); nb = normalize(mix(nb, N, k)); through *= 1.0 - k;
}
