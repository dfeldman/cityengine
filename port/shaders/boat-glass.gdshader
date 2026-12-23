// boat-glass.gdshader: what one looks through on the port's own boats: the trip boats' vaults, the wheelhouses, the ferry's saloons (boat_fleet.hpp Boat::glass). People and seats behind are real.
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;
#define TRACED_DONE 1
#include "./bjs-common.gdshaderinc"
const float GLASS_F0 = 0.075;
const float GLASS_DIM = 0.13;   // what it keeps of the light behind it
varying vec3 vP; varying vec3 vN;
void vertex() { mat4 w = bjs_F * MODEL_MATRIX; vec4 q = w * vec4(VERTEX, 1.0); vP = q.xyz; vN = mat3(w) * NORMAL; POSITION = PROJECTION_MATRIX * VIEW_MATRIX * bjs_F * q; }
void fragment() {
  vec3 ng = normalize(vN), v = normalize(tr_eye - vP); if (dot(ng, v) < 0.0) ng = -ng; vec3 r = reflect(-v, ng); float F = GLASS_F0 + (1.0 - GLASS_F0) * pow(1.0 - max(dot(ng, v), 0.0), 5.0), s = max(dot(r, tr_sunDir), 0.0);
  vec3 c = tr_mirror(vP + ng * 0.15, r) * F + tr_ambient(vP, ng) * 0.012; if (s > 0.998) c += tr_sun * tr_sunSeen(vP, ng, false) * smoothstep(0.9988, 0.9998, s) * 30.0 * F; float a = clamp(F + GLASS_DIM, 0.0, 1.0);
  ALBEDO = tr_air(c / a, vP); ALPHA = a;
}
