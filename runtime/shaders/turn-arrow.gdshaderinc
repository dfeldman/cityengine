// turn-arrow.gdshaderinc -- see turn-arrow.gdshader
#include "./bjs-common.gdshaderinc"
const float TA_SHAFT = 0.27;     // half a shaft's width, m; the head's half width and length; how soft the edges are
const float TA_HEAD = 1.05;
const float TA_HEAD_L = 2.9;
const float TA_SOFT = 0.16;
const float TA_NEAR = 26.0;      // m from the eye: full until here, gone at the second
const float TA_FAR = 42.0;
const float TA_PAST = 7.5;       // m from the eye: gone nearer than this, he rides over it
const float TA_DAY = 0.80;       // how bright, as painted, by day and at full night
const float TA_NIGHT = 0.72;
const float TA_STRONG = 1.35;    // times the strength the game gives
const float TA_PULL = 0.6;       // m: drawn this much nearer than it lies, so that a crowned road does not cut it
varying vec4 vTurn;
varying vec3 vAt;   // across, to the tip, from the eye

void vertex() {
  vec4 v = VIEW_MATRIX * MODEL_MATRIX * vec4(VERTEX, 1.0), p = PROJECTION_MATRIX * v, q = PROJECTION_MATRIX * vec4(v.xyz * (1.0 - TA_PULL / max(length(v.xyz), 2.0 * TA_PULL)), 1.0);
  vTurn = COLOR; vAt = vec3(UV, p.w); p.z = q.z / max(q.w, 1e-3) * p.w; POSITION = p;
}

void fragment() {
  float x = abs(vAt.x), l = vAt.y, soft = TA_SOFT + 0.5 * fwidth(vAt.x);
  float shaft = (1.0 - smoothstep(TA_SHAFT - soft * 0.5, TA_SHAFT + soft, x)) * smoothstep(TA_HEAD_L - 0.25, TA_HEAD_L, l);
  float head = 1.0 - smoothstep(-soft, soft, x - TA_HEAD * clamp(l / TA_HEAD_L, 0.0, 1.0)); head *= smoothstep(0.0, 0.25, l) * (1.0 - smoothstep(TA_HEAD_L, TA_HEAD_L + 0.2, l));
  vec3 c = vTurn.rgb * TA_DAY;
#ifdef TRACED
  c = tr_lin(vTurn.rgb * mix(TA_DAY, TA_NIGHT, tr_night));   // (as painted: the baker multiplies a plain shader by tr_unexpose itself)
#else
  c = bjs_lin(c);
#endif
  ALBEDO = c; ALPHA = clamp(max(shaft, head) * vTurn.a * TA_STRONG * (1.0 - smoothstep(TA_NEAR, TA_FAR, vAt.z)) * smoothstep(TA_PAST - 2.5, TA_PAST, vAt.z), 0.0, 1.0);
}
