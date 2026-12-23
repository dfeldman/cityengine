// moto.gdshaderinc: the port's motorcycles (geo/moto.hpp) and cable cars (geo/cable_car.hpp): one mesh a machine, lit by traced.gdshaderinc.
// COLOR.r: the material (moto.hpp Mat) / 255. UV: the axle, y and z, of what turns with a wheel, else 0. custom: rgb the paint, w how far the wheels have turned (radians) + 100 x brake; -1: parked, its lamps out
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float LAMP_GAIN = 1.5;
varying vec4 vA;    // local place, material
varying vec4 vB;    // paint, brake
varying vec3 vP; varying vec3 vN; varying vec3 vE;   // vE: the eye in the machine's own frame (the panes of rail_cars.hpp)
void vertex() {
  vec3 p = VERTEX, n = NORMAL; float w4 = INSTANCE_CUSTOM.w, sp = mod(w4, 100.0);
  if (UV.x > 0.001) { float c = cos(sp), s = sin(sp); vec2 d = p.yz - UV; p.yz = UV + vec2(d.x * c - d.y * s, d.x * s + d.y * c); n.yz = vec2(n.y * c - n.z * s, n.y * s + n.z * c); }
  vA = vec4(p, COLOR.r * 255.0); vB = vec4(COLOR.r * 255.0 > 29.5 ? COLOR.gba : INSTANCE_CUSTOM.rgb, w4 < 0.0 ? -1.0 : step(99.0, w4)); if (COLOR.r * 255.0 > 29.5) vB.w = floor(max(w4, 0.0) / 6.2831853 + 1e-3); vE = (CAMERA_POSITION_WORLD - MODEL_MATRIX[3].xyz) * mat3(MODEL_MATRIX);
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(p, 1.0); vP = q.xyz; vN = mat3(w) * n;
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
  if (UV.x < -0.5 && mod(floor(max(w4, 0.0) / 6.2831853 + 1e-3), 2.0) != -1.0 - UV.x) POSITION = vec4(2.0, 2.0, 2.0, 1.0);   // the other destination
}
// what one sees through a pane of a rail car: d the look in the car's frame, dim its half width / 2, floor / 4, ceiling / 4. glow: how much of it shines by night
vec3 railCabin(vec3 p, vec3 d, vec3 dim, float who, float k, out float glow) {
  who = floor(who + 0.5); dim = floor(dim * 255.0 + 0.5) / 255.0;   // (varyings: a hair off from pixel to pixel, and the hashes would sparkle)
  float w = dim.x * 2.0 - 0.07, f = dim.y * 4.0, c = dim.z * 4.0; d += (vec3(1.0) - step(vec3(1e-4), abs(d))) * 2e-4;
  float sx = d.x > 0.0 ? 1.0 : -1.0, tx = max((sx * w - p.x) / d.x, 0.0), ty = max(((d.y > 0.0 ? c : f) - p.y) / d.y, 0.0), t = min(min(tx, ty), 12.0); vec3 q = p + d * t, col; glow = 0.5;
  if (t > 11.9) col = vec3(0.12);
  else if (ty < tx) { float s = d.y > 0.0 ? step(abs(abs(q.x) - w * 0.42), 0.09) : 0.0; col = d.y > 0.0 ? mix(vec3(0.45), vec3(0.9), s) : vec3(0.10, 0.10, 0.11); glow = 0.5 + 2.5 * s; }   // the ceiling and its lamps, the floor
  else { float b = q.y - f, o = step(0.95, b) * step(b, 1.75) * step(0.09, abs(fract(q.z / 1.3) - 0.5)); col = mix(vec3(0.42, 0.41, 0.38), vec3(0.55, 0.60, 0.65), o); glow = mix(0.5, 0.05, o); }   // the far wall and its windows
  if (abs(d.x) > 0.3) for (int i = 0; i < 2; i++) {   // two rows of seats, the far one first, some taken
    float X = sx * (i == 0 ? w - 0.45 : 0.45 - w), s = (X - p.x) / d.x; if (s <= 0.0 || s >= t) continue;
    vec3 h = p + d * s; float z = floor(h.z / 0.85), a = tr_hash(vec2(z + 40.0 + who * 23.0, floor(X * 7.0 + 0.5) + floor(dim.z * 255.0 + 0.5) * 0.37)) / (0.45 + 0.13 * mod(who * 3.0, 7.0)), u = h.z - (z + 0.5) * 0.85, b = h.y - f;
    if (b < 0.98 && abs(u) < 0.24) { col = vec3(0.05, 0.08, 0.14); glow = 0.35; }
    if (a < 0.45) { if (length(vec2(u, (b - 1.20 - a * 0.12) / 1.25)) < 0.095) { col = mix(vec3(0.10, 0.06, 0.04), vec3(0.50, 0.33, 0.25), step(0.12, a)); glow = 0.5; } else if (length(vec2(u, max(b - 0.88, 0.0) * 1.1)) < 0.21) { col = 0.05 + 0.35 * vec3(tr_hash(vec2(a, 1.0)), tr_hash(vec2(a, 2.0)), tr_hash(vec2(a, 3.0))); glow = 0.45; } }
  }
  if (k > 35.5) { col *= 0.5; glow *= 0.4; float s = -0.8 / min(d.z, -1e-3); if (k < 36.5 && d.z < -0.3) { vec3 h = p + d * s; float b = h.y - f; if (length(vec2(h.x, (b - 1.36) / 1.25)) < 0.10) col = vec3(0.45, 0.30, 0.22); else if (length(vec2(h.x, max(b - 1.02, 0.0) * 1.1)) < 0.23) col = vec3(0.03, 0.04, 0.07); else if (b < 0.85) col = vec3(0.03); } }   // the cab, darker, its driver
  return col;
}
void fragment() {
  float k = floor(vA.w + 0.5); vec3 ng = normalize(vN), v = normalize(tr_eye - vP); if (dot(ng, v) < 0.0) ng = -ng;
  float dirt = smoothstep(0.65, 0.1, vA.y) * (0.3 + 0.7 * tr_noise(vec2(vA.z * 7.0 + vA.x * 5.0, vA.y * 11.0)));
  TrMat m = tr_mat(vec3(0.02), 0.85); vec3 shine = vec3(0.0);
  if (k < 0.5) m.alb = mix(vec3(0.016), vec3(0.09, 0.08, 0.07), dirt * 0.5);                             // tyres, grips
  else if (k < 1.5) { m.alb = vec3(0.022, 0.018, 0.016) * (0.8 + 0.4 * tr_noise(vA.xz * 60.0)); m.rough = 0.55; }   // the saddle
  else if (k < 2.5) { m.alb = vec3(0.42, 0.42, 0.43) * (1.0 - 0.35 * dirt); m.rough = 0.42; m.metal = 0.75; m.mirror = 0.15; }   // cast alloy
  else if (k < 3.5) { m.alb = vec3(0.78, 0.79, 0.81) * (1.0 - 0.3 * dirt); m.rough = 0.12; m.metal = 1.0; m.mirror = 0.85; }   // chrome
  else if (k < 4.5) { m.alb = tr_lin(vB.rgb); m.rough = 0.35; m.metal = 0.1; m.coat = 1.0; }             // paint
  else if (k < 5.5) { m.alb = vec3(0.55); m.rough = 0.1; m.coat = 1.0; shine = vec3(1.0, 0.95, 0.82) * mix(0.5, 1.6, tr_night) * step(-0.5, vB.w); }
  else if (k < 6.5) { m.alb = vec3(0.35, 0.01, 0.01); m.rough = 0.15; m.coat = 1.0; shine = vec3(1.0, 0.03, 0.02) * max(vB.w * 1.6, tr_night * 0.6) * step(-0.5, vB.w); }
  else if (k < 7.5) { m.alb = vec3(0.6, 0.2, 0.01); m.rough = 0.15; m.coat = 1.0; }
  else if (k < 8.5) { m.alb = vec3(0.02); m.rough = 0.35; m.coat = 0.5; }                                 // black enamel
  else if (k < 9.5) { m.alb = vec3(0.7); m.rough = 0.5; }
  else if (k < 11.5) { m.alb = vec3(0.78, 0.70, 0.52); m.rough = 0.35; m.coat = 0.6; }                    // cable_car.hpp from here: cream paint
  else if (k < 12.5) { float g = tr_noise(vec2(vA.y * 90.0 + vA.x * 70.0, vA.z * 6.0)); m.alb = mix(vec3(0.13, 0.045, 0.014), vec3(0.24, 0.10, 0.035), g); m.rough = 0.3; m.coat = 0.8; }   // varnished wood
  else if (k < 13.5) { m.alb = vec3(0.82, 0.78, 0.62); m.rough = 0.5; shine = m.alb * tr_night * 0.12; }  // the line's boards, lit
  else if (k < 14.5) { m.alb = vec3(0.70, 0.46, 0.16); m.rough = 0.2; m.metal = 1.0; m.mirror = 0.6; }     // brass
  else if (k < 15.5) { m.alb = vec3(0.8); m.rough = 0.3; shine = vec3(1.0, 0.72, 0.38) * tr_night * 2.2; } // bulbs
  else if (k < 16.5) { m.alb = vec3(0.72, 0.48, 0.14); m.rough = 0.35; m.metal = 0.6; }                    // gold leaf
  else if (k < 17.5) { m.alb = vec3(0.36, 0.34, 0.30) * (0.94 + 0.12 * tr_noise(vA.xz * 5.0)) * (0.9 + 0.1 * smoothstep(0.02, 0.05, abs(fract(vA.z * 0.8) - 0.5))); m.rough = 0.9; }   // painted canvas
  else if (k < 19.5) { m.alb = vec3(0.80, 0.80, 0.77); m.rough = 0.15; m.coat = 1.0; }                     // white enamel poles
  else if (k < 20.5) { m.alb = vec3(0.16, 0.10, 0.06) * (0.7 + 0.6 * tr_noise(vec2(vA.x * 40.0, vA.z * 3.0))); m.rough = 0.8; }   // worn planks
  else if (k < 21.5) { m.alb = mix(vec3(0.03), vec3(0.09, 0.06, 0.04), dirt); m.rough = 0.6; m.metal = 0.3; }   // iron
  else if (k > 29.5) {   // rail_cars.hpp
    if (k < 30.5) { m.alb = mix(tr_lin(vB.rgb), vec3(0.09, 0.08, 0.07), dirt * 0.3); m.rough = 0.35; m.metal = 0.05; m.coat = 1.0; }   // its painted panels
    else if (k < 31.5) { m.alb = tr_lin(vB.rgb) * (0.8 + 0.3 * tr_noise(vA.xz * 4.0)); m.rough = 0.8; }  // the roof's flat paint
    else if (k < 32.5 || k > 35.5) { float g; vec3 c = railCabin(vA.xyz, normalize(vA.xyz - vE), vB.rgb, vB.w, k, g); m.alb = c * 0.3; m.rough = 0.9; m.coat = 1.0; shine = c * g * vec3(1.0, 0.88, 0.68) * tr_night * 0.8; }   // panes
    else if (k < 33.5) { m.alb = tr_lin(vB.rgb) * 0.6; m.rough = 0.4; shine = tr_lin(vB.rgb) * mix(0.3, 0.8, tr_night); }   // destination boards
    else if (k < 34.5) { m.alb = vec3(0.62, 0.63, 0.64) * (1.0 - 0.3 * dirt); m.rough = 0.28; m.metal = 1.0; m.mirror = 0.4; }   // bright metal strips
    else { m.alb = vec3(0.022); m.rough = 0.75; }                                                        // rubber
    k = 0.0;   // (not under a cable car's roof: the block below)
  }
  else if (k < 22.5) { m.alb = vec3(0.02, 0.015, 0.012); m.rough = 0.5; }                                 // lettering
  else if (k < 23.5) { m.alb = vec3(0.30, 0.155, 0.07) * (0.85 + 0.3 * tr_noise(vA.xz * 60.0)); m.rough = 0.5; }   // scooters.hpp from here: the seat's tan
  else if (k < 24.5) { if (mod(FRAGCOORD.x, 2.0) > 1.0 || mod(FRAGCOORD.y, 2.0) > 1.0) discard; m.alb = vec3(0.35, 0.40, 0.42); m.rough = 0.05; m.coat = 1.0; }   // a clear screen: one point in four
  else { m.alb = vec3(0.045, 0.046, 0.048) * (1.0 + 0.6 * dirt); m.rough = 0.6; }                          // unpainted plastic
  m.ao = mix(0.6, 1.0, smoothstep(0.05, 0.6, vA.y));
  if (k > 9.5 && k < 22.5 && vA.y > 0.7 && vA.y < 3.2 && abs(vA.x) < 1.13) {   // under a cable car's roof: the sky is half hidden, and its bulbs light it by night
    m.ao *= 0.6; shine += m.alb * vec3(1.0, 0.72, 0.38) * tr_night * 0.35 * (0.4 + 0.6 * smoothstep(0.7, 2.9, vA.y));
  }
  ALBEDO = tr_air(tr_lit(m, vP, ng, ng, v) + shine * tr_unexpose * LAMP_GAIN, vP);
}
