// people-traced.gdshaderinc: skin that lets red light through, cloth with folds, a weave and a soft edge, hair that shines along the strand, wet eyes. The materials are those of local/research/teststreet/src/street.glsl fs_man.
// One row of `pose` a person (written each frame by cast_port.cpp): 21 bones x 3 texels (rows of a 3x4 matrix), then 5 garment colours, hair, skin, then the fingers (bones 21..24, geo/cast_riding.hpp).
// Vertex: COLOR = weight 0, weight 1, open sky (ao), zones (oily: low 4 bits, flushed: high 4) · UV2 = (kind + 64 layer, bone0 + 32 bone1 + 1024 bone2) · INSTANCE_CUSTOM = (row, seed, 1 = a shop dummy, 0; > 0 a helmet: no hair above this height; < 0 first person: the arms alone)
#define TRACED_DONE 1
uniform sampler2D pose : filter_nearest, repeat_disable;
uniform sampler2DArray folk : filter_linear_mipmap_anisotropic, repeat_enable;
const int P_SKIN = 29, P_CLOTH = 30, P_HAIR = 31, P_EYE = 32, P_DYE = 33, P_BAG = 39, P_COLOURS = 63;
const float FOLD = 0.010, WEAVE = 0.00022, HAIR_CUT = 0.42, HAIR_CUT_FAR = 0.30;            // how deep a garment's drawn folds and its weave stand, metres
const float SKIN_SAT = 0.84, SKIN_F0 = 0.028, FOLDS = 0.07, PORES = 0.75, PORE_N = 520.0;      // colour kept; mirror strength; depth of fine folds and pores (as slopes); pores per metre
const float FOOT_M = 0.0011;        // metres a pixel covers, a metre away (about right for 60 degrees and 1000 lines: what the near detail fades by)
const float FACE_DARK = 0.86, SKIN_LIT = 0.86, CLOTH_MOST = 0.58, CLOTH_SAT = 0.86;      // the last two: no cloth throws back more light than white linen does, nor is any as pure a colour as a lamp's       // how far eyes, brows and mouth are deepened where a pixel is wider than they are: their colour is then mixed with the skin round them, and a face from across the street went blank
const vec3 BAGS[5] = vec3[5](vec3(0.02, 0.07, 0.24), vec3(0.42, 0.04, 0.05), vec3(0.03, 0.22, 0.16), vec3(0.07, 0.07, 0.09), vec3(0.40, 0.10, 0.26));      // school bags
const float CREASE = 0.0022, BEND_0 = 0.04, BEND_1 = 0.20;      // depth of the folds at a bent joint (m), and from which bend to which they come (a third of 1 - cos of the angle: 28 and 66 degrees); no others are made up: a garment's own folds are in its shape
const vec3 GLOVE = vec3(0.105, 0.058, 0.030);      // brown leather
const vec3 DUMMY = vec3(0.78, 0.77, 0.75);

varying flat vec4 vTint;    // rgb the colour of its garment, hair or skin; a: the kind
varying flat vec3 vLay;     // layer, dummy, helmet or first person
varying float vArm;         // how much of it is arm
varying vec4 vRest;         // where it is on the body at rest, oil
varying vec2 vMore;         // flush, ao
varying float vBend;        // how far the joint here is turned: what the mean of its bones' matrices lost in length; 0 where all turn alike
varying float vFace;        // -1: a glove. Else how much of an eye, a brow or the mouth this spot is (dress-bake.cpp puts it where the head's openness was)

