// goods.gdshaderinc: fruit, flowers, books, clothes before the shops (geo/shop_goods_mesh.hpp, drawn by godot/src/goods_port.h), lit by traced.gdshaderinc.
// COLOR.r: the surface (shop_goods_mesh.hpp Surface) / 255; gba: its colour, or (piece's chance, where on it, how much light gets to it). custom: rgb the first colour, w the second, 5-6-5 bits as a number
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
uniform sampler2D boards : filter_linear_mipmap_anisotropic, repeat_disable;   // assets/signs/boards-CITY.png (tools/chalk-boards.py): 4 x 5 cells
varying vec4 vA;    // local place, surface
varying vec4 vB;    // colour or the three numbers; a number of its own for every instance
varying vec3 vP; varying vec3 vN; varying vec3 vC; varying vec3 vD;   // vC, vD: the instance's colours
vec3 go565(float w) { return vec3(floor(w / 2048.0) / 31.0, mod(floor(w / 32.0), 64.0) / 63.0, mod(w, 32.0) / 31.0); }
void vertex() {
  float k = floor(COLOR.r * 255.0 + 0.5); vA = vec4(VERTEX, k); vC = INSTANCE_CUSTOM.rgb; vD = go565(INSTANCE_CUSTOM.w);
  vec3 o = MODEL_MATRIX[3].xyz; vB = vec4(COLOR.gba, fract(sin(dot(floor(o.xz * 8.0), vec2(12.9898, 78.233))) * 43758.5453));
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL;
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
}
float goSeg(vec2 p, vec2 a, vec2 b) { vec2 d = b - a; return length(p - a - d * clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0)); }
float goArc(vec2 p, vec2 c, float r, float a0, float a1) { vec2 q = p - c; float a = mod(atan(q.y, q.x) - a0, 6.28318); return a < a1 - a0 ? abs(length(q) - r) : min(length(q - r * vec2(cos(a0), sin(a0))), length(q - r * vec2(cos(a1), sin(a1)))); }
/** how far p is from a figure written by hand in a box 0.6 wide and 1 high; 10 a comma, 11 a euro, 12 a dollar */
float goFig(vec2 p, int n) {
  if (n == 0) { vec2 q = (p - vec2(0.3, 0.5)) / vec2(0.55, 1.0); return abs(length(q) - 0.47) * 0.75; }
  if (n == 1) return min(goSeg(p, vec2(0.34, 0.0), vec2(0.36, 1.0)), goSeg(p, vec2(0.36, 1.0), vec2(0.12, 0.72)));
  if (n == 2) return min(goArc(p, vec2(0.3, 0.72), 0.26, -0.7, 2.8), min(goSeg(p, vec2(0.5, 0.55), vec2(0.04, 0.02)), goSeg(p, vec2(0.04, 0.02), vec2(0.6, 0.04))));
  if (n == 3) return min(goArc(p, vec2(0.28, 0.75), 0.24, -1.5, 2.6), goArc(p, vec2(0.28, 0.27), 0.27, -2.7, 1.5));
  if (n == 4) return min(goSeg(p, vec2(0.36, 1.0), vec2(0.02, 0.34)), min(goSeg(p, vec2(0.02, 0.34), vec2(0.6, 0.36)), goSeg(p, vec2(0.42, 0.62), vec2(0.40, 0.0))));
  if (n == 5) return min(goSeg(p, vec2(0.54, 0.98), vec2(0.12, 0.96)), min(goSeg(p, vec2(0.12, 0.96), vec2(0.09, 0.56)), goArc(p, vec2(0.26, 0.31), 0.30, -2.6, 2.1)));
  if (n == 6 || n == 8) return min(goArc(p, vec2(0.3, 0.27), 0.26, 0.0, 6.28), n == 8 ? goArc(p, vec2(0.3, 0.75), 0.22, 0.0, 6.28) : goSeg(p, vec2(0.08, 0.40), vec2(0.42, 1.0)));
  if (n == 7) return min(goSeg(p, vec2(0.04, 0.97), vec2(0.56, 0.98)), goSeg(p, vec2(0.56, 0.98), vec2(0.2, 0.0)));
  if (n == 9) return min(goArc(p, vec2(0.28, 0.70), 0.26, 0.0, 6.28), goSeg(p, vec2(0.54, 0.70), vec2(0.40, 0.0)));
  if (n == 10) return goSeg(p, vec2(0.16, 0.06), vec2(0.08, -0.14));
  if (n == 11) return min(goArc(p, vec2(0.40, 0.5), 0.36, 0.8, 5.5), min(goSeg(p, vec2(-0.04, 0.58), vec2(0.42, 0.60)), goSeg(p, vec2(-0.04, 0.42), vec2(0.38, 0.43))));
  return min(min(goArc(p, vec2(0.3, 0.68), 0.21, 0.5, 4.6), goArc(p, vec2(0.3, 0.28), 0.21, -2.6, 1.6)), goSeg(p, vec2(0.3, -0.06), vec2(0.3, 1.04)));
}
/** a price by hand: how much of it is on the pixel. u: 0..1 over the card */
float goPrice(vec2 u, float seed, bool euro) {
  vec2 p = (u - vec2(0.09, 0.27)) * vec2(3.3, 2.15); p.x -= p.y * 0.10; p.y += p.x * 0.03 * sin(seed * 40.0);
  int a = 1 + int(seed * 3.99), b = int(fract(seed * 17.0) * 9.99), c = fract(seed * 31.0) < 0.45 ? 9 : fract(seed * 31.0) < 0.75 ? 5 : 0; float d;
  if (euro) d = min(min(goFig(p, a), goFig(p - vec2(0.72, 0.0), 10)), min(min(goFig(p - vec2(1.02, 0.0), b), goFig(p - vec2(1.66, 0.0), c == 9 ? 0 : c)), goFig(p - vec2(2.34, 0.0), 11)));
  else d = min(min(goFig(p, 12), goFig(p - vec2(0.68, 0.0), a)), min(goFig((p - vec2(1.50, 0.38)) * 1.6, b) / 1.6, goFig((p - vec2(2.00, 0.38)) * 1.6, 9) / 1.6));
  float w = fwidth(p.y) + 0.001; return clamp((0.062 - d) / w + 0.5, 0.0, 1.0) * clamp(1.3 - w * 5.0, 0.0, 1.0);
}
void fragment() {
  float k = floor(vA.w + 0.5); vec3 ng = normalize(vN), v = normalize(tr_eye - vP); if (dot(ng, v) < 0.0) ng = -ng;
  float dist = length(tr_eye - vP), near = 1.0 - smoothstep(8.0, 24.0, dist), blot = tr_noise(vA.xz * 11.0 + vA.y * 8.0 + vB.w * 50.0), one = vB.r, at = vB.g;
  vec3 c = tr_lin(vB.rgb), a = tr_lin(vC), b = tr_lin(vD); TrMat m = tr_mat(c, 0.6);
  if (k < 0.5) {   // thin sawn wood: grain along the piece, knots, grey where hands and rain have been
    vec2 g = abs(ng.x) > 0.7 ? vec2(vA.z, vA.y) : vec2(vA.x, vA.y + vA.z * 0.9); float row = floor(g.y * 24.0), e = tr_noise(vec2(g.x * 4.0, g.y * 110.0) + vB.w * 30.0), f = tr_noise(vec2(g.x * 17.0, g.y * 380.0)), t = tr_hash(vec2(row, floor(vB.w * 90.0)));
    m.alb = c * mix(1.0, 0.62 + 0.46 * e + 0.28 * f, 0.3 + 0.7 * near) * (0.80 + 0.36 * t); m.alb = mix(m.alb, vec3(dot(m.alb, vec3(0.33))) * vec3(1.02, 1.0, 0.94), 0.35 * blot); m.rough = 0.62 + 0.2 * e;
  } else if (k < 1.5) {   // painted boards: worn to the wood along the edges and at the foot
    vec2 g = abs(ng.x) > 0.7 ? vA.zy : vA.xy; float e = tr_noise(vec2(g.x * 5.0, g.y * 90.0) + vB.w * 20.0), wear = smoothstep(0.76, 0.92, tr_noise(g * vec2(9.0, 26.0) + vB.w * 70.0) + 0.25 * smoothstep(0.16, 0.02, vA.y));
    m.alb = mix(a * (0.80 + 0.28 * e), vec3(0.20, 0.145, 0.085) * (0.7 + 0.6 * e), wear * 0.8 * near); m.alb = mix(m.alb, vec3(0.10, 0.09, 0.075), 0.4 * smoothstep(0.22, 0.0, vA.y) * blot); m.rough = 0.45 + 0.2 * e; m.coat = 0.2 * (1.0 - wear);
  } else if (k < 2.5) {   // fruit: one colour runs into the other, each a little riper or greener; a waxy shine
    float mixd = clamp((at - 0.45) * 1.5 + (one - 0.5) * 0.7 + (tr_noise(vA.xz * 90.0 + vA.y * 60.0) - 0.5) * 0.5, 0.0, 1.0); m.alb = mix(a, b, mixd * 0.85) * (0.78 + 0.40 * fract(one * 7.0)); m.alb *= 1.0 - 0.75 * smoothstep(0.965, 0.99, at); m.rough = 0.36 + 0.12 * blot; m.coat = 0.45; m.ao = vB.b * mix(0.35, 1.0, smoothstep(-0.35, 0.65, ng.y));
  } else if (k < 3.5) { m.alb = c * (0.7 + 0.6 * tr_noise(vA.xz * 60.0 + vA.y * 45.0)); m.rough = 0.5; m.ao = mix(0.45, 1.0, smoothstep(0.22, 0.42, vA.y)); }   // stalks and leaves
  else if (k < 4.5) { float ink = goPrice(vec2(one, at), vD.r, vD.b > 0.5); m.alb = mix(a * (0.92 + 0.08 * blot), fract(vD.g * 5.0) < 0.35 ? vec3(0.42, 0.02, 0.02) : vec3(0.02, 0.02, 0.03), ink); m.rough = 0.7; }   // a card
  else if (k < 5.5) { float ink = goPrice(vec2(one, at), vD.r, vD.b > 0.5), smear = tr_noise(vec2(one * 7.0, at * 3.0) + vB.w * 40.0); m.alb = mix(vec3(0.022, 0.025, 0.024) + 0.035 * smear, vec3(0.62, 0.61, 0.56), ink * (0.70 + 0.30 * tr_noise(vec2(one, at) * 90.0))); m.rough = 0.8; }   // a slate
  else if (k < 6.5) {   // cloth: each garment its own colour, some striped
    float h = fract(one * 13.0), s = fract(one * 29.0); vec3 t = s < 0.28 ? vec3(0.035, 0.04, 0.06) : s < 0.42 ? vec3(0.50, 0.47, 0.41) : s < 0.56 ? vec3(0.05, 0.085, 0.17) : s < 0.66 ? vec3(0.30, 0.20, 0.11) : s < 0.76 ? vec3(0.34, 0.045, 0.05) : s < 0.86 ? vec3(0.09, 0.15, 0.09) : mix(vec3(0.45, 0.18, 0.20), vec3(0.42, 0.33, 0.10), h);
    if (h > 0.78) t = mix(t, vec3(0.48), step(0.5, fract(at * 16.0)) * near); m.alb = t * (0.72 + 0.4 * tr_noise(vec2(vA.z * 24.0, vA.y * 3.0) + one * 50.0)); m.rough = 0.92; m.ao = mix(0.55, 1.0, abs(ng.y) * 0.4 + 0.6 * (1.0 - at * 0.4));
  } else if (k < 7.5) { m.alb = c * (0.9 + 0.2 * blot); m.rough = 0.32 + 0.12 * blot; m.metal = 0.85; m.mirror = 0.10; }   // steel
  else if (k < 8.5) { m.alb = mix(b * 0.0 + a, a * 1.12, at) * (0.80 + 0.34 * fract(one * 5.0)) * vB.b; if (vD.g > vD.r + 0.10 || vD.r > vD.g + 0.10) m.alb = mix(a, b, smoothstep(0.55, 1.0, at)) * (0.80 + 0.34 * fract(one * 5.0)) * vB.b; m.rough = 0.6; m.ao = mix(0.6, 1.0, at); }   // petals; leaves of salad run from the rib's colour to the edge's
  else if (k < 10.5) {   // backs of books: the cloth, a band or two where the title is
    float h = fract(one * 17.0), s = fract(one * 37.0); vec3 t = s < 0.3 ? vec3(0.50, 0.46, 0.36) : s < 0.45 ? vec3(0.32, 0.05, 0.04) : s < 0.6 ? vec3(0.04, 0.09, 0.18) : s < 0.72 ? vec3(0.06, 0.13, 0.08) : s < 0.85 ? vec3(0.42, 0.27, 0.05) : vec3(0.05); float band = smoothstep(0.02, 0.0, abs(abs(at - 0.62) - 0.13 - 0.05 * h) - 0.012) + 0.55 * step(abs(at - 0.62), 0.10) * step(0.45, tr_noise(vec2(at * 60.0, vA.z * 160.0)));
    m.alb = mix(t, s < 0.3 ? vec3(0.10, 0.05, 0.04) : vec3(0.46, 0.40, 0.25), band * near * 0.8) * (0.85 + 0.25 * blot); m.rough = 0.7;
  } else if (k < 11.5) { m.alb = b * (0.8 + 0.3 * blot); bool zinc = vD.r > 0.3; m.rough = zinc ? 0.42 + 0.15 * blot : 0.5; m.metal = zinc ? 0.6 : 0.0; m.coat = zinc ? 0.0 : 0.2; m.ao = mix(0.6, 1.0, smoothstep(0.0, 0.12, vA.y)); }   // a pail
  else if (k < 12.5) { float cut = smoothstep(0.30, 0.0, abs(fract(at * 5.0 + ng.x * 0.5) - 0.5)) * step(0.4, ng.y); m.alb = mix(mix(vec3(0.36, 0.17, 0.05), vec3(0.52, 0.30, 0.11), tr_noise(vA.xz * 50.0 + vA.y * 30.0) * 0.6 + 0.4 * one), vec3(0.66, 0.50, 0.28), cut * 0.7) * vB.b; m.rough = 0.7; }   // crust, cut across
  else if (k < 13.5) { m.alb = c; m.rough = 0.08; m.coat = 1.0; m.mirror = 0.1; }   // a bottle
  else if (k < 14.5) {   // picture cards: a sky, a town's roofs or hills under it, a white rim
    float id = floor(one * 255.0 / 4.0 + 0.01), u = clamp((one * 255.0 - id * 4.0 - 0.4) / 3.0, 0.0, 1.0), h = tr_hash(vec2(id, 3.0)), g = tr_hash(vec2(id, 9.0)); vec3 sky = mix(vec3(0.16, 0.34, 0.62), vec3(0.62, 0.34, 0.16), step(0.7, h)); sky = mix(sky, vec3(0.62, 0.66, 0.66), 1.0 - at);
    float roof = 0.30 + 0.22 * tr_hash(vec2(floor(u * (4.0 + 5.0 * g)), id)) + (g > 0.5 ? 0.30 * smoothstep(0.10, 0.0, abs(u - 0.3 - 0.4 * h)) : 0.0); vec3 pic = at < roof ? mix(vec3(0.30, 0.27, 0.21), vec3(0.08, 0.14, 0.06), step(0.6, fract(h * 7.0))) * (0.6 + 0.8 * tr_hash(vec2(floor(u * 18.0), floor(at * 16.0)) + id)) : sky; if (h < 0.18) pic = mix(vec3(0.45, 0.05, 0.05), vec3(0.6, 0.55, 0.4), step(abs(at - 0.5), 0.12));
    m.alb = mix(vec3(0.60), pic, step(0.06, u) * step(u, 0.94) * step(0.05, at) * step(at, 0.95)); m.rough = 0.25; m.coat = 0.6;
  } else if (k < 15.5) { float n = tr_noise(vA.xz * 34.0 + vB.w * 20.0 + vA.y * 20.0); m.alb = mix(a, b, 0.35 * at + 0.25 * n) * (0.55 + 0.6 * smoothstep(0.25, 0.65, n)); m.rough = 0.5; m.coat = 0.2; m.ao = vB.b; }   // a heap seen from far
  else if (k < 16.5) { m.alb = c; m.rough = 0.8; }
  else if (k > 17.5) {   // a board's face, or a machine's printed front
    vec2 cell = vec2(floor(vB.b * 4.0), 4.0); if (k < 18.5) { float n = floor(vD.r * 3.0 + 0.5) + 4.0 * floor(vD.g * 3.0 + 0.5); if (vB.b < 0.75) n = mod(n + 5.0, 16.0); cell = vec2(mod(n, 4.0), floor(n / 4.0)); }
    vec2 u = clamp(vec2(one, 1.0 - at), 0.008, 0.992), g = 1.0 / vec2(4.0, 5.0); m.alb = tr_lin(textureGrad(boards, (cell + u) * g, dFdx(vec2(one, -at)) * g, dFdy(vec2(one, -at)) * g).rgb) * (0.88 + 0.16 * blot); m.rough = k < 18.5 ? 0.75 : 0.3; m.coat = k < 18.5 ? 0.0 : 0.4;
    if (k > 19.5) { ALBEDO = tr_air(tr_lit(m, vP, ng, ng, v) + m.alb * tr_unexpose * mix(0.10, 0.9, tr_night), vP); return; }
  }
  else { m.alb = mix(vec3(0.10, 0.22, 0.12), vec3(0.42, 0.46, 0.44), step(0.45, vB.w)); m.rough = 0.35; }   // a punnet
  ALBEDO = tr_air(tr_lit(m, vP, ng, ng, v), vP);
}
