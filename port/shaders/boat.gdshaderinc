// boat.gdshaderinc: the port's own boats (geo/boat_fleet.hpp), drawn by godot/src/boats_own.h, lit by traced.gdshaderinc.
// COLOR.r: the material (boat_fleet.hpp Stuff) / 255, gba its colour. UV: 1 indoors; a line ashore's fraction, or what tells a window from the next. UV2.y: who shows it (Code), 0 all.
// custom: x the hull's colour, y the trim's, 24 bits each; z the name + 8 x side of the quay (1 +x, 2 -x) + 32 under way + 64 x the quay's rise + 4096 x its distance, eighths of a metre; w phase
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float LAMP_GAIN = 1.7;
const float NAVY_RUST = 0.38;   // ... and the grey warship, kept better
const float RUST = 0.55;        // how far the steel hulls have rusted
const float CABIN_LIT = 0.38;   // the light in a saloon by night
varying vec4 vA;    // local place, material
varying vec4 vB;    // its colour, phase
varying vec4 vC;    // indoors, the window's own number, under way
varying vec3 vP; varying vec3 vN; varying vec3 vL;   // vL: the side in the boat's own frame
vec3 unpack(float v) { float r = floor(v / 65536.0), g = floor((v - r * 65536.0) / 256.0); return vec3(r, g, v - r * 65536.0 - g * 256.0) / 255.0; }
void vertex() {
  vec3 p = VERTEX; float k = floor(COLOR.r * 255.0 + 0.5), code = floor(UV2.y + 0.5), z = floor(INSTANCE_CUSTOM.z + 0.5), name = mod(z, 8.0), side = mod(floor(z / 8.0), 4.0), way = mod(floor(z / 32.0), 2.0);
  if (code > 9.5 && code < 11.5) { p.x += (code < 10.5 ? 1.0 : -1.0) * UV.y * (floor(z / 4096.0) / 8.0 + 0.9); p.y += UV.y * mod(floor(z / 64.0), 64.0) / 8.0; }
  vA = vec4(p, k); vB = vec4(k < 1.5 || (k > 20.5 && k < 21.5) ? unpack(INSTANCE_CUSTOM.x) : k < 2.5 ? unpack(INSTANCE_CUSTOM.y) : COLOR.gba, fract(INSTANCE_CUSTOM.w)); vC = vec4(UV, way, 0.0); vL = NORMAL;
  mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(p, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL;
  POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q;
  if ((code > 0.5 && code < 6.5 && abs(code - 1.0 - name) > 0.5) || (code > 9.5 && code < 11.5 && abs(code - 9.0 - side) > 0.5) || (code > 11.5 && code < 12.5 && way < 0.5) || (code > 12.5 && way > 0.5)) POSITION = vec4(2.0, 2.0, 2.0, 1.0);
}
void fragment() {
  float k = floor(vA.w + 0.5), ph = floor(vB.w * 100.0 + 0.5) / 100.0; vec3 ng = normalize(vN), v = normalize(tr_eye - vP), o = vA.xyz; float px = max(length(fwidth(o)), 1e-4), away = distance(vP, tr_eye); if (dot(ng, v) < 0.0) ng = -ng; vec3 n = ng;
  TrMat m = tr_mat(tr_lin(vB.rgb), 0.4); vec3 shine = vec3(0.0); float side = step(abs(normalize(vL).y), 0.75), wet = smoothstep(0.32, 0.05, o.y + 0.10 * tr_noise(vec2(o.z * 1.7, ph * 40.0)));
  if (k < 2.5) {   // painted steel: plates and rivets, rust run down from above, weed at the water
    m.coat = 0.55; float a = tr_noise(vec2(o.z * 5.0 + ph * 90.0, o.y * 0.7)), b = tr_noise(vec2(o.z * 1.3 + ph * 50.0, o.y * 0.35 + 7.0)), run = smoothstep(0.62, 0.95, a * 0.6 + b * 0.55) * RUST * side;
    if (k < 1.5) { float s = abs(fract(o.z / 4.8 + 0.5) - 0.5) * 4.8, r = length(vec2(abs(s - 0.045), abs(fract(o.y / 0.10) - 0.5) * 0.10)), h = length(vec2(abs(abs(o.y - 0.78) - 0.03), abs(fract(o.z / 0.10) - 0.5) * 0.10)), f = smoothstep(0.045, 0.012, px); m.alb *= 1.0 - 0.35 * smoothstep(0.008 + px, 0.003, s) * smoothstep(0.12, 0.02, px); m.alb *= 1.0 + f * 0.5 * (smoothstep(0.016, 0.010, min(r, h)) - 0.5 * smoothstep(0.022, 0.016, min(r, h))); }
    m.alb *= 0.86 + 0.28 * tr_noise(o.zy * vec2(0.8, 1.6) + ph * 30.0); m.alb = mix(m.alb, vec3(0.10, 0.042, 0.018) * (0.6 + 0.8 * a), run * 0.7); m.rough = mix(0.4, 0.85, run); m.coat *= 1.0 - run;
    m.alb = mix(m.alb, vec3(0.045, 0.055, 0.03), wet * 0.8); m.coat *= 1.0 - wet;
  }
  else if (k < 3.5) { m.coat = 0.7; m.rough = 0.35; m.alb *= 0.90 + 0.2 * tr_noise(vec2(o.z * 6.0 + o.x * 5.0, o.y * 1.2) + ph * 30.0); }
  else if (k < 4.5) { m.rough = 0.78; m.alb *= 0.8 + 0.4 * tr_noise(o.xz * 9.0 + o.y * 7.0); }
  else if (k < 5.5) {   // a window that shows only its curtain, or a light behind it
    float w = floor(vC.y * 60.0 + 0.5) / 60.0, h = tr_hash(vec2(w * 91.0, ph * 71.0)), lit = step(h, vB.r); vec3 cur = mix(vec3(0.45, 0.42, 0.36), vec3(0.30, 0.18, 0.12), fract(h * 7.0)) * (0.7 + 0.3 * sin(o.z * 60.0)); m.alb = mix(vec3(0.02), cur * 0.5, step(0.6, fract(h * 13.0))); m.rough = 0.1; m.coat = 1.0; shine = tr_warm(fract(h * 5.0)) * (0.35 + m.alb) * lit * tr_night * 0.8;
  }
  else if (k < 6.5) { m.alb = mix(vec3(0.016, 0.014, 0.013), vec3(0.07, 0.045, 0.03), tr_noise(o.zy * vec2(3.0, 9.0) + ph * 20.0) * 0.6); m.alb = mix(m.alb, vec3(0.03, 0.05, 0.02), wet * 0.7); m.rough = mix(0.7, 0.25, wet); }   // tar
  else if (k < 7.5) { float b = o.x / 0.115, e = abs(fract(b) - 0.5), t = tr_hash(vec2(floor(b), floor(o.z / 3.1 + tr_hash(vec2(floor(b), 3.0)))) ); m.alb *= (0.72 + 0.5 * t) * (0.85 + 0.3 * tr_noise(vec2(o.z * 2.0, b * 5.0))); m.alb *= 1.0 - 0.65 * smoothstep(0.44 - px * 4.0, 0.49, e) * smoothstep(0.12, 0.02, px); m.rough = 0.7; }   // planks
  else if (k < 8.5) { m.alb *= 0.65 + 0.7 * tr_noise(vec2(o.y * 3.0 + o.z * 0.6, (o.x + o.z) * 26.0)); m.rough = 0.35; m.coat = 1.0; }   // varnish
  else if (k < 9.5) { m.rough = 0.3; m.metal = 1.0; m.mirror = 0.35; }
  else if (k < 10.5) { m.alb *= 0.65 + 0.7 * tr_noise(o.xz * 11.0 + o.y * 13.0); m.rough = 0.6; float s = max(-dot(ng, tr_sunDir), 0.0); if (s > 0.0) shine = m.alb * vec3(0.9, 1.1, 0.4) * tr_sun * s * 0.5 * tr_sunSeen(vP, tr_sunDir, false) / max(tr_unexpose * LAMP_GAIN, 1e-3); }
  else if (k < 11.5 || (k > 17.5 && k < 18.5)) {   // cloth, sails: the sun comes through
    bool sail = k > 17.5; if (sail) { float s = abs(fract(o.y / 0.95 + o.z * 0.06) - 0.5) * 0.95, u = tr_noise(vec2(o.y * 0.6, o.z * 0.8 + ph * 9.0)); m.alb *= 0.93 + 0.1 * u; m.alb *= 1.0 - 0.16 * smoothstep(0.012 + px, 0.004, 0.475 - s) * smoothstep(0.2, 0.03, px); n = normalize(n + vec3(0.0, 0.10 * (u - 0.5), 0.0)); }
    m.rough = 0.85; float s = max(-dot(ng, tr_sunDir), 0.0); if (s > 0.0) shine = m.alb * tr_sun * s * (sail ? 0.55 : 0.4) * tr_sunSeen(vP - ng * 0.05, tr_sunDir, true) / max(tr_unexpose * LAMP_GAIN, 1e-3);
  }
  else if (k < 12.5) m.rough = 0.85;
  else if (k < 14.5) { m.alb = k < 13.5 ? vec3(0.4, 0.01, 0.01) : vec3(0.01, 0.25, 0.06); m.rough = 0.15; m.coat = 1.0; shine = (k < 13.5 ? vec3(1.0, 0.05, 0.03) : vec3(0.05, 1.0, 0.35)) * tr_night * vC.z * 2.2; }
  else if (k < 15.5) { m.alb = vec3(0.65); m.rough = 0.12; m.coat = 1.0; shine = vec3(1.0, 0.93, 0.80) * tr_night * vC.z * vB.b * 2.4; }
  else if (k < 16.5) { m.alb = vec3(0.75, 0.70, 0.58); shine = vec3(1.0, 0.80, 0.52) * tr_night * 1.8; }
  else if (k < 17.5) { float g = tr_noise(o.xz * 14.0) * 0.5 + tr_noise(o.xz * 47.0) * 0.5; vec3 c = ph < 0.4 ? vec3(0.42, 0.31, 0.17) : ph < 0.75 ? vec3(0.23, 0.22, 0.21) : vec3(0.27, 0.13, 0.08); m.alb = c * (0.55 + 0.9 * mix(g, 0.5, smoothstep(0.02, 0.15, px))); m.rough = 0.95; }   // sand, gravel, spoil
  else if (k < 19.5) { float g = tr_noise(o.xz * 1.6 + ph * 20.0), w = smoothstep(0.55, 0.85, tr_noise(o.xz * vec2(2.6, 0.9) + ph * 60.0)); m.alb *= 0.78 + 0.35 * g; m.alb = mix(m.alb, vec3(0.13, 0.075, 0.045), w * 0.25); m.rough = 0.75; }   // painted deck
  else if (k > 21.5 && k < 22.5) {   // a warship's haze grey: plates 7 x 2.6 m each its own tone, weld seams, faint rust run down from edges and scuppers, black boot stripe, red below it
    float up = side; vec2 q = vec2(o.z + step(1.0, mod(floor(o.y / 2.6), 2.0)) * 3.5, o.y); vec2 c = floor(q / vec2(7.0, 2.6)), e = abs(fract(q / vec2(7.0, 2.6)) - 0.5) * vec2(7.0, 2.6); float far_ = smoothstep(0.5, 0.05, px);
    m.alb *= 0.93 + 0.12 * tr_hash(c + ph * 31.0) * far_; m.alb *= 0.90 + 0.18 * tr_noise(vec2(o.z * 0.05, o.y * 0.16) + 3.0); m.alb *= 1.0 - 0.22 * up * smoothstep(0.03 + px, 0.0, min(3.5 - e.x, 1.3 - e.y)) * smoothstep(0.25, 0.03, px);
    float a = tr_noise(vec2(o.z * 1.9, o.y * 0.10)), b = tr_noise(vec2(o.z * 0.35 + 9.0, o.y * 0.22)), run = smoothstep(0.60, 0.92, a * 0.62 + b * 0.5) * NAVY_RUST * up; m.alb = mix(m.alb, vec3(0.13, 0.062, 0.030), run); m.rough = 0.55 + 0.25 * run;
    float boot = smoothstep(1.55 + px, 1.5, o.y) * up; m.alb = mix(m.alb, vec3(0.022, 0.023, 0.025) + vec3(0.03, 0.035, 0.025) * a, boot); m.alb = mix(m.alb, vec3(0.16, 0.030, 0.022), smoothstep(0.25 + px, 0.2, o.y) * up); m.alb = mix(m.alb, vec3(0.045, 0.055, 0.03), wet * 0.6 * up);
  }
  else if (k > 22.5) {   // the flight deck's grit: near black, worn in patches, rubber laid down along the angled deck, oil, tie-down points every 1.9 m
    float g = tr_noise(o.xz * 0.13), h = tr_noise(o.xz * 0.9 + 5.0); m.alb *= 0.75 + 0.45 * g + 0.20 * h; float across = o.x - 8.0 + (o.z + 163.0) * 0.158, lane = exp(-pow(across / 5.0, 2.0)) * smoothstep(75.0, 20.0, o.z); m.alb *= 1.0 - 0.45 * lane * (0.5 + 0.5 * tr_noise(vec2(across * 2.6, o.z * 0.03)));
    m.alb = mix(m.alb, vec3(0.16, 0.135, 0.115), smoothstep(0.66, 0.9, tr_noise(vec2(o.x * 0.8 + 40.0, o.z * 0.12))) * 0.35 * (1.0 - lane)); float d = length((fract(o.xz / 1.9) - 0.5) * 1.9); m.alb *= 1.0 - 0.6 * smoothstep(0.13 + px, 0.10, d) * smoothstep(0.12, 0.02, px); m.alb *= 0.9 + 0.2 * mix(tr_noise(o.xz * 31.0), 0.5, smoothstep(0.02, 0.10, px)); m.rough = 0.92 - 0.25 * smoothstep(0.7, 0.9, h);
  }
  else { m.coat = 1.0; m.rough = 0.25; m.alb *= 0.96 + 0.06 * tr_noise(o.zy * 2.0 + ph * 30.0); m.alb = mix(m.alb, m.alb * vec3(0.80, 0.74, 0.55), smoothstep(0.5, 0.1, o.y) * 0.5); }   // glass fibre
  if (vC.x > 0.5) { m.ao = 0.7; shine += m.alb * vec3(1.0, 0.80, 0.55) * tr_night * CABIN_LIT; }
  ALBEDO = tr_air(tr_lit(m, vP, ng, n, v) + shine * tr_unexpose * LAMP_GAIN, vP);
}
