// wires.gdshaderinc — geo/wires.hpp's strips: power, telephone and tram wires. unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled.
// A wire is widened to WR_DOTS dots and made as much paler, so it neither breaks up nor crawls; from WR_FADE.x m it goes, at WR_FADE.y it is gone and its corners fall together.
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float WR_DOTS = 0.75;              // half the least width, dots
const vec2 WR_FADE = vec2(110.0, 190.0);
varying vec4 vP; varying vec3 vC; varying vec3 vT; varying vec2 vS;   // place, how much of the dot it fills; colour; the way it runs; edge
void vertex() {
  mat4 w = bjs_F * MODEL_MATRIX; vec3 p = (w * vec4(VERTEX, 1.0)).xyz, t = normalize(mat3(w) * NORMAL), e = CAMERA_POSITION_WORLD * vec3(1.0, 1.0, -1.0) - p; float d = max(length(e), 0.1), dot_ = 2.0 * d / (abs(PROJECTION_MATRIX[1][1]) * VIEWPORT_SIZE.y);
  vec3 s = cross(t, e / d); s /= max(length(s), 0.05); float half_ = max(UV.y, WR_DOTS * dot_), fade = 1.0 - smoothstep(WR_FADE.x, WR_FADE.y, d); half_ += 0.5 * dot_;
  vP = vec4(p, min(1.0, UV.y / (WR_DOTS * dot_)) * fade); vS = vec2(UV.x * half_, half_ - 0.5 * dot_); vC = COLOR.rgb; vT = t; p += s * UV.x * (fade > 0.0 ? half_ : 0.0); POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * vec4(p, 1.0);
}
void fragment() {
  float px = max(fwidth(vS.x), 1e-5), cover = clamp((vS.y - abs(vS.x)) / px + 0.5, 0.0, 1.0); vec3 v = normalize(tr_eye - vP.xyz), t = normalize(vT), s = normalize(cross(t, v) + vec3(1e-5)), n = normalize(v * sqrt(max(0.0, 1.0 - 0.8 * vS.x * vS.x / max(vS.y * vS.y, 1e-8))) + s * 0.9 * vS.x / max(vS.y, 1e-5));
  vec3 up = vec3(0.0, 1.0, 0.0); float sun = tr_sunSeen(vP.xyz, up, false), sh = sqrt(max(0.0, 1.0 - pow(dot(t, normalize(v + tr_sunDir)), 2.0)));   // the sun runs along it as a thin line
  vec3 c = vC * (tr_ambient(vP.xyz, n) + tr_sun * sun * max(dot(n, tr_sunDir), 0.0) / 3.14159) + tr_sun * sun * 0.012 * pow(sh, 60.0);
  ALBEDO = tr_air(c, vP.xyz); ALPHA = cover * vP.w;
}