void vertex() {
  int row = int(INSTANCE_CUSTOM.x + 0.5), b = int(UV2.y + 0.5), k = int(UV2.x + 0.5); vec4 w = vec4(COLOR.x, COLOR.y, max(0.0, 1.0 - COLOR.x - COLOR.y), 0.0); int kind = k & 63;
  ivec3 j = ivec3(b & 31, (b >> 5) & 31, (b >> 10) & 31), jj = j; j = j * 3 + ivec3(j.x > 20 ? 7 : 0, j.y > 20 ? 7 : 0, j.z > 20 ? 7 : 0); vec4 r0 = vec4(0.0), r1 = vec4(0.0), r2 = vec4(0.0); float whole = 0.0;
  for (int i = 0; i < 3; i++) { vec4 a = texelFetch(pose, ivec2(j[i], row), 0), c = texelFetch(pose, ivec2(j[i] + 1, row), 0), d = texelFetch(pose, ivec2(j[i] + 2, row), 0); r0 += a * w[i]; r1 += c * w[i]; r2 += d * w[i]; whole += w[i] * (dot(a.xyz, a.xyz) + dot(c.xyz, c.xyz) + dot(d.xyz, d.xyz)); }
  float z = floor(COLOR.w * 255.0 + 0.5); vRest = vec4(VERTEX, mod(z, 16.0) / 15.0); vMore = vec2(floor(z / 16.0) / 15.0, COLOR.z); vFace = 0.0; if (kind == P_SKIN) { float hd = 0.0; for (int i = 0; i < 3; i++) if (((b >> (5 * i)) & 31) == 4) hd += w[i]; if (hd > 0.5) { vFace = clamp((1.0 - COLOR.z) * 2.0, 0.0, 1.0); vMore.y = 1.0; } }
  vec3 tint = vec3(1.0); if (kind == P_BAG) tint = BAGS[int(INSTANCE_CUSTOM.y * 4.99)]; else if (kind >= P_DYE) tint = texelFetch(pose, ivec2(P_COLOURS + kind - P_DYE, row), 0).rgb; else if (kind == P_HAIR) tint = texelFetch(pose, ivec2(P_COLOURS + 5, row), 0).rgb; else if (kind == P_SKIN) tint = texelFetch(pose, ivec2(P_COLOURS + 6, row), 0).rgb;
  vTint = vec4(tint, float(kind)); vLay = vec3(float(k >> 6), INSTANCE_CUSTOM.zw); if (kind == P_SKIN && texelFetch(pose, ivec2(P_COLOURS + 6, row), 0).a < 0.5) vLay.y += 0.25;      // (a quarter: a child's skin)
  vBend = 1.0 - (dot(r0.xyz, r0.xyz) + dot(r1.xyz, r1.xyz) + dot(r2.xyz, r2.xyz)) / max(whole, 1e-6); if (kind == P_SKIN && texelFetch(pose, ivec2(P_COLOURS + 6, row), 0).a > 1.5) { float hd = 0.0; for (int i = 0; i < 3; i++) if (jj[i] == 8 || jj[i] == 12 || jj[i] > 20) hd += w[i]; if (hd > 0.0) vFace = -hd; }
  vArm = 0.0; for (int i = 0; i < 3; i++) if (jj[i] == 6 || jj[i] == 7 || jj[i] == 8 || (jj[i] > 9 && jj[i] < 13) || jj[i] > 20) vArm += w[i];
  vec4 p = vec4(VERTEX, 1.0), n = vec4(NORMAL, 0.0); VERTEX = vec3(dot(r0, p), dot(r1, p), dot(r2, p)); NORMAL = normalize(vec3(dot(r0, n), dot(r1, n), dot(r2, n)));
}

