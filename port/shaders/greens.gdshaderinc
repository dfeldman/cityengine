// greens.gdshaderinc: the scanned pots and plants (geo/greens.hpp, tools/greens-bake.py), drawn by godot/src/furniture_port.cpp, lit by traced.gdshaderinc.
// COLOR: r the layer / 255, g 1 where it is cut out (leaves). custom: rgb a tone of its own
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
uniform sampler2DArray grC : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2DArray grN : filter_linear_mipmap, repeat_enable;   // the relief's x y, roughness, shade
varying vec4 vA;   // place in the picture, layer, cut
varying vec4 vP;   // world, height over its foot
varying vec3 vN; varying vec3 vC;
void vertex() {
  vA = vec4(UV, floor(COLOR.r * 255.0 + 0.5), COLOR.g); vC = INSTANCE_CUSTOM.rgb; mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vec3 o = w[3].xyz;
  if (vA.w > 0.5) { float t = TIME * 1.3 + dot(o.xz, vec2(0.7, 1.1)), k = 0.012 * clamp(VERTEX.y * 2.0, 0.0, 1.5); q.x += k * (sin(t) + 0.5 * sin(t * 2.7 + VERTEX.x * 9.0)); q.z += k * cos(t * 0.83 + VERTEX.z * 7.0); }
  vP = vec4(q.xyz, VERTEX.y); vN = mat3(w) * NORMAL; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * vec4(q.xyz, 1.0);
}
void fragment() {
  vec3 at = vec3(vA.xy, vA.z); vec4 c = texture(grC, at); bool leaf = vA.w > 0.5; if (leaf && c.a < 0.42) discard; ENGINE_SHAPE_DONE; vec4 r = texture(grN, at);
  vec3 v = normalize(tr_eye - vP.xyz), ng = normalize(vN); if (dot(ng, v) < 0.0) ng = -ng;
  vec3 dx = dFdx(vP.xyz), dy = dFdy(vP.xyz); vec2 ux = dFdx(vA.xy), uy = dFdy(vA.xy); vec3 a = cross(dy, ng), b = cross(ng, dx), T = a * ux.x + b * uy.x, B = a * ux.y + b * uy.y; float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-12)); vec2 h = r.xy * 2.0 - 1.0;
  vec3 n = normalize(ng + (T * h.x - B * h.y) * k * (leaf ? 0.6 : 0.9)); TrMat m = tr_mat(c.rgb * vC, clamp(r.z, 0.25, 0.95)); m.ao = r.w * (leaf ? mix(0.6, 1.0, smoothstep(0.0, 0.3, vP.w)) : mix(0.7, 1.0, smoothstep(0.0, 0.08, vP.w)));
  if (leaf) m.rough = max(m.rough, 0.42); vec3 rad = tr_lit(m, vP.xyz, ng, n, v); float thru = max(-dot(ng, tr_sunDir), 0.0);
  if (leaf && thru > 0.02 && dot(tr_sun, vec3(1.0)) > 0.003) rad += m.alb * vec3(1.1, 1.05, 0.45) * tr_sun * thru * 0.45 * tr_sunSeen(vP.xyz, -ng, false);
  ALBEDO = tr_air(rad, vP.xyz);
}
