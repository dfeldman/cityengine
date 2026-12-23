// letters-port.gdshaderinc -- the famous large name signs (geo/letter_signs.hpp, godot/src/letters_port.cpp, material "letters3d"): painted or metal letters by day, neon, lit faces and
// bulbs after dark, some chasing, blinking or flickering. CUSTOM0 = the colour and, in a, mode * 2 + strength; UV = (phase, 1 = a small part that goes far away); UV2 = the sign's place.

#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float FINE_CUT = 160.0;     // bulbs and thin braces are drawn this near (metres)
const float DAY_SHARE = 0.16;     // how much of its light a tube shows by day
const float GLOW = 0.95;          // a lit letter after dark: 1 = its colour at full on the screen (more burns it white)
const float LIT_DIM = 0.3;        // how much of the street's light a shining letter still shows
const float CHASE = 1.1;          // turns a second of the running bulbs
const float BLINK = 0.35;         // turns a second of a blinking sign
varying vec3 tW;
varying vec4 vC;
varying float vPhase;
varying float vFine;
uniform vec3 camPos;
uniform float time;
void vertex() {
  vec4 w = (bjs_F * MODEL_MATRIX) * vec4(VERTEX, 1.0); tW = w.xyz; vC = CUSTOM0; vPhase = UV.x; vFine = UV.y;
  vec4 q = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * w;
  if (UV.y > 0.5 && distance(camPos.xz, UV2) > FINE_CUT) q = vec4(2.0, 2.0, 2.0, 1.0);
  POSITION = q;
}
void fragment() {
  vec3 v = normalize(tr_eye - tW), fn = normalize(cross(dFdy(tW), dFdx(tW))); if (dot(fn, v) < 0.0) fn = -fn;
  float mode = floor(vC.a * 0.5 + 0.0005), k = max(vC.a - mode * 2.0, 0.0);
  float beat = mode < 0.5 ? 1.0 : mode < 1.5 ? 0.25 + 0.95 * smoothstep(0.35, 0.65, abs(fract(vPhase - time * CHASE) * 2.0 - 1.0)) : mode < 2.5 ? 0.12 + 0.88 * smoothstep(0.1, 0.16, fract(time * BLINK)) : (fract(sin(floor(time * 11.0)) * 4375.5) > 0.93 ? 0.45 : 1.0);
  TrMat m = tr_mat(tr_lin(vC.rgb) * (k > 0.05 ? 0.8 : 0.9), k > 0.05 ? 0.25 : 0.4);
  vec3 lit = tr_lit(m, tW, fn, fn, v);
  float dark = clamp(tr_night, 0.0, 1.0), on = min(k, 1.0); vec3 hue = vC.rgb * vC.rgb / max(max(vC.r, max(vC.g, vC.b)), 0.05);   // (a tube is purer in colour than the paint)
  lit *= mix(1.0, LIT_DIM, dark * on);
  lit += tr_show(mix(vC.rgb, hue, dark)) * k * beat * mix(DAY_SHARE, GLOW, dark);
  ALBEDO = tr_air(lit, tW);
}