float p_h31(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
vec3 p_h33(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return fract((p.xxy + p.yxx) * p.zyx); }
float p_noise(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); return mix(mix(mix(p_h31(i), p_h31(i + vec3(1.0, 0.0, 0.0)), f.x), mix(p_h31(i + vec3(0.0, 1.0, 0.0)), p_h31(i + vec3(1.0, 1.0, 0.0)), f.x), f.y), mix(mix(p_h31(i + vec3(0.0, 0.0, 1.0)), p_h31(i + vec3(1.0, 0.0, 1.0)), f.x), mix(p_h31(i + vec3(0.0, 1.0, 1.0)), p_h31(i + vec3(1.0, 1.0, 1.0)), f.x), f.y), f.z); }
vec4 p_pores(vec3 p) { vec3 i = floor(p - 0.5), best = vec3(1.0); float d = 9.0; for (int k = 0; k < 8; k++) { vec3 c = i + vec3(float(k & 1), float((k >> 1) & 1), float(k >> 2)), v = c + 0.2 + 0.6 * p_h33(c) - p; float l = dot(v, v); if (l < d) { d = l; best = v; } } d = sqrt(d); return vec4(-best / max(d, 1e-4), d); }      // the way out of the nearest pore, and how far it is
float p_ggx(float nh, float nl, float nv, float r) { float a = r * r, a2 = a * a, d = nh * nh * (a2 - 1.0) + 1.0, k = a * 0.5; return a2 / (d * d) * 0.25 / ((nl * (1.0 - k) + k) * (nv * (1.0 - k) + k)); }      // (pi divided out, as all light here)
vec3 p_bumped(vec3 p, vec3 N, float h) { vec3 dx = dFdx(p), dy = dFdy(p), a = cross(dy, N), b = cross(N, dx); float d = dot(dx, a); vec3 g = sign(d) * (dFdx(h) * a + dFdy(h) * b), o = abs(d) * N - g; return dot(o, o) > 1e-20 ? normalize(o) : N; }

