// furniture.gdshaderinc: the port's street and park furniture (geo/furniture_fine.hpp, drawn by godot/src/furniture_port.h), lit by traced.gdshaderinc.
// COLOR.r: the surface (furniture_fine.hpp Surface) / 255, gba: its colour as painted. custom: rgb the piece's own colour (TINT), w its second one (TINT2), 5-6-5 bits as a number
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
varying vec4 vA;    // local place, surface
varying vec4 vB;    // colour, a number of its own for every piece
varying vec3 vP; varying vec3 vN; varying vec3 vC;   // vC: the second colour (CANE)
vec3 bits565(float w) { return vec3(floor(w / 2048.0) / 31.0, mod(floor(w / 32.0), 64.0) / 63.0, mod(w, 32.0) / 31.0); }
void vertex() {
  float k = floor(COLOR.r * 255.0 + 0.5); vA = vec4(VERTEX, k); vC = bits565(INSTANCE_CUSTOM.w);
  vec3 c = COLOR.gba; if (k == 1.0 || k == 12.0 || k == 14.0) c = INSTANCE_CUSTOM.rgb; if (k == 2.0) c = vC;
  vec3 o = MODEL_MATRIX[3].xyz; vB = vec4(c, fract(sin(dot(floor(o.xz * 4.0), vec2(12.9898, 78.233))) * 43758.5453));
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL;
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
}
void fragment() {
  float k = floor(vA.w + 0.5); vec3 ng = normalize(vN), v = normalize(tr_eye - vP); if (dot(ng, v) < 0.0) ng = -ng;
  float near = 1.0 - smoothstep(12.0, 40.0, length(tr_eye - vP)), blot = tr_noise(vA.xz * 9.0 + vA.y * 7.0 + vB.w * 50.0), foot = smoothstep(0.35, 0.0, vA.y) * (0.4 + 0.6 * blot);
  vec3 c = tr_lin(vB.rgb); TrMat m = tr_mat(c, 0.6);
  if (k < 2.5 || k == 14.0) {   // paint baked on steel, or thick on cast iron: dust near the ground, the sheen dulled in patches
    m.alb = mix(c * (0.92 + 0.16 * blot), vec3(0.17, 0.15, 0.12), 0.35 * foot); m.rough = (k == 14.0 ? 0.5 : 0.42) + 0.14 * blot; m.coat = 0.35;
  } else if (k < 3.5) {   // boards: the grain runs along them; they lie along x, or along z on a box's ends
    vec2 g = abs(ng.x) > 0.7 ? vec2(vA.z, vA.y) : vec2(vA.x, vA.y + vA.z * 0.9); float e = tr_noise(vec2(g.x * 3.0, g.y * 95.0) + vB.w * 30.0), f = tr_noise(vec2(g.x * 14.0, g.y * 330.0));
    m.alb = c * mix(1.0, 0.66 + 0.42 * e + 0.26 * f, 0.35 + 0.65 * near) * (0.9 + 0.2 * blot); m.rough = 0.55 + 0.2 * e; m.coat = 0.2;
  } else if (k < 4.5) { m.alb = c * (0.9 + 0.2 * blot) * (1.0 - 0.3 * foot); m.rough = 0.34 + 0.12 * blot; m.metal = 0.85; m.mirror = 0.12; }   // steel, brass
  else if (k < 5.5) { m.alb = mix(c, vec3(0.10, 0.075, 0.05), 0.4 * foot); m.rough = 0.5 + 0.1 * blot; m.metal = 0.15; m.coat = 0.25; }   // painted cast iron
  else if (k < 6.5) {   // granite and cast stone
    vec3 q = floor(vA.xyz * 420.0); float s = tr_hash(q.xy + q.z * 17.0); m.alb = c * mix(1.0, 0.72 + 0.56 * s, 0.7 * near) * (0.86 + 0.2 * blot) * (1.0 - 0.25 * foot); m.rough = 0.8;
  } else if (k < 7.5) { m.alb = c; m.rough = 0.08; m.coat = 1.0; }                                         // a screen, a solar cell
  else if (k < 8.5) { m.alb = c * (0.6 + 0.8 * tr_noise(vA.xz * 70.0)); m.rough = 0.95; }                 // soil
  else if (k < 9.5) { m.alb = c * mix(0.75 + 0.5 * tr_noise(vA.xz * 26.0 + vA.y * 31.0), 0.8 + 0.4 * tr_noise(vA.xy * 60.0 + vA.z * 40.0), near); m.rough = 0.55; m.ao = mix(0.45, 1.0, smoothstep(0.55, 0.95, vA.y)); }   // leaves
  else if (k < 10.5) { m.alb = c; m.rough = 0.55; }                                                       // plastic, rubber
  else if (k < 11.5) { m.alb = c * (0.55 + 0.45 * smoothstep(0.2, 0.75, vA.y + 0.15 * blot)) * mix(vec3(0.75, 0.70, 0.62), vec3(1.0), smoothstep(0.35, 0.6, vA.y + 0.2 * blot)); m.rough = 0.25; m.coat = 0.7; }   // a clear sack, what is in it showing dimly
  else if (k < 12.5) {   // woven cane: strands over and under, the second colour in every third
    vec2 g = vec2(vA.x, abs(ng.y) > 0.6 ? vA.z : vA.y) * 90.0, i = floor(g), f = fract(g) - 0.5; float over = mod(i.x + i.y, 2.0), e = over > 0.5 ? abs(f.y) : abs(f.x); bool two = mod(i.x, 3.0) < 0.5 && mod(i.y, 3.0) < 0.5;
    vec3 a = two ? tr_lin(vC) : c; m.alb = mix(mix(c, tr_lin(vC), 0.111), a * (1.15 - 0.75 * smoothstep(0.25, 0.5, e)), near); m.rough = 0.45; m.coat = 0.25;
  } else if (k < 13.5) { if (mod(FRAGCOORD.x, 2.0) > 1.0 || mod(FRAGCOORD.y, 2.0) > 1.0) discard; m.alb = c * 0.6; m.rough = 0.05; m.coat = 1.0; }   // a pane: one point in four
  else if (k > 15.5) {   // a goal's net: cords 12 cm apart, the holes let through; from far a scatter of points as thick as the cords
    vec2 g = (abs(ng.x) > 0.7 ? vec2(vA.z, vA.y) : abs(ng.y) > 0.8 ? vA.xz : vA.xy) / 0.12; vec2 f = abs(fract(g + 0.5) - 0.5), w = max(fwidth(g), vec2(0.0001)), q = clamp((vec2(0.035) - f) / w + 0.5, 0.0, 1.0); float far = smoothstep(0.35, 0.9, max(w.x, w.y)), a = mix(max(q.x, q.y), 0.14, far);
    if (a < fract(52.9829189 * fract(dot(floor(FRAGCOORD.xy), vec2(0.06711056, 0.00583715)))) * 0.98 + 0.01) discard; m.alb = c; m.rough = 0.8;
  } else { m.alb = c * (0.85 + 0.3 * tr_noise(vA.xz * 80.0)); m.rough = 0.6; }                               // petals
  if (k != 9.0) m.ao = mix(0.6, 1.0, smoothstep(0.0, 0.45, vA.y));
  ALBEDO = tr_air(tr_lit(m, vP, ng, ng, v), vP);
}
