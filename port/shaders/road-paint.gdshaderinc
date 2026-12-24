// road-paint.gdshaderinc — lines, zebras, arrows and coloured lanes on the street: a skin of paint that wheels wear off, so the street shows through. On tar it goes first from the tops of the stones and at its edges; on setts
// (vertex alpha = 1 + kind, uv = the street's metres across and along: geo/city_roads.hpp paintOnSetts) it lies on the crowns, is worn from the highest and never fills a joint. Strengths: tune/shaders.conf, shader.road-paint.NAME.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./setts.gdshaderinc"
#include "./wet.gdshaderinc"
#ifndef LAYER_PULL
#define LAYER_PULL 0
#endif
const float RP_ALB = 0.62;       // white road paint after a year (linear)
const float RP_WEAR = 0.40;      // how worn, on the whole; how unlike from place to place
const float RP_PLACES = 0.75;
const float RP_TRACK = 0.34;     // more where wheels pass
const float RP_EDGE = 0.012;     // m: how ragged an edge is
const float RP_KEPT = 0.24;      // San Francisco's paint (vertex alpha 0.25; its crosswalks -100 - half the width): how worn, how unlike from place to place
const float RP_KEPT_PLACES = 0.22;
const float RP_WORD = 0.12;       // STOP and its line (vertex alpha 0.28): repainted often
const float RP_LANE_THIN = 0.13;  // a red or green lane there (vertex alpha 0.30 + its width / 100, uv in metres): how much of the street shows through, evenly
const float RP_LANE_FADE = 0.30;  // how far its colour has gone to grey
const float RP_LANE_TRACK = 0.30; // darker where wheels run
const float RP_LANE_CUTS = 0.30;  // share of its 27 m pieces with a square cut
uniform float wetness;
uniform vec3 eye;
varying vec3 pW; varying vec3 pN; varying vec2 pU; varying vec4 pC;
void vertex() {
  mat4 world = bjs_F * MODEL_MATRIX; vec4 bjs_pos = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * (world * vec4(VERTEX, 1.0)); pW = (world * vec4(VERTEX, 1.0)).xyz; pN = normalize(mat3(world) * NORMAL); pU = UV; pC = BJS_COLOR;
#if LAYER_PULL > 0
  bjs_pos.z += PROJECTION_MATRIX[3].z * (LAYER_PULL_K + LAYER_PULL_C / max(bjs_pos.w, 5.0));
#endif
  POSITION = bjs_pos;
}
void fragment() {
  vec3 gx_ = dFdx(pW), gy_ = dFdy(pW); vec2 ux = dFdx(pU), uy = dFdy(pU); float px = 0.7 * length(fwidth(pW.xz - tr_eye.xz)); vec3 n = normalize(pN), v = normalize(tr_eye - pW), nm = n; if (n.y < 0.0) n = -n;
  vec3 paint = tr_lin(pC.rgb); float top = max(paint.r, max(paint.g, paint.b)); if (top > 0.45) paint *= RP_ALB / top;
  float al = pC.a; bool kept = (al > 0.1 && al < 0.4) || al < -50.0; if (al < -50.0) al += 100.0; else if (kept) al = 0.0; bool lane = pC.a > 0.295 && pC.a < 0.4; float laneW = (pC.a - 0.30) * 100.0;
  float place = tr_noise(pW.xz * 0.13 + 3.0) * 0.6 + tr_noise(pW.xz * 0.61 + 13.0) * 0.4, wear = clamp(RP_WEAR + (place - 0.5) * RP_PLACES * 2.0, 0.05, 0.95), cov, high = 1.0; if (kept) wear = clamp((pC.a > 0.265 && pC.a < 0.295 ? RP_WORD : RP_KEPT) + (place - 0.5) * (pC.a > 0.265 && pC.a < 0.295 ? 0.12 : RP_KEPT_PLACES) * 2.0, 0.05, 0.6); TrMat m = tr_mat(paint, 0.62);
  float mid = tr_noise(pW.xz * 9.0 + 5.0), fine = 1.0 - smoothstep(0.3, 1.0, px / 0.02), n2 = tr_noise(pW.xz * 55.0), stone = mix(0.5, n2, fine) * 0.65 + 0.35 * mid;
  paint *= 0.86 + 0.2 * mid; paint = mix(paint, paint * vec3(0.62, 0.60, 0.56), 0.5 * smoothstep(0.45, 0.9, tr_noise(pW.xz * 1.7 + 71.0)));   // tyre black, dust
  if (pC.a > 19.5) {   // slabs of bumps for the blind: rows set off by half, worn and dirty between
    vec2 g = pU / 0.062; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 q = (fract(g) - 0.5) * 0.062; float r = length(q), nr = 1.0 - smoothstep(0.008, 0.026, px), up = 1.0 - smoothstep(0.0125, 0.0155, r), rim = smoothstep(0.006, 0.0135, r) * up; vec3 U = normalize(vec3(dFdx(pW).x, 0.0, dFdx(pW).z) + vec3(1e-6, 0.0, 0.0)); float det = ux.x * uy.y - uy.x * ux.y; det = abs(det) < 1e-12 ? 1e-12 : det; U = normalize((gx_ * uy.y - gy_ * ux.y) / det); vec3 V = normalize((gy_ * ux.x - gx_ * uy.x) / det);
    vec2 l = q / max(r, 1e-4) * rim * 1.1 * nr; nm = normalize(n + U * l.x + V * l.y); paint *= mix(0.88, 0.80 + 0.30 * up, nr) * (0.72 + 0.4 * place); vec2 sl = abs(fract(pU / vec2(0.40, 0.60)) - 0.5) * vec2(0.40, 0.60); float jt = 1.0 - smoothstep(0.004, 0.004 + px, min(0.20 - sl.x, 0.30 - sl.y)); paint *= 1.0 - 0.5 * jt; cov = 1.0; m.ao = 1.0 - 0.25 * nr * (1.0 - up) * smoothstep(0.022, 0.014, r);
  } else if (pC.a > 0.5) {
    float det = ux.x * uy.y - uy.x * ux.y; det = abs(det) < 1e-12 ? 1e-12 : det; vec3 U = normalize((gx_ * uy.y - gy_ * ux.y) / det + vec3(1e-7, 0.0, 0.0)), V = normalize((gy_ * ux.x - gx_ * uy.x) / det + vec3(0.0, 0.0, 1e-7));
    StOut s = st_look(int(pC.a - 0.5), pU, ux, uy, vec3(dot(v, U), dot(v, V), dot(v, n)), vec3(dot(tr_sunDir, U), dot(tr_sunDir, V), dot(tr_sunDir, n)), 0.0, 0.0);
    cov = smoothstep(0.30, 0.55, s.high) * (1.0 - 0.75 * smoothstep(0.80, 0.97, s.high) * smoothstep(0.2, 0.8, wear)) * (1.0 - 0.75 * smoothstep(0.35, 0.75, stone * 0.6 + wear * 0.5 - 0.05)); cov = mix(0.62 * (1.0 - 0.45 * wear), cov, s.near_); high = s.high; nm = normalize(n + U * s.lean.x + V * s.lean.y); m.ao = s.ao; tr_selfSun = s.sun;
  } else {
    if (al < -0.5) { float hw = -al, n_ = max(1.0, floor(hw / 3.4 + 0.35)), lx = fract(abs(pU.x) / hw * n_); wear += RP_TRACK * (kept ? 0.5 : 1.0) * (1.0 - smoothstep(0.06, 0.20, min(abs(lx - 0.27), abs(lx - 0.73)))); }
    float flake = tr_noise(pW.xz * 8.0 + 5.0) * 0.44 + tr_noise(pW.xz * 21.0 + 9.0) * 0.30 + mix(0.5, tr_noise(pW.xz * 64.0), fine) * 0.26, at_ = mix(0.16, 0.74, clamp(wear, 0.0, 1.0)), soft = 0.018 + px * 1.6;   // it comes off in flakes
    cov = smoothstep(-soft, soft, flake - at_); cov = mix(1.0 - smoothstep(0.12, 0.98, wear) * 0.92, cov, 1.0 - smoothstep(0.03, 0.12, px)); cov *= 1.0 - 0.35 * fine * smoothstep(0.62, 0.8, tr_hash(floor(pW.xz / 0.0085))) * smoothstep(0.1, 0.5, wear);
    float w = 1.0 / max(length(vec2(ux.x, uy.x)) / max(px * 1.4, 1e-5), 1e-3); if (al > -0.5 && w < 0.40) { float d = min(pU.x, 1.0 - pU.x) * w; cov *= smoothstep(0.0, RP_EDGE * 0.4 + px * 0.3, d - RP_EDGE * mix(0.5, n2, fine) * 1.3 - RP_EDGE * (mid - 0.4)); }   // a line's own edges
  }
  if (lane) {   // coloured tar: whole, faded, dark under the wheels, thin at its edges, a square cut out here and there where the street was dug up
    float x = pU.x, e = min(x, laneW - x), tr = laneW > 2.4 ? max(0.0, 1.0 - abs(abs(x - laneW * 0.5) - 0.92) / 0.42) : 0.5 * max(0.0, 1.0 - abs(x - laneW * 0.5) / 0.4), grain = mix(0.5, mid * 0.4 + n2 * 0.6, fine); tr = tr * tr * (3.0 - 2.0 * tr) * (0.7 + 0.6 * place);
    float grey = dot(tr_lin(pC.rgb), vec3(0.3, 0.5, 0.2)); paint = mix(tr_lin(pC.rgb), vec3(grey), RP_LANE_FADE) * (0.90 + 0.12 * mid + 0.10 * place) * (1.0 - RP_LANE_TRACK * tr);
    cov = 1.0 - RP_LANE_THIN * (0.4 + 1.2 * grain) - RP_LANE_THIN * 0.7 * tr; cov *= mix(1.0, smoothstep(0.0, 1.0, (e + 0.02 - 0.09 * grain) / (0.05 + px)), 0.85);
    float cell = floor(pU.y / 27.0), h = tr_hash(vec2(cell, floor(laneW * 10.0))); if (h < RP_LANE_CUTS) { vec2 q = abs(vec2(x - laneW * (h < RP_LANE_CUTS * 0.5 ? 0.34 : 0.66), pU.y - (cell + 0.5) * 27.0)) - vec2(0.5, 0.62); cov *= smoothstep(-px, px + 0.01, max(q.x, q.y)); }
  }
  m.alb = paint; m.rough = mix(0.66, 0.45, wetness); if (wetness > 0.01) m.alb *= mix(1.0, 0.7, wetness);
  ALBEDO = tr_air(wet_lit(m, pW, n, nm, v, wetness * 0.8, wetness > 0.01 ? wet_puddle(pW.xz, 0.0) * wetness * 0.7 : 0.0, px), pW); ALPHA = clamp(cov, 0.0, 1.0);
}