void fragment() {
  if (vLay.z < 0.0 && vArm < 0.6) discard;
  int m = int(vTint.a + 0.5); bool young = vLay.y > 0.1 && vLay.y < 0.4; vec4 t = texture(folk, vec3(UV, vLay.x), young ? 2.0 : -0.5);      // (no lines, stubble or make-up: the picture a few steps coarser)
  float hcut = mix(HAIR_CUT, HAIR_CUT_FAR, smoothstep(0.003, 0.016, distance(tr_eye, (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0)) * FOOT_M));
#ifdef ENGINE_SHADOW
  if (m == P_HAIR && (t.a < hcut || vLay.y > 0.5 || (vLay.z > 0.0 && vRest.y > vLay.z))) discard;
#else
  if (m == P_HAIR && (t.a < hcut || vLay.y > 0.5 || (vLay.z > 0.0 && vRest.y > vLay.z))) discard;
  vec3 wp = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz, V = mat3(INV_VIEW_MATRIX) * VIEW, N = mat3(INV_VIEW_MATRIX) * normalize(NORMAL), g = mat3(INV_VIEW_MATRIX) * normalize(cross(dFdx(VERTEX), dFdy(VERTEX)));
  wp.z = -wp.z; V.z = -V.z; N.z = -N.z; g.z = -g.z;      // into the light's frame: x east, z north
  if (dot(g, V) < 0.0) g = -g; if (dot(N, V) < -0.15) N = -N; vec3 ng = normalize(N + g * (dot(N, g) < 0.0 ? 0.0 : 0.5));
  t.rgb = tr_lin(t.rgb); float dist = distance(tr_eye, wp), foot = dist * FOOT_M, near = 1.0 - smoothstep(0.004, 0.02, foot), lum = dot(t.rgb, vec3(0.3, 0.6, 0.1)); vec3 L = tr_sunDir, alb = t.rgb;
  if (m == P_BAG) { alb = vTint.rgb; m = P_CLOTH; } else if (m >= P_DYE) { alb = mix(alb, vTint.rgb * t.g * 2.0, t.a); m = P_CLOTH; } if (m == P_CLOTH) { alb *= min(1.0, CLOTH_MOST / max(max(alb.r, alb.g), max(alb.b, 0.01))); alb = mix(vec3(dot(alb, vec3(0.3, 0.6, 0.1))), alb, CLOTH_SAT); } else if (m == P_EYE) alb = min(alb * mix(1.3, 0.25, smoothstep(0.002, 0.008, foot)), vec3(0.75)); else if (m != P_CLOTH) { alb *= vTint.rgb; lum *= dot(vTint.rgb, vec3(0.3, 0.6, 0.1)); }
  bool glove = vFace < -0.42 && m == P_SKIN; if (glove) { vec3 r = vRest.xyz; float g = p_noise(r * 260.0), wear = p_noise(r * 60.0); alb = GLOVE * (0.75 + 0.35 * g + 0.3 * wear) * (vFace > -0.52 ? 0.45 : 1.0); lum = 0.35 + 0.3 * g; m = P_CLOTH; N = p_bumped(wp, N, 0.0007 * g * near); }      // (its cuff: the darker edge)
  bool dummy = vLay.y > 0.5 && m != P_CLOTH; if (dummy) { m = P_CLOTH; alb = DUMMY; }
  if (m == P_CLOTH && !dummy && !glove && near > 0.0) {      // folds: short ones across a bent elbow or knee
    vec3 r = vRest.xyz; float s = vArm > 0.5 ? dot(r, vec3(sign(r.x) * 0.62, -0.78, 0.0)) : r.y, warp = p_noise(r * 11.0) * 2.2 + p_noise(r * 27.0) * 0.8, f1 = p_noise(vec3(s * 46.0 + warp, r.z * 7.0 + 3.0, r.x * 5.0)); f1 = 1.0 - abs(2.0 * f1 - 1.0); float bend = smoothstep(BEND_0, BEND_1, vBend), h = f1 * f1 * bend * CREASE; h *= smoothstep(0.04, 0.30, abs(vArm - 0.5)); N = p_bumped(wp, N, h * near); alb *= 1.0 - near * 0.10 * bend * smoothstep(0.45, 0.05, f1); }
  if (m == P_CLOTH && !dummy && !glove) { vec2 w = UV * 1024.0; float weave = near > 0.0 && foot < 0.0025 ? sin(w.x * 3.1) * sin(w.y * 3.1) * (1.0 - smoothstep(0.25, 0.6, max(fwidth(w.x), fwidth(w.y)))) * (1.0 - smoothstep(0.0008, 0.0025, foot)) : 0.0; N = p_bumped(wp, N, FOLD * sqrt(clamp(lum, 0.0, 1.0)) * near / (0.35 + sqrt(lum)) + WEAVE * weave * 0.3); }
  vec3 pore = N, q = vRest.xyz; float rough = 0.5, cav = 1.0, flush = vMore.x * (young ? 0.6 : 1.0);
  if (m == P_SKIN) { float blot = p_noise(q * 38.0), fine = near > 0.0 ? p_noise(q * 170.0) : 0.5, pale = smoothstep(0.04, 0.30, lum), oil = vRest.w * (0.75 + 0.5 * blot);
    alb = mix(vec3(dot(alb, vec3(0.3, 0.6, 0.1))), alb, SKIN_SAT) * (1.0 + 0.16 * (blot - 0.5) + 0.12 * (fine - 0.5)); alb *= mix(vec3(1.0), vec3(1.05, 0.84, 0.82), pale * clamp(flush * (0.5 + blot), 0.0, 1.0)); alb *= 1.0 - FACE_DARK * pow(max(vFace, 0.0), mix(1.0, 0.55, smoothstep(0.008, 0.022, foot))) * smoothstep(0.003, 0.012, foot); alb *= SKIN_LIT * mix(vec3(1.0), vec3(0.90, 0.58, 0.56), smoothstep(0.15, 0.6, vFace) * smoothstep(0.35, 0.75, flush));      // lips
   
    N = p_bumped(wp, N, 0.0012 * lum * near); float kf = 1.0 - smoothstep(0.0008, 0.004, foot), kp = 1.0 - smoothstep(0.0003, 0.0012, foot); vec3 e = vec3(0.0);
    if (kf > 0.0) { vec3 u = q * 240.0; float s = 0.35, h = p_noise(u); e += (vec3(p_noise(u + vec3(s, 0.0, 0.0)), p_noise(u + vec3(0.0, s, 0.0)), p_noise(u + vec3(0.0, 0.0, s))) - h) / s * FOLDS * kf; }
    if (kp > 0.0) { if (young) kp *= 0.25; vec4 w = p_pores(q * PORE_N); e += w.xyz * smoothstep(0.42, 0.10, w.w) * PORES * kp; cav = 1.0 - 0.55 * kp * smoothstep(0.38, 0.05, w.w); }
    e -= N * dot(N, e); pore = normalize(N - e); rough = clamp(mix(0.66, 0.45, oil) + 0.10 * (fine - 0.5) + 0.05 * (1.0 - kf), 0.3, 0.8); }
  float ao = clamp(vMore.y, 0.35, 1.0), nl = dot(N, L), nv = max(dot(N, V), 0.03), sh = dot(tr_sun, vec3(1.0)) > 0.003 && nl > -0.45 ? tr_sunSeen(wp, ng, true) : 0.0; vec3 H = normalize(V + L), E0 = tr_ambient(wp, N) * ao, S = tr_sun * sh, c; if (tr_lampN > 0.5) E0 += tr_lamps(wp, N) * mix(ao, 1.0, 0.5); float nh = max(dot(N, H), 0.0), fr = pow(1.0 - nv, 5.0);
  if (m == P_SKIN) { float pn = dot(pore, L); vec3 ndl = vec3(nl, mix(nl, pn, 0.6), pn), wrap = vec3(0.24, 0.10, 0.06), d = clamp((ndl + wrap) / (1.0 + wrap), 0.0, 1.0), shade = pow(vec3(sh), vec3(0.72, 1.0, 1.12)); d *= d * 0.35 + 0.65;      // light that went under the skin: red travels furthest, so it rounds the shadow's edge and never sees the pores
    c = alb * (E0 + tr_sun * shade * d); float ph = max(dot(pore, H), 0.0), pl = max(pn, 0.0), F = SKIN_F0 + (1.0 - SKIN_F0) * pow(1.0 - max(dot(V, H), 0.0), 5.0), s = 0.8 * p_ggx(ph, pl, nv, rough) + 0.2 * p_ggx(ph, pl, nv, rough * 0.55);
    c += S * pl * s * F * cav + E0 * (SKIN_F0 + (max(1.0 - rough, SKIN_F0) - SKIN_F0) * fr) * cav * ao * 0.8; c += alb * vec3(1.0, 0.22, 0.10) * S * smoothstep(0.8, 1.0, flush) * pow(max(dot(-L, V), 0.0), 2.0) * 0.8; }
  else if (m == P_CLOTH) { float soft = pow(1.0 - nv, 3.0); c = alb * (E0 + S * max(nl, 0.0)) + (alb * 0.5 + 0.05) * soft * (E0 + S * max(nl * 0.7 + 0.3, 0.0)) * 0.55 + S * max(nl, 0.0) * pow(nh, 14.0) * 0.038; }
  else if (m == P_HAIR) { vec3 T = normalize(vec3(0.0, 1.0, 0.0) - N * N.y + vec3(1e-4)); float th = dot(T, H), st = sqrt(max(0.0, 1.0 - th * th)), dif = clamp(nl * 0.6 + 0.4, 0.0, 1.0); c = alb * (E0 + S * dif) * 1.1 + S * dif * (pow(st, 70.0) * 0.031 + pow(st, 12.0) * 0.69 * alb) * (0.45 + 1.1 * smoothstep(0.0, 0.25, lum)) + E0 * 0.012; }
  else { c = alb * 0.8 * (E0 + S * max(nl, 0.0)) + tr_skyAt(reflect(-V, N), 3.0) * (0.03 + 0.6 * fr) * 0.6 * ao + S * pow(nh, 400.0) * 3.8; }
  ALBEDO = tr_air(min(c, vec3(200.0)), wp);
#endif
}
