// boat-water.gdshader: the water round one of the port's own boats (godot/src/boats_own.h): her picture in it, the foam at her stem and the wake behind. The water's own shader mirrors only the city's grid.
// The mesh is a square, -1 to 1. custom: x the hull's colour, y what stands on deck, 24 bits each; z length x 10 + 2048 x (beam x 10) + 524288 x shape (0 barge, 1 trip boat, 2 yacht, 3 catamaran, 4 a square float); w speed x 10 + 256 x (freeboard x 10) + 16384 x (roof's height x 5) + 2097152 with sails up
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
#include "./water-body.gdshaderinc"
const float WAKE_LEN = 5.0;     // s of way: how long the churned water stays white
const float FOAM = 0.85;
const float RIPPLE = 0.045;     // how the small waves tear her picture
const float KELVIN = 0.34;      // the slope of the two arms of the V
varying vec4 vA;    // the place in the boat's frame, x and z; half length, half beam
varying vec4 vB;    // speed, freeboard, roof, shape
varying vec3 vC; varying vec4 vD;   // the hull's colour; the deck house's, sails
varying vec3 vP; varying vec2 vZ;   // where she points
vec3 unpack(float v) { float r = floor(v / 65536.0), g = floor((v - r * 65536.0) / 256.0); return vec3(r, g, v - r * 65536.0 - g * 256.0) / 255.0; }
void vertex() {
  float z = floor(INSTANCE_CUSTOM.z + 0.5), w = floor(INSTANCE_CUSTOM.w + 0.5), L = mod(z, 2048.0) / 20.0, B = mod(floor(z / 2048.0), 256.0) / 20.0, sp = mod(w, 256.0) / 10.0, fb = mod(floor(w / 256.0), 64.0) / 10.0, top = mod(floor(w / 16384.0), 128.0) / 5.0, sail = floor(w / 2097152.0), form = floor(z / 524288.0); if (form > 4.5) { L *= 2.0; B *= 2.0; form = 1.0; }   // 5: a ship over 200 m, sent at half her size
 
  float far_ = max(top * 3.5, 8.0) + sail * 26.0, tail = L + (sp > 0.05 ? sp * WAKE_LEN * 2.4 + 6.0 : far_), wide = B + max(far_, sp > 0.05 ? (tail + L) * KELVIN + 2.0 : 0.0);
  vec2 q = vec2(VERTEX.x * wide, VERTEX.z > 0.0 ? L + far_ : -tail); vA = vec4(q, L, B); vB = vec4(sp, fb, top, form); vC = tr_lin(unpack(INSTANCE_CUSTOM.x)); vD = vec4(tr_lin(unpack(INSTANCE_CUSTOM.y)), sail);
  mat4 M = bjs_F * MODEL_MATRIX; vec4 p = M * vec4(q.x, 0.0, q.y, 1.0); vP = p.xyz; vZ = normalize((M * vec4(0.0, 0.0, 1.0, 0.0)).xz); vec3 e = CAMERA_POSITION_WORLD * vec3(1.0, 1.0, -1.0); p.xyz = e + (p.xyz - e) * 0.9985;   // (a hair nearer: over the water it lies on, however far)
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * p;
}
float waves(vec2 p) { return sin(p.x * 0.7 + TIME * 0.9) * 0.5 + sin(p.y * 0.53 - TIME * 0.7) * 0.35 + sin((p.x + p.y) * 1.7 + TIME * 1.6) * 0.15; }   // (water-material.gdshaderinc's)
float plan(float z) {   // how wide she is there: 0 past her ends
  float u = z / vA.z, k = vB.w, a, w; if (abs(u) >= 1.0) return 0.0; if (k > 3.5) return vA.w;
  if (u > 0.0) { a = k < 0.5 ? 0.80 : k < 1.5 ? 0.62 : k < 2.5 ? 0.0 : 0.62; a = clamp((u - a) / (1.0 - a), 0.0, 1.0); w = pow(1.0 - pow(a, k < 0.5 ? 2.5 : 1.9), k < 0.5 ? 0.45 : k < 1.5 ? 0.65 : 0.95); }
  else { a = k < 0.5 ? 0.76 : k < 2.5 ? 0.6 : 0.95; float s = k < 0.5 ? 0.0 : k < 1.5 ? 0.8 : k < 2.5 ? 0.6 : 1.0; a = clamp((-u - a) / (1.0 - a), 0.0, 1.0); w = s + (1.0 - s) * pow(1.0 - a * a, 0.45); }
  return w * vA.w;
}
void fragment() {
  vec2 q = vA.xy; float L = vA.z, B = vA.w, sp = vB.x, fb = vB.y, top = vB.z, sail = floor(vD.w + 0.5), w = plan(q.y), d = abs(q.x) - w; if (w > 0.1 && d < -0.35) discard;
  vec2 g = vP.xz * 0.35; float e = 0.35, h0 = waves(g); vec3 up = vec3(0.0, 1.0, 0.0), n = normalize(vec3(waves(g + vec2(e, 0.0)) - h0, 6.0, waves(g + vec2(0.0, e)) - h0)); float away = distance(vP, tr_eye); vec3 view = normalize(vP - tr_eye);
  vec2 X = vec2(vZ.y, -vZ.x); float ax = dot(vec2(1.0, 0.0), X), zz = L - q.y, arm = B * 0.6 + zz * KELVIN, a = 0.0, foam = 0.0, kel = 0.0;
  if (sp > 0.05) {
    float far_ = zz / max(sp * WAKE_LEN + L, 1.0), way = clamp(sp / 5.0, 0.25, 1.0), ns = tr_noise(vP.xz * 1.7) * 0.40 + tr_noise(vP.xz * 4.3 + 7.0) * 0.32 + tr_noise(vP.xz * 11.0) * 0.28, back = -L - q.y;
    float ridge = B * 0.25 + zz * 0.20, bow = exp(-pow((abs(q.x) - max(w, ridge)) / (0.22 + zz * 0.035), 2.0)) * exp(-zz / (2.0 + sp * 1.1)) * step(0.0, zz + 0.3), wash = smoothstep(0.55, 0.0, d) * step(0.0, d + 0.4) * step(abs(q.y), L) * 0.55;
    float half_ = B * 0.62 + max(back, 0.0) * 0.045, churn = back > -0.4 ? smoothstep(half_, half_ * 0.55, abs(q.x)) * exp(-max(back, 0.0) / (sp * WAKE_LEN)) : 0.0;
    foam = clamp(smoothstep(0.42, 0.85, ns + bow * 0.75 - 0.05) * bow * 1.3 + smoothstep(0.35, 0.8, ns + 0.1) * wash * way + smoothstep(0.35, 0.95, ns + churn * 0.25) * churn * 0.7, 0.0, 1.0) * FOAM * way;
    float across = abs(q.x) - arm; kel = exp(-pow(across / (1.0 + zz * 0.06), 2.0)) * smoothstep(1.35, 0.3, far_) * step(0.0, zz) * way; float s = sin(across * 2.0 + zz * 0.9), t = back > 0.0 ? smoothstep(arm, arm * 0.6, abs(q.x)) * exp(-back / (sp * 9.0)) * way * 0.5 : 0.0, s2 = sin(back * 9.8 / max(sp * sp, 1.0));
    vec2 tilt = X * sign(q.x) * s * kel * 0.16 + vZ * (s * kel * 0.10 + s2 * t * 0.14); n = normalize(n + vec3(tilt.x, 0.0, tilt.y)); kel = max(kel, t); a = max(foam, smoothstep(0.02, 0.4, kel));
  }
  vec3 r = reflect(view, normalize(mix(n, up, 0.5))); r.y = max(abs(r.y), 0.012); float hl = max(length(r.xz), 1e-3); vec2 dir = vec2(dot(r.xz, X), dot(r.xz, vZ)) / hl; float wob = sin(dot(vP.xz, vec2(2.3, 1.1)) + TIME * 1.9) + sin(dot(vP.xz, vec2(-1.3, 3.7)) - TIME * 2.3) + sin(dot(vP.xz, vec2(5.1, -4.3)) + TIME * 3.1); dir = normalize(dir + vec2(-dir.y, dir.x) * wob * RIPPLE); float rise = r.y / hl * (1.0 + wob * RIPPLE * 1.5), hit = 0.0; vec3 seen = vec3(0.0);
  vec3 side = normalize(vec3(-r.x, 0.0, -r.z)), light = tr_ambient(vP + up, side) + tr_sun * max(dot(side, tr_sunDir), 0.0) * 0.8 * tr_sunSeen(vP + up * 1.5 - vec3(r.x, 0.0, r.z) * 0.5, side, false);
  float reach_ = min(max(top, fb) / rise, L * 2.0 + B * 4.0), s = max(max(d, abs(q.y) - L), 0.02) * 0.8, much = 0.94;
  for (int i = 0; i < 26; i++) {   // along the mirrored ray, over the water, to her side: each step as long as the way is surely clear
    if (s > reach_) break; vec2 c = q + dir * s; float gap = max(abs(c.x) - plan(c.y), abs(c.y) - L); if (gap > 0.04) { s += max(gap * 0.8, 0.04); continue; }
    float y = s * rise, z = c.y / L; bool house = vB.w < 0.5 ? (z < -0.44 && z > -0.60) : vB.w < 1.5 ? z < 0.56 && z > -0.70 : vB.w < 2.5 ? z > -0.4 && z < 0.4 : vB.w < 3.5 ? z < 0.55 && z > -0.72 : z < 0.68 && z > -0.88; float roof = house ? top : vB.w < 0.5 ? fb + 0.45 : fb;
    if (y < roof) { seen = y < 0.12 ? vC * 0.3 : y < fb ? vC : vD.rgb; seen *= light; hit = 1.0; if (y > fb && house && vB.w > 0.5) { float win = vB.w > 2.5 ? 0.45 : vB.w < 1.5 ? 1.0 : 0.0; seen = mix(seen, vec3(0.03) * light + tr_show(vec3(1.0, 0.72, 0.42)) * tr_night * (0.12 + 0.16 * tr_noise(vec2(z * 40.0, y * 3.0))), win); if (vB.w < 1.5) much = (0.35 + 0.4 * tr_night) * smoothstep(0.0, 0.06, min(0.56 - z, z + 0.70)) * smoothstep(1.0, 0.8, (y - fb) / (top - fb)); } if (y > fb && vB.w > 1.5) much = 0.75 * smoothstep(1.0, 0.45, (y - fb) / max(top - fb, 0.1)) * smoothstep(0.0, 0.10, min(0.55 - z, z + 0.72)); break; }
    s += B * 0.25;
  }
  if (hit < 0.5 && sail > 0.5 && abs(dir.x) > 0.02) { float t = -q.x / dir.x; vec2 c = q + dir * t; float y = t * rise, H = L * 2.55, f = (y - 1.6) / H; float in_ = min(mix(L * 0.95, L * 0.2, f) - c.y, c.y - mix(-L * 0.65, L * 0.15, f)); if (t > 0.0 && f > 0.0 && f < 0.7 && in_ > 0.0) { much = 0.55 * smoothstep(0.7, 0.1, f) * smoothstep(0.0, 0.8, in_); seen = vec3(0.72, 0.71, 0.66) * light; if (sail > 1.5) seen *= vec3(0.55, 0.14, 0.06); hit = 1.0; } }
  float F = 0.02 + 0.98 * pow(1.0 - clamp(dot(-view, n), 0.0, 1.0), 5.0), sun = tr_sunSeen(vP, up, true); F = clamp(F, 0.0, water_most(vP)); vec3 lit = tr_sun * max(tr_sunDir.y, 0.0) * sun + tr_ambient(vP, up), body = water_body(vP, away) * lit;
  vec3 rr = reflect(view, n); rr.y = max(abs(rr.y), 0.015); if (hit < 0.5) seen = kel > 0.02 ? tr_mirror(vP + up * 0.1, normalize(rr)) : vec3(0.0); a = max(a, hit * much);
  vec3 c = mix(body, seen, F); float shade_ = d < 0.8 && w > 0.1 ? 0.45 * smoothstep(0.8, 0.0, d) : 0.0; if (shade_ > a) { a = shade_; c = body * 0.4; } c = mix(c, vec3(0.80, 0.84, 0.86) * lit, foam);
  if (a < 0.01) discard; ALBEDO = tr_air(c, vP); ALPHA = a;
}
