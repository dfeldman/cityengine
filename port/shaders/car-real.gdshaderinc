// car-real.gdshaderinc — the scanned-looking vehicles (Comrade1280's packs, CC BY 4.0; tools/cars, godot/src/cars_real.h): one mesh a vehicle, wheels and all, lit by traced.gdshaderinc.
// COLOR: r kind (17 glass, 27 skin, 28 lamps, /255), g skin layer /255, b 1 on a wheel, a the wheel's |x| * 120 / 255. UV2: the wheel's axle, y and z.
// custom: x paint (24 bit), y steering and spin, z light bits (1 brake, 2 * indicator, 8 head, 32 beacon, 64 sign, + 128 a driver, 256 one beside, 512 one behind, + 1024 x the driver's head: (z + 1) / 0.05, + 131072 x (y - 0.9) / 0.05), w livery tint (0 none, 1 Muni's red, 2 RATP's green, 3 the French police's stripes) + phase
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./car-people.gdshaderinc"
#include "./car-wear.gdshaderinc"
const float PAINT_ROUGH = 0.38;
const float PAINT_METAL = 0.15;
const float GLASS_F0 = 0.08;
const float LAMP_GAIN = 1.7;
const float GRIME = 0.35;       // road dirt on the sills
const vec3 MUNI = vec3(0.72, 0.07, 0.09);
const vec3 RATP = vec3(0.22, 0.60, 0.48);
varying vec4 vA;    // local place, kind
varying vec4 vB;    // paint, layer
varying vec4 vC;    // light bits, tint, phase, wheel
varying vec3 vD;    // who is in it (1, 2, 4), their heads' z and y
varying vec3 vP; varying vec3 vN; varying vec3 vL;
varying vec4 vE; varying vec4 vW;   // front and rear axle, front and rear end; a wheel's radius (0 on a wheel), seed, wear, 1 Paris + 2 looked after
varying vec3 vX; varying vec3 vY; varying vec3 vZ;
uniform sampler2DArray skins : filter_linear_mipmap_anisotropic, repeat_enable;
vec3 unpack(float v) { float r = floor(v / 65536.0), g = floor((v - r * 65536.0) / 256.0); return vec3(r, g, v - r * 65536.0 - g * 256.0) / 255.0; }
void vertex() {
  vec3 p = VERTEX, n = NORMAL; float st = floor(INSTANCE_CUSTOM.y / 1024.0) / 1000.0 - 1.0, sp = mod(INSTANCE_CUSTOM.y, 1024.0) / 1024.0 * 6.2831853;
  if (COLOR.b > 0.5) {
    float hub = COLOR.a * 255.0 / 120.0 * sign(p.x), c = cos(sp), s = sin(sp); vec3 d = p - vec3(hub, UV2.x, UV2.y);
    d = vec3(d.x, d.y * c - d.z * s, d.y * s + d.z * c); n = vec3(n.x, n.y * c - n.z * s, n.y * s + n.z * c);
    if (UV2.y > 0.0) { c = cos(st); s = sin(st); d = vec3(d.x * c + d.z * s, d.y, d.z * c - d.x * s); n = vec3(n.x * c + n.z * s, n.y, n.z * c - n.x * s); }
    p = d + vec3(hub, UV2.x, UV2.y);
  }
  vA = vec4(p, COLOR.r * 255.0); vB = vec4(unpack(INSTANCE_CUSTOM.x), COLOR.g * 255.0); float zb = floor(INSTANCE_CUSTOM.z + 0.5); vD = vec3(mod(floor(zb / 128.0), 8.0), mod(floor(zb / 1024.0), 128.0) * 0.05 - 1.0, (zb < 8388608.0 ? 1.0 : -1.0) * (mod(floor(zb / 131072.0), 64.0) * 0.05 + 0.9)); vC = vec4(mod(zb, 128.0), mod(floor(INSTANCE_CUSTOM.w), 4.0), fract(INSTANCE_CUSTOM.w), COLOR.b); vL = n;
  { float w4 = floor(INSTANCE_CUSTOM.w), a = floor(UV2.x), b = floor(-UV2.y); vE = vec4(fract(UV2.x) * 10.0, -fract(-UV2.y) * 10.0, a / 100.0, -b / 100.0); if (COLOR.b > 0.5) vE = vec4(UV2.y); vec3 q = floor(vB.rgb * 255.0 + 0.5);
    vW = vec4(COLOR.b > 0.5 ? 0.0 : COLOR.a, floor(fract(INSTANCE_CUSTOM.w) * 100.0 + 0.5) + mod(q.x + q.y * 3.0 + q.z * 7.0, 911.0), mod(floor(w4 / 8.0), 64.0) / 63.0, mod(floor(w4 / 4.0), 2.0) + 2.0 * floor(w4 / 512.0)); }
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(p, 1.0); vP = q.xyz; vN = mat3(w) * n; vX = w[0].xyz; vY = w[1].xyz; vZ = w[2].xyz;
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
}
void fragment() {
  float kind = vA.w, bits = floor(vC.x + 0.5), brake = mod(bits, 2.0), ind = mod(floor(bits / 2.0), 4.0), head = mod(floor(bits / 8.0), 2.0), beacon = mod(floor(bits / 32.0), 2.0), sgn = mod(floor(bits / 64.0), 2.0);
  vec3 ng = normalize(vN), v = normalize(tr_eye - vP), col; if (!FRONT_FACING) ng = -ng; float t = TIME + vC.z;
  CwCar cw = CwCar(vE, vW.x, vD.y + 1.22, vD.z + 0.17, floor(vW.y + 0.5), vW.z, mod(floor(vW.w + 0.5), 2.0), vD.x < 0.5 ? 1.0 : 0.0, step(1.5, vW.w)); float far = length(tr_eye - vP);
  if (kind < 20.0) {   // a pane: the street in it, and the cabin behind it (seats, a dash, the light of the far windows)
    vec3 e = tr_eye - vP, d = -normalize(vec3(dot(vX, e), dot(vY, e), dot(vZ, e))), o = vA.xyz, amb = tr_ambient(vP, ng), inside = vec3(0.012) * amb; vec3 head = vec3(vD.z > 0.0 ? -CP_SEAT_X : CP_SEAT_X, abs(vD.z), vD.y); float sill = head.y > 1.45 ? head.y - 0.42 : 0.93, floorY = sill - 0.15;
    float tx = d.x > 0.0 ? (0.8 - o.x) / max(d.x, 1e-3) : (-0.8 - o.x) / min(d.x, -1e-3); vec3 q = o + d * tx;
    if (tx > 0.25 && q.y > sill) inside = tr_ambient(vP, normalize(-v + vec3(0.0, 0.25, 0.0))) * 0.4 * smoothstep(sill, sill + 0.06, q.y);
    if (d.y < -0.02) { float k = (floorY - o.y) / d.y; vec3 s = o + d * k; if (k > 0.0 && k < tx) inside = vec3(0.035) * amb * (0.6 + 0.4 * tr_noise(s.xz * 9.0)); }
    for (int i = 0; i < 2; i++) { float k = (head.z - (i == 0 ? 0.17 : 1.03) - o.z) / (abs(d.z) < 1e-3 ? 1e-3 : d.z); vec3 s = o + d * k; float x = abs(abs(s.x) - 0.37); if (k > 0.02 && k < tx + 0.1 && ((x < 0.23 && s.y < head.y - 0.2) || (x < 0.12 && s.y < head.y + 0.02))) inside = vec3(0.045) * amb * (0.55 + 0.5 * smoothstep(head.y - 0.5, head.y, s.y)); }
    if (vD.x > 0.5) cp_people(o, d, head, vD.x, vC.z, amb, tx + 0.1, inside);
    col = tr_pane(vP, ng, ng, v, inside * 0.75, vec3(1.0), GLASS_F0); if (WEAR_ON > 0.5) col = cw_pane(col, cw, o, normalize(vL), amb, far);
  } else {
    vec4 s = texture(skins, vec3(UV, floor(vB.w + 0.5))); vec3 c = s.rgb, lin = tr_lin(c), shine = vec3(0.0); float paint = smoothstep(0.5, 0.7, s.a), rough = clamp(s.a * 2.0, 0.25, 0.95);
    if (kind > 27.5) {   // lamps: what each glass is, from its own colour and where it sits
      bool red = c.r > c.g * 2.0 && c.r > c.b * 2.0, amber = c.r > c.b * 2.0 && !red, blue = c.b > c.r * 1.5, up = vA.y > 1.35;
      float side = vA.x < 0.0 ? 1.0 : 2.0, blink = step(0.5, fract(t * 1.5));   // (x runs to the vehicle's right)
      if (up && (blue || red)) shine = (blue ? vec3(0.08, 0.2, 1.0) : vec3(1.0, 0.05, 0.03)) * beacon * step(0.5, fract(t * 2.3 + (vA.x > 0.0 ? 0.5 : 0.0))) * step(0.3, fract(t * 9.0)) * 3.0;
      else if (red) shine = vec3(1.0, 0.04, 0.02) * max(brake * 1.6, head * 0.5) * step(vA.z, 0.0);
      else if (amber) shine = vec3(1.0, 0.42, 0.02) * step(0.5, ind) * (ind > 2.5 || abs(ind - side) < 0.5 ? 1.0 : 0.0) * blink * 1.5;
      else if (vA.z > 0.5 && !up) shine = vec3(1.0, 0.95, 0.82) * head * 1.6 * smoothstep(0.35, 0.8, c.g);
      else if (up) shine = vec3(1.0, 0.95, 0.8) * sgn * tr_night;
      TrMat m = tr_mat(lin * 0.85, 0.15); m.coat = 1.0; if (WEAR_ON > 0.5) { float g = (1.0 - smoothstep(0.3, 1.0, vA.y)) * 0.5 * vW.z; m.alb = mix(m.alb, CW_GRIME_C, g); m.coat = 1.0 - 0.7 * vW.z; } col = tr_lit(m, vP, ng, ng, v) + lin * shine * tr_unexpose * LAMP_GAIN + shine * shine * tr_unexpose * 0.35 * LAMP_GAIN;
    } else {
      if (vC.y > 0.5 && vC.y < 2.5 && c.b > c.r * 1.25 && c.b > 0.15) { lin = tr_lin((vC.y < 1.5 ? MUNI : RATP) * clamp(c.b * 1.7, 0.2, 1.15)); paint = 1.0; }   // a bus in its city's own colours
      else lin = mix(lin, tr_lin(vB.rgb) * tr_lin(vec3(min(c.r * 1.13, 1.0))), paint);
      if (vC.y > 2.5 && paint > 0.5 && abs(vL.x) > 0.6) { if (vA.y > 0.70 && vA.y < 0.83) lin = vec3(0.004, 0.022, 0.20); else if (vA.y > 0.655 && vA.y < 0.68) lin = vec3(0.60, 0.006, 0.008); }   // along its doors
      bool coat = paint > 0.5 || (vC.w < 0.5 && rough < 0.55 && max(c.r, max(c.g, c.b)) > 0.25);
      float low = smoothstep(0.75, 0.2, vA.y) * GRIME * (0.4 + 0.6 * tr_noise(vec2(vA.z * 3.0, vA.y * 9.0) + vC.z * 40.0)); if (WEAR_ON > 0.5) low = 0.0; lin = mix(lin, vec3(0.12, 0.108, 0.09), low * (1.0 - vC.w * 0.5));
      TrMat m = tr_mat(lin, mix(rough, PAINT_ROUGH, paint)); if (coat) { m.coat = 1.0 - low; m.metal = PAINT_METAL * paint; }
      if (vC.w > 0.5 && c.g > 0.3) { m.metal = 0.8; m.rough = 0.3; m.mirror = 0.5; }   // alloy
      if (WEAR_ON > 0.5) { if (vC.w > 0.5) cw_wheel(m, cw, step(0.3, c.g), step(0.0, vE.x)); else { vec3 bend, ln = normalize(vL); float plate = (1.0 - paint) * smoothstep(0.35, 0.6, min(c.r, c.g)) * step(0.6, abs(ln.z)); cw_skin(m, cw, vA.xyz, ln, paint, plate, far, bend); if (dot(bend, bend) > 1e-6) ng = normalize(ng + vX * bend.x + vY * bend.y + vZ * bend.z); } }
      m.ao = mix(0.55, 1.0, smoothstep(0.05, 0.7, vA.y)); col = tr_lit(m, vP, ng, ng, v);
    }
  }
  ALBEDO = tr_air(col, vP);
}
