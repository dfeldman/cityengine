#define ENGINE_SHADOW
shader_type spatial;
render_mode unshaded, cull_back, fog_disabled;
// lit by shaders/traced.gdshaderinc: lacquer that mirrors the street, panes with a cabin behind them, bright trim
#define TRACED_DONE 1
const float PAINT_COAT = 1.0, GLASS_F0 = 0.09, GLASS_TINT = 0.75, GLASS_BOW_X = 0.22, GLASS_BOW_Y = 0.45, GLASS_BOW_Z = 0.07, SEAT_FRONT = 0.15, SEAT_BACK = -0.75, LAMP_GAIN = 1.6;
#include "res://shaders/port/car-people.gdshaderinc"
varying vec4 vPackA; varying vec4 vPackB;   // (16 varyings is all a stage has, and shdc crashes past them)
#define vLetter vPackA.x
#define vGlass vPackA.y
#define vAO vPackA.z
#define vBands vPackA.w
#define vPainted vPackB.x
#define vChecker vPackB.y
#define vPeople vPackB.z
#define vHead vPackB.w
varying vec3 vToX; varying vec3 vToY; varying vec3 vToZ;
varying vec3 vWPos; varying vec3 vWN;
#define LETTERS
uniform float night = 0.0;
#ifdef LETTERS
uniform sampler2D letters : filter_linear;
#endif
varying vec2 vUV2; 
varying vec3 vBase; varying vec3 vEmit; 
varying vec3 vLocal; varying vec3 vLocalN;  varying vec3 vPaint2;
vec3 unpack(float v) { float r = floor(v / 65536.0); float g = floor((v - r * 65536.0) / 256.0); float b = v - r * 65536.0 - g * 256.0; return vec3(r, g, b) / 255.0; }
float flash(float t, float hz) { return step(0.5, fract(t * hz)); }
bool isr(float r, float k) { return abs(r - k) < 0.5; }
void vertex() {
  float role = UV.x;
  vec3 paint = unpack(INSTANCE_CUSTOM.x);
  vec3 paint2 = unpack(INSTANCE_CUSTOM.y);
  float fl = INSTANCE_CUSTOM.z;
  float brake = mod(fl, 2.0);
  float ind = mod(floor(fl / 2.0), 4.0);
  float head = mod(floor(fl / 8.0), 2.0);
  float reverse = mod(floor(fl / 16.0), 2.0);
  float beacon = mod(floor(fl / 32.0), 2.0);
  float signOn = mod(floor(fl / 64.0), 2.0);
  float zb = floor(INSTANCE_CUSTOM.z + 0.5); vPeople = mod(floor(zb / 128.0), 8.0); vHead = mod(floor(zb / 1024.0), 128.0) + 128.0 * floor(zb / 131072.0);   // (cars_real.h put())
  float w = INSTANCE_CUSTOM.w;
  vBands = floor(w) / 100.0;
  float phase = fract(w);
  vLocal = VERTEX; vLocalN = NORMAL; vPaint2 = paint2;
  vWPos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; vWN = normalize(mat3(MODEL_MATRIX) * NORMAL);
  vToX = MODEL_MATRIX[0].xyz; vToY = MODEL_MATRIX[1].xyz; vToZ = MODEL_MATRIX[2].xyz;
  vPainted = (isr(role, 1.0) || isr(role, 2.0) || isr(role, 3.0)) ? 1.0 : 0.0;
  vChecker = isr(role, 12.0) ? 1.0 : 0.0;
  vUV2 = UV2;
  vLetter = (isr(role, 14.0) || isr(role, 15.0) || isr(role, 16.0)) ? 1.0 : 0.0;   // lettering: letters.ts, the atlas's alpha cuts the letterforms out of the label's quad
  vAO = mix(1.0, mix(0.62, 1.0, smoothstep(0.08, 0.8, VERTEX.y)), COLOR.a);
  vec3 base = COLOR.rgb;
  vec3 emit = vec3(0.0);
  vGlass = 0.0;
  float blink = flash(TIME + phase, 1.5);
  float strobe = flash(TIME + phase, 2.5);
  bool left = abs(ind - 1.0) < 0.5 || abs(ind - 3.0) < 0.5;
  bool right = abs(ind - 2.0) < 0.5 || abs(ind - 3.0) < 0.5;
  if (isr(role, 1.0)) base = paint;
  else if (isr(role, 2.0)) base = vBands > 10.5 ? paint : paint2;
  else if (isr(role, 3.0)) vGlass = 1.0;
  else if (isr(role, 4.0)) emit = vec3(1.0, 0.96, 0.82) * head * 1.3;
  else if (isr(role, 5.0)) emit = vec3(1.0, 0.04, 0.02) * max(brake * 1.5, head * 0.45);
  else if (isr(role, 6.0)) emit = left ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : vec3(0.0);
  else if (isr(role, 7.0)) emit = right ? vec3(1.0, 0.42, 0.0) * blink * 1.25 : vec3(0.0);
  else if (isr(role, 8.0)) emit = vec3(reverse);
  else if (isr(role, 9.0)) emit = normalize(COLOR.rgb) * beacon * strobe * 1.8;
  else if (isr(role, 10.0)) emit = normalize(COLOR.rgb) * beacon * (1.0 - strobe) * 1.8;
  else if (isr(role, 11.0)) emit = COLOR.rgb * max(signOn, night) * 0.9;
  else if (isr(role, 13.0)) emit = vec3(0.15, 1.0, 0.35) * max(signOn, night) * 1.4;
  else if (isr(role, 15.0)) base = paint;
  else if (isr(role, 16.0)) base = paint2;
  vBase = base; vEmit = emit;
}
void fragment() {
  vec3 base = vBase; float glass = vGlass;
#ifdef LETTERS
  if (vLetter > 0.5 && texture(letters, vUV2).a < 0.5) discard;
#endif
  if (vChecker > 0.5) { vec2 c = floor(vec2(vLocal.z, vLocal.y) / 0.06); base = mod(c.x + c.y, 2.0) < 0.5 ? vec3(0.06) : vec3(0.95); }
  if (vBands > 10.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6) {
    float H = vBands - 10.0, y = vLocal.y;
    float belt = 0.29 * H;
    if (vLocalN.z > 0.7) { if (y < belt - 0.02) base = vPaint2; }
    else if (y > belt + 0.03 && y < H - 0.42) { glass = 1.0; }
    else if (y >= H - 0.42 && glass > 0.5) { glass = 0.0; }
    else if (y > 0.1 && y < 0.24 * H) { base = vPaint2; glass = 0.0; }
    if (vLocalN.z <= 0.7 && glass < 0.5 && y < belt + 0.03 && vLocal.z > 4.6) base = vPaint2;
  } else if (vBands > 0.5 && vPainted > 0.5 && abs(vLocalN.y) < 0.6 && vLocalN.z < 0.7) {
    float H = vBands, y = vLocal.y;
    bool top = y > 0.71 * H && y < 0.87 * H;
    bool skirt = y > 0.1 && y < 0.27 * H;
    if (top || skirt) { base = vec3(0.8, 0.1, 0.09); glass = 0.0; }
    else if (y >= 0.87 * H && glass > 0.5) { base = vec3(0.7, 0.71, 0.72); glass = 0.0; }
  }
  const vec3 Z = vec3(1.0, 1.0, -1.0);   // (the traced light's frame)
  vec3 p = vWPos * Z, ng = normalize(vWN) * Z, v = normalize(tr_eye - p); if (!FRONT_FACING) ng = -ng;
  vec3 col;
  if (glass > 0.5) {   // a bowed pane that mirrors the street, over what is inside: seats, a dash, and the light of the far windows
    vec3 bow = vec3(vLocal.x * GLASS_BOW_X, (vLocal.y - 1.0) * GLASS_BOW_Y, vLocal.z * GLASS_BOW_Z); vec3 ln = normalize(vLocalN); bow -= ln * dot(bow, ln);
    vec3 n = normalize(ng + (vToX * bow.x + vToY * bow.y + vToZ * bow.z) * Z);
    vec3 e = (tr_eye - p) * Z, d = -normalize(vec3(dot(vToX, e), dot(vToY, e), dot(vToZ, e))), o = vLocal, amb = tr_ambient(p, ng); vec3 inside = vec3(0.012) * amb;
    float hw = 0.78, tx = d.x > 0.0 ? (hw - o.x) / max(d.x, 1e-3) : (-hw - o.x) / min(d.x, -1e-3); vec3 q = o + d * tx;
    if (tx > 0.25 && q.y > 0.95) inside = (tr_ambient(p, normalize(-v + vec3(0.0, 0.25, 0.0))) * 0.42) * smoothstep(0.95, 1.0, q.y);   // clean through and out of the other side
    if (d.y < -0.02) { float t = (0.78 - o.y) / d.y; vec3 s = o + d * t; if (t > 0.0 && t < tx) inside = vec3(0.035, 0.034, 0.034) * amb * (0.6 + 0.4 * tr_noise(s.xz * 9.0)); }
    for (int i = 0; i < 2; i++) {   // the seats' backs and headrests, front row and back row
      float t = ((i == 0 ? SEAT_FRONT : SEAT_BACK) - o.z) / (abs(d.z) < 1e-3 ? 1e-3 : d.z); vec3 s = o + d * t; float x = abs(s.x) - 0.37;
      if (t > 0.02 && t < tx + 0.1 && ((abs(x) < 0.23 && s.y < 1.02) || (abs(x) < 0.12 && s.y < 1.22))) inside = vec3(0.045, 0.043, 0.042) * amb * (0.55 + 0.5 * smoothstep(0.7, 1.2, s.y));
    }
    if (vPeople > 0.5) { float hh = floor(vHead + 0.5); cp_people(o, d, vec3(hh < 8192.0 ? -CP_SEAT_X : CP_SEAT_X, mod(floor(hh / 128.0), 64.0) * 0.05 + 0.9, mod(hh, 128.0) * 0.05 - 1.0), floor(vPeople + 0.5), fract(0.5 + dot(vPaint2, vec3(3.1, 7.7, 5.3))), amb, tx + 0.1, inside); }
    col = tr_pane(p, ng, n, v, inside * GLASS_TINT + vEmit * tr_unexpose, vec3(1.0), GLASS_F0);
  } else {
    TrMat m = tr_mat(tr_lin(base), 0.45); m.ao = vAO; float hi = max(base.r, max(base.g, base.b)), lo = min(base.r, min(base.g, base.b));
    if (vPainted > 0.5) { m.coat = PAINT_COAT; m.rough = 0.4; m.metal = 0.18; }
    else if (hi > 0.6 && hi - lo < 0.08 && vLetter < 0.5) { m.metal = 0.85; m.rough = 0.28; m.mirror = 0.6; }   // bright trim and alloy wheels
    else if (hi < 0.2) m.rough = 0.8;   // tyres, grilles
    col = tr_lit(m, p, ng, ng, v);
  }
  col += tr_lin(min(vEmit, vec3(1.0))) * tr_unexpose * max(1.0, max(vEmit.r, vEmit.g)) * LAMP_GAIN;
  ALBEDO = tr_air(col, p);
}