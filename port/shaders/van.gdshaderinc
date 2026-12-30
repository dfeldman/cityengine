// van.gdshaderinc: the port's own working vehicles (geo/work_vans.hpp: vans, step van, trucks): one mesh a vehicle, wheels and all, lit by traced.gdshaderinc.
// COLOR.r: the material (work_vans.hpp look()) / 255, gba its colour. UV: a wheel's axle, y and z, else 0. UV2: the front wheels' |x|; 1 + the trade a letter belongs to, else 0.
// custom, as car-real.gdshaderinc has it (cars_real.h put()): x paint, y steering and spin + 2097152 x trade, z light bits (64: it carries a trade's name) and who is in it, w 0 or 1 + the second paint, six bits a channel, + phase
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./car-people.gdshaderinc"
#include "./car-wear.gdshaderinc"
const float VAN_WEAR = 0.46;     // working-dirty, but cared for: from here ...
const float VAN_WEAR2 = 0.80;    // ... to here
uniform float grey_dust = 1.0;
uniform sampler2D sideTex : filter_linear_mipmap, repeat_disable;   // the deliveries' painted sides, 4 x 8 (tools/truck-sides.py)
uniform float sides_on = 0.0;
const float SIDE_PRINT = 0.92;   // how bright the print is
varying vec2 vS;    // a painted side: where in the sheet
const float LAMP_GAIN = 1.7;
const float GLASS_F0 = 0.08;
const float GRIME = 0.45;       // road dirt on the sills: these work for a living
varying vec4 vA;    // local place, material
varying vec4 vB;    // its colour, phase
varying vec3 vC;    // the second paint
varying vec4 vD;    // who is in it (1, 2, 4), their heads' z and y, light bits
varying vec3 vL; varying vec3 vX; varying vec3 vY; varying vec3 vZ;
varying vec3 vP; varying vec3 vN; varying vec3 vE;   // vE: the eye in the vehicle's own frame
vec3 unpack(float v) { float r = floor(v / 65536.0), g = floor((v - r * 65536.0) / 256.0); return vec3(r, g, v - r * 65536.0 - g * 256.0) / 255.0; }
void vertex() {
  vec3 p = VERTEX, n = NORMAL; float y4 = mod(INSTANCE_CUSTOM.y, 2097152.0), trade = floor(INSTANCE_CUSTOM.y / 2097152.0), st = floor(y4 / 1024.0) / 1000.0 - 1.0, sp = mod(y4, 1024.0) / 1024.0 * 6.2831853;
  if (UV.x > 0.001) {
    float hub = UV2.x * sign(p.x), c = cos(sp), s = sin(sp); vec3 d = p - vec3(hub, UV); d = vec3(d.x, d.y * c - d.z * s, d.y * s + d.z * c); n = vec3(n.x, n.y * c - n.z * s, n.y * s + n.z * c);
    if (UV.y > 0.0) { c = cos(st); s = sin(st); d = vec3(d.x * c + d.z * s, d.y, d.z * c - d.x * s); n = vec3(n.x * c + n.z * s, n.y, n.z * c - n.x * s); }
    p = d + vec3(hub, UV);
  }
  float k = floor(COLOR.r * 255.0 + 0.5), zb = floor(INSTANCE_CUSTOM.z + 0.5), w4 = floor(INSTANCE_CUSTOM.w), two = w4 - 1.0; vec3 paint = unpack(INSTANCE_CUSTOM.x), second = w4 < 0.5 ? paint : vec3(floor(two / 4096.0), mod(floor(two / 64.0), 64.0), mod(two, 64.0)) / 63.0;
  vA = vec4(p, k); vB = vec4(k < 1.5 || k > 15.5 ? paint : k < 2.5 ? second : COLOR.gba, fract(INSTANCE_CUSTOM.w)); vC = second; vD = vec4(mod(floor(zb / 128.0), 8.0), mod(floor(zb / 1024.0), 128.0) * 0.05 - 1.0, (zb < 8388608.0 ? 1.0 : -1.0) * (mod(floor(zb / 131072.0), 64.0) * 0.05 + 0.9), mod(zb, 128.0));
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(p, 1.0); vP = q.xyz; vN = mat3(w) * n; vL = n; vX = w[0].xyz; vY = w[1].xyz; vZ = w[2].xyz; vE = (CAMERA_POSITION_WORLD - MODEL_MATRIX[3].xyz) * mat3(MODEL_MATRIX);
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
  float pic = step(9.5, UV2.y), des = mod(trade + 8.0 * floor(fract(INSTANCE_CUSTOM.w) * 6.05), 32.0);   /* which of the 32 it carries: the same one all its life */ vS = (vec2(mod(des, 4.0), floor(des / 4.0)) + clamp(vec2(UV2.x, UV2.y - 10.0), 0.004, 0.996)) / vec2(4.0, 8.0);
  if (UV2.y > 0.5 && (zb - floor(zb / 128.0) * 128.0 < 63.5 || abs(pic - sides_on) > 0.5 || (pic < 0.5 && abs(UV2.y - 1.0 - trade) > 0.5))) POSITION = vec4(2.0, 2.0, 2.0, 1.0);   // another trade's letters: all three corners at one place
}
void fragment() {
  float k = floor(vA.w + 0.5), bits = floor(vD.w + 0.5), brake = mod(bits, 2.0), ind = mod(floor(bits / 2.0), 4.0), head = mod(floor(bits / 8.0), 2.0), beacon = mod(floor(bits / 32.0), 2.0), t = TIME + vB.w;
  vec3 ng = normalize(vN), v = normalize(tr_eye - vP), col; if (dot(ng, v) < 0.0) ng = -ng;
  float seed = floor(vB.w * 64.0 + 0.5), far = length(tr_eye - vP); CwCar cw = CwCar(vec4(0.0), 0.0, vD.y + 0.85, vD.z + 0.17, seed, mix(VAN_WEAR, VAN_WEAR2, tr_hash(vec2(seed * 1.7, 3.0))), grey_dust, vD.x < 0.5 ? 1.0 : 0.0, 1.0);
  if (k > 4.5 && k < 5.5) {   // a pane: the street in it, the cab behind it
    vec3 o = vA.xyz, d = normalize(o - vE), amb = tr_ambient(vP, ng), inside = vec3(0.012) * amb, hd = vec3(vD.z > 0.0 ? -CP_SEAT_X : CP_SEAT_X, abs(vD.z), vD.y); float sill = hd.y - 0.42, floorY = sill - 0.5;
    float tx = d.x > 0.0 ? (0.92 - o.x) / max(d.x, 1e-3) : (-0.92 - o.x) / min(d.x, -1e-3), wall = hd.z - 0.42; vec3 q = o + d * tx;
    if (tx > 0.25 && q.y > sill) inside = tr_ambient(vP, normalize(-v + vec3(0.0, 0.25, 0.0))) * 0.4 * smoothstep(sill, sill + 0.06, q.y);
    if (d.y < -0.02) { float g = (floorY - o.y) / d.y; vec3 s = o + d * g; if (g > 0.0 && g < tx) inside = vec3(0.03) * amb * (0.6 + 0.4 * tr_noise(s.xz * 9.0)); }
    if (vB.x > 0.5 && d.z < -0.01) { float g = (wall - o.z) / d.z; if (g > 0.0 && g < tx) { tx = g; inside = vec3(0.075) * amb; } }   // the wall between cab and load
    for (int i = 0; i < 2; i++) { if (i == 1 && vB.x > 0.5) break; float g = (hd.z - (i == 0 ? 0.17 : 1.03) - o.z) / (abs(d.z) < 1e-3 ? 1e-3 : d.z); vec3 s = o + d * g; float x = abs(abs(s.x) - 0.37); if (g > 0.02 && g < tx + 0.1 && ((x < 0.23 && s.y < hd.y - 0.2) || (x < 0.12 && s.y < hd.y + 0.02))) inside = vec3(0.045) * amb * (0.55 + 0.5 * smoothstep(hd.y - 0.5, hd.y, s.y)); }
    if (vD.x > 0.5) cp_people(o, d, hd, vB.x > 0.5 ? mod(floor(vD.x + 0.5), 4.0) : vD.x, vB.w, amb, tx + 0.1, inside);
    col = tr_pane(vP, ng, ng, v, inside * 0.75, vec3(1.0), GLASS_F0); if (WEAR_ON > 0.5) col = cw_pane(col, cw, o, normalize(vL), amb, far);
  } else {
    float dirt = tr_noise(vec2(vA.z * 3.0, vA.y * 9.0) + vB.w * 40.0), low = smoothstep(0.85, 0.2, vA.y) * GRIME * (0.4 + 0.6 * dirt) * (WEAR_ON > 0.5 && k < 4.5 ? 0.0 : 1.0); TrMat m = tr_mat(tr_lin(vB.rgb), 0.38); vec3 shine = vec3(0.0), glow = vec3(0.0); float side = vA.x < 0.0 ? 1.0 : 2.0, blink = step(0.5, ind) * (ind > 2.5 || abs(ind - side) < 0.5 ? 1.0 : 0.0) * step(0.5, fract(t * 1.5));   // (x runs to the vehicle's right)
    if (k < 3.5) { m.coat = 1.0 - low; m.metal = k < 2.5 ? 0.08 : 0.0; m.alb = mix(m.alb, vec3(0.12, 0.108, 0.09), low); }          // painted panels
    else if (k < 4.5) { m.rough = 0.7; m.alb = mix(m.alb, vec3(0.12, 0.108, 0.09), low); }                                       // plastic, rubber
    else if (k < 6.5) { m.alb = mix(vec3(0.018), vec3(0.09, 0.08, 0.07), dirt * 0.4); m.rough = 0.88; }                          // tyres
    else if (k < 7.5) { m.alb = vec3(0.45, 0.45, 0.46) * (1.0 - 0.45 * dirt); m.rough = 0.45; m.metal = 0.7; m.mirror = 0.1; }   // wheels
    else if (k < 8.5) { m.alb = vec3(0.6); m.rough = 0.12; m.coat = 1.0; glow = vec3(1.0, 0.95, 0.82) * head * 1.6; }
    else if (k < 9.5) { m.alb = vec3(0.30, 0.01, 0.01); m.rough = 0.15; m.coat = 1.0; glow = vec3(1.0, 0.04, 0.02) * max(brake * 1.4, head * 0.45); }
    else if (k < 10.5) { m.alb = vec3(0.55, 0.17, 0.01); m.rough = 0.15; m.coat = 1.0; glow = vec3(1.0, 0.42, 0.02) * (abs(vA.x) > 0.5 ? blink * 1.5 : head * 0.5); }   // indicators; the small ones over a truck's cab
    else if (k < 11.5) { m.alb = vec3(0.02, 0.06, 0.42); m.rough = 0.12; m.coat = 1.0; glow = vec3(0.08, 0.2, 1.0) * beacon * step(0.5, fract(t * 2.3 + (vA.x > 0.0 ? 0.5 : 0.0))) * step(0.3, fract(t * 9.0)) * 3.0; }   // the blue lamps
    else if (k < 12.5) { m.alb = vec3(0.6); m.rough = 0.15; m.coat = 1.0; }
    else if (k < 13.5) { m.alb = dot(vC, vec3(0.3, 0.6, 0.1)) > 0.45 ? vec3(0.012, 0.012, 0.016) : vec3(0.80, 0.78, 0.72); m.coat = 0.6; }   // the trade's name
    else if (k < 14.5) { m.alb = mix(vec3(0.02), vec3(0.07, 0.06, 0.05), dirt); m.rough = 0.9; }                                 // underneath
    else if (k > 16.5) { m.alb = mix(tr_lin(texture(sideTex, vS).rgb) * SIDE_PRINT, vec3(0.12, 0.108, 0.09), low * 0.7); m.rough = 0.42; m.coat = 0.5; }
    else if (k > 15.5) { m.alb = tr_lin(vB.rgb) * 0.6; m.rough = 0.3; m.coat = 1.0; glow = tr_lin(vB.rgb) * mix(0.25, 0.9, tr_night); }   // a taxi's sign
    else { m.alb = vec3(0.62, 0.63, 0.64) * (1.0 - 0.3 * low); m.rough = 0.3; m.metal = 1.0; m.mirror = 0.4; }                   // bright metal
    if (WEAR_ON > 0.5) { if (k < 4.5) { vec3 bend; cw_skin(m, cw, vA.xyz, normalize(vL), k < 3.5 ? 1.0 : 0.0, 0.0, far, bend); if (dot(bend, bend) > 1e-6) ng = normalize(ng + vX * bend.x + vY * bend.y + vZ * bend.z); } else if (k > 5.5 && k < 7.5) cw_wheel(m, cw, step(6.5, k), 1.0); }
    m.ao = mix(0.5, 1.0, smoothstep(0.05, 0.7, vA.y)) * step(-1.0, grey_dust);   /* (always 1; the switch off would leave the uniform unused, and the baker cannot do that) */ col = tr_lit(m, vP, ng, ng, v) + (glow + glow * glow * 0.35) * tr_unexpose * LAMP_GAIN;
  }
  ALBEDO = tr_air(col, vP);
}
